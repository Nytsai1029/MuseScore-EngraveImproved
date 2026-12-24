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

#include "engraving/types/symnames.h"

#include "symbols/internal/glyphsymbols.h"
#include "symbols/internal/symbolfinder.h"
#include "symbols/internal/symbollibraryservice.h"

using namespace mu::symbols;
using namespace mu::engraving;

class Symbols_FinderTests : public ::testing::Test
{
protected:
    void SetUp() override
    {
        m_finder.setDefinitions({ m_builtIn });
        m_finder.setGlyphs({ SymNames::symIdByName(u"stringsBowBehindBridge"), SymNames::symIdByName(u"harpSalzedoSnareDrum"),
                             SymNames::symIdByName(u"noteheadXBlack") });
    }

    static std::string idOf(const SymbolDefinitionPtr& definition)
    {
        const std::string id = definition->id.toStdString();
        return id.rfind("builtin.", 0) == 0 ? id.substr(8) : id;
    }

    //! The best way to understand it: "sulPonticello > sulTasto", "…" for an open end, "=3" for measures
    std::string best(const char* text) const
    {
        const std::vector<SymbolEntry> entries = m_finder.entries(QString::fromUtf8(text));
        if (entries.empty()) {
            return "nothing";
        }
        std::string result;
        for (const SymbolDefinitionPtr& step : entries.front().steps) {
            result += (result.empty() ? "" : " > ") + idOf(step);
        }
        return result + (entries.front().isOpenEnd ? " …" : "")
               + (entries.front().measures > 0 ? "=" + std::to_string(entries.front().measures) : "");
    }

    const SymbolDefinitions m_builtIn = SymbolLibraryService::loadBuiltIn();
    SymbolFinder m_finder;
};

TEST_F(Symbols_FinderTests, whatIsTypedIsUnderstood)
{
    static const std::vector<std::pair<const char*, const char*> > CASES {
        { "pont", "sulPonticello" }, { "近码", "sulPonticello" }, { "pont -> tasto -> ord", "sulPonticello > sulTasto > ordinario" },
        { "近码→近指板", "sulPonticello > sulTasto" }, { "近码－＞近指板－＞常规", "sulPonticello > sulTasto > ordinario" },
        { "pont ->", "sulPonticello …" }, { "pnot -> tatso", "sulPonticello > sulTasto" }, { "box", "shape.box" }, { "box -> 3", "shape.box=3" },
        { "方框→3小节", "shape.box=3" }, { "box ->", "shape.box …" }, { "head x", "head.x" }, { "符头菱形", "head.diamond" }, { "cluster", "head.cluster" },
        { "音簇", "head.cluster" }, { "arrow", "line.arrow" }, { "弓压", "line.pressureIncrease" }, { "pont -> 2", "sulPonticello=2" },
        // Only symbols turn into one another, and a note lasts as long as it does
        { "box -> pont", "nothing" }, { "head x ->", "nothing" }, { "cluster -> 3", "nothing" },
        { "", "nothing" }, { "->", "nothing" }, { "qqqq", "nothing" }, { "qqqq -> pont", "nothing" }, { "pont -> qqqq", "nothing" },
        // Glyphs that nobody made a symbol of
        { "snare drum effect", "glyph.harpSalzedoSnareDrum" }, { "harpsalzedo", "glyph.harpSalzedoSnareDrum" },
    };
    for (const auto& [text, expected] : CASES) {
        EXPECT_EQ(best(text), expected) << "typed: " << text;
    }
}

TEST_F(Symbols_FinderTests, bracketsWithAText)
{
    static const std::vector<std::tuple<const char*, const char*, const char*> > CASES {
        { "2''", "line.timeBracket", "2″" }, { "ca. 10\"", "line.timeBracket", "ca. 10″" }, { "[free]", "line.timeBracket", "free" },
        { "2'' -> 3", "line.timeBracket=3", "2″" }, { "dashed [accel.]", "line.dashed", "accel." }, { "括号 [自由]", "line.timeBracket", "自由" },
        { "time bracket", "line.timeBracket", "" }, { "时长括号", "line.timeBracket", "" },
        { "pont [x]", "nothing", "" }, { "pont -> tasto [x]", "nothing", "" },
    };
    for (const auto& [typed, expected, text] : CASES) {
        EXPECT_EQ(best(typed), expected) << "typed: " << typed;
        const std::vector<SymbolEntry> entries = m_finder.entries(QString::fromUtf8(typed));
        if (!entries.empty()) {
            EXPECT_EQ(entries.front().text.toStdString(), text) << "typed: " << typed;
            EXPECT_EQ(m_finder.entries(m_finder.textOf(entries.front())).front().text, entries.front().text); // and it is found again
            EXPECT_EQ(m_finder.entries(m_finder.textOf(entries.front())).front().steps, entries.front().steps);
        }
    }

    // One of the user with a text is offered too, after the plain one
    SymbolDefinition own;
    own.id = u"mine";
    own.name = u"Mine";
    own.kind = SymbolKind::Line;
    SymbolLayer text;
    text.type = SymbolLayer::Type::Text;
    text.text = u"x";
    own.body.middle = { text };
    m_finder.setDefinitions({ { std::make_shared<const SymbolDefinition>(own) }, m_builtIn });
    const std::vector<SymbolEntry> entries = m_finder.entries("5''");
    ASSERT_EQ(entries.size(), size_t(2));
    EXPECT_EQ(idOf(entries.front().steps.front()), "line.timeBracket");
    EXPECT_EQ(m_finder.textOf(entries.front()).toStdString(), "5″");
    EXPECT_EQ(m_finder.textOf(entries.back()).toStdString(), "Mine [5″]");

    // The plain one stays the one for this, also without a text of its own
    SymbolDefinition empty = *SymbolLibraryService::find(m_builtIn, u"builtin.line.timeBracket");
    empty.body.middle.clear();
    m_finder.setDefinitions({ { std::make_shared<const SymbolDefinition>(empty) }, m_builtIn });
    EXPECT_EQ(best("5''"), "line.timeBracket");
    EXPECT_EQ(best("[free]"), "line.timeBracket");
}

TEST_F(Symbols_FinderTests, curatedSymbolsComeBeforeGlyphs)
{
    const std::vector<SymbolEntry> entries = m_finder.entries("behind bridge");
    ASSERT_GE(entries.size(), size_t(2));
    EXPECT_EQ(idOf(entries.front().steps.front()), "behindBridge");
    EXPECT_EQ(idOf(entries.back().steps.front()), "glyph.stringsBowBehindBridge");
}

TEST_F(Symbols_FinderTests, headOnlyListsNoteheads)
{
    const std::vector<SymbolEntry> entries = m_finder.entries("head");
    ASSERT_GE(entries.size(), size_t(8));
    size_t heads = 0;
    for (const SymbolEntry& entry : entries) {
        heads += entry.steps.front()->kind == SymbolKind::Notehead ? 1 : 0;
    }
    EXPECT_GE(heads, size_t(8));
    EXPECT_EQ(entries.front().steps.front()->kind, SymbolKind::Notehead);
}

TEST_F(Symbols_FinderTests, symbolCalledLikeANoteheadIsFound)
{
    SymbolDefinition voice;
    voice.id = u"mine";
    voice.name = u"Head voice";
    m_finder.setDefinitions({ { std::make_shared<const SymbolDefinition>(voice) }, m_builtIn });
    EXPECT_EQ(best("head voice"), "mine");
    EXPECT_EQ(best("head x"), "head.x");
}

TEST_F(Symbols_FinderTests, symbolsOfTheUserGoFirst)
{
    SymbolDefinition own;
    own.id = u"builtin.sulPonticello"; // one with the same id takes its place
    own.name = u"Mine";
    own.words = { u"pont" };
    m_finder.setDefinitions({ { std::make_shared<const SymbolDefinition>(own) }, m_builtIn });
    const SymbolDefinitions found = m_finder.symbols("pont");
    ASSERT_FALSE(found.empty());
    EXPECT_EQ(found.front()->name, String(u"Mine"));
}

TEST_F(Symbols_FinderTests, textOfASymbolFindsItAgain)
{
    for (const SymbolDefinitionPtr& definition : m_builtIn) {
        const QString text = m_finder.textOf(*definition);
        const std::vector<SymbolEntry> entries = m_finder.entries(text);
        ASSERT_FALSE(entries.empty()) << definition->id.toStdString();
        EXPECT_EQ(entries.front().steps.front()->id, definition->id) << text.toStdString();
    }
}

TEST_F(Symbols_FinderTests, textOfAnEntryGivesTheEntryAgain)
{
    for (const char* text : { "pont -> tasto -> ord", "pont ->", "box -> 3", "pont -> 2" }) {
        const std::vector<SymbolEntry> entries = m_finder.entries(QString::fromUtf8(text));
        ASSERT_FALSE(entries.empty()) << text;
        const std::vector<SymbolEntry> again = m_finder.entries(m_finder.textOf(entries.front()));
        ASSERT_FALSE(again.empty()) << text;
        EXPECT_EQ(again.front().steps, entries.front().steps) << text;
        EXPECT_EQ(again.front().measures, entries.front().measures) << text;
        EXPECT_EQ(again.front().isOpenEnd, entries.front().isOpenEnd) << text;
    }
}
