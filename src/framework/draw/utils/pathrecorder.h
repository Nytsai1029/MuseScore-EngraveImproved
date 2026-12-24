/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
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

#include <functional>
#include <vector>

#include "global/types/bytearray.h"

#include "../types/color.h"
#include "../types/geometry.h"
#include "../types/painterpath.h"

namespace muse::draw {
class Painter;

//! Takes down what is drawn as outlines: text and dashed lines too, pictures not.
//! For turning a drawing into an SVG file, and an SVG file into outlines
class PathRecorder
{
public:
    struct Item {
        PainterPath path;
        Color color;
        double strokeWidth = 0.0; // 0: not stroked
        bool filled = false;
    };

    using Items = std::vector<Item>;

    //! \p dpi: how many units of the drawing are an inch, for the size of text
    static Items record(const std::function<void(Painter*)>& draw, double dpi);

    //! Nothing if it is not an SVG file, or an empty one. In its own units, \p size is its size in them
    static Items fromSvg(const ByteArray& svg, SizeF* size = nullptr);
    static ByteArray toSvg(const Items& items, const RectF& viewBox);

    static RectF boundingRect(const Items& items);
};
}
