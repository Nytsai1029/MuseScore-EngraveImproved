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

#include <vector>

#include "symboldefinition.h"

namespace mu::engraving {
class Score;
class TBox;

//! The performance notes: a text frame for each symbol the score uses, with the symbol in its margin. They are
//! before the music, on a page of their own, and in the parts too. The symbols follow their definitions, the text
//! is left to the user
class SymbolLegend
{
public:
    struct Entry {
        SymbolDefinitionPtr definition;
        String name;
        String description;
    };

    //! What the score uses and the legend does not have yet: by kind, category and name
    static std::vector<SymbolDefinitionPtr> missing(Score* score);

    //! Goes on with the legend there is, or begins one under this title. A part of an edit that the caller has started
    static void add(Score* score, const String& title, const std::vector<Entry>& entries);

private:
    static std::vector<TBox*> frames(const Score* score);
};
}
