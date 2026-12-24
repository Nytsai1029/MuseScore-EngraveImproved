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
#include "symbolsearch.h"

#include <algorithm>
#include <limits>

#include "symbolentryparser.h"

using namespace mu::symbols;
using namespace mu::engraving;

void SymbolSearch::clear()
{
    m_items.clear();
}

void SymbolSearch::add(const SymbolDefinitionPtr& definition, const QStringList& words)
{
    Item item;
    item.definition = definition;
    for (const QString& word : words) {
        const QString normalized = SymbolEntryParser::normalized(word);
        if (!normalized.isEmpty() && !item.words.contains(normalized)) {
            item.words << normalized;
        }
    }
    m_items.push_back(std::move(item));
}

void SymbolSearch::setRecent(const std::vector<String>& ids)
{
    for (Item& item : m_items) {
        const auto it = std::find(ids.cbegin(), ids.cend(), item.definition->id);
        item.recent = it != ids.cend() ? static_cast<int>(it - ids.cbegin()) + 1 : std::numeric_limits<int>::max();
    }
}

bool SymbolSearch::isBetter(const Quality& a, const Quality& b)
{
    return a.rank != b.rank ? a.rank < b.rank : a.distance < b.distance;
}

//! Whether the parts of the text begin the parts of the word, in this order: "su po" for "sul ponticello".
//! Returns with which part of the word it starts, or -1
static int startingPart(const QStringList& textParts, const QStringList& wordParts)
{
    int start = -1;
    int next = 0;
    for (const QString& part : textParts) {
        int i = next;
        while (i < wordParts.size() && !wordParts.at(i).startsWith(part)) {
            ++i;
        }
        if (i == wordParts.size()) {
            return -1;
        }
        if (start < 0) {
            start = i;
        }
        next = i + 1;
    }
    return start;
}

bool SymbolSearch::quality(const QString& text, const QString& word, Quality& result)
{
    if (word == text) {
        result = { Rank::Exact, 0.0 };
        return true;
    }

    const double missing = 1.0 - static_cast<double>(text.size()) / std::max(word.size(), text.size() + 1);
    if (word.startsWith(text)) {
        result = { Rank::Prefix, missing };
        return true;
    }

    const int start = startingPart(text.split(' '), word.split(' '));
    if (start >= 0) {
        result = { start == 0 ? Rank::Prefix : Rank::WordPrefix, missing + start };
        return true;
    }

    // One ideograph means something, one letter does not
    const bool isLongEnough = text.size() >= 3 || SymbolEntryParser::isIdeograph(text.front());
    if (isLongEnough && word.contains(text)) {
        result = { Rank::Inside, missing };
        return true;
    }
    return false;
}

int SymbolSearch::typos(const QString& a, const QString& b, int limit)
{
    if (std::abs(a.size() - b.size()) > limit) {
        return limit + 1;
    }

    // Damerau-Levenshtein, with three rows of the table at a time
    std::vector<int> beforeLast(b.size() + 1);
    std::vector<int> last(b.size() + 1);
    std::vector<int> current(b.size() + 1);
    for (int j = 0; j <= b.size(); ++j) {
        last[j] = j;
    }
    for (int i = 1; i <= a.size(); ++i) {
        current[0] = i;
        int least = current[0];
        for (int j = 1; j <= b.size(); ++j) {
            const int wrong = a.at(i - 1) == b.at(j - 1) ? 0 : 1;
            current[j] = std::min({ last[j] + 1, current[j - 1] + 1, last[j - 1] + wrong });
            if (i > 1 && j > 1 && a.at(i - 1) == b.at(j - 2) && a.at(i - 2) == b.at(j - 1)) {
                current[j] = std::min(current[j], beforeLast[j - 2] + 1);
            }
            least = std::min(least, current[j]);
        }
        if (least > limit) {
            return limit + 1;
        }
        std::swap(beforeLast, last);
        std::swap(last, current);
    }
    return std::min(last[b.size()], limit + 1);
}

bool SymbolSearch::fuzzyQuality(const QString& text, const QString& word, Quality& result)
{
    const bool isIdeographic = SymbolEntryParser::isIdeograph(text.front());
    const int limit = isIdeographic ? (text.size() >= 3 ? 1 : 0)
                      : text.size() >= 8 ? 2 : text.size() >= 4 ? 1 : 0;
    if (limit == 0) {
        return false;
    }

    // What is typed may be the beginning of the word, or of one of its parts
    QStringList candidates { word };
    if (!text.contains(' ')) {
        candidates << word.split(' ');
    }
    int least = limit + 1;
    for (const QString& candidate : std::as_const(candidates)) {
        least = std::min(least, typos(text, candidate, limit));
        for (int size = text.size() - 1; size <= text.size() + 1; ++size) {
            if (size >= 4 && size < candidate.size()) {
                least = std::min(least, typos(text, candidate.left(size), limit));
            }
        }
    }
    if (least > limit) {
        return false;
    }
    result = { Rank::Fuzzy, least + static_cast<double>(std::abs(word.size() - text.size())) / 100.0 };
    return true;
}

SymbolSearch::Matches SymbolSearch::find(const QString& text, const Filter& filter, bool isFuzzyAllowed) const
{
    if (text.isEmpty()) {
        return {};
    }

    struct Found {
        size_t index = 0;
        Quality quality;
    };

    auto findWith = [&](bool (*qualityOf)(const QString&, const QString&, Quality&)) {
        std::vector<Found> found;
        for (size_t i = 0; i < m_items.size(); ++i) {
            const Item& item = m_items.at(i);
            if (filter && !filter(*item.definition)) {
                continue;
            }
            bool isFound = false;
            Quality best;
            for (const QString& word : item.words) {
                Quality quality;
                if (qualityOf(text, word, quality) && (!isFound || isBetter(quality, best))) {
                    isFound = true;
                    best = quality;
                }
            }
            if (isFound) {
                found.push_back({ i, best });
            }
        }
        return found;
    };

    std::vector<Found> found = findWith(&SymbolSearch::quality);
    if (found.empty() && isFuzzyAllowed) {
        found = findWith(&SymbolSearch::fuzzyQuality);
    }

    std::stable_sort(found.begin(), found.end(), [this](const Found& a, const Found& b) {
        if (a.quality.rank != b.quality.rank) {
            return a.quality.rank < b.quality.rank;
        }
        const int recentA = m_items.at(a.index).recent;
        const int recentB = m_items.at(b.index).recent;
        if (recentA != recentB) {
            return recentA < recentB;
        }
        return a.quality.distance < b.quality.distance;
    });

    Matches matches;
    matches.reserve(found.size());
    for (const Found& one : found) {
        matches.push_back({ m_items.at(one.index).definition, one.quality.rank });
    }
    return matches;
}
