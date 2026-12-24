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
#pragma once

#include <functional>
#include <vector>

#include <QString>
#include <QStringList>

#include "../symbolstypes.h"

namespace mu::symbols {
//! Finds symbols by what they are called. The best ones come first: the word itself, then words that begin so, then
//! those with it inside, and only if there is nothing of that, the ones which are a slip of the finger away
class SymbolSearch
{
public:
    enum class Rank : unsigned char {
        Exact,
        Prefix,     // "pont" for "ponticello", "su po" for "sul ponticello"
        WordPrefix, // "pont" for "sul ponticello"
        Inside,     // "琴码" for "靠近琴码"
        Fuzzy       // "pnot" for "pont"
    };

    struct Match {
        SymbolDefinitionPtr definition;
        Rank rank = Rank::Exact;
    };

    using Matches = std::vector<Match>;

    void clear();
    //! \p words: all it can be found by, in any language
    void add(const SymbolDefinitionPtr& definition, const QStringList& words);
    size_t size() const { return m_items.size(); }

    //! The ids of what was used last, the last one first: among equals these are the better ones
    void setRecent(const std::vector<mu::engraving::String>& ids);

    using Filter = std::function<bool (const SymbolDefinition&)>;

    //! \p text has to be normalized (SymbolEntryParser). Nothing is found by an empty text
    Matches find(const QString& text, const Filter& filter = nullptr, bool isFuzzyAllowed = true) const;

    //! How many letters are wrong, left out, too many or in the wrong order. Stops counting at \p limit + 1
    static int typos(const QString& a, const QString& b, int limit);

private:
    struct Item {
        SymbolDefinitionPtr definition;
        QStringList words;
        int recent = 0; // 1: the last one used, greater: longer ago
    };

    struct Quality {
        Rank rank = Rank::Fuzzy;
        double distance = 0.0; // of two with the same rank, the closer one is better
    };

    static bool isBetter(const Quality& a, const Quality& b);
    static bool quality(const QString& text, const QString& word, Quality& result);
    static bool fuzzyQuality(const QString& text, const QString& word, Quality& result);

    std::vector<Item> m_items;
};
}
