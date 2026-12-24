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

#include <QString>

#include "engraving/types/symid.h"

#include "../symbolstypes.h"
#include "symbolentryparser.h"
#include "symbolsearch.h"

namespace mu::symbols {
//! What can be typed to get which symbols. The curated ones come first, then all other glyphs of the music font
class SymbolFinder
{
public:
    static constexpr size_t MAX_GLYPHS = 120;

    //! The first definition with an id counts, so what the user made goes before what comes with the app
    void setDefinitions(const std::vector<SymbolDefinitions>& sources);
    void setRecent(const std::vector<mu::engraving::String>& ids);
    void setGlyphs(const std::vector<mu::engraving::SymId>& glyphs);
    bool hasGlyphs() const { return m_glyphs.size() > 0; }

    //! For a list of single symbols
    SymbolDefinitions symbols(const QString& text) const;
    SymbolDefinitions glyphs(const QString& text) const;

    //! For the entry box: the ways to understand what was typed, the best one first. Nothing if a part of it is unknown
    std::vector<SymbolEntry> entries(const QString& text) const;

    //! What to type to get the symbol again: its shortest word that is not better for another one
    QString textOf(const SymbolDefinition& definition) const;
    //! With how long the last one lasts
    QString textOf(const SymbolEntry& entry) const;

private:
    SymbolDefinitions candidates(const SymbolEntryText::Step& step, bool isInChain) const;
    std::vector<SymbolEntry> brackets(const SymbolEntryText& typed) const;

    SymbolDefinitions m_brackets; // the lines with a text in their middle, the plain one first
    SymbolSearch m_curated;
    SymbolSearch m_glyphs;
};
}
