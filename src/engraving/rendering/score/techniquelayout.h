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

#include "symbols/symboldefinition.h"

namespace mu::engraving {
class EngravingItem;
class Score;
class Spanner;
class Symbol;
class System;
}

namespace mu::engraving::rendering::score {
class LayoutContext;

//! The user's symbols that stand at a beat, and the lines of the user between them: how long a technique
//! lasts, and how it turns into the next one. A line begins and ends where the symbols at its two ends do,
//! and all that hangs together stands at one height
class TechniqueLayout
{
public:
    static void layout(System* system, const std::vector<Symbol*>& symbols, const std::vector<Spanner*>& lines, LayoutContext& ctx);

    //! In continuous view, only the measures around a change are laid out. What hangs together there, lines of the
    //! user with their symbols, boxes and contours, is laid out as a whole or stays at its height
    static void extendLayoutRange(const Score* score, Fraction& startTick, Fraction& endTick);
    static bool isInLayoutRange(const Spanner* spanner, const LayoutContext& ctx);

    //! How far something with this definition is from the staff before it gives way to anything else
    static double distanceFromStaff(const EngravingItem* item, const SymbolDefinitionPtr& definition);

    //! By which a symbol lines up with a line beside it: relative to its position
    static double opticalCenterY(const Symbol* symbol);
};
}
