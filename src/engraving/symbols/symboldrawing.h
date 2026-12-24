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

#include "draw/painter.h"

#include "../infrastructure/shape.h"

#include "symboldefinition.h"

namespace mu::engraving {
class EngravingItem;
class IEngravingFont;
class MStyle;

//! Draws the layers of a symbol, and tells what space they take. For the score as well as for
//! previews, where there is no item of the score
class SymbolDrawing
{
public:
    struct Params {
        std::shared_ptr<IEngravingFont> font; // the music font of the score
        String textFont;
        double spatium = 0.0;
    };

    static Params params(const EngravingItem* item);
    static Params params(const MStyle& style, double spatium);

    static RectF layerBBox(const SymbolLayer& layer, const Params& params);
    static Shape shape(const SymbolLayers& layers, const Params& params, const EngravingItem* item = nullptr);
    static void draw(const SymbolLayers& layers, const Params& params, muse::draw::Painter* painter, const Color& color);

    //! Stands for a symbol whose definition is missing: on the screen only
    static RectF placeholder(double spatium);
    static void drawPlaceholder(double spatium, muse::draw::Painter* painter, const Color& color);

    //! A path of a layer in the units of the canvas
    static muse::draw::PainterPath scaledPath(const muse::draw::PainterPath& path, double scale);

private:
    //! The box without the position and the rotation of the layer
    static RectF contentBBox(const SymbolLayer& layer, const Params& params);
    static void drawContent(const SymbolLayer& layer, const Params& params, muse::draw::Painter* painter,
                            const Color& color);
};
}
