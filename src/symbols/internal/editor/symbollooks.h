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

#include "../../symbolstypes.h"

namespace mu::symbols {
//! What a line, its ends and the other kinds can look like at a click: what the pictures of the editor stand for
class SymbolLooks
{
public:
    enum class Line : unsigned char {
        None,
        Solid,
        Dashed,
        Dotted,
        Parallel,
        Wavy,
        Zigzag,
        SquareWave,
        Thickness,
        Glyphs
    };
    static constexpr int LINE_COUNT = static_cast<int>(Line::Glyphs) + 1;

    enum class End : unsigned char {
        None,
        Arrow,
        OpenArrow,
        HalfArrow,
        Circle,
        Square,
        Diamond,
        Bar,
        Hook,
        Text,
        Drawing
    };
    static constexpr int END_COUNT = static_cast<int>(End::Drawing) + 1;

    static Line lineLook(const SymbolLineBody& body);
    static void setLineLook(SymbolLineBody& body, Line look);

    static End endLook(const SymbolLineCap& cap);
    //! What is chosen again is as it was before, as far as the other look has left it
    static void setEndLook(SymbolLineCap& cap, End look, const SymbolLineBody& body, bool isStart);
    //! The end as outlines that can be edited by their points
    static void turnIntoDrawing(SymbolLineCap& cap, const SymbolLineBody& body, bool isStart);

    static SymbolDefinition pictureOf(Line look);
    static SymbolDefinition pictureOf(End look, bool isStart);

    //! Takes what it looks like from another one of its kind, and nothing else
    static void takeLook(SymbolDefinition& definition, const SymbolDefinition& like);
};
}
