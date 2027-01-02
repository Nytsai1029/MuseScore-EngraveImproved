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

#include "draw/types/transform.h"

#include "../../symbolstypes.h"

namespace mu::symbols {
//! Moves, scales and turns the layers of a symbol, and nothing else
class LayerGeometry
{
public:
    //! From the outline of the layer to the canvas
    static muse::draw::Transform transform(const SymbolLayer& layer);

    //! The outline as it lies on the canvas
    static muse::draw::PainterPath pathOnCanvas(const SymbolLayer& layer);
    //! Gives the layer this outline of the canvas. It lies in the middle of its box, so that it turns around it
    static void setPathOnCanvas(SymbolLayer& layer, const muse::draw::PainterPath& path);

    static void translate(SymbolLayer& layer, const muse::PointF& delta);
    //! Outlines are stretched and keep the width of their lines. Glyphs and text can only be scaled as a whole
    static void scale(SymbolLayer& layer, double factorX, double factorY, const muse::PointF& origin);
    static void rotate(SymbolLayer& layer, double angle, const muse::PointF& origin);
    //! Left becomes right, or up becomes down
    static void flip(SymbolLayer& layer, bool isHorizontal, const muse::PointF& origin);
};
}
