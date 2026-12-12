/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
#include <gtest/gtest.h>

#include <clocale>
#include <cstring>
#include <map>
#include <utility>

#include <QTemporaryDir>

#include "fontdesign/internal/io/fontexporter.h"
#include "fontdesign/internal/io/fontfacereader.h"
#include "fontdesign/internal/project/fontdesignproject.h"
#include "fontdesign/internal/project/projectcommands.h"
#include "fontdesign/internal/smufldatabase.h"

using namespace mu::fontdesign;
using namespace muse;

namespace {
io::path_t fontsRoot()
{
    return io::path_t(FONTDESIGN_FONTS_ROOT);
}

bool containsBytes(const std::vector<uint8_t>& haystack, const std::vector<uint8_t>& needle)
{
    return std::search(haystack.begin(), haystack.end(), needle.begin(), needle.end()) != haystack.end();
}

//! 有向面积符号（shoelace，含控制点足以判方向）：+1 = 逆时针（y 向上）
double contourSignedArea(const GlyphOutline::Contour& c)
{
    double area = 0.0;
    const size_t n = c.points.size();
    for (size_t i = 0; i < n; ++i) {
        const muse::PointF& p = c.points[i].pos;
        const muse::PointF& q = c.points[(i + 1) % n].pos;
        area += p.x() * q.y() - q.x() * p.y();
    }
    return area / 2.0;
}

std::vector<int> contourDirectionSigns(const GlyphOutline& outline)
{
    std::vector<int> signs;
    for (const GlyphOutline::Contour& c : outline.contours()) {
        signs.push_back(contourSignedArea(c) > 0 ? 1 : -1);
    }
    return signs;
}
}

class FontDesign_FontExportTests : public ::testing::Test
{
protected:
    void SetUp() override
    {
        m_db.init((fontsRoot() + "/smufl").toStdString());
        ASSERT_TRUE(m_db.isInited());
    }

    SmuflDatabase m_db;
};

TEST_F(FontDesign_FontExportTests, LelandExportOpensInFreeType)
{
    FontDesignProject project;
    Ret ret = project.load(fontsRoot() + "/leland/Leland.otf",
                           fontsRoot() + "/leland/leland_metadata.json", m_db);
    ASSERT_TRUE(ret) << ret.toString();

    FontExporter::Report report;
    std::vector<uint8_t> bytes;
    Ret buildRet = FontExporter::buildFontBytes(project, bytes, &report);
    ASSERT_TRUE(buildRet) << buildRet.toString();
    ASSERT_FALSE(bytes.empty());
    EXPECT_TRUE(report.ok);
    EXPECT_GT(report.numGlyphs, 1);

    // 写盘后用 FontFaceReader 回读
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    const io::path_t outPath = io::path_t(dir.path().toStdString()) + "/LelandExport.otf";
    Ret expRet = FontExporter::exportFont(project, outPath, &report);
    ASSERT_TRUE(expRet) << expRet.toString();

    FontFaceReader::FaceData face;
    Ret readRet = FontFaceReader::read(outPath, face);
    ASSERT_TRUE(readRet) << readRet.toString();
    EXPECT_EQ(static_cast<int>(face.upem), 1000);
    EXPECT_GE(static_cast<int>(face.glyphs.size()), 10);

    // 至少一个 SMuFL 符头码位存在
    bool hasNotehead = false;
    for (const auto& g : face.glyphs) {
        if (g.codepoint == 0xE0A4) {
            hasNotehead = true;
            EXPECT_FALSE(g.outline.isEmpty());
            EXPECT_GT(g.advance, 0);
            break;
        }
    }
    EXPECT_TRUE(hasNotehead);

    //! CFF Private DICT 操作符编码回归：defaultWidthX/nominalWidthX 是
    //! 单字节操作符 20/21（0x14/0x15），不是 12 x 转义（严格解析器会报错）
    const std::vector<uint8_t> GOOD_PRIVATE { 0x8b, 0x14, 0x8b, 0x15 };
    const std::vector<uint8_t> BAD_PRIVATE { 0x8b, 0x0c, 0x14, 0x8b, 0x0c, 0x15 };
    EXPECT_TRUE(containsBytes(bytes, GOOD_PRIVATE)) << "Private DICT missing single-byte width operators";
    EXPECT_FALSE(containsBytes(bytes, BAD_PRIVATE)) << "Private DICT uses invalid escaped width operators";

    //! 轮廓方向（镂空）在导出往返中保持：gClef 外轮廓与内孔方向符号序列一致
    auto findGlyph = [](const FontFaceReader::FaceData& data, char32_t code) -> const FontFaceReader::FaceGlyph* {
        for (const auto& g : data.glyphs) {
            if (g.codepoint == code) {
                return &g;
            }
        }
        return nullptr;
    };

    FontFaceReader::FaceData sourceFace;
    ASSERT_TRUE(FontFaceReader::read(fontsRoot() + "/leland/Leland.otf", sourceFace));

    const FontFaceReader::FaceGlyph* srcClef = findGlyph(sourceFace, 0xE050);
    const FontFaceReader::FaceGlyph* expClef = findGlyph(face, 0xE050);
    ASSERT_TRUE(srcClef != nullptr);
    ASSERT_TRUE(expClef != nullptr);
    EXPECT_GE(srcClef->outline.contours().size(), size_t(2)) << "gClef should have holes";
    EXPECT_EQ(contourDirectionSigns(srcClef->outline), contourDirectionSigns(expClef->outline))
        << "contour winding directions changed across export round-trip";
}

TEST_F(FontDesign_FontExportTests, PreservesSourceLicenseAndFsType)
{
    // 源字体的授权信息（版权/许可证名记录 + fsType 嵌入位）必须保留到导出字体，
    // 否则 OFL 派生字体会丢失必需的版权/许可声明。
    FontFaceReader::FaceData source;
    ASSERT_TRUE(FontFaceReader::read(fontsRoot() + "/leland/Leland.otf", source));
    // Leland 属 SIL OFL，含版权(0)与许可证(13)记录
    ASSERT_TRUE(source.legalNameRecords.count(0) > 0) << "source has no copyright record";

    FontDesignProject project;
    Ret ret = project.load(fontsRoot() + "/leland/Leland.otf",
                           fontsRoot() + "/leland/leland_metadata.json", m_db);
    ASSERT_TRUE(ret) << ret.toString();

    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    const io::path_t outPath = io::path_t(dir.path().toStdString()) + "/LelandLicensed.otf";
    FontExporter::Report report;
    ASSERT_TRUE(FontExporter::exportFont(project, outPath, &report));

    FontFaceReader::FaceData exported;
    ASSERT_TRUE(FontFaceReader::read(outPath, exported));

    EXPECT_EQ(exported.fsType, source.fsType) << "fsType embedding bits not preserved";
    ASSERT_TRUE(exported.legalNameRecords.count(0) > 0) << "copyright record dropped on export";
    EXPECT_EQ(exported.legalNameRecords.at(0), source.legalNameRecords.at(0));
    if (source.legalNameRecords.count(13) > 0) {
        ASSERT_TRUE(exported.legalNameRecords.count(13) > 0) << "license record dropped on export";
        EXPECT_EQ(exported.legalNameRecords.at(13), source.legalNameRecords.at(13));
    }
}

TEST_F(FontDesign_FontExportTests, EditedAdvanceSurvivesExport)
{
    FontDesignProject project;
    Ret ret = project.load(fontsRoot() + "/leland/Leland.otf",
                           fontsRoot() + "/leland/leland_metadata.json", m_db);
    ASSERT_TRUE(ret) << ret.toString();

    const char32_t code = 0xE0A4;
    const GlyphItem* before = project.glyph(code);
    ASSERT_NE(before, nullptr);
    const double newAdv = project.spatium() * 2.5;
    project.undoStack().push(std::make_unique<SetAdvanceCommand>(&project, code, newAdv));

    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    const io::path_t outPath = io::path_t(dir.path().toStdString()) + "/edited.otf";
    FontExporter::Report report;
    ASSERT_TRUE(FontExporter::exportFont(project, outPath, &report));

    FontFaceReader::FaceData face;
    ASSERT_TRUE(FontFaceReader::read(outPath, face));
    bool found = false;
    for (const auto& g : face.glyphs) {
        if (g.codepoint == code) {
            found = true;
            EXPECT_NEAR(g.advance, newAdv, 1.0);
            break;
        }
    }
    EXPECT_TRUE(found);
}

//! 16 位字段放不下的数值必须报错，而不是回绕后写出坏字体
TEST_F(FontDesign_FontExportTests, RejectsOutOfRangeAdvance)
{
    FontDesignProject project;
    ASSERT_TRUE(project.load(fontsRoot() + "/leland/Leland.otf",
                             fontsRoot() + "/leland/leland_metadata.json", m_db));

    project.undoStack().push(std::make_unique<SetAdvanceCommand>(&project, 0xE0A4, 40000.0));

    std::vector<uint8_t> bytes;
    EXPECT_FALSE(FontExporter::buildFontBytes(project, bytes));

    project.undoStack().undo();
    EXPECT_TRUE(FontExporter::buildFontBytes(project, bytes));
}

TEST_F(FontDesign_FontExportTests, RejectsOutOfRangeCoordinates)
{
    FontDesignProject project;
    ASSERT_TRUE(project.load(fontsRoot() + "/leland/Leland.otf",
                             fontsRoot() + "/leland/leland_metadata.json", m_db));

    GlyphOutline outline;
    outline.contours().push_back(GlyphOutline::rectContour(RectF(0, 0, 40000, 100)));
    project.undoStack().push(std::make_unique<ReplaceOutlineCommand>(&project, 0xE0A4, outline));

    std::vector<uint8_t> bytes;
    EXPECT_FALSE(FontExporter::buildFontBytes(project, bytes));
}

//! upem ≠ 1000 时 CFF 要写 FontMatrix（实数）。曾用 snprintf 格式化：
//! 小数点为逗号的 locale 下逗号被丢弃，矩阵变成天文数字
TEST_F(FontDesign_FontExportTests, BytesDoNotDependOnNumericLocale)
{
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());

    NewFontParams params;
    params.fontName = "LocaleProbe";
    params.fontVersion = 1.25;
    params.upem = 2048.0;
    params.folder = io::path_t(dir.path().toStdString());

    FontDesignProject project;
    ASSERT_TRUE(project.createNew(params, m_db));

    const RectF rect(100, 200, 600, 400);
    GlyphOutline outline;
    outline.contours().push_back(GlyphOutline::rectContour(rect));
    project.undoStack().push(std::make_unique<ReplaceOutlineCommand>(&project, 0xE0A4, outline));

    std::vector<uint8_t> reference;
    ASSERT_TRUE(FontExporter::buildFontBytes(project, reference));

    const std::string previous = std::setlocale(LC_NUMERIC, nullptr);
    if (!std::setlocale(LC_NUMERIC, "de_DE.UTF-8")) {
        GTEST_SKIP() << "de_DE.UTF-8 locale is not available";
    }
    std::vector<uint8_t> underCommaLocale;
    Ret ret = FontExporter::buildFontBytes(project, underCommaLocale);
    std::setlocale(LC_NUMERIC, previous.c_str());

    ASSERT_TRUE(ret) << ret.toString();
    EXPECT_EQ(reference, underCommaLocale);

    // 回读：upem 与轮廓坐标原样（FontMatrix 写坏的话坐标会被缩放）
    const io::path_t outPath = io::path_t(dir.path().toStdString()) + "/LocaleProbe.otf";
    ASSERT_TRUE(FontExporter::writeFontBytes(reference, outPath));

    FontFaceReader::FaceData face;
    ASSERT_TRUE(FontFaceReader::read(outPath, face));
    EXPECT_DOUBLE_EQ(face.upem, 2048.0);
    ASSERT_EQ(face.glyphs.size(), 1u);
    const RectF bbox = face.glyphs.front().outline.boundingRect();
    EXPECT_NEAR(bbox.x(), rect.x(), 1.0);
    EXPECT_NEAR(bbox.y(), rect.y(), 1.0);
    EXPECT_NEAR(bbox.width(), rect.width(), 1.0);
    EXPECT_NEAR(bbox.height(), rect.height(), 1.0);
}

//! 本模块写出的字体带自己的 vendor ID 与字形名：再次打开时据此判断无需备份、并能按名字对上元数据
TEST_F(FontDesign_FontExportTests, ExportedFontCarriesVendorIdAndGlyphNames)
{
    FontDesignProject project;
    ASSERT_TRUE(project.load(fontsRoot() + "/leland/Leland.otf",
                             fontsRoot() + "/leland/leland_metadata.json", m_db));
    EXPECT_TRUE(project.backupBeforeOverwrite());      // Leland 不是本模块写出的

    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    const io::path_t outPath = io::path_t(dir.path().toStdString()) + "/Leland.otf";
    ASSERT_TRUE(FontExporter::exportFont(project, outPath));

    FontFaceReader::FaceData face;
    ASSERT_TRUE(FontFaceReader::read(outPath, face));
    EXPECT_EQ(face.vendorId, std::string(FontFaceReader::VENDOR_ID));

    FontDesignProject reopened;
    ASSERT_TRUE(reopened.load(outPath, io::path_t(), m_db));
    EXPECT_FALSE(reopened.backupBeforeOverwrite());

    bool foundName = false;
    for (const FontFaceReader::FaceGlyph& g : face.glyphs) {
        if (g.codepoint == 0xE0A4) {
            foundName = true;
            EXPECT_EQ(g.name, std::string("noteheadBlack"));
        }
    }
    EXPECT_TRUE(foundName);
}

namespace {
uint16_t readU16BE(const std::vector<uint8_t>& buf, size_t at)
{
    return static_cast<uint16_t>((static_cast<uint16_t>(buf[at]) << 8) | buf[at + 1]);
}

uint32_t readU32BE(const std::vector<uint8_t>& buf, size_t at)
{
    return (uint32_t(buf[at]) << 24) | (uint32_t(buf[at + 1]) << 16)
           | (uint32_t(buf[at + 2]) << 8) | uint32_t(buf[at + 3]);
}

uint32_t sfntChecksum(const uint8_t* data, size_t len)
{
    uint32_t sum = 0;
    size_t i = 0;
    for (; i + 3 < len; i += 4) {
        sum += (uint32_t(data[i]) << 24) | (uint32_t(data[i + 1]) << 16)
               | (uint32_t(data[i + 2]) << 8) | uint32_t(data[i + 3]);
    }
    if (i < len) {
        uint32_t tail = 0;
        for (int s = 24; i < len; ++i, s -= 8) {
            tail |= uint32_t(data[i]) << s;
        }
        sum += tail;
    }
    return sum;
}

struct ParsedGsub {
    bool present = false;
    bool checksumOk = false;
    bool wholeFontChecksumOk = false;
    bool coverageSorted = false;
    bool ligatureSetsDescending = false;
    std::string scriptTag;
    std::string featureTag;
    // component glyph IDs -> target ligature glyph ID
    std::vector<std::pair<std::vector<uint16_t>, uint16_t> > rules;
};

ParsedGsub parseGsubLiga(const std::vector<uint8_t>& font)
{
    ParsedGsub out;
    if (font.size() < 12) {
        return out;
    }
    out.wholeFontChecksumOk = (sfntChecksum(font.data(), font.size()) == 0xB1B0AFBAu);

    const uint16_t numTables = readU16BE(font, 4);
    uint32_t gsubOff = 0;
    uint32_t gsubLen = 0;
    uint32_t gsubSum = 0;
    for (uint16_t i = 0; i < numTables; ++i) {
        const size_t rec = 12 + size_t(i) * 16;
        if (rec + 16 > font.size()) {
            return out;
        }
        if (std::memcmp(font.data() + rec, "GSUB", 4) == 0) {
            out.present = true;
            gsubSum = readU32BE(font, rec + 4);
            gsubOff = readU32BE(font, rec + 8);
            gsubLen = readU32BE(font, rec + 12);
            break;
        }
    }
    if (!out.present || gsubOff + gsubLen > font.size() || gsubLen < 10) {
        return out;
    }
    out.checksumOk = (sfntChecksum(font.data() + gsubOff, gsubLen) == gsubSum);

    const uint16_t maj = readU16BE(font, gsubOff + 0);
    const uint16_t minv = readU16BE(font, gsubOff + 2);
    if (maj != 1 || minv != 0) {
        return out;
    }
    const size_t scriptListPos = gsubOff + readU16BE(font, gsubOff + 4);
    const size_t featureListPos = gsubOff + readU16BE(font, gsubOff + 6);
    const size_t lookupListPos = gsubOff + readU16BE(font, gsubOff + 8);

    if (readU16BE(font, scriptListPos) >= 1) {
        out.scriptTag.assign(reinterpret_cast<const char*>(font.data() + scriptListPos + 2), 4);
    }
    if (readU16BE(font, featureListPos) >= 1) {
        out.featureTag.assign(reinterpret_cast<const char*>(font.data() + featureListPos + 2), 4);
    }

    const uint16_t lookupCount = readU16BE(font, lookupListPos);
    if (lookupCount < 1) {
        return out;
    }
    const size_t lookupPos = lookupListPos + readU16BE(font, lookupListPos + 2);
    const uint16_t lookupType = readU16BE(font, lookupPos);
    const uint16_t subtableCount = readU16BE(font, lookupPos + 4);
    if (lookupType != 4 || subtableCount < 1) {
        return out;
    }

    const size_t subPos = lookupPos + readU16BE(font, lookupPos + 6);
    const uint16_t substFormat = readU16BE(font, subPos);
    const size_t covPos = subPos + readU16BE(font, subPos + 2);
    const uint16_t ligSetCount = readU16BE(font, subPos + 4);
    if (substFormat != 1 || readU16BE(font, covPos) != 1 || readU16BE(font, covPos + 2) != ligSetCount) {
        return out;
    }

    out.coverageSorted = true;
    out.ligatureSetsDescending = true;
    uint16_t prevFirst = 0;
    for (uint16_t i = 0; i < ligSetCount; ++i) {
        const uint16_t firstGlyph = readU16BE(font, covPos + 4 + size_t(i) * 2);
        if (i > 0 && firstGlyph <= prevFirst) {
            out.coverageSorted = false;
        }
        prevFirst = firstGlyph;

        const size_t setPos = subPos + readU16BE(font, subPos + 6 + size_t(i) * 2);
        const uint16_t ligCount = readU16BE(font, setPos);
        size_t prevCompCount = SIZE_MAX;
        for (uint16_t j = 0; j < ligCount; ++j) {
            const size_t ligPos = setPos + readU16BE(font, setPos + 2 + size_t(j) * 2);
            const uint16_t targetGlyph = readU16BE(font, ligPos);
            const uint16_t compCount = readU16BE(font, ligPos + 2);
            if (compCount > prevCompCount) {
                out.ligatureSetsDescending = false;
            }
            prevCompCount = compCount;

            std::vector<uint16_t> comps;
            comps.reserve(compCount);
            comps.push_back(firstGlyph);
            for (uint16_t k = 1; k < compCount; ++k) {
                comps.push_back(readU16BE(font, ligPos + 4 + size_t(k - 1) * 2));
            }
            out.rules.emplace_back(std::move(comps), targetGlyph);
        }
    }

    return out;
}

std::map<char32_t, uint16_t> readCmapFromSfnt(const std::vector<uint8_t>& font,
                                              const std::vector<char32_t>& codepoints)
{
    std::map<char32_t, uint16_t> result;
    if (font.size() < 12) {
        return result;
    }
    const uint16_t numTables = readU16BE(font, 4);
    uint32_t cmapOff = 0;
    uint32_t cmapLen = 0;
    for (uint16_t i = 0; i < numTables; ++i) {
        const size_t rec = 12 + size_t(i) * 16;
        if (rec + 16 > font.size()) {
            return result;
        }
        if (std::memcmp(font.data() + rec, "cmap", 4) == 0) {
            cmapOff = readU32BE(font, rec + 8);
            cmapLen = readU32BE(font, rec + 12);
            break;
        }
    }
    if (cmapOff == 0 || cmapOff + cmapLen > font.size() || cmapLen < 4) {
        return result;
    }

    const uint16_t numSubtables = readU16BE(font, cmapOff + 2);
    for (uint16_t i = 0; i < numSubtables; ++i) {
        const size_t subRec = cmapOff + 4 + size_t(i) * 8;
        if (subRec + 8 > font.size()) {
            break;
        }
        const size_t subOff = cmapOff + readU32BE(font, subRec + 4);
        if (subOff + 2 > font.size()) {
            continue;
        }
        const uint16_t fmt = readU16BE(font, subOff);
        if (fmt == 12 && subOff + 16 <= font.size()) {
            const uint32_t numGroups = readU32BE(font, subOff + 12);
            for (char32_t cp : codepoints) {
                for (uint32_t g = 0; g < numGroups; ++g) {
                    const size_t gp = subOff + 16 + size_t(g) * 12;
                    if (gp + 12 > font.size()) {
                        break;
                    }
                    const uint32_t startCp = readU32BE(font, gp);
                    const uint32_t endCp = readU32BE(font, gp + 4);
                    const uint32_t startGid = readU32BE(font, gp + 8);
                    if (cp >= startCp && cp <= endCp) {
                        result[cp] = static_cast<uint16_t>(startGid + (cp - startCp));
                        break;
                    }
                }
            }
            return result;
        }
    }
    return result;
}
}

TEST_F(FontDesign_FontExportTests, ExportsGsubLigaForStandardDynamics)
{
    FontDesignProject project;
    ASSERT_TRUE(project.load(fontsRoot() + "/leland/Leland.otf",
                             fontsRoot() + "/leland/leland_metadata.json", m_db));

    std::vector<uint8_t> bytes;
    ASSERT_TRUE(FontExporter::buildFontBytes(project, bytes));

    const ParsedGsub gsub = parseGsubLiga(bytes);
    ASSERT_TRUE(gsub.present);
    EXPECT_TRUE(gsub.checksumOk);
    EXPECT_TRUE(gsub.wholeFontChecksumOk);
    EXPECT_EQ(gsub.scriptTag, "DFLT");
    EXPECT_EQ(gsub.featureTag, "liga");
    EXPECT_TRUE(gsub.coverageSorted);
    EXPECT_TRUE(gsub.ligatureSetsDescending);

    const std::vector<char32_t> cps = {
        0xE520, 0xE521, 0xE522, 0xE523, 0xE524, 0xE525,
        0xE527, 0xE528, 0xE529, 0xE52A, 0xE52B, 0xE52C, 0xE52D, 0xE52E,
        0xE52F, 0xE530, 0xE534, 0xE536, 0xE537, 0xE538, 0xE539, 0xE53D
    };
    const auto gids = readCmapFromSfnt(bytes, cps);
    ASSERT_TRUE(gids.count(0xE521) && gids.count(0xE520) && gids.count(0xE52C));

    auto findTarget = [&](const std::vector<char32_t>& seq) -> uint16_t {
        std::vector<uint16_t> compGids;
        for (char32_t cp : seq) {
            auto it = gids.find(cp);
            if (it == gids.end()) {
                return 0;
            }
            compGids.push_back(it->second);
        }
        for (const auto& rule : gsub.rules) {
            if (rule.first == compGids) {
                return rule.second;
            }
        }
        return 0;
    };

    EXPECT_EQ(findTarget({ 0xE521, 0xE520 }), gids.at(0xE52C)); // m + p -> dynamicMP
    EXPECT_EQ(findTarget({ 0xE521, 0xE522 }), gids.at(0xE52D)); // m + f -> dynamicMF
    EXPECT_EQ(findTarget({ 0xE520, 0xE520 }), gids.at(0xE52B)); // p + p -> dynamicPP
    EXPECT_EQ(findTarget({ 0xE520, 0xE520, 0xE520 }), gids.at(0xE52A)); // ppp -> dynamicPPP
    EXPECT_EQ(findTarget({ 0xE522, 0xE522 }), gids.at(0xE52F)); // f + f -> dynamicFF
    EXPECT_EQ(findTarget({ 0xE524, 0xE522, 0xE520, 0xE520 }), gids.at(0xE538)); // sfpp
    EXPECT_EQ(findTarget({ 0xE523, 0xE522, 0xE525 }), gids.at(0xE53D)); // rfz
}

TEST_F(FontDesign_FontExportTests, GsubSkipsEmptyGlyphsAndValidatesMetadataLigatures)
{
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());

    NewFontParams params;
    params.fontName = "GsubProbe";
    params.fontVersion = 1.0;
    params.upem = 1000.0;
    params.folder = io::path_t(dir.path().toStdString());

    FontDesignProject project;
    ASSERT_TRUE(project.createNew(params, m_db));

    auto makeBox = [](double w) {
        GlyphOutline o;
        o.contours().push_back(GlyphOutline::rectContour(RectF(0, 0, w, 200)));
        return o;
    };

    // 仅有一个非连字符头时不应写出 GSUB 表
    project.undoStack().push(std::make_unique<ReplaceOutlineCommand>(&project, 0xE0A4, makeBox(300)));
    {
        std::vector<uint8_t> minimalBytes;
        ASSERT_TRUE(FontExporter::buildFontBytes(project, minimalBytes));
        EXPECT_FALSE(parseGsubLiga(minimalBytes).present);
    }

    // 绘制 m, p, f, dynamicMF（非空），但 dynamicMP 留空槽位
    project.undoStack().push(std::make_unique<ReplaceOutlineCommand>(&project, 0xE520, makeBox(250))); // dynamicPiano
    project.undoStack().push(std::make_unique<ReplaceOutlineCommand>(&project, 0xE521, makeBox(350))); // dynamicMezzo
    project.undoStack().push(std::make_unique<ReplaceOutlineCommand>(&project, 0xE522, makeBox(280))); // dynamicForte
    project.undoStack().push(std::make_unique<ReplaceOutlineCommand>(&project, 0xE52D, makeBox(580))); // dynamicMF
    project.ensureGlyph(0xE52C); // dynamicMP 存在但无轮廓

    // 有效的自定义 metadata.ligatures 条目（PUA 0xF600，通用名 uniF600）
    project.undoStack().push(std::make_unique<ReplaceOutlineCommand>(&project, 0xF600, makeBox(700)));
    LigatureInfo customLig;
    customLig.codepoint = 0xF600;
    customLig.componentGlyphs = { "dynamicMezzo", "dynamicPiano", "dynamicForte" };
    project.metadata().ligatures["customMpf"] = customLig;

    // 指向已有名冲突字形（0xE0A4 = noteheadBlack）的脏 metadata.ligatures 条目必须被忽略
    LigatureInfo bogusLig;
    bogusLig.codepoint = 0xE0A4;
    bogusLig.componentGlyphs = { "dynamicForte", "dynamicPiano" };
    project.metadata().ligatures["bogusDynamicFp"] = bogusLig;

    std::vector<uint8_t> bytes;
    ASSERT_TRUE(FontExporter::buildFontBytes(project, bytes));

    const ParsedGsub gsub = parseGsubLiga(bytes);
    ASSERT_TRUE(gsub.present);
    EXPECT_TRUE(gsub.checksumOk);
    EXPECT_TRUE(gsub.wholeFontChecksumOk);
    EXPECT_TRUE(gsub.coverageSorted);
    EXPECT_TRUE(gsub.ligatureSetsDescending);

    const auto gids = readCmapFromSfnt(bytes, { 0xE0A4, 0xE520, 0xE521, 0xE522, 0xE52C, 0xE52D, 0xF600 });
    ASSERT_TRUE(gids.count(0xE520) && gids.count(0xE521) && gids.count(0xE522)
                && gids.count(0xE52D) && gids.count(0xF600));

    auto hasRule = [&](const std::vector<char32_t>& seq, char32_t targetCp) {
        std::vector<uint16_t> compGids;
        for (char32_t cp : seq) {
            compGids.push_back(gids.at(cp));
        }
        const uint16_t targetGid = gids.at(targetCp);
        for (const auto& rule : gsub.rules) {
            if (rule.first == compGids && rule.second == targetGid) {
                return true;
            }
        }
        return false;
    };

    EXPECT_TRUE(hasRule({ 0xE521, 0xE522 }, 0xE52D));             // m+f -> dynamicMF
    EXPECT_TRUE(hasRule({ 0xE521, 0xE520, 0xE522 }, 0xF600));     // customMpf
    EXPECT_FALSE(hasRule({ 0xE521, 0xE520 }, 0xE52C));            // 空轮廓 dynamicMP 不生成连字
    EXPECT_FALSE(hasRule({ 0xE522, 0xE520 }, 0xE0A4));            // 字形名冲突的脏条目被忽略
    EXPECT_EQ(gsub.rules.size(), size_t(2));
}
