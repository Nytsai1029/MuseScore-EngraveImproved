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
#include "symbols/internal/symbolentryparser.h"
#include "symbols/internal/symbollibraryservice.h"
#include "symbols/internal/symbolsearch.h"

using namespace mu::symbols;
using namespace mu::engraving;

class Symbols_SearchTests : public ::testing::Test
{
protected:
    void SetUp() override
    {
        for (const SymbolDefinitionPtr& definition : SymbolLibraryService::loadBuiltIn()) {
            QStringList words { definition->name };
            for (const String& word : definition->words) {
                words << word;
            }
            m_search.add(definition, words);
        }
        ASSERT_GT(m_search.size(), size_t(100));
    }

    std::string best(const char* text) const
    {
        const SymbolSearch::Matches matches = find(text);
        return matches.empty() ? std::string() : matches.front().definition->id.toStdString().substr(8); // without "builtin."
    }

    SymbolSearch::Matches find(const char* text) const
    {
        return m_search.find(SymbolEntryParser::normalized(QString::fromUtf8(text)));
    }

    SymbolSearch m_search;
};

TEST_F(Symbols_SearchTests, typedTextFindsItsSymbol)
{
    static const std::vector<std::pair<const char*, const char*> > CASES {
        { "pont", "sulPonticello" }, { "PONT", "sulPonticello" }, { "sul pont.", "sulPonticello" }, { "近码", "sulPonticello" },
        { "靠近琴码", "sulPonticello" }, { "s.p.", "sulPonticello" }, { "tasto", "sulTasto" }, { "ord", "ordinario" }, { "ord.", "ordinario" },
        { "flz", "flutterTongue" }, { "花舌", "flutterTongue" }, { "flutter-tongue", "flutterTongue" }, { "键击声", "keyClick" },
        { "气声", "airSound" }, { "box", "shape.box" }, { "方框", "shape.box" }, { "框", "shape.box" }, { "cluster", "head.cluster" },
        { "音簇", "head.cluster" }, { "x", "head.x" }, { "jeté", "jete" }, { "弓杆击奏", "colLegnoBattuto" }, { "superball", "beater.superball" },
        // Beginnings
        { "pontic", "sulPonticello" }, { "su po", "sulPonticello" }, { "flaut", "flautando" }, { "flutt", "flutterTongue" },
        { "ordi", "ordinario" }, { "snap p", "snapPizzicato" }, { "极靠近琴", "moltoSulPonticello" },
        // Slips
        { "pnot", "sulPonticello" }, { "ponticelo", "sulPonticello" }, { "ponticllo", "sulPonticello" }, { "tatso", "sulTasto" },
        { "fluter tongue", "flutterTongue" }, { "clsuter", "head.cluster" }, { "靠进琴码", "sulPonticello" }, { "supreball", "beater.superball" },
        { "flautnado", "flautando" },
        // Nothing
        { "", "" }, { "qqqq", "" }, { "zzzzzzzz", "" }, { "龘", "" },
    };
    for (const auto& [text, expected] : CASES) {
        EXPECT_EQ(best(text), expected) << "typed: " << text;
    }
}

TEST_F(Symbols_SearchTests, betterMatchesComeFirst)
{
    const SymbolSearch::Matches matches = find("pizz");
    ASSERT_GE(matches.size(), size_t(4));
    EXPECT_EQ(matches.front().rank, SymbolSearch::Rank::Exact);
    EXPECT_TRUE(std::is_sorted(matches.cbegin(), matches.cend(), [](const SymbolSearch::Match& a, const SymbolSearch::Match& b) {
        return a.rank < b.rank;
    }));
}

TEST_F(Symbols_SearchTests, slipsAreOnlyLookedForIfThereIsNothingElse)
{
    for (const SymbolSearch::Match& match : find("tast")) {
        EXPECT_NE(match.rank, SymbolSearch::Rank::Fuzzy);
    }
    const SymbolSearch::Matches slips = find("tatso");
    ASSERT_FALSE(slips.empty());
    EXPECT_EQ(slips.front().rank, SymbolSearch::Rank::Fuzzy);
}

TEST_F(Symbols_SearchTests, whatWasUsedLastIsBetterAmongEquals)
{
    const std::string before = best("scr");
    std::string other;
    for (const SymbolSearch::Match& match : find("scr")) {
        if (match.rank == find("scr").front().rank && match.definition->id.toStdString().substr(8) != before) {
            other = match.definition->id.toStdString();
        }
    }
    ASSERT_FALSE(other.empty());
    m_search.setRecent({ String::fromStdString(other) });
    EXPECT_EQ(best("scr"), other.substr(8));

    // But it does not go before the word itself
    m_search.setRecent({ u"builtin.moltoSulPonticello" });
    EXPECT_EQ(best("pont"), "sulPonticello");
}

TEST_F(Symbols_SearchTests, filterLeavesOutOtherKinds)
{
    const SymbolSearch::Matches matches = m_search.find("diamond", [](const SymbolDefinition& definition) {
        return definition.kind == SymbolKind::Notehead;
    });
    ASSERT_FALSE(matches.empty());
    for (const SymbolSearch::Match& match : matches) {
        EXPECT_EQ(match.definition->kind, SymbolKind::Notehead);
    }
}

TEST_F(Symbols_SearchTests, typosAreCounted)
{
    EXPECT_EQ(SymbolSearch::typos("pont", "pont", 2), 0);
    EXPECT_EQ(SymbolSearch::typos("pnot", "pont", 2), 1);
    EXPECT_EQ(SymbolSearch::typos("pon", "pont", 2), 1);
    EXPECT_EQ(SymbolSearch::typos("poont", "pont", 2), 1);
    EXPECT_EQ(SymbolSearch::typos("pint", "pont", 2), 1);
    EXPECT_EQ(SymbolSearch::typos("abcd", "wxyz", 2), 3);
    EXPECT_EQ(SymbolSearch::typos("", "ab", 2), 2);
    EXPECT_EQ(SymbolSearch::typos("", "abc", 2), 3);
}

TEST_F(Symbols_SearchTests, everyGlyphCanBeFound)
{
    const SymId id = SymNames::symIdByName(u"stringsBowBehindBridge");
    const SymbolDefinitionPtr definition = GlyphSymbols::definitionOf(id);
    EXPECT_EQ(definition->id, String(u"glyph.stringsBowBehindBridge"));
    EXPECT_EQ(GlyphSymbols::glyphOf(definition->id), id);
    EXPECT_EQ(GlyphSymbols::glyphOf(u"builtin.box"), SymId::noSym);
    EXPECT_EQ(GlyphSymbols::glyphOf(u"glyph.nonsense"), SymId::noSym);

    SymbolSearch glyphs;
    GlyphSymbols::fill(glyphs, { id, SymNames::symIdByName(u"noteheadBlack") });
    ASSERT_EQ(glyphs.find("strings bow behind").size(), size_t(1));
    EXPECT_EQ(glyphs.find("stringsbowbehindbridge").size(), size_t(1));
    EXPECT_EQ(glyphs.find("notehead").size(), size_t(1));
}
