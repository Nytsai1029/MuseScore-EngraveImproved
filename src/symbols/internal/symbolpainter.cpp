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
#include "symbolpainter.h"

#include <algorithm>
#include <cmath>

#include <QPainter>

#include "engraving/dom/mscore.h"
#include "engraving/iengravingfont.h"

using namespace mu::symbols;
using namespace mu::engraving;
using namespace muse;
using namespace muse::draw;

//! In spatium: what a box, a contour and a notehead are shown with where there is no music
static constexpr double SAMPLE_STEM = 2.75;
static constexpr double SAMPLE_CLUSTER = 3.0;
static const RectF SAMPLE_BOX(0.0, 0.0, 3.2, 2.4);
static const RectF SAMPLE_CONTOUR(0.0, 0.0, 5.0, 0.0);

SymbolPainter::DeviceScope::DeviceScope(const QPainter* painter)
    : m_pixelRatio(MScore::pixelRatio)
{
    MScore::pixelRatio = DPI / painter->device()->logicalDpiX();
}

SymbolPainter::DeviceScope::~DeviceScope()
{
    MScore::pixelRatio = m_pixelRatio;
}

//---------------------------------------------------------
//   The parts
//---------------------------------------------------------

void SymbolPainter::drawLine(const SymbolDefinition& line, const PointF& from, const PointF& to, const Params& params,
                             Painter* painter, const Color& color)
{
    SymbolLineGeometry geometry;
    geometry.start = from;
    geometry.end = to;
    SymbolDrawing::drawLine(line, geometry, params, painter, color);
}

void SymbolPainter::drawShape(const SymbolDefinition& shape, const RectF& area, double continuationLength, const Params& params,
                              Painter* painter, const Color& color)
{
    const SymbolShapeGeometry geometry = SymbolDrawing::sampleGeometry(shape.shape, area, continuationLength, params.spatium);
    const SymbolDefinition& continuation = shape.shape.hasOwnLine ? shape : *SymbolDrawing::plainContinuation();
    SymbolDrawing::drawShape(shape, geometry, continuation, params, painter, color);
}

void SymbolPainter::drawHead(const SymbolHead& head, const PointF& pos, double stemLength, const Params& params, Painter* painter,
                             const Color& color)
{
    static constexpr double STEM_WIDTH = 0.11;

    painter->translate(pos);
    const PointF from = head.stemUp * params.spatium;
    const double x = from.x() - 0.5 * STEM_WIDTH * params.spatium;
    painter->setPen(Pen(color, STEM_WIDTH * params.spatium, PenStyle::SolidLine, PenCapStyle::FlatCap));
    painter->drawLine(LineF(x, from.y(), x, -stemLength * params.spatium));
    SymbolDrawing::draw(head.layers, params, painter, color);
    painter->translate(-pos);
}

//---------------------------------------------------------
//   Pictures
//---------------------------------------------------------

static RectF sampleArea(const SymbolShapeStyle& shape, double spatium)
{
    const RectF& area = shape.type == SymbolShapeStyle::Type::Box ? SAMPLE_BOX : SAMPLE_CONTOUR;
    return RectF(area.topLeft() * spatium, area.size() * spatium);
}

RectF SymbolPainter::sampleBox(const SymbolDefinition& definition, const Params& params)
{
    const double spatium = params.spatium;
    switch (definition.kind) {
    case SymbolKind::Symbol:
    case SymbolKind::Line:
        break;
    case SymbolKind::Notehead: {
        const SymbolHead& head = definition.head(NoteHeadType::HEAD_QUARTER);
        const RectF box = SymbolDrawing::headBBox(head, params);
        if (definition.isCluster) {
            return box.adjusted(0.0, 0.0, 0.0, SAMPLE_CLUSTER * spatium);
        }
        return box.united(RectF(head.stemUp.x() * spatium, -SAMPLE_STEM * spatium, 0.01, SAMPLE_STEM * spatium));
    }
    case SymbolKind::Shape: {
        const SymbolShapeGeometry geometry = SymbolDrawing::sampleGeometry(definition.shape, sampleArea(definition.shape, spatium), 0.0,
                                                                           spatium);
        return SymbolDrawing::shapeShape(definition, geometry, *SymbolDrawing::plainContinuation(), params).bbox();
    }
    }
    return SymbolDrawing::definitionShape(definition, params).bbox();
}

void SymbolPainter::drawSample(const SymbolDefinition& definition, const Params& params, Painter* painter, const Color& color)
{
    const double spatium = params.spatium;
    switch (definition.kind) {
    case SymbolKind::Symbol:
    case SymbolKind::Line:
        SymbolDrawing::drawDefinition(definition, params, painter, color);
        break;
    case SymbolKind::Notehead: {
        const SymbolHead& head = definition.head(NoteHeadType::HEAD_QUARTER);
        if (definition.isCluster) {
            SymbolDrawing::drawHead(head, SAMPLE_CLUSTER * spatium, params, painter, color);
        } else {
            drawHead(head, PointF(), SAMPLE_STEM, params, painter, color);
        }
    } break;
    case SymbolKind::Shape:
        drawShape(definition, sampleArea(definition.shape, spatium), 0.0, params, painter, color);
        break;
    }
}

void SymbolPainter::drawIn(const SymbolDefinition& definition, const MStyle& style, QPainter* painter, const QRectF& rect,
                           const QColor& color, double maxPixelsPerSpatium)
{
    const DeviceScope scope(painter);
    const Params params = SymbolDrawing::params(style, SPATIUM20);
    const RectF box = sampleBox(definition, params);
    if (rect.isEmpty() || (box.width() <= 0.0 && box.height() <= 0.0)) {
        return;
    }

    const double scale = std::min({ maxPixelsPerSpatium / SPATIUM20, rect.width() / std::max(box.width(), 1.0),
                                    rect.height() / std::max(box.height(), 1.0) });
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->translate(rect.center());
    painter->scale(scale, scale);
    painter->translate(-box.center().toQPointF());
    {
        Painter p(painter, "symbolpainter");
        drawSample(definition, params, &p, Color::fromQColor(color));
    }
    painter->restore();
}
