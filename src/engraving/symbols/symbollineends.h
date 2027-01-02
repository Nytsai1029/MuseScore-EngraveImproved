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

#include "symboldefinition.h"

namespace mu::engraving {
//! The ends of lines that are not drawn by hand, as outlines: what is drawn, the space it takes, and the drawing that it
//! can be turned into are the same. All lengths are in spatium
class SymbolLineEnds
{
public:
    //! The line comes from the left and ends at (0, 0)
    static SymbolLayers layers(const SymbolLineCap& cap, const SymbolLineBody& body);
    //! At the start the line goes to the right. \p isBelow: a hook points to the staff
    static SymbolLayers layers(const SymbolLineCap& cap, const SymbolLineBody& body, bool isStart, bool isBelow);

    //! How much of the line it takes from its body
    static double length(const SymbolLineCap& cap, const SymbolLineBody& body);

    //! What a new one looks like
    static SymbolLineCap ofType(SymbolLineCap::Type type);

    //! Whether it has an extent across the line
    static bool hasWidth(SymbolLineCap::Type type);
    static bool isArrow(SymbolLineCap::Type type);

    //! Of the lines it is drawn with
    static double strokeWidth(const SymbolLineCap& cap, const SymbolLineBody& body);

    //! How far down a hook is upright, before it slants: as far as there are lines
    static double uprightHeight(const SymbolLineBody& body);

private:
    //! Of all parallel lines together
    static double lineHeight(const SymbolLineBody& body);
};
}
