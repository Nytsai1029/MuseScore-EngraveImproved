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
#include "symboldrawing.h"

#include <algorithm>
#include <cmath>

#include "draw/fontmetrics.h"
#include "draw/types/transform.h"

#include "../dom/engravingitem.h"
#include "../dom/mscore.h"
#include "../dom/score.h"
#include "../dom/symbol.h"
#include "../iengravingfont.h"
#include "../iengravingfontsprovider.h"
#include "../style/style.h"
#include "../types/symnames.h"

using namespace muse;
using namespace muse::draw;
using namespace mu::engraving;

static GlobalInject<IEngravingFontsProvider> engravingFonts;

static std::shared_ptr<IEngravingFont> glyphFont(const SymbolLayer& layer, const SymbolDrawing::Params& params)
{
    if (!layer.font.empty()) {
        if (std::shared_ptr<IEngravingFont> font = engravingFonts()->fontByName(layer.font.toStdString())) {
            return font;
        }
    }
    return params.font;
}

static Font textFont(const SymbolLayer& layer, const SymbolDrawing::Params& params)
{
    Font font(layer.font.empty() ? params.textFont : layer.font, Font::Type::Text);
    const int style = static_cast<int>(layer.fontStyle);
    font.setBold(style & static_cast<int>(FontStyle::Bold));
    font.setItalic(style & static_cast<int>(FontStyle::Italic));
    font.setUnderline(style & static_cast<int>(FontStyle::Underline));
    font.setStrike(style & static_cast<int>(FontStyle::Strike));
    font.setPointSizeF(layer.fontSize * layer.scale * params.spatium / SPATIUM20);
    return font;
}

SymbolDrawing::Params SymbolDrawing::params(const MStyle& style, double spatium)
{
    Params params;
    params.font = engravingFonts()->fontByName(style.styleSt(Sid::musicalSymbolFont).toStdString());
    params.textFont = style.styleSt(Sid::staffTextFontFace);
    params.spatium = spatium;
    return params;
}

SymbolDrawing::Params SymbolDrawing::params(const EngravingItem* item)
{
    Params params;
    params.font = item->score()->engravingFont();
    params.textFont = item->style().styleSt(Sid::staffTextFontFace);
    params.spatium = item->magS() * SPATIUM20;
    if (item->isSymbol()) {
        params.spatium *= toSymbol(item)->symbolsSize();
    }
    return params;
}

static SymbolLineGeometry sampleLine(double spatium)
{
    SymbolLineGeometry line;
    line.end = PointF(5.0 * spatium, 0.0);
    return line;
}

static RectF sampleArea(double spatium)
{
    return RectF(0.0, 0.0, 5.0 * spatium, 3.0 * spatium);
}

Shape SymbolDrawing::definitionShape(const SymbolDefinition& definition, const Params& params, const EngravingItem* item)
{
    switch (definition.kind) {
    case SymbolKind::Symbol:
        return shape(definition.layers, params, item);
    case SymbolKind::Line:
        return lineShape(definition, sampleLine(params.spatium), params, {}, item);
    case SymbolKind::Notehead:
        return shape(definition.head(NoteHeadType::HEAD_QUARTER).layers, params, item);
    case SymbolKind::Shape:
        return shapeShape(definition, sampleGeometry(definition.shape, sampleArea(params.spatium), 0.0, params.spatium), definition, params,
                          item);
    }
    return Shape();
}

void SymbolDrawing::drawDefinition(const SymbolDefinition& definition, const Params& params, Painter* painter, const Color& color)
{
    switch (definition.kind) {
    case SymbolKind::Symbol:
        draw(definition.layers, params, painter, color);
        break;
    case SymbolKind::Line:
        drawLine(definition, sampleLine(params.spatium), params, painter, color);
        break;
    case SymbolKind::Notehead:
        draw(definition.head(NoteHeadType::HEAD_QUARTER).layers, params, painter, color);
        break;
    case SymbolKind::Shape:
        drawShape(definition, sampleGeometry(definition.shape, sampleArea(params.spatium), 0.0, params.spatium), definition, params, painter,
                  color);
        break;
    }
}

Shape SymbolDrawing::symbolShape(const Symbol* symbol)
{
    const SymbolDefinitionPtr definition = symbol->definition();
    const Shape upright = definition ? definitionShape(*definition, params(symbol), symbol) : Shape();
    if (upright.empty()) {
        return Shape(placeholder(symbol->spatium()), symbol);
    }
    if (RealIsNull(symbol->symAngle())) {
        return upright;
    }
    const Transform turn = Transform().rotate(symbol->symAngle());
    Shape turned(Shape::Type::Composite);
    for (const ShapeElement& element : upright.elements()) {
        turned.add(turn.map(element), symbol);
    }
    return turned;
}

void SymbolDrawing::drawSymbol(const Symbol* symbol, Painter* painter)
{
    const SymbolDefinitionPtr definition = symbol->definition();
    if (!definition || definitionShape(*definition, params(symbol)).empty()) {
        if (!symbol->score()->printing()) {
            drawPlaceholder(symbol->spatium(), painter, symbol->configuration()->invisibleColor());
        }
        return;
    }
    const bool isTurned = !RealIsNull(symbol->symAngle());
    if (isTurned) {
        painter->save();
        painter->rotate(symbol->symAngle());
    }
    drawDefinition(*definition, params(symbol), painter, symbol->curColor());
    if (isTurned) {
        painter->restore();
    }
}

RectF SymbolDrawing::placeholder(double spatium)
{
    return RectF(-spatium, -2.0 * spatium, 2.0 * spatium, 2.0 * spatium);
}

void SymbolDrawing::drawPlaceholder(double spatium, Painter* painter, const Color& color)
{
    const RectF box = placeholder(spatium);
    painter->setPen(Pen(color, 0.1 * spatium, PenStyle::DashLine));
    painter->setBrush(BrushStyle::NoBrush);
    painter->drawRect(box);
    painter->drawLine(box.topLeft(), box.bottomRight());
    painter->drawLine(box.topRight(), box.bottomLeft());
}

PainterPath SymbolDrawing::scaledPath(const PainterPath& path, double scale)
{
    return Transform().scale(scale, scale).map(path);
}

RectF SymbolDrawing::contentBBox(const SymbolLayer& layer, const Params& params)
{
    switch (layer.type) {
    case SymbolLayer::Type::Glyph: {
        const std::shared_ptr<IEngravingFont> font = glyphFont(layer, params);
        const SymId id = SymNames::symIdByName(layer.glyph);
        return font && id != SymId::noSym ? font->bbox(id, params.spatium / SPATIUM20 * layer.scale) : RectF();
    }
    case SymbolLayer::Type::Text:
        return FontMetrics::tightBoundingRect(textFont(layer, params), layer.text);
    case SymbolLayer::Type::Path: {
        const double scale = params.spatium * layer.scale;
        const RectF box = scaledPath(layer.path, scale).boundingRect();
        const double halfStroke = layer.strokeWidth * scale * 0.5;
        return box.adjusted(-halfStroke, -halfStroke, halfStroke, halfStroke);
    }
    }
    return RectF();
}

RectF SymbolDrawing::layerBBox(const SymbolLayer& layer, const Params& params)
{
    RectF box = contentBBox(layer, params);
    if (!RealIsNull(layer.angle)) {
        box = Transform().rotate(layer.angle).map(box);
    }
    return box.translated(layer.pos * params.spatium);
}

Shape SymbolDrawing::shape(const SymbolLayers& layers, const Params& params, const EngravingItem* item)
{
    Shape shape(Shape::Type::Composite);
    for (const SymbolLayer& layer : layers) {
        shape.add(layerBBox(layer, params), item);
    }
    return shape;
}

double SymbolDrawing::opticalCenterY(const SymbolLayers& layers, const Params& params)
{
    for (const SymbolLayer& layer : layers) {
        if (layer.type == SymbolLayer::Type::Text && RealIsNull(layer.angle)) {
            return layer.pos.y() * params.spatium - FontMetrics(textFont(layer, params)).xHeight() * 0.5;
        }
    }
    return shape(layers, params).bbox().center().y();
}

void SymbolDrawing::drawContent(const SymbolLayer& layer, const Params& params, Painter* painter, const Color& color)
{
    switch (layer.type) {
    case SymbolLayer::Type::Glyph: {
        const std::shared_ptr<IEngravingFont> font = glyphFont(layer, params);
        const SymId id = SymNames::symIdByName(layer.glyph);
        if (font && id != SymId::noSym) {
            painter->setPen(color);
            font->draw(id, painter, params.spatium / SPATIUM20 * layer.scale, PointF());
        }
    } break;
    case SymbolLayer::Type::Text: {
        Font font = textFont(layer, params);
        font.setPointSizeF(font.pointSizeF() * MScore::pixelRatio);
        painter->setFont(font);
        painter->setPen(color);
        painter->drawText(PointF(), layer.text);
    } break;
    case SymbolLayer::Type::Path: {
        const double scale = params.spatium * layer.scale;
        if (layer.strokeWidth > 0.0) {
            painter->setPen(Pen(color, layer.strokeWidth * scale, PenStyle::SolidLine,
                                PenCapStyle::RoundCap, PenJoinStyle::RoundJoin));
        } else {
            painter->setNoPen();
        }
        painter->setBrush(layer.filled ? Brush(color) : Brush(BrushStyle::NoBrush));
        painter->drawPath(scaledPath(layer.path, scale));
        painter->setBrush(BrushStyle::NoBrush);
    } break;
    }
}

void SymbolDrawing::draw(const SymbolLayers& layers, const Params& params, Painter* painter, const Color& color)
{
    for (const SymbolLayer& layer : layers) {
        const PointF pos = layer.pos * params.spatium;
        const bool isRotated = !RealIsNull(layer.angle);
        if (isRotated) {
            painter->save();
        }
        painter->translate(pos);
        if (isRotated) {
            painter->rotate(layer.angle);
        }
        drawContent(layer, params, painter, color);
        if (isRotated) {
            painter->restore();
        } else {
            painter->translate(-pos);
        }
    }
}

//---------------------------------------------------------
//   Lines
//---------------------------------------------------------

static constexpr double CAP_GAP = 0.3; // spatium, between a symbol at the end of a line and the line
static constexpr double ARROW_HALF_WIDTH = 0.4; // of the length of its head
static constexpr double MIDDLE_MIN_PIECE = 0.5; // spatium, of a line on either side of what is in its middle

double SymbolLineGeometry::length() const
{
    return std::hypot(end.x() - start.x(), end.y() - start.y());
}

double SymbolDrawing::capLength(const SymbolLineCap& cap, const SymbolLineBody& body, const Params& params)
{
    switch (cap.type) {
    case SymbolLineCap::Type::Arrow:
        return std::abs(cap.size) * params.spatium * 0.9; // the line goes a little into the head
    case SymbolLineCap::Type::Layers:
        return shape(cap.layers, params).bbox().width() + CAP_GAP * params.spatium;
    case SymbolLineCap::Type::OpenArrow:
        // Two lines end where they meet the sides of the head
        return body.type == SymbolLineBody::Type::Double ? body.gap * 0.5 / ARROW_HALF_WIDTH * params.spatium : 0.0;
    case SymbolLineCap::Type::None:
    case SymbolLineCap::Type::Hook:
        break;
    }
    return 0.0;
}

//! On a line that runs along the x axis
void SymbolDrawing::drawCap(const SymbolLineCap& cap, bool isStart, bool isBelow, double x, double lineWidth, const Params& params,
                            Painter* painter, const Color& color)
{
    const double size = cap.size * params.spatium;
    const double back = isStart ? std::abs(size) : -std::abs(size);
    const double halfWidth = std::abs(size) * ARROW_HALF_WIDTH;

    switch (cap.type) {
    case SymbolLineCap::Type::None:
        break;
    case SymbolLineCap::Type::Arrow: {
        PainterPath path;
        path.moveTo(x, 0.0);
        path.lineTo(x + back, -halfWidth);
        path.lineTo(x + back, halfWidth);
        path.closeSubpath();
        painter->setNoPen();
        painter->setBrush(Brush(color));
        painter->drawPath(path);
    } break;
    case SymbolLineCap::Type::OpenArrow: {
        const PointF points[] { PointF(x + back, -halfWidth), PointF(x, 0.0), PointF(x + back, halfWidth) };
        painter->setPen(Pen(color, lineWidth, PenStyle::SolidLine, PenCapStyle::RoundCap, PenJoinStyle::MiterJoin));
        painter->setBrush(BrushStyle::NoBrush);
        painter->drawPolyline(points, 3);
    } break;
    case SymbolLineCap::Type::Hook: {
        const double inside = isStart ? lineWidth * 0.5 : -lineWidth * 0.5;
        const double overlap = size > 0.0 ? -lineWidth * 0.5 : lineWidth * 0.5;
        const double sign = isBelow ? -1.0 : 1.0;
        painter->setPen(Pen(color, lineWidth, PenStyle::SolidLine, PenCapStyle::FlatCap));
        painter->drawLine(PointF(x + inside, overlap * sign), PointF(x + inside, size * sign));
    } break;
    case SymbolLineCap::Type::Layers: {
        const RectF box = shape(cap.layers, params).bbox();
        const double offset = isStart ? x - box.left() : x - box.right();
        painter->translate(offset, 0.0);
        draw(cap.layers, params, painter, color);
        painter->translate(-offset, 0.0);
    } break;
    }
    painter->setBrush(BrushStyle::NoBrush);
}

//! The dashes of a line, made to end with a whole one: (from, to) along the line
static std::vector<std::pair<double, double> > dashes(LineType type, double length, double width)
{
    if (type == LineType::SOLID) {
        return { { 0.0, length } };
    }
    const double dash = (type == LineType::DASHED ? 5.0 : 1.0) * width;
    const double gap = (type == LineType::DASHED ? 5.0 : 1.5) * width;
    if (length <= dash) {
        return { { 0.0, length } };
    }
    const int count = std::clamp(int(std::lround((length + gap) / (dash + gap))), 2, 5000);
    const double step = (length - dash) / (count - 1);
    std::vector<std::pair<double, double> > result;
    for (int i = 0; i < count; ++i) {
        result.emplace_back(i * step, i * step + dash);
    }
    return result;
}

SymbolLayer SymbolDrawing::middleText(const String& text, const Params& params)
{
    SymbolLayer layer;
    layer.type = SymbolLayer::Type::Text;
    layer.fontSize = 12.0;
    layer.text = text;

    const FontMetrics metrics(textFont(layer, params));
    bool isTall = false;
    for (size_t i = 0; i < text.size(); ++i) {
        isTall = isTall || text.at(i).isDigit() || text.at(i) != text.at(i).toLower();
    }
    layer.pos.setY((isTall ? metrics.capHeight() : metrics.xHeight()) * 0.5 / params.spatium);
    return layer;
}

SymbolDrawing::Middle SymbolDrawing::middleOf(const SymbolLineBody& body, const SymbolLineGeometry& line, double x1, double x2,
                                              const Params& params)
{
    Middle middle;
    middle.pieces = { { x1, x2 } };
    // Of a line in several systems, it is in one of them
    if ((body.middle.empty() && line.text.empty()) || line.from > 0.5 || line.to <= 0.5) {
        return middle;
    }

    if (line.text.empty()) {
        middle.layers = body.middle;
    } else {
        SymbolLineBody own = body;
        own.setMiddleText(middleText(line.text, params));
        middle.layers = own.middle;
    }

    const RectF box = shape(middle.layers, params).bbox();
    const double center = (x1 + x2) * 0.5;
    const double half = box.width() * 0.5 + MIDDLE_GAP * params.spatium;
    PointF offset(center - box.center().x(), 0.0);
    if (center - half - x1 >= MIDDLE_MIN_PIECE * params.spatium) {
        middle.pieces = { { x1, center - half }, { center + half, x2 } };
    } else {
        // There is no room in the line: beside it, away from the staff
        const double distance = (MIDDLE_GAP + body.width * 0.5) * params.spatium;
        offset.setY(line.isBelow ? distance - box.top() : -distance - box.bottom());
    }
    for (SymbolLayer& layer : middle.layers) {
        layer.pos += offset / params.spatium;
    }
    return middle;
}

void SymbolDrawing::drawBody(const SymbolLineBody& body, const std::vector<PointF>& profile, const SymbolLineGeometry& line,
                             double x1, double x2, const Params& params, Painter* painter, const Color& color)
{
    const double length = x2 - x1;
    if (length <= 0.0) {
        return;
    }
    const double spatium = params.spatium;
    const double width = body.width * spatium;

    switch (body.type) {
    case SymbolLineBody::Type::None:
        break;
    case SymbolLineBody::Type::Single:
    case SymbolLineBody::Type::Double: {
        const bool isDouble = body.type == SymbolLineBody::Type::Double;
        const double offset = isDouble ? body.gap * spatium * 0.5 : 0.0;
        const bool isDotted = body.dash == LineType::DOTTED;
        painter->setNoPen();
        painter->setBrush(Brush(color));
        for (const double y : isDouble ? std::vector<double> { -offset, offset } : std::vector<double> { 0.0 }) {
            for (const auto& [from, to] : dashes(body.dash, length, width)) {
                const RectF piece(x1 + from, y - width * 0.5, to - from, width);
                if (isDotted) {
                    painter->drawEllipse(piece);
                } else {
                    painter->drawRect(piece);
                }
            }
        }
        painter->setBrush(BrushStyle::NoBrush);
    } break;
    case SymbolLineBody::Type::Glyphs: {
        const SymId id = SymNames::symIdByName(body.glyph);
        const double mag = spatium / SPATIUM20;
        const double advance = params.font && id != SymId::noSym ? params.font->advance(id, mag) : 0.0;
        if (advance <= 0.0) {
            break;
        }
        const int count = std::clamp(int(std::floor(length / advance + 1e-6)), 1, 5000);
        const RectF box = params.font->bbox(id, mag);
        double x = x1 + std::max(0.0, length - count * advance) * 0.5;
        painter->setPen(color);
        for (int i = 0; i < count; ++i, x += advance) {
            params.font->draw(id, painter, mag, PointF(x, -box.center().y()));
        }
    } break;
    case SymbolLineBody::Type::Profile: {
        const int steps = profile.size() > 2 ? std::clamp(int(std::ceil(length / (0.25 * spatium))), 2, 2000) : 1;
        std::vector<PointF> upper;
        std::vector<PointF> lower;
        for (int i = 0; i <= steps; ++i) {
            const double t = double(i) / steps;
            const double half = SymbolLineBody::thicknessAt(profile, line.from + (line.to - line.from) * t) * spatium * 0.5;
            upper.emplace_back(x1 + length * t, -half);
            lower.emplace_back(x1 + length * t, half);
        }
        upper.insert(upper.end(), lower.rbegin(), lower.rend());
        painter->setNoPen();
        painter->setBrush(Brush(color));
        painter->drawPolygon(upper.data(), upper.size(), FillRule::WindingFill);
        painter->setBrush(BrushStyle::NoBrush);
    } break;
    }
}

void SymbolDrawing::drawLine(const SymbolDefinition& definition, const SymbolLineGeometry& line, const Params& params,
                             Painter* painter, const Color& color, const std::vector<PointF>& profile)
{
    const double length = line.length();
    if (length <= 0.0) {
        return;
    }

    painter->save();
    painter->translate(line.start);
    painter->rotate(std::atan2(line.end.y() - line.start.y(), line.end.x() - line.start.x()) * 180.0 / M_PI);

    const double lineWidth = definition.body.width * params.spatium;
    const double x1 = line.hasStartCap ? capLength(definition.startCap, definition.body, params) : 0.0;
    const double x2 = length - (line.hasEndCap ? capLength(definition.endCap, definition.body, params) : 0.0);
    const Middle middle = middleOf(definition.body, line, x1, x2, params);
    for (const auto& [from, to] : middle.pieces) {
        SymbolLineGeometry piece = line;
        if (middle.pieces.size() > 1) {
            piece.from = line.from + (line.to - line.from) * (from - x1) / (x2 - x1);
            piece.to = line.from + (line.to - line.from) * (to - x1) / (x2 - x1);
        }
        drawBody(definition.body, profile.empty() ? definition.body.profile : profile, piece, from, to, params, painter, color);
    }
    draw(middle.layers, params, painter, color);
    if (line.hasStartCap) {
        drawCap(definition.startCap, true, line.isBelow, 0.0, lineWidth, params, painter, color);
    }
    if (line.hasEndCap) {
        drawCap(definition.endCap, false, line.isBelow, length, lineWidth, params, painter, color);
    }
    painter->restore();
}

Shape SymbolDrawing::lineShape(const SymbolDefinition& definition, const SymbolLineGeometry& line, const Params& params,
                               const std::vector<PointF>& profile, const EngravingItem* item)
{
    Shape result(Shape::Type::Composite);
    const double length = line.length();
    if (length <= 0.0) {
        return result;
    }

    const double spatium = params.spatium;
    const SymbolLineBody& body = definition.body;
    const std::vector<PointF>& thickness = profile.empty() ? body.profile : profile;

    auto halfHeightAt = [&](double t) {
        switch (body.type) {
        case SymbolLineBody::Type::None:
            return 0.0;
        case SymbolLineBody::Type::Single:
            return body.width * spatium * 0.5;
        case SymbolLineBody::Type::Double:
            return (body.width + body.gap) * spatium * 0.5;
        case SymbolLineBody::Type::Glyphs: {
            const SymId id = SymNames::symIdByName(body.glyph);
            return params.font && id != SymId::noSym ? params.font->bbox(id, spatium / SPATIUM20).height() * 0.5 : 0.0;
        }
        case SymbolLineBody::Type::Profile:
            return SymbolLineBody::thicknessAt(thickness, line.from + (line.to - line.from) * t) * spatium * 0.5;
        }
        return 0.0;
    };

    // Short pieces, so that the shape follows a slope and a changing thickness
    const bool isLevel = RealIsNull(line.end.y() - line.start.y());
    const bool isEven = body.type != SymbolLineBody::Type::Profile;
    const double capStart = line.hasStartCap ? capLength(definition.startCap, body, params) : 0.0;
    const double capEnd = line.hasEndCap ? capLength(definition.endCap, body, params) : 0.0;
    const Middle middle = middleOf(body, line, capStart, length - capEnd, params);
    std::vector<std::pair<double, double> > parts { { 0.0, 1.0 } }; // of the whole length, with the caps
    if (middle.pieces.size() > 1) {
        parts = { { 0.0, middle.pieces.front().second / length }, { middle.pieces.back().first / length, 1.0 } };
    }
    for (const auto& [first, last] : parts) {
        const int pieces = isLevel && isEven ? 1 : std::clamp(int(std::ceil(length * (last - first) / spatium)), 1, 200);
        const PointF start = line.start + (line.end - line.start) * first;
        const PointF step = (line.end - line.start) * (last - first) / double(pieces);
        auto at = [&, first = first, last = last](double i) { return first + (last - first) * i / pieces; };
        for (int i = 0; i < pieces; ++i) {
            const PointF from = start + step * double(i);
            const double half = std::max({ halfHeightAt(at(i)), halfHeightAt(at(i + 0.5)), halfHeightAt(at(i + 1.0)) });
            result.add(RectF(from, from + step).normalized().adjusted(0.0, -half, 0.0, half), item);
        }
    }

    const Transform turn = Transform().translate(line.start.x(), line.start.y())
                           .rotate(std::atan2(line.end.y() - line.start.y(), line.end.x() - line.start.x()) * 180.0 / M_PI);
    for (const SymbolLayer& layer : middle.layers) {
        result.add(turn.map(layerBBox(layer, params)), item);
    }
    auto addCap = [&](const SymbolLineCap& cap, bool isStart) {
        const double x = isStart ? 0.0 : length;
        const double size = cap.size * spatium;
        RectF box;
        switch (cap.type) {
        case SymbolLineCap::Type::None:
            return;
        case SymbolLineCap::Type::Arrow:
        case SymbolLineCap::Type::OpenArrow:
            box = RectF(isStart ? x : x - std::abs(size), -std::abs(size) * ARROW_HALF_WIDTH, std::abs(size),
                        2.0 * std::abs(size) * ARROW_HALF_WIDTH);
            break;
        case SymbolLineCap::Type::Hook: {
            const double width = body.width * spatium;
            const double y = line.isBelow ? -size : size;
            box = RectF(isStart ? x : x - width, std::min(0.0, y), width, std::abs(y));
        } break;
        case SymbolLineCap::Type::Layers: {
            const Shape layers = shape(cap.layers, params);
            const RectF all = layers.bbox();
            for (const ShapeElement& element : layers.elements()) {
                result.add(turn.map(element.translated(isStart ? x - all.left() : x - all.right(), 0.0)), item);
            }
            return;
        }
        }
        result.add(turn.map(box), item);
    };
    if (line.hasStartCap) {
        addCap(definition.startCap, true);
    }
    if (line.hasEndCap) {
        addCap(definition.endCap, false);
    }
    return result;
}

//---------------------------------------------------------
//   Shapes
//---------------------------------------------------------

std::vector<PointF> SymbolDrawing::contourCurve(const std::vector<PointF>& points, bool isClosed, bool isCurved)
{
    const size_t count = points.size();
    if (count < 2) {
        return points;
    }
    if (!isCurved || count == 2) {
        std::vector<PointF> line = points;
        if (isClosed) {
            line.push_back(points.front());
        }
        return line;
    }

    // Catmull-Rom: through every point, in the direction from the one before to the one after
    static constexpr int STEPS = 24;
    auto at = [&](int i) {
        if (isClosed) {
            return points[(i + int(count)) % int(count)];
        }
        if (i < 0) {
            return points[0] * 2.0 - points[1];
        }
        if (i >= int(count)) {
            return points[count - 1] * 2.0 - points[count - 2];
        }
        return points[i];
    };

    std::vector<PointF> curve;
    const int spans = int(count) - (isClosed ? 0 : 1);
    curve.reserve(size_t(spans * STEPS + 1));
    for (int i = 0; i < spans; ++i) {
        const PointF p0 = at(i - 1);
        const PointF p1 = at(i);
        const PointF p2 = at(i + 1);
        const PointF p3 = at(i + 2);
        for (int step = 0; step < STEPS; ++step) {
            const double t = double(step) / STEPS;
            const double t2 = t * t;
            const double t3 = t2 * t;
            curve.push_back((p1 * 2.0 + (p2 - p0) * t + (p0 * 2.0 - p1 * 5.0 + p2 * 4.0 - p3) * t2
                             + (p1 * 3.0 - p0 - p2 * 3.0 + p3) * t3) * 0.5);
        }
    }
    curve.push_back(at(spans));
    return curve;
}

static PointF pointAtX(const PointF& a, const PointF& b, double x)
{
    return PointF(x, a.y() + (b.y() - a.y()) * (x - a.x()) / (b.x() - a.x()));
}

std::vector<std::vector<PointF> > SymbolDrawing::cutToRange(const std::vector<PointF>& line, double from, double to)
{
    std::vector<std::vector<PointF> > pieces;
    std::vector<PointF> piece;
    auto finish = [&]() {
        if (piece.size() > 1) {
            pieces.push_back(piece);
        }
        piece.clear();
    };

    for (size_t i = 0; i + 1 < line.size(); ++i) {
        PointF a = line[i];
        PointF b = line[i + 1];
        if (std::max(a.x(), b.x()) < from || std::min(a.x(), b.x()) > to) {
            finish();
            continue;
        }
        const bool startsOutside = a.x() < from || a.x() > to;
        const bool endsOutside = b.x() < from || b.x() > to;
        const PointF start = a;
        if (startsOutside) {
            finish();
            a = pointAtX(start, b, start.x() < from ? from : to);
        }
        if (endsOutside) {
            b = pointAtX(start, b, b.x() < from ? from : to);
        }
        if (piece.empty()) {
            piece.push_back(a);
        }
        piece.push_back(b);
        if (endsOutside) {
            finish();
        }
    }
    finish();
    return pieces;
}

std::vector<PointF> SymbolDrawing::cutAreaToRange(const std::vector<PointF>& outline, double from, double to)
{
    // Sutherland and Hodgman, against the two upright edges
    std::vector<PointF> area = outline;
    for (const bool isLeft : { true, false }) {
        const double edge = isLeft ? from : to;
        auto isInside = [&](const PointF& point) { return isLeft ? point.x() >= edge : point.x() <= edge; };
        std::vector<PointF> cut;
        for (size_t i = 0; i < area.size(); ++i) {
            const PointF& a = area[i];
            const PointF& b = area[(i + 1) % area.size()];
            if (isInside(a)) {
                cut.push_back(a);
            }
            if (isInside(a) != isInside(b)) {
                cut.push_back(pointAtX(a, b, edge));
            }
        }
        area = std::move(cut);
    }
    return area;
}

static Pen strokePen(const SymbolShapeStyle& style, double spatium, const Color& color)
{
    const double width = style.strokeWidth * spatium;
    Pen pen(color, width, PenStyle::SolidLine, PenCapStyle::FlatCap, PenJoinStyle::MiterJoin);
    if (style.dash == LineType::DASHED) {
        pen.setDashPattern({ 5.0, 5.0 });
    } else if (style.dash == LineType::DOTTED) {
        pen.setCapStyle(PenCapStyle::RoundCap);
        pen.setDashPattern({ 0.01, 2.5 });
    }
    return pen;
}

//! Without the edges at which the box goes on in another system
static PainterPath boxPath(const SymbolShapeGeometry& geometry, double radius)
{
    const RectF& box = geometry.box;
    const double r = std::max(0.0, std::min({ radius, box.width() * 0.5, box.height() * 0.5 }));
    PainterPath path;
    if (geometry.hasLeft && geometry.hasRight) {
        if (r > 0.0) {
            path.addRoundedRect(box, r, r);
        } else {
            path.addRect(box);
        }
        return path;
    }

    static constexpr double KAPPA = 0.5522847498;
    //! From the top line around one edge to the bottom line
    auto addEdge = [&](double inner, double edge) {
        const double sign = edge > inner ? 1.0 : -1.0;
        const double k = r * (1.0 - KAPPA);
        path.moveTo(inner, box.top());
        path.lineTo(edge - sign * r, box.top());
        if (r > 0.0) {
            path.cubicTo(edge - sign * k, box.top(), edge, box.top() + k, edge, box.top() + r);
        }
        path.lineTo(edge, box.bottom() - r);
        if (r > 0.0) {
            path.cubicTo(edge, box.bottom() - k, edge - sign * k, box.bottom(), edge - sign * r, box.bottom());
        }
        path.lineTo(inner, box.bottom());
    };
    if (geometry.hasRight) {
        addEdge(box.left(), box.right());
    } else if (geometry.hasLeft) {
        addEdge(box.right(), box.left());
    } else {
        path.moveTo(box.topLeft());
        path.lineTo(box.topRight());
        path.moveTo(box.bottomLeft());
        path.lineTo(box.bottomRight());
    }
    return path;
}

void SymbolDrawing::drawShape(const SymbolDefinition& definition, const SymbolShapeGeometry& geometry,
                              const SymbolDefinition& continuation, const Params& params, Painter* painter, const Color& color)
{
    const SymbolShapeStyle& style = definition.shape;
    if (style.fillOpacity > 0.0) {
        Color fill = color;
        fill.setAlpha(int(std::lround(color.alpha() * style.fillOpacity)));
        painter->setNoPen();
        painter->setBrush(Brush(fill));
        if (geometry.hasBox) {
            const bool isWhole = geometry.hasLeft && geometry.hasRight;
            const double radius = isWhole ? style.cornerRadius * params.spatium : 0.0;
            painter->drawRoundedRect(geometry.box, radius, radius);
        } else if (geometry.fill.size() > 2) {
            painter->drawPolygon(geometry.fill.data(), geometry.fill.size(), FillRule::WindingFill);
        }
    }

    painter->setBrush(BrushStyle::NoBrush);
    if (style.strokeWidth > 0.0) {
        Pen pen = strokePen(style, params.spatium, color);
        if (geometry.hasBox) {
            painter->setPen(pen);
            painter->drawPath(boxPath(geometry, style.cornerRadius * params.spatium));
        }
        pen.setJoinStyle(PenJoinStyle::RoundJoin);
        if (style.dash == LineType::SOLID) {
            pen.setCapStyle(PenCapStyle::RoundCap);
        }
        painter->setPen(pen);
        for (const std::vector<PointF>& stroke : geometry.strokes) {
            painter->drawPolyline(stroke.data(), stroke.size());
        }
    }

    if (geometry.hasContinuation) {
        drawLine(continuation, geometry.continuation, params, painter, color);
    }
}

const SymbolDefinitionPtr& SymbolDrawing::plainContinuation()
{
    static const SymbolDefinitionPtr plainArrow = []() {
        auto definition = std::make_shared<SymbolDefinition>();
        definition->kind = SymbolKind::Line;
        definition->body.width = 0.35; // it runs along the middle staff line, and has to stand out from it
        definition->endCap.type = SymbolLineCap::Type::Arrow;
        definition->endCap.size = 1.75;
        return definition;
    }();
    return plainArrow;
}

SymbolShapeGeometry SymbolDrawing::sampleGeometry(const SymbolShapeStyle& style, const RectF& area, double continuationLength,
                                                  double spatium)
{
    SymbolShapeGeometry geometry;
    if (style.type == SymbolShapeStyle::Type::Box) {
        geometry.box = area;
        geometry.hasBox = true;
        geometry.hasContinuation = continuationLength > 0.0;
        geometry.continuation.start = PointF(area.right(), area.center().y());
        geometry.continuation.end = geometry.continuation.start + PointF(continuationLength, 0.0);
        return geometry;
    }

    for (const PointF& point : style.points) {
        geometry.points.push_back(area.topLeft() + PointF(point.x() * area.width(), point.y() * spatium));
    }
    geometry.strokes = { contourCurve(geometry.points, style.closed, style.curved) };
    if (style.fillOpacity > 0.0) {
        geometry.fill = geometry.strokes.front();
    }
    return geometry;
}

Shape SymbolDrawing::filledArea(const SymbolDefinition& definition, const SymbolShapeGeometry& geometry, double columnWidth,
                                const EngravingItem* item)
{
    Shape shape(Shape::Type::Composite);
    const std::vector<PointF>& outline = geometry.fill;
    if (definition.shape.fillOpacity <= 0.0 || columnWidth <= 0.0) {
        return shape;
    }
    if (geometry.hasBox) {
        shape.add(geometry.box, item);
        return shape;
    }
    if (outline.size() < 3) {
        return shape;
    }
    const auto [first, last] = std::minmax_element(outline.cbegin(), outline.cend(), [](const PointF& a, const PointF& b) {
        return a.x() < b.x();
    });
    for (double left = first->x(); left < last->x(); left += columnWidth) {
        const double width = std::min(columnWidth, last->x() - left);
        const double x = left + 0.5 * width;
        std::vector<double> crossings;
        for (size_t i = 0; i < outline.size(); ++i) {
            const PointF& a = outline[i];
            const PointF& b = outline[(i + 1) % outline.size()];
            if ((a.x() <= x) != (b.x() <= x)) {
                crossings.push_back(a.y() + (b.y() - a.y()) * (x - a.x()) / (b.x() - a.x()));
            }
        }
        std::sort(crossings.begin(), crossings.end());
        for (size_t i = 0; i + 1 < crossings.size(); i += 2) {
            shape.add(RectF(left, crossings[i], width, crossings[i + 1] - crossings[i]), item);
        }
    }
    return shape;
}

Shape SymbolDrawing::shapeShape(const SymbolDefinition& definition, const SymbolShapeGeometry& geometry,
                                const SymbolDefinition& continuation, const Params& params, const EngravingItem* item)
{
    Shape shape(Shape::Type::Composite);
    // At least as wide as it takes to hit it with the mouse
    const double half = std::max(definition.shape.strokeWidth * 0.5, 0.05) * params.spatium;
    if (geometry.hasBox) {
        // Only its edges: what is within can still be clicked
        const RectF outer = geometry.box.adjusted(-half, -half, half, half);
        shape.add(RectF(outer.left(), outer.top(), outer.width(), 2.0 * half), item);
        shape.add(RectF(outer.left(), outer.bottom() - 2.0 * half, outer.width(), 2.0 * half), item);
        if (geometry.hasLeft) {
            shape.add(RectF(outer.left(), outer.top(), 2.0 * half, outer.height()), item);
        }
        if (geometry.hasRight) {
            shape.add(RectF(outer.right() - 2.0 * half, outer.top(), 2.0 * half, outer.height()), item);
        }
    }
    for (const std::vector<PointF>& stroke : geometry.strokes) {
        for (size_t i = 0; i + 1 < stroke.size(); ++i) {
            // A slanted line is not as large as the area between its ends
            const PointF delta = stroke[i + 1] - stroke[i];
            const double slant = std::min(std::abs(delta.x()), std::abs(delta.y()));
            const int pieces = std::clamp(static_cast<int>(std::ceil(slant / (0.5 * params.spatium))), 1, 200);
            for (int piece = 0; piece < pieces; ++piece) {
                const PointF from = stroke[i] + delta * (double(piece) / pieces);
                const PointF to = stroke[i] + delta * (double(piece + 1) / pieces);
                shape.add(RectF(from, to).normalized().adjusted(-half, -half, half, half), item);
            }
        }
    }
    if (geometry.hasContinuation) {
        shape.add(lineShape(continuation, geometry.continuation, params, {}, item));
    }
    return shape;
}

//---------------------------------------------------------
//   Noteheads
//---------------------------------------------------------

RectF SymbolDrawing::headBBox(const SymbolHead& head, const Params& params)
{
    return shape(head.layers, params).bbox();
}

void SymbolDrawing::drawHead(const SymbolHead& head, double height, const Params& params, Painter* painter, const Color& color)
{
    if (RealIsNull(height)) {
        draw(head.layers, params, painter, color);
        return;
    }

    const double stretch = height / params.spatium;
    SymbolLayers layers = head.layers;
    for (SymbolLayer& layer : layers) {
        if (layer.type != SymbolLayer::Type::Path || !RealIsNull(layer.angle)) {
            // It can not be stretched: with the upper or the lower end, or in the middle
            const double y = layer.pos.y();
            layer.pos.setY(y < -0.01 ? y : y > 0.01 ? y + stretch : stretch * 0.5);
            continue;
        }
        PainterPath stretched;
        auto place = [&](const PainterPath::Element& element) {
            const bool isLower = layer.pos.y() + element.y * layer.scale > 0.0;
            return PointF(element.x, element.y + (isLower ? stretch / layer.scale : 0.0));
        };
        for (size_t i = 0; i < layer.path.elementCount(); ++i) {
            const PainterPath::Element element = layer.path.elementAt(i);
            if (element.isMoveTo()) {
                stretched.moveTo(place(element));
            } else if (element.isLineTo()) {
                stretched.lineTo(place(element));
            } else if (element.isCurveTo() && i + 2 < layer.path.elementCount()) {
                stretched.cubicTo(place(element), place(layer.path.elementAt(i + 1)), place(layer.path.elementAt(i + 2)));
                i += 2;
            }
        }
        layer.path = stretched;
    }
    draw(layers, params, painter, color);
}
