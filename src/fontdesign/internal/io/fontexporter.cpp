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
#include "fontexporter.h"

#include <cmath>
#include <cstdio>

#include <QByteArray>
#include <QSaveFile>

#include <ft2build.h>
#include FT_FREETYPE_H

#include "translation.h"

#include "cffwriter.h"
#include "sfntwriter.h"

#include "../project/fontdesignproject.h"

#include "log.h"

using namespace mu::fontdesign;
using namespace muse;

namespace {
//! 导出格式的数值上限：超出时各表里的 16 位字段会回绕，写出的是坏字体，必须拒绝导出。
constexpr int MIN_UPEM = 16;
constexpr int MAX_UPEM = 16384;
constexpr size_t MAX_GLYPHS = 64000;        // CFF SID ≤ 64999，sfnt 字形索引 16 位
constexpr int MAX_ADVANCE = 32767;          // Type2 charstring 数值为 16.16 定点
constexpr double MAX_COORD = 32767.0;       // head/CFF FontBBox 为 int16

QString glyphLabel(const CffWriter::GlyphInput& glyph)
{
    return QStringLiteral("U+%1 %2")
           .arg(QString::number(static_cast<uint>(glyph.codepoint), 16).toUpper().rightJustified(4, u'0'),
                QString::fromStdString(glyph.name));
}

//! 按 charstring 的写法走一遍轮廓：绝对坐标要落在 int16 内，
//! 相邻点的相对位移（charstring 写的是位移）也要落在 16.16 定点范围内
bool outlineEncodable(const GlyphOutline& outline)
{
    auto fits = [](double v) {
        return std::isfinite(v) && std::abs(v) <= MAX_COORD;
    };

    double curX = 0.0;
    double curY = 0.0;
    for (const GlyphOutline::Contour& contour : outline.contours()) {
        const auto& pts = contour.points;
        if (pts.size() < 2) {
            continue;
        }
        for (size_t i = 0; i <= pts.size(); ++i) {
            const muse::PointF& p = pts[i % pts.size()].pos;     // 末尾回到起点（闭合）
            if (!fits(p.x()) || !fits(p.y()) || !fits(p.x() - curX) || !fits(p.y() - curY)) {
                return false;
            }
            curX = p.x();
            curY = p.y();
        }
    }
    return true;
}

Ret checkExportLimits(const CffWriter::Input& input)
{
    if (input.upem < MIN_UPEM || input.upem > MAX_UPEM) {
        return make_ret(Ret::Code::UnknownError,
                        qtrc("fontdesign", "Units per em must be between %1 and %2.")
                        .arg(MIN_UPEM).arg(MAX_UPEM).toStdString());
    }

    if (input.glyphs.size() > MAX_GLYPHS) {
        return make_ret(Ret::Code::UnknownError,
                        qtrc("fontdesign", "The font has too many glyphs to export (%1; the limit is %2).")
                        .arg(input.glyphs.size()).arg(MAX_GLYPHS).toStdString());
    }

    for (const CffWriter::GlyphInput& glyph : input.glyphs) {
        if (glyph.advance < 0 || glyph.advance > MAX_ADVANCE) {
            return make_ret(Ret::Code::UnknownError,
                            qtrc("fontdesign", "Glyph %1 has an advance width outside the supported range (0 to %2 font units).")
                            .arg(glyphLabel(glyph)).arg(MAX_ADVANCE).toStdString());
        }
        if (!outlineEncodable(glyph.outline)) {
            return make_ret(Ret::Code::UnknownError,
                            qtrc("fontdesign", "Glyph %1 has outline coordinates outside the supported range (±%2 font units).")
                            .arg(glyphLabel(glyph)).arg(static_cast<int>(MAX_COORD)).toStdString());
        }
    }

    return make_ok();
}

bool isHexDigit(char c)
{
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f');
}

bool isGenericUniName(const std::string& name)
{
    if (name.empty()) {
        return true;
    }
    if (name.size() >= 7 && name.compare(0, 3, "uni") == 0) {
        for (size_t i = 3; i < name.size(); ++i) {
            if (!isHexDigit(name[i])) {
                return false;
            }
        }
        return true;
    }
    return false;
}

std::vector<SfntWriter::Ligature> collectLigatures(const FontDesignProject& project,
                                                   const CffWriter::Input& cffIn)
{
    std::map<char32_t, uint16_t> nonEmptyByCode;
    std::map<std::string, uint16_t> nonEmptyByName;

    for (size_t i = 1; i < cffIn.glyphs.size(); ++i) {
        const CffWriter::GlyphInput& g = cffIn.glyphs[i];
        if (g.outline.isEmpty()) {
            continue;
        }
        const uint16_t gid = static_cast<uint16_t>(i);
        if (g.codepoint != 0) {
            nonEmptyByCode[g.codepoint] = gid;
        }
        if (!g.name.empty()) {
            nonEmptyByName.emplace(g.name, gid);
        }
    }

    std::vector<SfntWriter::Ligature> out;

    // 1. 23 组标准 SMuFL 组合力度（U+E527..U+E53D）
    constexpr char32_t DYN_P = 0xE520;
    constexpr char32_t DYN_M = 0xE521;
    constexpr char32_t DYN_F = 0xE522;
    constexpr char32_t DYN_R = 0xE523;
    constexpr char32_t DYN_S = 0xE524;
    constexpr char32_t DYN_Z = 0xE525;

    struct StandardDynamicLigature {
        char32_t components[6];
        size_t count;
        char32_t target;
    };

    static constexpr StandardDynamicLigature STANDARD_DYNAMIC_LIGATURES[] = {
        { { DYN_P, DYN_P, DYN_P, DYN_P, DYN_P, DYN_P }, 6, 0xE527 }, // dynamicPPPPPP
        { { DYN_P, DYN_P, DYN_P, DYN_P, DYN_P, 0 },     5, 0xE528 }, // dynamicPPPPP
        { { DYN_P, DYN_P, DYN_P, DYN_P, 0, 0 },         4, 0xE529 }, // dynamicPPPP
        { { DYN_P, DYN_P, DYN_P, 0, 0, 0 },             3, 0xE52A }, // dynamicPPP
        { { DYN_P, DYN_P, 0, 0, 0, 0 },                 2, 0xE52B }, // dynamicPP
        { { DYN_M, DYN_P, 0, 0, 0, 0 },                 2, 0xE52C }, // dynamicMP
        { { DYN_M, DYN_F, 0, 0, 0, 0 },                 2, 0xE52D }, // dynamicMF
        { { DYN_P, DYN_F, 0, 0, 0, 0 },                 2, 0xE52E }, // dynamicPF
        { { DYN_F, DYN_F, 0, 0, 0, 0 },                 2, 0xE52F }, // dynamicFF
        { { DYN_F, DYN_F, DYN_F, 0, 0, 0 },             3, 0xE530 }, // dynamicFFF
        { { DYN_F, DYN_F, DYN_F, DYN_F, 0, 0 },         4, 0xE531 }, // dynamicFFFF
        { { DYN_F, DYN_F, DYN_F, DYN_F, DYN_F, 0 },     5, 0xE532 }, // dynamicFFFFF
        { { DYN_F, DYN_F, DYN_F, DYN_F, DYN_F, DYN_F }, 6, 0xE533 }, // dynamicFFFFFF
        { { DYN_F, DYN_P, 0, 0, 0, 0 },                 2, 0xE534 }, // dynamicFortePiano
        { { DYN_F, DYN_Z, 0, 0, 0, 0 },                 2, 0xE535 }, // dynamicForzando
        { { DYN_S, DYN_F, 0, 0, 0, 0 },                 2, 0xE536 }, // dynamicSforzando1
        { { DYN_S, DYN_F, DYN_P, 0, 0, 0 },             3, 0xE537 }, // dynamicSforzandoPiano
        { { DYN_S, DYN_F, DYN_P, DYN_P, 0, 0 },         4, 0xE538 }, // dynamicSforzandoPianissimo
        { { DYN_S, DYN_F, DYN_Z, 0, 0, 0 },             3, 0xE539 }, // dynamicSforzato
        { { DYN_S, DYN_F, DYN_Z, DYN_P, 0, 0 },         4, 0xE53A }, // dynamicSforzatoPiano
        { { DYN_S, DYN_F, DYN_F, DYN_Z, 0, 0 },         4, 0xE53B }, // dynamicSforzatoFF
        { { DYN_R, DYN_F, 0, 0, 0, 0 },                 2, 0xE53C }, // dynamicRinforzando1
        { { DYN_R, DYN_F, DYN_Z, 0, 0, 0 },             3, 0xE53D }, // dynamicRinforzando2
    };

    for (const StandardDynamicLigature& rule : STANDARD_DYNAMIC_LIGATURES) {
        const auto targetIt = nonEmptyByCode.find(rule.target);
        if (targetIt == nonEmptyByCode.end()) {
            continue;
        }
        SfntWriter::Ligature lig;
        lig.ligatureGlyph = targetIt->second;
        lig.components.reserve(rule.count);
        bool allFound = true;
        for (size_t k = 0; k < rule.count; ++k) {
            const auto compIt = nonEmptyByCode.find(rule.components[k]);
            if (compIt == nonEmptyByCode.end()) {
                allFound = false;
                break;
            }
            lig.components.push_back(compIt->second);
        }
        if (allFound) {
            out.push_back(std::move(lig));
        }
    }

    // 2. metadata.ligatures 中的有效自定义连字
    for (const auto& pair : project.metadata().ligatures) {
        const std::string& ligName = pair.first;
        const LigatureInfo& info = pair.second;
        if (info.codepoint == 0 || info.componentGlyphs.size() < 2) {
            continue;
        }
        const auto targetIt = nonEmptyByCode.find(info.codepoint);
        if (targetIt == nonEmptyByCode.end()) {
            continue;
        }
        const uint16_t targetGid = targetIt->second;
        const std::string& targetName = cffIn.glyphs[targetGid].name;
        if (targetName != ligName && !isGenericUniName(targetName)) {
            continue;
        }

        SfntWriter::Ligature lig;
        lig.ligatureGlyph = targetGid;
        lig.components.reserve(info.componentGlyphs.size());
        bool allFound = true;
        for (const std::string& compName : info.componentGlyphs) {
            const auto compIt = nonEmptyByName.find(compName);
            if (compIt == nonEmptyByName.end()) {
                allFound = false;
                break;
            }
            lig.components.push_back(compIt->second);
        }
        if (allFound) {
            out.push_back(std::move(lig));
        }
    }

    return out;
}
}

Ret FontExporter::buildFontBytes(const FontDesignProject& project, std::vector<uint8_t>& out, Report* report)
{
    Report local;
    Report& rep = report ? *report : local;
    rep = Report();

    CffWriter::Input cffIn = CffWriter::fromProject(project);
    if (cffIn.glyphs.empty()) {
        return make_ret(Ret::Code::UnknownError, std::string("no glyphs to export"));
    }

    Ret limitsRet = checkExportLimits(cffIn);
    if (!limitsRet) {
        return limitsRet;
    }

    // 保证 glyph 0 = .notdef（空白新建字体可能一个字形都没有）
    if (cffIn.glyphs.empty() || cffIn.glyphs[0].name != ".notdef") {
        CffWriter::GlyphInput notdef;
        notdef.name = ".notdef";
        notdef.codepoint = 0;
        notdef.advance = cffIn.upem / 2;
        cffIn.glyphs.insert(cffIn.glyphs.begin(), std::move(notdef));
    }

    std::vector<uint8_t> cff;
    Ret cffRet = CffWriter::write(cffIn, cff);
    if (!cffRet) {
        return cffRet;
    }

    SfntWriter::Input sfntIn;
    sfntIn.metrics.upem = cffIn.upem;
    sfntIn.metrics.ascender = static_cast<int>(std::lround(project.ascender() != 0 ? project.ascender() : cffIn.upem * 0.8));
    sfntIn.metrics.descender = static_cast<int>(std::lround(project.descender() != 0 ? project.descender() : -cffIn.upem * 0.2));
    sfntIn.metrics.xMin = cffIn.fontBBoxXMin;
    sfntIn.metrics.yMin = cffIn.fontBBoxYMin;
    sfntIn.metrics.xMax = cffIn.fontBBoxXMax;
    sfntIn.metrics.yMax = cffIn.fontBBoxYMax;
    // 保留源字体的嵌入许可位（OFL/商业字体的授权信息）
    sfntIn.metrics.fsType = project.sourceFsType();

    const std::string family = cffIn.fontName.empty() ? "Untitled" : cffIn.fontName;
    sfntIn.names.family = family;
    sfntIn.names.subfamily = "Regular";
    sfntIn.names.fullName = family;
    sfntIn.names.postScriptName = CffWriter::postScriptName(family);
    //! QByteArray::number 恒用 C locale（snprintf 的小数点随 LC_NUMERIC 变化）
    sfntIn.names.version = "Version " + QByteArray::number(cffIn.fontVersion, 'f', 3).toStdString();
    // 保留源字体的版权/许可证/署名记录（OFL 要求派生字体保留）
    sfntIn.names.legalRecords = project.sourceLegalNameRecords();

    sfntIn.glyphMetrics.reserve(cffIn.glyphs.size());
    for (size_t i = 0; i < cffIn.glyphs.size(); ++i) {
        SfntWriter::GlyphMetrics gm;
        gm.advance = cffIn.glyphs[i].advance;
        if (!cffIn.glyphs[i].outline.isEmpty()) {
            const RectF bb = cffIn.glyphs[i].outline.boundingRect();
            gm.lsb = static_cast<int>(std::floor(bb.x()));
        }
        sfntIn.glyphMetrics.push_back(gm);

        // cmap: skip mapping .notdef (codepoint 0)
        if (cffIn.glyphs[i].codepoint != 0) {
            sfntIn.cmap[cffIn.glyphs[i].codepoint] = static_cast<uint16_t>(i);
        }
    }

    sfntIn.cffTable = std::move(cff);
    sfntIn.ligatures = collectLigatures(project, cffIn);

    Ret sfntRet = SfntWriter::write(sfntIn, out);
    if (!sfntRet) {
        return sfntRet;
    }

    rep.numGlyphs = static_cast<int>(cffIn.glyphs.size());
    rep.cmapEntries = static_cast<int>(sfntIn.cmap.size());

    // FreeType 回读校验
    FT_Library library = nullptr;
    if (FT_Init_FreeType(&library) != 0) {
        rep.ok = false;
        rep.message = "FreeType initialization failed; cannot validate exported font";
        return make_ret(Ret::Code::UnknownError, rep.message);
    }

    FT_Face face = nullptr;
    FT_Error err = FT_New_Memory_Face(library, out.data(), static_cast<FT_Long>(out.size()), 0, &face);
    if (err != 0 || !face) {
        FT_Done_FreeType(library);
        rep.ok = false;
        rep.message = "FreeType cannot open exported font";
        return make_ret(Ret::Code::UnknownError, rep.message);
    }

    //! 字形数对不上 = 字形表结构已坏，不是可以带着告警写盘的问题
    if (static_cast<int>(face->num_glyphs) != rep.numGlyphs) {
        LOGE() << "FontExporter: glyph count mismatch: exported " << rep.numGlyphs
               << ", FreeType reads " << static_cast<long>(face->num_glyphs);
        FT_Done_Face(face);
        FT_Done_FreeType(library);
        rep.ok = false;
        rep.message = trc("fontdesign", "The exported font failed validation (glyph count mismatch).");
        return make_ret(Ret::Code::UnknownError, rep.message);
    }

    if (face->units_per_EM != cffIn.upem) {
        char buf[128];
        std::snprintf(buf, sizeof(buf), "upem mismatch: %d vs FT %d", cffIn.upem, face->units_per_EM);
        rep.warnings.push_back(buf);
    }

    // 抽样校验若干有轮廓字形的 advance
    int checked = 0;
    for (size_t i = 0; i < cffIn.glyphs.size() && checked < 32; ++i) {
        if (cffIn.glyphs[i].outline.isEmpty() && cffIn.glyphs[i].codepoint == 0) {
            continue;
        }
        if (FT_Load_Glyph(face, static_cast<FT_UInt>(i), FT_LOAD_NO_SCALE | FT_LOAD_NO_HINTING) != 0) {
            continue;
        }
        const int ftAdv = static_cast<int>(face->glyph->metrics.horiAdvance);
        if (std::abs(ftAdv - cffIn.glyphs[i].advance) > 1) {
            char buf[160];
            std::snprintf(buf, sizeof(buf), "advance mismatch glyph %zu (%s): %d vs FT %d",
                          i, cffIn.glyphs[i].name.c_str(), cffIn.glyphs[i].advance, ftAdv);
            rep.warnings.push_back(buf);
        }
        ++checked;
    }

    // 抽样 cmap
    int cmapOk = 0;
    for (const auto& pair : sfntIn.cmap) {
        FT_UInt idx = FT_Get_Char_Index(face, pair.first);
        if (idx != pair.second) {
            char buf[128];
            std::snprintf(buf, sizeof(buf), "cmap U+%04X: expected glyph %u, FT %u",
                          static_cast<unsigned>(pair.first), pair.second, idx);
            rep.warnings.push_back(buf);
        } else {
            ++cmapOk;
        }
        if (cmapOk + static_cast<int>(rep.warnings.size()) > 64) {
            break;
        }
    }

    FT_Done_Face(face);
    FT_Done_FreeType(library);

    rep.ok = true;
    if (rep.warnings.empty()) {
        rep.message = "exported and validated";
    } else {
        rep.message = "exported with validation warnings";
    }

    for (const std::string& w : rep.warnings) {
        LOGW() << "FontExporter: " << w;
    }

    return make_ok();
}

Ret FontExporter::exportFont(const FontDesignProject& project, const io::path_t& path, Report* report)
{
    std::vector<uint8_t> bytes;
    Ret ret = buildFontBytes(project, bytes, report);
    if (!ret) {
        return ret;
    }

    return writeFontBytes(bytes, path);
}

Ret FontExporter::writeFontBytes(const std::vector<uint8_t>& bytes, const io::path_t& path)
{
    //! QSaveFile：先写临时文件，commit 时原子替换。写失败不会留下截断的字体，
    //! 已被本进程按路径注册/映射的旧文件也不会被原地改写。
    QSaveFile file(path.toQString());
    if (!file.open(QIODevice::WriteOnly)) {
        return make_ret(Ret::Code::UnknownError, std::string("cannot write font: ") + path.toStdString());
    }

    if (file.write(reinterpret_cast<const char*>(bytes.data()), static_cast<qint64>(bytes.size()))
        != static_cast<qint64>(bytes.size())) {
        file.cancelWriting();
        return make_ret(Ret::Code::UnknownError, std::string("short write exporting font: ") + path.toStdString());
    }

    if (!file.commit()) {
        return make_ret(Ret::Code::UnknownError, std::string("cannot write font: ") + path.toStdString());
    }

    LOGI() << "font exported: " << path << " (" << bytes.size() << " bytes)";
    return make_ok();
}
