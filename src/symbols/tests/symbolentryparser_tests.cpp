/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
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

#include <vector>

#include <QStringList>

#include "symbols/internal/symbolentryparser.h"

using namespace mu::symbols;

class Symbols_EntryParserTests : public ::testing::Test
{
};

//! "pont > tasto", "[x]" for a notehead, "…" for an open end, "=3" for measures
static QString written(const SymbolEntryText& entry)
{
    QStringList steps;
    for (const SymbolEntryText::Step& step : entry.steps) {
        steps << (step.isHead ? "[" + step.head + "]" : step.text);
    }
    return steps.join(" > ") + (entry.isOpenEnd ? QString::fromUtf8(" …") : QString())
           + (entry.measures > 0 ? "=" + QString::number(entry.measures) : QString());
}

TEST_F(Symbols_EntryParserTests, textIsTakenApart)
{
    static const std::vector<std::pair<const char*, const char*> > CASES {
        // Nothing
        { "", "" }, { "   ", "" }, { "->", "" }, { "→", "" }, { "-> ->", "" }, { "...", "" }, { "　", "" }, { "-", "" },
        // One symbol
        { "pont", "pont" }, { "  pont ", "pont" }, { "PONT", "pont" }, { "Pont.", "pont" }, { "s.p.", "sp" }, { "S. P.", "sp" },
        { "s.p", "sp" }, { "sul ponticello", "sul ponticello" }, { "sul   ponticello", "sul ponticello" },
        { "sul-ponticello", "sul ponticello" }, { "sul_ponticello", "sul ponticello" }, { "Jeté", "jete" },
        { "près de la table", "pres de la table" }, { "Bartók", "bartok" }, { "ｐｏｎｔ", "pont" }, { "ＳＵＬ　ＴＡＳＴＯ", "sul tasto" },
        { "近码", "近码" }, { "近 码", "近码" }, { " 靠近 琴码 ", "靠近琴码" }, { "½ air", "1⁄2 air" }, { "con sord.", "con sord" },
        { "rim 2", "rim 2" }, { "box 3", "box 3" }, { "laissez vibrer", "laissez vibrer" }, { "l'air", "lair" }, { "8", "8" },
        // One into another
        { "pont -> tasto", "pont > tasto" }, { "pont->tasto", "pont > tasto" }, { "pont → tasto", "pont > tasto" },
        { "pont→tasto", "pont > tasto" }, { "pont => tasto", "pont > tasto" }, { "pont --> tasto", "pont > tasto" },
        { "pont > tasto", "pont > tasto" }, { "pont —> tasto", "pont > tasto" }, { "pont – > tasto", "pont > tasto" },
        { "pont－＞tasto", "pont > tasto" }, { "近码 －＞ 近指板", "近码 > 近指板" }, { "近码→近指板", "近码 > 近指板" },
        { "近码-》近指板", "近码 > 近指板" }, { "近码——》近指板", "近码 > 近指板" }, { "近码〉近指板", "近码 > 近指板" },
        { "pont ⇒ tasto", "pont > tasto" }, { "pont ➔ tasto", "pont > tasto" }, { "pont ⟶ ord", "pont > ord" },
        { "pont -> tasto -> ord", "pont > tasto > ord" }, { "pont→tasto→ord", "pont > tasto > ord" },
        { "pont -> -> ord", "pont > ord" }, { "-> ord", "ord" }, { "a -> b -> c -> d", "a > b > c > d" },
        { "sul pont. -> sul tasto", "sul pont > sul tasto" }, { "S.P. -> S.T.", "sp > st" },
        // Lasting
        { "pont ->", "pont …" }, { "pont->", "pont …" }, { "pont →", "pont …" }, { "pont -> ", "pont …" }, { "近码→", "近码 …" },
        { "近码－＞", "近码 …" }, { "近码-》", "近码 …" }, { "pont -> tasto ->", "pont > tasto …" }, { "box ->", "box …" },
        // For so many measures
        { "box -> 3", "box=3" }, { "box->3", "box=3" }, { "box → 3", "box=3" }, { "box -> ３", "box=3" }, { "方框 → 3 小节", "方框=3" },
        { "方框→3小节", "方框=3" }, { "box -> 3 bars", "box=3" }, { "box -> 1 bar", "box=1" }, { "box -> 12 measures", "box=12" },
        { "box -> 3m", "box=3" }, { "box -> 0", "box …" }, { "box -> 3 -> 4", "box=3" }, { "3 -> 4", "3=4" }, { "box -> 3x", "box > 3x" },
        { "box -> 1234", "box > 1234" }, { "pont -> tasto -> 2", "pont > tasto=2" },
        // Noteheads
        { "head x", "[x]" }, { "HEAD X", "[x]" }, { "head", "[]" }, { "notehead diamond", "[diamond]" }, { "heads x", "[x]" },
        { "head  triangle  up", "[triangle up]" }, { "符头 x", "[x]" }, { "符头菱形", "[菱形]" }, { "符頭 叉形", "[叉形]" }, { "符头", "[]" },
        { "headphones", "headphones" }, { "cluster", "cluster" }, { "音簇", "音簇" },
    };

    EXPECT_GE(CASES.size(), size_t(80));
    for (const auto& [text, expected] : CASES) {
        EXPECT_EQ(written(SymbolEntryParser::parse(QString::fromUtf8(text))).toStdString(), expected) << "typed: " << text;
    }
}

TEST_F(Symbols_EntryParserTests, bracketsAndDurations)
{
    struct Case {
        const char* typed;
        const char* bracket;
        const char* others; // what else was typed
    };
    static const std::vector<Case> CASES {
        { "2''", "2″", "" }, { "2\"", "2″", "" }, { "2”", "2″", "" }, { "2’’", "2″", "" }, { " 2 '' ", "", "2" }, { "2″", "2″", "" }, { "3'", "3′", "" },
        { "1'30''", "1′30″", "" }, { "1' 30''", "1′ 30″", "" }, { "ca. 5''", "ca. 5″", "" }, { "c. 5''", "c. 5″", "" }, { "ca 5''", "ca 5″", "" },
        { "~5''", "~5″", "" }, { "约5''", "约5″", "" }, { "約 5”", "約 5″", "" }, { "5-10''", "5-10″", "" }, { "5''–10''", "5″–10″", "" },
        { "2.5''", "2.5″", "" }, { "2''→", "2″", " …" }, { "2'' -> 3", "2″", "=3" }, { "2''→3小节", "2″", "=3" },
        { "[free]", "free", "" }, { "[2'']", "2″", "" }, { "[ca. 1' ]", "ca. 1′", "" }, { "[自由", "自由", "" }, { "【自由】", "自由", "" },
        { "［3''］", "3″", "" }, { "[a -> b]", "a -> b", "" }, { "[free] -> 2", "free", "=2" }, { "[free] ->", "free", " …" },
        { "dashed [accel.]", "accel.", "dashed" }, { "dashed [accel.] -> 2", "accel.", "dashed=2" }, { "dashed[ad lib]", "ad lib", "dashed" },
        // No duration, and nothing in the brackets
        { "2", "", "2" }, { "box 2", "", "box 2" }, { "l'air", "", "lair" }, { "rim 2''x", "", "rim 2x" }, { "[]", "", "" }, { "[", "", "" },
        { "pont [ ]", "", "pont" }, { "cc 5''", "", "cc 5\"" },
    };
    for (const Case& test : CASES) {
        const SymbolEntryText entry = SymbolEntryParser::parse(QString::fromUtf8(test.typed));
        EXPECT_EQ(entry.bracket.toStdString(), test.bracket) << "typed: " << test.typed;
        if (!entry.bracket.isEmpty()) {
            EXPECT_EQ(written(entry).toStdString(), test.others) << "typed: " << test.typed;
            EXPECT_EQ(entry.steps.size(), size_t(1));
        }
    }
}

TEST_F(Symbols_EntryParserTests, noteheadKeepsWhatWasTyped)
{
    const SymbolEntryText entry = SymbolEntryParser::parse("head voice");
    ASSERT_EQ(entry.steps.size(), size_t(1));
    EXPECT_TRUE(entry.steps.front().isHead);
    EXPECT_EQ(entry.steps.front().head, "voice");
    EXPECT_EQ(entry.steps.front().text, "head voice"); // it may be the name of a symbol
}

TEST_F(Symbols_EntryParserTests, anythingCanBeTyped)
{
    for (const char* text : { ">>>>>", "\t\n", "<b>", "->3", "🎻", "🎻 -> 🎻", "((", "\\d+", "->->->3->", "－－－", "٣" }) {
        SymbolEntryParser::parse(QString::fromUtf8(text));
    }
    const SymbolEntryText long_ = SymbolEntryParser::parse(QString("a -> ").repeated(5000));
    EXPECT_EQ(long_.steps.size(), size_t(5000));
    EXPECT_TRUE(long_.isOpenEnd);
}
