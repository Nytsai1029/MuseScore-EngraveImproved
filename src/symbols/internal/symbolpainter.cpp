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
#include "engraving/types/symnames.h"

#include "editor/layergeometry.h"

using namespace mu::symbols;
using namespace mu::engraving;
using namespace muse;
using namespace muse::draw;

//! In spatium: what a line, a box and a contour are shown with where there is no music
static constexpr double SAMPLE_LINE = 5.0;
static constexpr double SAMPLE_STEM = 2.75;
static constexpr double SAMPLE_CLUSTER = 2.0;
static constexpr double SAMPLE_CONTINUATION = 2.5;
static const RectF SAMPLE_BOX(0.0, 0.0, 3.2, 2.4);
static constexpr double SAMPLE_CONTOUR = 5.0;

static Pen linePen(const Color& color, double width, LineType type, double spatium)
{
    Pen pen(color, width, PenStyle::SolidLine, PenCapStyle::FlatCap, PenJoinStyle::MiterJoin);
    if (type != LineType::SOLID && width > 0.0) {
        // The pattern is in widths of the pen
        const double unit = spatium / width;
        pen.setDashPattern(type == LineType::DASHED ? std::vector<double> { 0.75 * unit, 0.5 * unit }
                           : std::vector<double> { 0.01, 0.45 * unit });
        pen.setCapStyle(type == LineType::DASHED ? PenCapStyle::FlatCap : PenCapStyle::RoundCap);
    }
    return pen;
}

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
//   Lines
//---------------------------------------------------------

static void drawBody(const SymbolLineBody& body, double length, const SymbolPainter::Params& params, Painter* painter,
                     const Color& color)
{
    const double spatium = params.spatium;
    switch (body.type) {
    case SymbolLineBody::Type::None:
        break;
    case SymbolLineBody::Type::Single:
        painter->setPen(linePen(color, body.width * spatium, body.dash, spatium));
        painter->drawLine(LineF(0.0, 0.0, length, 0.0));
        break;
    case SymbolLineBody::Type::Double: {
        const double y = body.gap * spatium * 0.5;
        painter->setPen(linePen(color, body.width * spatium, body.dash, spatium));
        painter->drawLine(LineF(0.0, -y, length, -y));
        painter->drawLine(LineF(0.0, y, length, y));
    } break;
    case SymbolLineBody::Type::Glyphs: {
        const SymId id = SymNames::symIdByName(body.glyph);
        const double mag = spatium / SPATIUM20;
        const double advance = params.font && id != SymId::noSym ? params.font->advance(id, mag) : 0.0;
        if (advance <= 0.0) {
            break;
        }
        const RectF box = params.font->bbox(id, mag);
        const int count = std::max(1, static_cast<int>(std::floor(length / advance)));
        painter->setPen(color);
        for (int i = 0; i < count; ++i) {
            params.font->draw(id, painter, mag, PointF(i * advance, -box.center().y()));
        }
    } break;
    case SymbolLineBody::Type::Profile: {
        if (body.profile.size() < 2) {
            break;
        }
        PolygonF band;
        for (const PointF& point : body.profile) {
            band << PointF(point.x() * length, -point.y() * spatium * 0.5);
        }
        for (auto it = body.profile.crbegin(); it != body.profile.crend(); ++it) {
            band << PointF(it->x() * length, it->y() * spatium * 0.5);
        }
        painter->setNoPen();
        painter->setBrush(Brush(color));
        painter->drawPolygon(band);
        painter->setBrush(BrushStyle::NoBrush);
    } break;
    }
}

//! \p direction: 1 at the end, -1 at the start of the line
static void drawCap(const SymbolLineCap& cap, double lineWidth, int direction, const SymbolPainter::Params& params, Painter* painter,
                    const Color& color)
{
    const double size = cap.size * params.spatium;
    const double back = -direction * std::abs(size);
    const double side = std::abs(size) * 0.38;
    const Pen pen(color, lineWidth * params.spatium, PenStyle::SolidLine, PenCapStyle::FlatCap, PenJoinStyle::MiterJoin);

    switch (cap.type) {
    case SymbolLineCap::Type::None:
        break;
    case SymbolLineCap::Type::Arrow: {
        PolygonF head;
        head << PointF(0.0, 0.0) << PointF(back, -side) << PointF(back * 0.8, 0.0) << PointF(back, side);
        painter->setNoPen();
        painter->setBrush(Brush(color));
        painter->drawPolygon(head);
        painter->setBrush(BrushStyle::NoBrush);
    } break;
    case SymbolLineCap::Type::OpenArrow: {
        PainterPath head;
        head.moveTo(back, -side);
        head.lineTo(0.0, 0.0);
        head.lineTo(back, side);
        painter->setPen(pen);
        painter->setBrush(BrushStyle::NoBrush);
        painter->drawPath(head);
    } break;
    case SymbolLineCap::Type::Hook:
        painter->setPen(pen);
        painter->drawLine(LineF(0.0, -lineWidth * params.spatium * 0.5, 0.0, size));
        break;
    case SymbolLineCap::Type::Layers:
        SymbolDrawing::draw(cap.layers, params, painter, color);
        break;
    }
}

void SymbolPainter::drawLine(const SymbolDefinition& line, const PointF& from, const PointF& to, const Params& params,
                             Painter* painter, const Color& color)
{
    const PointF delta = to - from;
    const double length = std::hypot(delta.x(), delta.y());
    const double capWidth = line.body.type == SymbolLineBody::Type::Glyphs || line.body.type == SymbolLineBody::Type::Profile
                            ? SymbolLineBody().width : std::min(line.body.width, 0.3);

    // The line ends inside of a filled arrow, or its corners would stand out at the tip
    auto shortening = [&](const SymbolLineCap& cap) {
        return cap.type == SymbolLineCap::Type::Arrow ? std::abs(cap.size) * params.spatium * 0.6 : 0.0;
    };
    const double start = shortening(line.startCap);
    const double end = shortening(line.endCap);

    painter->save();
    painter->translate(from);
    painter->rotate(std::atan2(delta.y(), delta.x()) * 180.0 / M_PI);
    drawCap(line.startCap, capWidth, -1, params, painter, color);
    painter->translate(PointF(start, 0.0));
    drawBody(line.body, std::max(0.0, length - start - end), params, painter, color);
    painter->translate(PointF(length - start, 0.0));
    drawCap(line.endCap, capWidth, 1, params, painter, color);
    painter->restore();
}

//---------------------------------------------------------
//   Shapes
//---------------------------------------------------------

static Color withOpacity(const Color& color, double opacity)
{
    Color result = color;
    result.setAlpha(static_cast<int>(std::lround(color.alpha() * opacity)));
    return result;
}

static void setShapeStyle(const SymbolShapeStyle& shape, const SymbolPainter::Params& params, Painter* painter, const Color& color,
                          bool isFillable)
{
    if (shape.strokeWidth > 0.0) {
        painter->setPen(linePen(color, shape.strokeWidth * params.spatium, shape.dash, params.spatium));
    } else {
        painter->setNoPen();
    }
    const bool isFilled = isFillable && shape.fillOpacity > 0.0;
    painter->setBrush(isFilled ? Brush(withOpacity(color, shape.fillOpacity)) : Brush(BrushStyle::NoBrush));
}

void SymbolPainter::drawBox(const SymbolShapeStyle& shape, const RectF& rect, const Params& params, Painter* painter,
                            const Color& color)
{
    setShapeStyle(shape, params, painter, color, true);
    const double radius = std::min({ shape.cornerRadius* params.spatium, rect.width() * 0.5, rect.height() * 0.5 });
    if (radius > 0.0) {
        PainterPath path;
        path.addRoundedRect(rect, radius, radius);
        painter->drawPath(path);
    } else {
        painter->drawRect(rect);
    }
    painter->setBrush(BrushStyle::NoBrush);
}

PainterPath SymbolPainter::contourPath(const SymbolShapeStyle& shape, double length, double spatium)
{
    std::vector<PointF> points;
    for (const PointF& point : shape.points) {
        points.emplace_back(point.x() * length, point.y() * spatium);
    }

    PainterPath path;
    const int count = static_cast<int>(points.size());
    if (count < 2) {
        return path;
    }

    // Catmull-Rom: the curve goes through every point, with the direction from the one before to the one after
    const bool isClosed = shape.closed && count > 2;
    auto at = [&](int i) {
        return isClosed ? points[(i + count) % count] : points[std::clamp(i, 0, count - 1)];
    };

    path.moveTo(points.front());
    const int segments = isClosed ? count : count - 1;
    for (int i = 0; i < segments; ++i) {
        if (shape.curved && count > 2) {
            path.cubicTo(at(i) + (at(i + 1) - at(i - 1)) / 6.0, at(i + 1) - (at(i + 2) - at(i)) / 6.0, at(i + 1));
        } else {
            path.lineTo(at(i + 1));
        }
    }
    if (isClosed) {
        path.closeSubpath();
    }
    return path;
}

void SymbolPainter::drawContour(const SymbolShapeStyle& shape, const PointF& origin, double length, const Params& params,
                                Painter* painter, const Color& color)
{
    painter->translate(origin);
    setShapeStyle(shape, params, painter, color, shape.closed);
    painter->drawPath(contourPath(shape, length, params.spatium));
    painter->setBrush(BrushStyle::NoBrush);
    painter->translate(-origin);
}

//---------------------------------------------------------
//   Noteheads
//---------------------------------------------------------

SymbolHead SymbolPainter::stretched(const SymbolHead& head, double height)
{
    SymbolHead result = head;
    result.stemDown.setY(head.stemDown.y() + height);
    for (SymbolLayer& layer : result.layers) {
        if (layer.type != SymbolLayer::Type::Path) {
            layer.pos.setY(layer.pos.y() + (layer.pos.y() > 0.0 ? height : 0.0));
            continue;
        }
        const PainterPath path = LayerGeometry::pathOnCanvas(layer);
        PainterPath moved;
        auto point = [&path, height](size_t i) {
            const PainterPath::Element element = path.elementAt(i);
            return PointF(element.x, element.y + (element.y > 0.0 ? height : 0.0));
        };
        for (size_t i = 0; i < path.elementCount(); ++i) {
            const PainterPath::Element element = path.elementAt(i);
            if (element.isMoveTo()) {
                moved.moveTo(point(i));
            } else if (element.isCurveTo() && i + 2 < path.elementCount()) {
                moved.cubicTo(point(i), point(i + 1), point(i + 2));
                i += 2;
            } else {
                moved.lineTo(point(i));
            }
        }
        LayerGeometry::setPathOnCanvas(layer, moved);
    }
    return result;
}

void SymbolPainter::drawHead(const SymbolHead& head, const PointF& pos, double stemLength, const Params& params, Painter* painter,
                             const Color& color)
{
    static constexpr double STEM_WIDTH = 0.11;

    painter->translate(pos);
    if (stemLength != 0.0) {
        const bool isUp = stemLength > 0.0;
        const PointF from = (isUp ? head.stemUp : head.stemDown) * params.spatium;
        const double x = from.x() + (isUp ? -0.5 : 0.5) * STEM_WIDTH * params.spatium;
        painter->setPen(Pen(color, STEM_WIDTH * params.spatium, PenStyle::SolidLine, PenCapStyle::FlatCap));
        painter->drawLine(LineF(x, from.y(), x, -stemLength * params.spatium));
    }
    SymbolDrawing::draw(head.layers, params, painter, color);
    painter->translate(-pos);
}

//---------------------------------------------------------
//   Pictures
//---------------------------------------------------------

//! Room for the line and what is at its ends
static RectF lineBox(const SymbolDefinition& line, double length, const SymbolPainter::Params& params)
{
    const double spatium = params.spatium;
    double half = std::max(line.body.width, 0.2) * spatium * 0.5;
    if (line.body.type == SymbolLineBody::Type::Double) {
        half += line.body.gap * spatium * 0.5;
    } else if (line.body.type == SymbolLineBody::Type::Glyphs) {
        const SymId id = SymNames::symIdByName(line.body.glyph);
        half = params.font && id != SymId::noSym ? params.font->bbox(id, spatium / SPATIUM20).height() * 0.5 : half;
    } else if (line.body.type == SymbolLineBody::Type::Profile) {
        for (const PointF& point : line.body.profile) {
            half = std::max(half, point.y() * spatium * 0.5);
        }
    }

    RectF box(0.0, -half, length, 2.0 * half);
    auto unite = [&](const SymbolLineCap& cap, double x) {
        const double size = cap.size * spatium;
        switch (cap.type) {
        case SymbolLineCap::Type::None:
            break;
        case SymbolLineCap::Type::Arrow:
        case SymbolLineCap::Type::OpenArrow:
            box.unite(RectF(x, -std::abs(size) * 0.4, 0.01, std::abs(size) * 0.8));
            break;
        case SymbolLineCap::Type::Hook:
            box.unite(RectF(PointF(x, std::min(0.0, size)), PointF(x + 0.01, std::max(0.0, size))));
            break;
        case SymbolLineCap::Type::Layers:
            for (const SymbolLayer& layer : cap.layers) {
                box.unite(SymbolDrawing::layerBBox(layer, params).translated(PointF(x, 0.0)));
            }
            break;
        }
    };
    unite(line.startCap, 0.0);
    unite(line.endCap, length);
    return box;
}

static RectF layersBox(const SymbolLayers& layers, const SymbolPainter::Params& params)
{
    RectF box;
    for (const SymbolLayer& layer : layers) {
        box.unite(SymbolDrawing::layerBBox(layer, params));
    }
    return box;
}

RectF SymbolPainter::sampleBox(const SymbolDefinition& definition, const Params& params)
{
    const double spatium = params.spatium;
    switch (definition.kind) {
    case SymbolKind::Symbol:
        return layersBox(definition.layers, params);
    case SymbolKind::Line:
        return lineBox(definition, SAMPLE_LINE * spatium, params);
    case SymbolKind::Notehead: {
        const SymbolHead& head = definition.head(NoteHeadType::HEAD_QUARTER);
        RectF box = layersBox(head.layers, params);
        if (definition.isCluster) {
            return layersBox(stretched(head, SAMPLE_CLUSTER).layers, params);
        }
        box.unite(RectF(head.stemUp.x() * spatium, -SAMPLE_STEM * spatium, 0.01, SAMPLE_STEM * spatium));
        return box;
    }
    case SymbolKind::Shape:
        if (definition.shape.type == SymbolShapeStyle::Type::Box) {
            const double continuation = definition.shape.continuationLine.empty() ? 0.0 : SAMPLE_CONTINUATION * spatium;
            return RectF(SAMPLE_BOX.topLeft() * spatium, SAMPLE_BOX.size() * spatium).adjusted(0.0, 0.0, continuation, 0.0);
        }
        return contourPath(definition.shape, SAMPLE_CONTOUR * spatium, spatium).boundingRect();
    }
    return RectF();
}

void SymbolPainter::drawSample(const SymbolDefinition& definition, const Params& params, Painter* painter, const Color& color)
{
    const double spatium = params.spatium;
    switch (definition.kind) {
    case SymbolKind::Symbol:
        SymbolDrawing::draw(definition.layers, params, painter, color);
        break;
    case SymbolKind::Line:
        drawLine(definition, PointF(), PointF(SAMPLE_LINE * spatium, 0.0), params, painter, color);
        break;
    case SymbolKind::Notehead: {
        const SymbolHead& head = definition.head(NoteHeadType::HEAD_QUARTER);
        if (definition.isCluster) {
            SymbolDrawing::draw(stretched(head, SAMPLE_CLUSTER).layers, params, painter, color);
            break;
        }
        drawHead(head, PointF(), SAMPLE_STEM, params, painter, color);
    } break;
    case SymbolKind::Shape:
        if (definition.shape.type == SymbolShapeStyle::Type::Box) {
            const RectF box(SAMPLE_BOX.topLeft() * spatium, SAMPLE_BOX.size() * spatium);
            drawBox(definition.shape, box, params, painter, color);
            if (!definition.shape.continuationLine.empty()) {
                SymbolDefinition arrow;
                arrow.kind = SymbolKind::Line;
                arrow.endCap.type = SymbolLineCap::Type::Arrow;
                arrow.body.dash = definition.shape.dash;
                const double y = box.center().y();
                drawLine(arrow, PointF(box.right(), y), PointF(box.right() + SAMPLE_CONTINUATION * spatium, y), params, painter, color);
            }
            break;
        }
        drawContour(definition.shape, PointF(), SAMPLE_CONTOUR * spatium, params, painter, color);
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
