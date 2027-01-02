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

#include "../../symbolstypes.h"

namespace mu::symbols {
//! By which the end of a line is dragged into its form. The line comes from the left and ends at (0, 0), in spatium,
//! as in SymbolLineEnds
class LineEndHandles
{
public:
    enum class Type : unsigned char {
        Size,
        Width,
        Notch
    };

    struct Handle {
        Type type = Type::Size;
        muse::PointF pos;
    };

    static std::vector<Handle> of(const SymbolLineCap& cap, const SymbolLineBody& body);
    //! \p isFree: not in small steps
    static void drag(SymbolLineCap& cap, const SymbolLineBody& body, Type type, const muse::PointF& pos, bool isFree);
};
}
