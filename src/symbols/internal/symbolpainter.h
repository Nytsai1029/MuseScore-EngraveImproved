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

#include <QColor>
#include <QRectF>

#include "draw/painter.h"
#include "engraving/symbols/symboldrawing.h"

#include "../symbolstypes.h"

class QPainter;

namespace mu::engraving {
class MStyle;
}

namespace mu::symbols {
//! Draws definitions of every kind without a score: for the lists, the canvas and the preview
class SymbolPainter
{
public:
    using Params = mu::engraving::SymbolDrawing::Params;

    //! The parts, in the units of params.spatium
    static void drawLine(const SymbolDefinition& line, const muse::PointF& from, const muse::PointF& to, const Params& params,
                         muse::draw::Painter* painter, const muse::draw::Color& color);
    static void drawBox(const mu::engraving::SymbolShapeStyle& shape, const muse::RectF& rect, const Params& params,
                        muse::draw::Painter* painter, const muse::draw::Color& color);
    //! \p origin: where the shape begins, on the top line of the staff
    static void drawContour(const mu::engraving::SymbolShapeStyle& shape, const muse::PointF& origin, double length,
                            const Params& params, muse::draw::Painter* painter, const muse::draw::Color& color);
    //! \p stemLength: 0 for none, negative: the stem goes down
    static void drawHead(const mu::engraving::SymbolHead& head, const muse::PointF& pos, double stemLength,
                         const Params& params, muse::draw::Painter* painter, const muse::draw::Color& color);

    //! The head of a cluster whose lowest note is so far below the highest one, in spatium: what is drawn below the
    //! middle goes down there, so both ends keep their form
    static mu::engraving::SymbolHead stretched(const mu::engraving::SymbolHead& head, double height);

    //! The outline through the points of a contour, which are x: 0 to 1, y: in spatium
    static muse::draw::PainterPath contourPath(const mu::engraving::SymbolShapeStyle& shape, double length, double spatium);

    //! A picture of the definition, whatever its kind is, as large as it can be in the rectangle
    static void drawIn(const SymbolDefinition& definition, const mu::engraving::MStyle& style, QPainter* painter,
                       const QRectF& rect, const QColor& color, double maxPixelsPerSpatium);

    //! While it lives, music and text have the right size on the device of a painter that is scaled to the units
    //! of the engraving
    class DeviceScope
    {
    public:
        explicit DeviceScope(const QPainter* painter);
        ~DeviceScope();

    private:
        double m_pixelRatio = 1.0;
    };

private:
    static muse::RectF sampleBox(const SymbolDefinition& definition, const Params& params);
    static void drawSample(const SymbolDefinition& definition, const Params& params, muse::draw::Painter* painter,
                           const muse::draw::Color& color);
};
}
