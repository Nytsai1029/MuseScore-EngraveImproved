/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited and others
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

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <vector>

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJSEngine>
#include <QObject>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QRegularExpression>
#include <QString>
#include <QStringList>

#include "engraving/compat/scoreaccess.h"
#include "engraving/dom/masterscore.h"
#include "engraving/style/style.h"

#include "notation/view/engravingoptions/previewmusic.h"
#include "notation/view/styledialog/styleuivalue.h"
#include "notation/view/styledialog/textstylepagecodes.h"

#include "engravingoptionspagesource.h"

using namespace mu::engraving;
using namespace mu::notation;
using namespace mu::notation::tests;

//! NOTE The pages of the Engraving Options dialog are QML descriptions; these tests read their sources as text
//! (the directories come from the CMakeLists of the tests)
namespace {
const QString OPTIONS_DIR = QString::fromUtf8(ENGRAVING_OPTIONS_QML_DIR);
const QString DIALOG_FILE = QString::fromUtf8(ENGRAVING_OPTIONS_DIALOG_FILE);
const QString QRC_FILE = QString::fromUtf8(ENGRAVING_OPTIONS_QRC_FILE);

QString readText(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        ADD_FAILURE() << "cannot read " << path.toStdString();
        return QString();
    }

    return QString::fromUtf8(file.readAll());
}

QStringList pageFiles()
{
    return QDir(OPTIONS_DIR + "/pages").entryList({ "*.qml" }, QDir::Files, QDir::Name);
}

QStringList allMatches(const QString& text, const QRegularExpression& re, int group = 1)
{
    QStringList result;
    QRegularExpressionMatchIterator it = re.globalMatch(text);
    while (it.hasNext()) {
        result << it.next().captured(group);
    }

    return result;
}

//! The quoted names in an `extraSids: [ "a", "b" ]`
QStringList extraSidsOf(const QString& text)
{
    static const QRegularExpression ARRAY(R"(extraSids:\s*\[([^\]]*)\])");
    static const QRegularExpression QUOTED("\"([^\"]*)\"");

    QStringList result;
    for (const QString& array : allMatches(text, ARRAY)) {
        result << allMatches(array, QUOTED);
    }

    return result;
}

//! The style values which the options of a page edit: their `sid`, their `extraSids`, the `lockSid` of a scale,
//! and the `spanSid`/`heightSid`/`distanceSid` of an EoCurveSet
QStringList sidsOptionsClaim(const QString& text)
{
    static const QRegularExpression SID(R"re(\b(?:sid|lockSid|spanSid|heightSid|distanceSid):\s*"([^"]+)")re");
    return allMatches(text, SID) + extraSidsOf(text);
}

//! The paths in the qrc, relative to the directory of the qrc
QStringList qrcFiles()
{
    static const QRegularExpression FILE_TAG(R"(<file[^>]*>([^<]+)</file>)");
    return allMatches(readText(QRC_FILE), FILE_TAG);
}

QString qrcDir()
{
    return QFileInfo(QRC_FILE).absolutePath();
}

//! The sources of the dialog which the application packages, as paths relative to the directory of the qrc
QStringList sourcesOfTheDialog()
{
    QStringList result;
    const QDir root(qrcDir());

    QDirIterator it(OPTIONS_DIR, { "*.qml", "*.js", "*.mscx" }, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        result << root.relativeFilePath(it.next());
    }

    result << root.relativeFilePath(DIALOG_FILE);
    result.sort();
    return result;
}
}

class Notation_EngravingOptionsPagesTests : public ::testing::Test
{
};

/**
 * @TEST_CASE everyOptionNamesAStyleValue
 * @details Every `sid`, every name in `extraSids`, every `lockSid` and every `page.value("x")` of a page is a style
 *          value
 */
TEST_F(Notation_EngravingOptionsPagesTests, everyOptionNamesAStyleValue)
{
    const QStringList files = pageFiles();
    ASSERT_FALSE(files.isEmpty());

    static const QRegularExpression PAGE_VALUE(R"re(page\.value\("([^"]+)"\))re");

    size_t names = 0;
    for (const QString& file : files) {
        const QString text = readText(OPTIONS_DIR + "/pages/" + file);

        QStringList used = sidsOptionsClaim(text);
        used << allMatches(text, PAGE_VALUE);

        for (const QString& name : used) {
            ++names;
            EXPECT_NE(MStyle::styleIdx(muse::String::fromQString(name)), Sid::NOSTYLE)
                << file.toStdString() << ": " << name.toStdString() << " is not a style value";
        }
    }

    EXPECT_GT(names, 500u);
}

/**
 * @TEST_CASE noOptionDoesNothing
 * @details A style value which no layout code reads, or which something else always overrules, is not offered on a
 *          page (All style values has it). Each has the reason
 */
TEST_F(Notation_EngravingOptionsPagesTests, noOptionDoesNothing)
{
    static const std::map<QString, const char*> DEAD {
        { "autoplaceVerticalAlignRange", "nothing reads LayoutConfiguration::verticalAlignRange()" },
        { "barGraceDistance", "nothing reads it: the padding table has no pair of barline and grace note" },
        { "beamCustomMaxSlantForTwoNotes", "nothing reads it: the slants for two notes are those of the table" },
        { "bracketedAccidentalBraceYOffset", "braces around an accidental are gone from the interface" },
        { "figuredBassFontFamily", "TLayout::layoutFiguredBassItem always takes the first font" },
        { "slurMinDistance", "only written when a file of before 4.3 is read" },
        { "tieMinDistance", "only written when a file of before 4.3 is read" },
        { "trillPlacement", "TLayout::layoutTrillSegment takes the side from the anchor of the ornament" },
    };

    for (const QString& file : pageFiles()) {
        for (const QString& name : sidsOptionsClaim(readText(OPTIONS_DIR + "/pages/" + file))) {
            const auto found = DEAD.find(name);
            EXPECT_EQ(found, DEAD.end()) << file.toStdString() << ": " << name.toStdString() << " does nothing: "
                                         << (found != DEAD.end() ? found->second : "");
        }
    }
}

/**
 * @TEST_CASE noPropertyOfTheDialogIsBoundToItself
 * @details `name: name` inside of a sourceComponent is the property itself, not the object of the dialog with this id:
 *          the preview pane once had no dialog state this way, and with it no guides and no handle
 */
TEST_F(Notation_EngravingOptionsPagesTests, noPropertyOfTheDialogIsBoundToItself)
{
    static const QRegularExpression SELF_BINDING(R"re(^\s*(\w+):\s*\1\s*$)re", QRegularExpression::MultilineOption);

    QStringList files { OPTIONS_DIR + "/../../EngravingOptionsDialog.qml" };
    for (const char* folder : { "", "/editors", "/pages" }) {
        const QDir dir(OPTIONS_DIR + folder);
        for (const QString& name : dir.entryList({ "*.qml" }, QDir::Files)) {
            files << dir.filePath(name);
        }
    }
    ASSERT_GT(files.size(), 50);

    for (const QString& file : files) {
        const QString text = readText(file);
        ASSERT_FALSE(text.isEmpty()) << file.toStdString();
        const QRegularExpressionMatch match = SELF_BINDING.match(text);
        EXPECT_FALSE(match.hasMatch()) << file.toStdString() << ": " << match.captured().trimmed().toStdString();
    }
}

/**
 * @TEST_CASE noStyleValueIsOnTwoPages
 * @details A style value is the `sid` or in the `extraSids` of one option at most
 */
TEST_F(Notation_EngravingOptionsPagesTests, noStyleValueIsOnTwoPages)
{
    std::map<QString, QString> places;

    for (const QString& file : pageFiles()) {
        const QString text = readText(OPTIONS_DIR + "/pages/" + file);

        std::map<QString, int> inThisPage;
        for (const QString& name : sidsOptionsClaim(text)) {
            ++inThisPage[name];
        }

        for (const auto& [name, count] : inThisPage) {
            EXPECT_EQ(count, 1) << name.toStdString() << " is claimed " << count << " times in " << file.toStdString();

            auto found = places.find(name);
            if (found != places.end()) {
                ADD_FAILURE() << name.toStdString() << " is on " << found->second.toStdString() << " and on "
                              << file.toStdString();
            } else {
                places.emplace(name, file);
            }
        }
    }

    EXPECT_FALSE(places.empty());
}

/**
 * @TEST_CASE everyFileIsPackaged
 * @details What the dialog is made of is in the qrc and what the qrc has of it is there, and every page is in
 *          the list of the pages
 */
TEST_F(Notation_EngravingOptionsPagesTests, everyFileIsPackaged)
{
    const QStringList packaged = qrcFiles();
    const std::set<QString> inQrc(packaged.begin(), packaged.end());

    for (const QString& source : sourcesOfTheDialog()) {
        EXPECT_TRUE(inQrc.count(source)) << source.toStdString() << " is not in the qrc";
    }

    const QStringList sources = sourcesOfTheDialog();
    const std::set<QString> sourceSet(sources.begin(), sources.end());
    for (const QString& path : packaged) {
        if (!path.contains("EngravingOptions")) {
            continue;
        }

        EXPECT_TRUE(QFileInfo::exists(qrcDir() + "/" + path)) << path.toStdString() << " of the qrc does not exist";
        EXPECT_TRUE(sourceSet.count(path)) << path.toStdString() << " is in the qrc, but is not a source of the dialog";
    }

    const QString list = readText(OPTIONS_DIR + "/EoPages.qml");
    for (const QString& file : pageFiles()) {
        const QString type = QFileInfo(file).completeBaseName();
        EXPECT_TRUE(list.contains(QRegularExpression("\\b" + type + R"(\s*\{)")))
            << type.toStdString() << " is not in EoPages.qml";
    }
}

/**
 * @TEST_CASE textStyleMusicsNameTextStyles
 * @details The music of the text styles page is given to text styles which exist, each once
 */
TEST_F(Notation_EngravingOptionsPagesTests, textStyleMusicsNameTextStyles)
{
    const SourceBlock page = readPageSource(OPTIONS_DIR + "/pages/TextStylesPage.qml");
    ASSERT_EQ(page.type, QString("EoPage"));

    std::set<QString> codes;
    for (const SourceBlock& block : page.children) {
        if (block.type != "EoTextStyleMusic") {
            continue;
        }
        const QString code = SourceBlock::unquoted(block.property("styleCode").value_or(QString()));
        EXPECT_TRUE(textStyleSubPageCodes().contains(code)) << code.toStdString() << " is no text style";
        EXPECT_TRUE(codes.insert(code).second) << code.toStdString() << " has two musics";
    }

    EXPECT_EQ(codes.size(), static_cast<size_t>(textStyleSubPageCodes().size()))
        << "every editable text style must have a preview music in TextStylesPage.qml";
}

/**
 * @TEST_CASE pageCodesAreUnique
 * @details The code of a page is its own, and no code of the style dialog stands for two pages
 */
TEST_F(Notation_EngravingOptionsPagesTests, pageCodesAreUnique)
{
    static const QRegularExpression CODE(R"re(^\s*code:\s*"([^"]+)")re", QRegularExpression::MultilineOption);
    static const QRegularExpression LEGACY(R"(legacyCodes:\s*\[([^\]]*)\])");
    static const QRegularExpression QUOTED("\"([^\"]*)\"");

    std::map<QString, QString> codes;
    std::map<QString, QString> legacyCodes;

    for (const QString& file : pageFiles()) {
        const QString text = readText(OPTIONS_DIR + "/pages/" + file);

        const QStringList own = allMatches(text, CODE);
        ASSERT_EQ(own.size(), 1) << file.toStdString() << " has no code, or more than one";
        EXPECT_FALSE(codes.count(own.front())) << own.front().toStdString() << " is the code of two pages";
        codes.emplace(own.front(), file);

        for (const QString& list : allMatches(text, LEGACY)) {
            for (const QString& legacy : allMatches(list, QUOTED)) {
                auto found = legacyCodes.find(legacy);
                EXPECT_TRUE(found == legacyCodes.end())
                    << legacy.toStdString() << " is claimed by " << file.toStdString() << " and by "
                    << (found != legacyCodes.end() ? found->second.toStdString() : std::string());
                legacyCodes.emplace(legacy, file);
            }
        }
    }

    //! NOTE A code which opens one page must not be the own code of another
    for (const auto& [legacy, file] : legacyCodes) {
        auto found = codes.find(legacy);
        if (found != codes.end()) {
            EXPECT_EQ(found->second, file) << legacy.toStdString() << " is a legacy code of " << file.toStdString()
                                           << " and the code of " << found->second.toStdString();
        }
    }
}

namespace {
//! Every block of a page: the page, its sections and their options
void forEachBlock(const SourceBlock& block, const std::function<void(const SourceBlock&)>& visit)
{
    visit(block);
    for (const SourceBlock& child : block.children) {
        forEachBlock(child, visit);
    }
}

QStringList musicLiteralsOf(const SourceBlock& block)
{
    const std::optional<QString> expression = block.property("music");
    return expression ? SourceBlock::literalsOf(*expression) : QStringList();
}
}

/**
 * @TEST_CASE everyMusicIsValid
 * @details Every text which can be the music of a page, a section or an option (also each branch of a
 *          conditional) is music which PreviewMusic takes
 */
TEST_F(Notation_EngravingOptionsPagesTests, everyMusicIsValid)
{
    size_t texts = 0;

    for (const QString& file : pageFiles()) {
        const SourceBlock page = readPageSource(OPTIONS_DIR + "/pages/" + file);
        ASSERT_EQ(page.type, QString("EoPage")) << file.toStdString();

        forEachBlock(page, [&](const SourceBlock& block) {
            for (const QString& music : musicLiteralsOf(block)) {
                ++texts;
                const muse::RetVal<muse::ByteArray> mscx = PreviewMusic::toMscx(music);
                EXPECT_TRUE(mscx.ret) << file.toStdString() << ": " << music.toStdString() << ": " << mscx.ret.text();
            }
        });
    }

    EXPECT_GT(texts, 0u);
}

/**
 * @TEST_CASE optionsOfPagesWithMusicHaveMusic
 * @details On a page which has any music, every option which is a style value has music: its own, its
 *          section's or its page's
 */
TEST_F(Notation_EngravingOptionsPagesTests, optionsOfPagesWithMusicHaveMusic)
{
    size_t checked = 0;

    for (const QString& file : pageFiles()) {
        const SourceBlock page = readPageSource(OPTIONS_DIR + "/pages/" + file);

        bool hasMusic = false;
        forEachBlock(page, [&hasMusic](const SourceBlock& block) {
            hasMusic |= block.property("music").has_value();
        });

        if (!hasMusic) {
            continue;
        }

        for (const SourceBlock& section : page.children) {
            for (const auto& entry : optionsOf(section)) {
                const SourceBlock& option = *entry.first;
                if (option.sid().isEmpty()) {
                    continue;
                }

                ++checked;
                const bool isNonVisual = option.property("playbackOnly").value_or(QString()).trimmed() == "true"
                                         || option.property("noPreviewReason").has_value();
                const bool hasOwn = isNonVisual || option.property("music") || section.property("music")
                                    || page.property("music")
                                    || (entry.second && entry.second->property("music").has_value());
                EXPECT_TRUE(hasOwn) << file.toStdString() << ": " << option.sid().toStdString() << " has no music";
            }
        }
    }

    EXPECT_GT(checked, 0u);
}

/**
 * @TEST_CASE everyGridIsARectangle
 * @details The cells of an EoGrid fill its rows and its columns exactly: as many cells (gaps count)
 *          as the titles of its rows and columns ask for
 */
TEST_F(Notation_EngravingOptionsPagesTests, everyGridIsARectangle)
{
    size_t grids = 0;

    //! NOTE: count top-level comma-separated entries inside `[ … ]`, ignoring commas inside quotes or nested delimiters
    const auto titleCount = [](const SourceBlock& block, const QString& name) {
        const QString list = block.property(name).value_or(QString()).trimmed();
        if (!list.startsWith('[') || !list.endsWith(']')) {
            return 0;
        }
        const QString inner = list.mid(1, list.size() - 2).trimmed();
        if (inner.isEmpty()) {
            return 0;
        }

        int count = 1;
        int depth = 0;
        bool inString = false;
        for (int i = 0; i < inner.size(); ++i) {
            const QChar c = inner.at(i);
            if (inString) {
                if (c == '\\') {
                    ++i;
                } else if (c == '"') {
                    inString = false;
                }
                continue;
            }
            if (c == '"') {
                inString = true;
            } else if (c == '(' || c == '[' || c == '{') {
                ++depth;
            } else if (c == ')' || c == ']' || c == '}') {
                --depth;
            } else if (c == ',' && depth == 0) {
                ++count;
            }
        }
        return count;
    };

    for (const QString& file : pageFiles()) {
        const SourceBlock page = readPageSource(OPTIONS_DIR + "/pages/" + file);

        forEachBlock(page, [&](const SourceBlock& block) {
            if (block.type != "EoGrid") {
                return;
            }

            ++grids;

            const int rows = titleCount(block, "rowTitles");
            const int columns = titleCount(block, "columnTitles");
            EXPECT_GT(rows * columns, 0) << file.toStdString() << ": an EoGrid has no row or column titles";
            EXPECT_EQ(static_cast<int>(block.children.size()), rows * columns)
                << file.toStdString() << ": an EoGrid does not fill its rows and columns";

            for (const SourceBlock& cell : block.children) {
                EXPECT_TRUE(cell.sid().isEmpty() || cell.type.startsWith("Eo"))
                    << file.toStdString() << ": a cell of an EoGrid is not an option";
            }
        });
    }

    EXPECT_GT(grids, 0u);
}

/**
 * @TEST_CASE everyNumberDefaultFitsItsRange
 * @details Every EoNumber's default style value (converted into its shown units via percent/unitScale)
 *          fits within its [min, max] range and has a positive step
 */
TEST_F(Notation_EngravingOptionsPagesTests, everyNumberDefaultFitsItsRange)
{
    std::unique_ptr<MasterScore> score(compat::ScoreAccess::createMasterScoreWithBaseStyle(nullptr));
    const MStyle& style = score->style();

    size_t checked = 0;
    for (const QString& file : pageFiles()) {
        const SourceBlock page = readPageSource(OPTIONS_DIR + "/pages/" + file);

        forEachBlock(page, [&](const SourceBlock& block) {
            if (block.type != "EoNumber") {
                return;
            }

            const QString sid = block.sid();
            if (sid.isEmpty()) {
                return;
            }

            const StyleId id = MStyle::styleIdx(muse::String::fromQString(sid));
            ASSERT_NE(id, StyleId::NOSTYLE) << file.toStdString() << ": " << sid.toStdString();

            const double minVal = block.property("min").value_or(QString("0")).toDouble();
            const double maxVal = block.property("max").value_or(QString("99.99")).toDouble();
            const double stepVal = block.property("step").value_or(QString("0.05")).toDouble();
            const int decimals = block.property("decimals").value_or(QString("2")).toInt();
            EXPECT_LT(minVal, maxVal) << file.toStdString() << ": " << sid.toStdString();
            EXPECT_GT(stepVal, 0.0) << file.toStdString() << ": " << sid.toStdString();
            EXPECT_GE(decimals, 0) << file.toStdString() << ": " << sid.toStdString();

            const bool isPercent = block.property("percent").value_or(QString()) == "true";
            const double scale = isPercent ? 100.0 : block.property("unitScale").value_or(QString("1.0")).toDouble();
            const QString axis = SourceBlock::unquoted(block.property("axis").value_or(QString()));

            const QVariant uiVal = styleValueToUi(id, style.styleV(id));
            double stored = 0.0;
            if (axis == "x") {
                stored = uiVal.toPointF().x();
            } else if (axis == "y") {
                stored = uiVal.toPointF().y();
            } else {
                stored = uiVal.toDouble();
            }

            const double shown = stored * scale;
            const double precision = std::pow(10.0, decimals);
            ++checked;
            EXPECT_GE(shown, minVal - 1e-6) << file.toStdString() << ": " << sid.toStdString()
                                            << " default " << shown << " < min " << minVal;
            EXPECT_LE(shown, maxVal + 1e-6) << file.toStdString() << ": " << sid.toStdString()
                                            << " default " << shown << " > max " << maxVal;
            EXPECT_NEAR(std::round(shown * precision) / precision, shown, 1e-6)
                << file.toStdString() << ": " << sid.toStdString()
                << " default " << shown << " is truncated by decimals=" << decimals;
            EXPECT_NEAR(std::round(stepVal * precision) / precision, stepVal, 1e-6)
                << file.toStdString() << ": " << sid.toStdString()
                << " step " << stepVal << " is finer than decimals=" << decimals;
        });
    }

    EXPECT_GT(checked, 400u);
}

/**
 * @TEST_CASE eoFilterCollectsGridSidsAndSearchesGridHint
 * @details EoFilter.optionSids / sectionSids / pageSids descend into EoGrid cells (ignoring EoGap),
 *          and searchedText includes the enclosing grid's hint
 */
TEST_F(Notation_EngravingOptionsPagesTests, eoFilterCollectsGridSidsAndSearchesGridHint)
{
    QString source = readText(OPTIONS_DIR + "/EoFilter.js");
    ASSERT_FALSE(source.isEmpty());
    source.replace(".pragma library", "");

    QJSEngine engine;
    const QJSValue loadResult = engine.evaluate(source, "EoFilter.js");
    ASSERT_FALSE(loadResult.isError()) << loadResult.toString().toStdString();

    const QJSValue result = engine.evaluate(R"js(
        (function() {
            var grid = {
                kind: "grid",
                visible: true,
                hint: "Horizontal offsets for headers",
                keywords: ["matrix"],
                cells: [
                    { kind: "text", sid: "oddHeaderL", extraSids: [], visible: true, fullTitle: "Odd, Left",
                      hint: "", keywords: [] },
                    { kind: "gap", visible: true },
                    { kind: "text", sid: "evenHeaderR", extraSids: ["evenHeaderC"], visible: true,
                      fullTitle: "Even, Right", hint: "", keywords: [] }
                ]
            };
            grid.cells[0].grid = grid;
            grid.cells[2].grid = grid;

            var page = {
                title: "Header and footer",
                keywords: [],
                sections: [{
                    title: "Headers",
                    visible: true,
                    options: [
                        { kind: "toggle", sid: "showHeader", extraSids: [], visible: true, fullTitle: "Show header",
                          hint: "", keywords: [] },
                        grid
                    ]
                }]
            };

            var sids = pageSids(page);
            var hintMatch = isOptionShown(grid, page.sections[0], page, ["horizontal", "matrix"], false, null);
            var ledgerOpt = { kind: "toggle", sid: "ledgerLineAutoCut", extraSids: [], visible: true,
                              fullTitle: "Auto-cut ledger lines", hint: "", keywords: [] };
            var ledgerSection = { title: "Ledger lines", visible: true, options: [ledgerOpt] };
            var ledgerPage = { code: "notes", title: "Notes", group: "Notes and rests", keywords: [],
                               sections: [ledgerSection] };
            var zhMatch = isOptionShown(ledgerOpt, ledgerSection, ledgerPage, ["加线", "裁切"], false, null);
            var camelMatch = isOptionShown(ledgerOpt, ledgerSection, ledgerPage, ["ledger", "cut"], false, null);
            var slurOpt = { kind: "number", sid: "slurMinDistance", extraSids: [], visible: true,
                            fullTitle: "Autoplace min. distance", hint: "", keywords: [] };
            var slurSection = { title: "Collision avoidance", visible: true, options: [slurOpt] };
            var slurPage = { code: "slurs", title: "Slurs", group: "Notes and rests", keywords: [],
                             sections: [slurSection] };
            var sidMatch = isOptionShown(slurOpt, slurSection, slurPage, ["slurmin"], false, null);
            var slurZhMatch = isOptionShown(slurOpt, slurSection, slurPage, ["连音线", "距离"], false, null);
            return { sids: sids, hintMatch: hintMatch, zhMatch: zhMatch, camelMatch: camelMatch,
                     sidMatch: sidMatch, slurZhMatch: slurZhMatch };
        })()
    )js");
    ASSERT_FALSE(result.isError()) << result.toString().toStdString();

    const QStringList sids = result.property("sids").toVariant().toStringList();
    EXPECT_EQ(sids, QStringList({ "showHeader", "oddHeaderL", "evenHeaderR", "evenHeaderC" }));
    EXPECT_TRUE(result.property("hintMatch").toBool());
    EXPECT_TRUE(result.property("zhMatch").toBool());
    EXPECT_TRUE(result.property("camelMatch").toBool());
    EXPECT_TRUE(result.property("sidMatch").toBool());
    EXPECT_TRUE(result.property("slurZhMatch").toBool());
}

/**
 * @TEST_CASE eoFilterAvoidsWeakMapAndSurvivesGcAcrossSessions
 * @details EoFilter.js (.pragma library) must not retain object references in WeakMap/WeakSet
 *          (Qt 6.10 QV4::WeakMapCtor::construct skips registerWeakMap when setProtoFromNewTarget succeeds,
 *          leaving dangling keys after GC) and must survive repeated dialog open/close + GC cycles.
 */
TEST_F(Notation_EngravingOptionsPagesTests, eoFilterAvoidsWeakMapAndSurvivesGcAcrossSessions)
{
    const QString rawSource = readText(OPTIONS_DIR + "/EoFilter.js");
    ASSERT_FALSE(rawSource.isEmpty());

    // Guardrail: never re-introduce WeakMap / WeakSet into executable code of the .pragma library filter module
    QString codeOnly = rawSource;
    codeOnly.remove(QRegularExpression(R"(/\*[\s\S]*?\*/)"));
    codeOnly.remove(QRegularExpression(R"(//[^\n]*)"));
    EXPECT_FALSE(codeOnly.contains(QRegularExpression(R"(\bWeak(?:Map|Set)\b)")))
        << "EoFilter.js must not use WeakMap/WeakSet (crashes on Qt 6.10 QV4 after GC)";

    QString source = rawSource;
    source.replace(".pragma library", "");

    QQmlEngine engine;
    const QJSValue loadResult = engine.evaluate(source, "EoFilter.js");
    ASSERT_FALSE(loadResult.isError()) << loadResult.toString().toStdString();

    QQmlComponent optionComp(&engine);
    optionComp.setData(R"qml(
        import QtQml
        QtObject {
            property string kind: "number"
            property string sid: ""
            property var extraSids: []
            property bool visible: true
            property string fullTitle: ""
            property string hint: ""
            property var keywords: []
        }
    )qml", QUrl());
    ASSERT_TRUE(optionComp.isReady()) << "status=" << optionComp.status()
                                      << " err=" << optionComp.errorString().toStdString();

    const QJSValue runBatch = engine.evaluate(R"js(
        (function(qOptions, roundIndex) {
            var page = {
                code: "slurs",
                title: "Slurs",
                group: "Notes and rests",
                keywords: ["curve"],
                sections: []
            };
            var section = {
                title: "Collision avoidance",
                visible: true,
                options: qOptions
            };
            page.sections.push(section);

            var sids = pageSids(page);
            var shownCount = shownOptionCountOfPage(page, ["连音线", "距离"], false, null);

            // Also exercise undefined optional fields, splitCamelCase caching, and plain JS objects
            var minimalOpt = {
                kind: "toggle",
                sid: "ledgerLineAutoCut",
                visible: true,
                fullTitle: "Auto-cut ledger lines"
            };
            var minimalSection = { title: "Ledger lines", visible: true, options: [minimalOpt] };
            var minimalPage = { code: "notes", title: "Notes", group: "Notes", sections: [minimalSection] };
            var minimalShown = isOptionShown(minimalOpt, minimalSection, minimalPage, ["加线", "裁切"], false, null);
            var minimalSids = optionSids(minimalOpt);
            var splitFirst = splitCamelCase("ledgerLineAutoCut");
            var splitSecond = splitCamelCase("ledgerLineAutoCut");

            return {
                round: roundIndex,
                sidCount: sids.length,
                shownCount: shownCount,
                minimalShown: minimalShown,
                minimalSidCount: minimalSids.length,
                splitStable: splitFirst === splitSecond && splitFirst.indexOf("ledger Line Auto Cut") >= 0
            };
        })
    )js");
    ASSERT_TRUE(runBatch.isCallable()) << runBatch.toString().toStdString();

    constexpr int ROUNDS = 5;
    constexpr int OPTIONS_PER_ROUND = 128;

    for (int round = 0; round < ROUNDS; ++round) {
        std::vector<std::unique_ptr<QObject>> ownedOptions;
        ownedOptions.reserve(OPTIONS_PER_ROUND);

        QJSValue jsOptions = engine.newArray(OPTIONS_PER_ROUND);
        for (int i = 0; i < OPTIONS_PER_ROUND; ++i) {
            std::unique_ptr<QObject> opt(optionComp.create());
            ASSERT_NE(opt, nullptr);
            opt->setProperty("sid", QStringLiteral("slurMinDistance_%1_%2").arg(round).arg(i));
            opt->setProperty("fullTitle", QStringLiteral("Autoplace min. distance %1").arg(i));

            QQmlEngine::setObjectOwnership(opt.get(), QQmlEngine::CppOwnership);
            jsOptions.setProperty(static_cast<quint32>(i), engine.newQObject(opt.get()));
            ownedOptions.push_back(std::move(opt));
        }

        const QJSValue res = runBatch.call({ jsOptions, round });
        ASSERT_FALSE(res.isError()) << "round " << round << ": " << res.toString().toStdString();
        EXPECT_EQ(res.property("sidCount").toInt(), OPTIONS_PER_ROUND);
        EXPECT_EQ(res.property("shownCount").toInt(), OPTIONS_PER_ROUND);
        EXPECT_TRUE(res.property("minimalShown").toBool());
        EXPECT_EQ(res.property("minimalSidCount").toInt(), 1);
        EXPECT_TRUE(res.property("splitStable").toBool());

        // Destroy the dialog's QML QtObject option wrappers and force full GC before the next "dialog open"
        jsOptions = QJSValue();
        ownedOptions.clear();
        engine.collectGarbage();
        // Allocate temporary JS objects to trigger block reuse in QV4's BlockAllocator
        engine.evaluate("(function() { var tmp = []; for (var k = 0; k < 2000; ++k) { tmp.push({ a: k, b: k + 1 }); } })()");
        engine.collectGarbage();
    }
}

/**
 * @TEST_CASE eoMusicSubstitutesPreviewVariablesByExactName
 * @details EoMusic.musicInfoOf substitutes `$name` placeholders by full variable name in a single pass,
 *          records matched variables, strips unknown variables, and keeps option → grid → section → page precedence
 */
TEST_F(Notation_EngravingOptionsPagesTests, eoMusicSubstitutesPreviewVariablesByExactName)
{
    QString source = readText(OPTIONS_DIR + "/EoMusic.js");
    ASSERT_FALSE(source.isEmpty());
    source.replace(".pragma library", "");

    QJSEngine engine;
    const QJSValue loadResult = engine.evaluate(source, "EoMusic.js");
    ASSERT_FALSE(loadResult.isError()) << loadResult.toString().toStdString();

    const QJSValue result = engine.evaluate(R"js(
        (function() {
            var section = {
                music: "$tie $tieDir c'4~ c'",
                options: [
                    {
                        kind: "context",
                        variable: "tie",
                        value: "up",
                        choices: [
                            { value: "auto", title: "Auto", music: "\\stemNeutral" },
                            { value: "up", title: "Up", music: "\\stemUp" }
                        ]
                    },
                    {
                        kind: "context",
                        variable: "tieDir",
                        value: "down",
                        choices: [
                            { value: "auto", title: "Auto", music: "\\tieAuto" },
                            { value: "down", title: "Down", music: "\\tieDown" }
                        ]
                    },
                    {
                        kind: "context",
                        variable: "",
                        value: "single",
                        choices: [
                            { value: "single", title: "Single" }
                        ]
                    }
                ]
            };

            var fromSection = musicInfoOf({ kind: "number", sid: "a", music: "" }, section, {});
            var fromOption = musicInfoOf(
                { kind: "number", sid: "b", music: "$tieDir $unknown $tieDir d'4~ d'" },
                section, {});
            var grid = { kind: "grid", music: "$tie e'4~ e'" };
            var fromGrid = musicInfoOf({ kind: "number", sid: "c", grid: grid, music: "" }, section, {});
            return {
                sectionMusic: fromSection.music,
                sectionVars: fromSection.variables,
                sectionFromSection: fromSection.fromSection,
                optionMusic: fromOption.music,
                optionVars: fromOption.variables,
                optionFromSection: fromOption.fromSection,
                gridMusic: fromGrid.music,
                gridVars: fromGrid.variables,
                gridFromSection: fromGrid.fromSection
            };
        })()
    )js");
    ASSERT_FALSE(result.isError()) << result.toString().toStdString();

    EXPECT_EQ(result.property("sectionMusic").toString(), QString("\\stemUp \\tieDown c'4~ c'"));
    EXPECT_EQ(result.property("sectionVars").toVariant().toStringList(), QStringList({ "$tie", "$tieDir" }));
    EXPECT_TRUE(result.property("sectionFromSection").toBool());

    EXPECT_EQ(result.property("optionMusic").toString(), QString("\\tieDown  \\tieDown d'4~ d'"));
    EXPECT_EQ(result.property("optionVars").toVariant().toStringList(), QStringList({ "$tieDir", "$unknown" }));
    EXPECT_FALSE(result.property("optionFromSection").toBool());

    EXPECT_EQ(result.property("gridMusic").toString(), QString("\\stemUp e'4~ e'"));
    EXPECT_EQ(result.property("gridVars").toVariant().toStringList(), QStringList({ "$tie" }));
    EXPECT_FALSE(result.property("gridFromSection").toBool());
}

/**
 * @TEST_CASE everyPreviewVariableIsDeclaredAndValid
 * @details Every `$name` placeholder used in a section's music is declared by a matching `EoContext { variable }`
 *          in that section, and substituting its choices produces valid PreviewMusic
 */
TEST_F(Notation_EngravingOptionsPagesTests, everyPreviewVariableIsDeclaredAndValid)
{
    static const QRegularExpression VALID_NAME(R"(^[A-Za-z][A-Za-z0-9_]*$)");
    static const QRegularExpression PLACEHOLDER(R"(\$([A-Za-z][A-Za-z0-9_]*))");

    for (const QString& file : pageFiles()) {
        const SourceBlock page = readPageSource(OPTIONS_DIR + "/pages/" + file);
        ASSERT_EQ(page.type, QString("EoPage")) << file.toStdString();

        for (const SourceBlock& section : page.children) {
            if (section.type != "EoSection") {
                continue;
            }

            std::map<QString, PreviewVariableContext> declared;
            for (const PreviewVariableContext& ctx : variableContextsOf(section)) {
                EXPECT_TRUE(VALID_NAME.match(ctx.variable).hasMatch())
                    << file.toStdString() << ": invalid variable name " << ctx.variable.toStdString();
                EXPECT_TRUE(declared.emplace(ctx.variable, ctx).second)
                    << file.toStdString() << ": duplicate variable " << ctx.variable.toStdString();
                EXPECT_FALSE(ctx.choices.empty())
                    << file.toStdString() << ": variable " << ctx.variable.toStdString() << " has no choices";
                const bool defaultFound = std::any_of(ctx.choices.begin(), ctx.choices.end(),
                                                      [&ctx](const PreviewVariableChoice& choice) {
                    return choice.value == ctx.defaultValue;
                });
                EXPECT_TRUE(defaultFound)
                    << file.toStdString() << ": variable " << ctx.variable.toStdString()
                    << " default value '" << ctx.defaultValue.toStdString() << "' is not among its choices";
            }

            QMap<QString, QString> defaults;
            for (const auto& [name, ctx] : declared) {
                defaults.insert(name, ctx.defaultMusic());
            }

            forEachBlock(section, [&](const SourceBlock& block) {
                for (const QString& rawMusic : musicLiteralsOf(block)) {
                    QStringList usedVars;
                    QRegularExpressionMatchIterator it = PLACEHOLDER.globalMatch(rawMusic);
                    while (it.hasNext()) {
                        const QString name = it.next().captured(1);
                        if (!usedVars.contains(name)) {
                            usedVars << name;
                        }
                        EXPECT_TRUE(declared.count(name))
                            << file.toStdString() << ": undeclared preview variable $" << name.toStdString()
                            << " in " << rawMusic.toStdString();
                    }

                    if (usedVars.isEmpty()) {
                        continue;
                    }

                    // Test all combinations when the product is small (e.g. 3 x 3 x 3 = 27); otherwise vary each.
                    size_t product = 1;
                    for (const QString& var : usedVars) {
                        auto found = declared.find(var);
                        if (found != declared.end()) {
                            product *= std::max<size_t>(1, found->second.choices.size());
                        }
                    }

                    if (product <= 64) {
                        std::function<void(int, QMap<QString, QString>&)> testCombos
                            = [&](int idx, QMap<QString, QString>& values) {
                            if (idx == usedVars.size()) {
                                const QString resolved = substitutePreviewVariables(rawMusic, values);
                                const muse::RetVal<muse::ByteArray> mscx = PreviewMusic::toMscx(resolved);
                                EXPECT_TRUE(mscx.ret) << file.toStdString() << ": " << resolved.toStdString()
                                                      << ": " << mscx.ret.text();
                                return;
                            }
                            auto found = declared.find(usedVars[idx]);
                            if (found == declared.end()) {
                                testCombos(idx + 1, values);
                                return;
                            }
                            for (const PreviewVariableChoice& choice : found->second.choices) {
                                values[usedVars[idx]] = choice.music;
                                testCombos(idx + 1, values);
                            }
                        };
                        QMap<QString, QString> values = defaults;
                        testCombos(0, values);
                    } else {
                        for (const QString& var : usedVars) {
                            auto found = declared.find(var);
                            if (found == declared.end()) {
                                continue;
                            }
                            for (const PreviewVariableChoice& choice : found->second.choices) {
                                QMap<QString, QString> values = defaults;
                                values[var] = choice.music;
                                const QString resolved = substitutePreviewVariables(rawMusic, values);
                                const muse::RetVal<muse::ByteArray> mscx = PreviewMusic::toMscx(resolved);
                                EXPECT_TRUE(mscx.ret) << file.toStdString() << ": " << resolved.toStdString()
                                                      << ": " << mscx.ret.text();
                            }
                        }
                    }
                }
            });
        }
    }
}

/**
 * @TEST_CASE everyStandaloneOptionHasATitle
 * @details Every option directly inside a section (outside EoGrid cells, which derive titles from row/column headers)
 *          that edits a style value has a non-empty title
 */
TEST_F(Notation_EngravingOptionsPagesTests, everyStandaloneOptionHasATitle)
{
    size_t checked = 0;

    for (const QString& file : pageFiles()) {
        const SourceBlock page = readPageSource(OPTIONS_DIR + "/pages/" + file);

        for (const SourceBlock& section : page.children) {
            if (section.type != "EoSection") {
                continue;
            }
            for (const SourceBlock& option : section.children) {
                if (option.type == "EoGrid" || option.type == "EoContext"
                    || option.type == "EoNote" || option.type == "EoLink"
                    || option.type == "EoCustom") {
                    continue;
                }
                if (option.sid().isEmpty() && option.type != "EoCurveSet") {
                    continue;
                }
                ++checked;
                EXPECT_TRUE(option.property("title").has_value()
                            && !option.property("title")->trimmed().isEmpty())
                    << file.toStdString() << ": " << option.type.toStdString()
                    << " (" << option.sid().toStdString() << ") has no title";
            }
        }
    }

    EXPECT_GT(checked, 400u);
}
