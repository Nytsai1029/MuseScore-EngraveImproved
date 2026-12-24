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
#include "symbolfinder.h"

#include <algorithm>
#include <set>

#include "glyphsymbols.h"
#include "symbolnames.h"

using namespace mu::symbols;
using namespace mu::engraving;

void SymbolFinder::setDefinitions(const std::vector<SymbolDefinitions>& sources)
{
    m_curated.clear();
    std::set<String> ids;
    for (const SymbolDefinitions& source : sources) {
        for (const SymbolDefinitionPtr& definition : source) {
            if (!ids.insert(definition->id).second) {
                continue;
            }
            QStringList words { SymbolNames::displayName(*definition), definition->name };
            for (const String& word : definition->words) {
                words << word;
            }
            m_curated.add(definition, words);
        }
    }
}

void SymbolFinder::setRecent(const std::vector<String>& ids)
{
    m_curated.setRecent(ids);
    m_glyphs.setRecent(ids);
}

void SymbolFinder::setGlyphs(const std::vector<SymId>& glyphs)
{
    m_glyphs.clear();
    GlyphSymbols::fill(m_glyphs, glyphs);
}

static SymbolDefinitions definitionsOf(const SymbolSearch::Matches& matches, size_t limit)
{
    SymbolDefinitions definitions;
    for (size_t i = 0; i < std::min(matches.size(), limit); ++i) {
        definitions.push_back(matches.at(i).definition);
    }
    return definitions;
}

SymbolDefinitions SymbolFinder::symbols(const QString& text) const
{
    const SymbolSearch::Matches matches = m_curated.find(SymbolEntryParser::normalized(text));
    return definitionsOf(matches, matches.size());
}

SymbolDefinitions SymbolFinder::glyphs(const QString& text) const
{
    const QString normalized = SymbolEntryParser::normalized(text);
    // One letter begins hundreds of names
    if (normalized.size() < 2 && (normalized.isEmpty() || !SymbolEntryParser::isIdeograph(normalized.front()))) {
        return {};
    }
    return definitionsOf(m_glyphs.find(normalized, nullptr, false), MAX_GLYPHS);
}

SymbolDefinitions SymbolFinder::candidates(const SymbolEntryText::Step& step, bool isInChain) const
{
    const SymbolSearch::Filter inChain = [](const SymbolDefinition& definition) { return definition.kind == SymbolKind::Symbol; };
    const SymbolSearch::Matches matches = m_curated.find(step.text, isInChain ? inChain : nullptr);
    if (!step.isHead || isInChain) {
        return definitionsOf(matches, matches.size());
    }

    const SymbolSearch::Filter isHead = [](const SymbolDefinition& definition) { return definition.kind == SymbolKind::Notehead; };
    // "head voice" can be the name of a symbol: then this is meant
    SymbolDefinitions result;
    const bool isName = !matches.empty() && matches.front().rank == SymbolSearch::Rank::Exact;
    if (isName) {
        result.push_back(matches.front().definition);
    }
    const SymbolSearch::Matches heads = step.head.isEmpty() ? m_curated.find("notehead", isHead) : m_curated.find(step.head, isHead);
    for (const SymbolSearch::Match& match : heads) {
        result.push_back(match.definition);
    }
    return result;
}

std::vector<SymbolEntry> SymbolFinder::entries(const QString& text) const
{
    const SymbolEntryText typed = SymbolEntryParser::parse(text);
    if (typed.isEmpty()) {
        return {};
    }

    const bool isChain = typed.steps.size() > 1;
    SymbolEntry entry;
    entry.isOpenEnd = typed.isOpenEnd;
    entry.measures = typed.measures;
    for (size_t i = 0; i + 1 < typed.steps.size(); ++i) {
        const SymbolDefinitions found = candidates(typed.steps.at(i), true);
        if (found.empty()) {
            return {};
        }
        entry.steps.push_back(found.front());
    }

    // The last one is being typed: there is a choice
    const SymbolEntryText::Step& last = typed.steps.back();
    const bool isLasting = entry.isOpenEnd || entry.measures > 0;
    SymbolDefinitions choice = candidates(last, isChain);
    if (!isLasting && !isChain) {
        const SymbolDefinitions others = glyphs(last.text);
        choice.insert(choice.end(), others.cbegin(), others.cend());
    }

    std::vector<SymbolEntry> entries;
    for (const SymbolDefinitionPtr& definition : choice) {
        if (isLasting && definition->kind == SymbolKind::Notehead) {
            continue; // a note lasts as long as it does
        }
        SymbolEntry one = entry;
        one.steps.push_back(definition);
        entries.push_back(std::move(one));
    }
    return entries;
}

QString SymbolFinder::textOf(const SymbolDefinition& definition) const
{
    QStringList words;
    for (const String& word : definition.words) {
        words << word;
    }
    words << SymbolNames::displayName(definition);

    for (const QString& word : std::as_const(words)) {
        const std::vector<SymbolEntry> found = entries(word);
        if (!found.empty() && found.front().isSingle() && found.front().steps.front()->id == definition.id) {
            return word;
        }
    }
    return words.back();
}

QString SymbolFinder::textOf(const SymbolEntry& entry) const
{
    QStringList steps;
    for (const SymbolDefinitionPtr& step : entry.steps) {
        steps << textOf(*step);
    }
    if (entry.measures > 0) {
        steps << QString::number(entry.measures);
    } else if (entry.isOpenEnd) {
        steps << QString();
    }
    return steps.join(" -> ").trimmed();
}
