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

#include "types/bytearray.h"

#include "../../symbolstypes.h"

namespace mu::symbols {
//! A drawing made elsewhere as layers. Symbols have one colour: what is white in the drawing is left out
class SvgImport
{
public:
    static constexpr double SIZE = 4.0; // the longer side, in spatium
    static constexpr size_t MAX_LAYERS = 100; // more parts than that share layers

    //! Nothing if it is not an SVG file, or an empty one. It stands on the point of attachment, in the middle
    static SymbolLayers layers(const muse::ByteArray& svg);
};
}
