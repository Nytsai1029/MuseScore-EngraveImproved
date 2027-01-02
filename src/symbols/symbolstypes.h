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

#include <memory>
#include <vector>

#include <QMetaType>

#include "engraving/symbols/symboldefinition.h"

namespace mu::symbols {
using mu::engraving::SymbolDefinition;
using mu::engraving::SymbolDefinitionPtr;
using mu::engraving::SymbolKind;
using mu::engraving::SymbolLayer;
using mu::engraving::SymbolLayers;
using mu::engraving::SymbolLineBody;
using mu::engraving::SymbolLineCap;

using SymbolDefinitions = std::vector<SymbolDefinitionPtr>;

//! Where a definition comes from
enum class SymbolSource : unsigned char {
    Unknown,
    BuiltIn,    // the set that comes with the app
    Own,        // the library of the user
    Score,      // only in the current score
    Glyph       // any glyph of the music font, made into a symbol on the fly
};

//! What is to be put into the score: one symbol, or several joined by lines
struct SymbolEntry {
    SymbolDefinitions steps;    // "pont -> tasto -> ord": the three of them, one after the other
    bool isOpenEnd = false;     // "pont ->": the last one lasts to the end of the selection
    int measures = 0;           // "box -> 3": it goes on for so many measures. 0: not said
    mu::engraving::String text; // "2''", "[2″]": what a line has in its middle, instead of the text of its definition

    //! One symbol at one place, without any line
    bool isSingle() const { return steps.size() == 1 && !isOpenEnd && measures == 0; }
};
}

Q_DECLARE_METATYPE(mu::engraving::SymbolDefinitionPtr)
