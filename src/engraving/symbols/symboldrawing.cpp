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

#include "symbollineends.h"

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
    font.setLetterSpacing(layer.letterSpacing);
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
    const std::shared_ptr<IEngravingConfiguration>& configuration = item->configuration();
    params.isInverted = !item->score()->printing() && item->colorsInversionEnabled() && configuration->scoreInversionEnabled();
    params.plainColor = item->score()->printing() ? Color::BLACK
                        : params.isInverted ? configuration->defaultColor().inverted() : configuration->defaultColor();
    return params;
}

Color SymbolDrawing::colorOf(const std::optional<Color>& own, const Params& params, const Color& color)
{
    if (!own || (params.plainColor && color != *params.plainColor)) {
        return color;
    }
    return params.isInverted ? own->inverted() : *own;
}

static constexpr double FRAME_RADIUS = 0.4; // spatium

//! Long enough to see something of the line beside its ends
SymbolLineGeometry SymbolDrawing::sampleLine(const SymbolDefinition& definition, const Params& params)
{
    SymbolLineGeometry line;
    line.end = PointF(5.0 * params.spatium, 0.0);
    const double ends = startOf(definition, line, params).length + endOf(definition, line, params).length;
    const double middle = shape(definition.body.middle, params).bbox().width() + 2.0 * definition.body.middleGap * params.spatium;
    line.end.setX(std::max(line.end.x(), ends + 2.0 * params.spatium + (definition.body.middle.empty() ? 0.0 : middle)));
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
        return lineShape(definition, sampleLine(definition, params), params, {}, item);
    case SymbolKind::Notehead:
        return shape(definition.head(NoteHeadType::HEAD_QUARTER).layers, params, item);
    case SymbolKind::Shape:
        return shapeShape(definition, sampleGeometry(definition.shape, sampleArea(params.spatium), 0.0, params.spatium), definition, params,
                          item);
    }
    return Shape();
}

void SymbolDrawing::drawDefinition(const SymbolDefinition& definition, const Params& params, Painter* painter, const Color& itemColor)
{
    const Color color = colorOf(definition.color, params, itemColor);
    switch (definition.kind) {
    case SymbolKind::Symbol:
        draw(definition.layers, params, painter, color);
        break;
    case SymbolKind::Line:
        drawLine(definition, sampleLine(definition, params), params, painter, itemColor);
        break;
    case SymbolKind::Notehead:
        draw(definition.head(NoteHeadType::HEAD_QUARTER).layers, params, painter, color);
        break;
    case SymbolKind::Shape:
        drawShape(definition, sampleGeometry(definition.shape, sampleArea(params.spatium), 0.0, params.spatium), definition, params, painter,
                  itemColor);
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

//! Around the text. As high for small letters as for capital ones, so that the frames beside each other are alike
static RectF frameOf(const SymbolLayer& layer, const Font& font, const RectF& text, double spatium)
{
    const double distance = (layer.framePadding + layer.frameWidth * 0.5) * layer.scale * spatium;
    const RectF content = text.united(RectF(text.left(), -FontMetrics(font).capHeight(), text.width(), FontMetrics(font).capHeight()));
    if (layer.frame != SymbolLayer::Frame::Circle) {
        return content.adjusted(-distance, -distance, distance, distance);
    }
    const double radius = 0.5 * std::hypot(content.width(), content.height()) + distance * 0.5;
    return RectF(content.center() - PointF(radius, radius), SizeF(2.0 * radius, 2.0 * radius));
}

static Pen pathPen(const SymbolLayer& layer, double scale, const Color& color)
{
    Pen pen(color, layer.strokeWidth * scale, PenStyle::SolidLine, layer.hasRoundEnds ? PenCapStyle::RoundCap : PenCapStyle::FlatCap,
            layer.hasRoundCorners ? PenJoinStyle::RoundJoin : PenJoinStyle::MiterJoin);
    if (layer.dash == LineType::DASHED) {
        pen.setCapStyle(PenCapStyle::FlatCap);
        pen.setDashPattern({ 5.0, 5.0 });
    } else if (layer.dash == LineType::DOTTED) {
        pen.setCapStyle(PenCapStyle::RoundCap);
        pen.setDashPattern({ 0.01, 2.5 });
    }
    return pen;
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
    {
        const Font font = textFont(layer, params);
        const RectF box = FontMetrics::tightBoundingRect(font, layer.text);
        if (layer.frame == SymbolLayer::Frame::None) {
            return box;
        }
        const double half = layer.frameWidth * layer.scale * params.spatium * 0.5;
        return frameOf(layer, font, box, params.spatium).adjusted(-half, -half, half, half);
    }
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
    if (layer.isMirrored) {
        box = RectF(-box.right(), box.top(), box.width(), box.height());
    }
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
        if (layer.frame != SymbolLayer::Frame::None) {
            const RectF frame = frameOf(layer, font, FontMetrics::tightBoundingRect(font, layer.text), params.spatium);
            painter->setPen(Pen(color, layer.frameWidth * layer.scale * params.spatium, PenStyle::SolidLine, PenCapStyle::FlatCap,
                                PenJoinStyle::MiterJoin));
            painter->setBrush(BrushStyle::NoBrush);
            if (layer.frame == SymbolLayer::Frame::Circle) {
                painter->drawEllipse(frame);
            } else {
                const double radius = layer.frame == SymbolLayer::Frame::RoundedBox ? FRAME_RADIUS * layer.scale * params.spatium : 0.0;
                painter->drawRoundedRect(frame, radius, radius);
            }
        }
        font.setPointSizeF(font.pointSizeF() * MScore::pixelRatio);
        painter->setFont(font);
        painter->setPen(color);
        painter->drawText(PointF(), layer.text);
    } break;
    case SymbolLayer::Type::Path: {
        const double scale = params.spatium * layer.scale;
        if (layer.strokeWidth > 0.0) {
            painter->setPen(pathPen(layer, scale, color));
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
        const bool isTurned = !RealIsNull(layer.angle) || layer.isMirrored;
        if (isTurned) {
            painter->save();
        }
        painter->translate(pos);
        if (isTurned) {
            painter->rotate(layer.angle);
            painter->scale(layer.isMirrored ? -1.0 : 1.0, 1.0);
        }
        drawContent(layer, params, painter, colorOf(layer.color, params, color));
        if (isTurned) {
            painter->restore();
        } else {
            painter->translate(-pos);
        }
    }
}

//---------------------------------------------------------
//   Lines
//---------------------------------------------------------

static constexpr double MIDDLE_MIN_PIECE = 0.5; // spatium, of a line on either side of what is in its middle

double SymbolLineGeometry::length() const
{
    return std::hypot(end.x() - start.x(), end.y() - start.y());
}

SymbolDrawing::End SymbolDrawing::endOf(const SymbolLineCap& cap, const SymbolLineBody& body, bool isStart, bool isBelow, double x,
                                        const Params& params)
{
    End end;
    double offset = x / params.spatium;
    if (cap.type == SymbolLineCap::Type::Layers) {
        end.layers = cap.layers;
        const RectF box = shape(cap.layers, params).bbox();
        end.length = std::max(0.0, box.width() + (SymbolLineCap::LAYERS_GAP + cap.gap) * params.spatium);
        offset -= (isStart ? box.left() : box.right()) / params.spatium;
    } else {
        end.layers = SymbolLineEnds::layers(cap, body, isStart, isBelow);
        end.length = SymbolLineEnds::length(cap, body) * params.spatium;
    }
    for (SymbolLayer& layer : end.layers) {
        layer.pos.setX(layer.pos.x() + offset);
    }
    return end;
}

//! (pont.)
static SymbolLayers inBrackets(const SymbolLayers& layers, const SymbolDrawing::Params& params)
{
    const auto text = std::find_if(layers.cbegin(), layers.cend(), [](const SymbolLayer& layer) {
        return layer.type == SymbolLayer::Type::Text;
    });
    if (text == layers.cend()) {
        return layers;
    }
    const RectF box = SymbolDrawing::shape(layers, params).bbox();
    SymbolLayers result = layers;
    for (const bool isLeft : { true, false }) {
        SymbolLayer bracket = *text;
        bracket.text = isLeft ? u"(" : u")";
        bracket.fontStyle = FontStyle::Normal;
        bracket.letterSpacing = 0.0;
        bracket.frame = SymbolLayer::Frame::None;
        bracket.pos.setX(0.0);
        const RectF bracketBox = SymbolDrawing::layerBBox(bracket, params);
        static constexpr double DISTANCE = 0.15;
        bracket.pos.setX(isLeft ? (box.left() - bracketBox.right()) / params.spatium - DISTANCE
                         : (box.right() - bracketBox.left()) / params.spatium + DISTANCE);
        result.push_back(bracket);
    }
    return result;
}

SymbolDrawing::End SymbolDrawing::startOf(const SymbolDefinition& definition, const SymbolLineGeometry& line, const Params& params)
{
    const bool isRepeated = line.isContinued && definition.startCap.isRepeated;
    if (!line.hasStartCap && !isRepeated) {
        return End();
    }
    if (line.hasStartCap || !definition.startCap.isRepeatedInBrackets || definition.startCap.type != SymbolLineCap::Type::Layers) {
        return endOf(definition.startCap, definition.body, true, line.isBelow, 0.0, params);
    }
    SymbolLineCap cap = definition.startCap;
    cap.layers = inBrackets(cap.layers, params);
    return endOf(cap, definition.body, true, line.isBelow, 0.0, params);
}

SymbolDrawing::End SymbolDrawing::endOf(const SymbolDefinition& definition, const SymbolLineGeometry& line, const Params& params)
{
    return line.hasEndCap ? endOf(definition.endCap, definition.body, false, line.isBelow, line.length(), params) : End();
}

//! The dashes of a line, made to end with a whole one: (from, to) along the line. Their lengths are 0 if they go by its width
static std::vector<std::pair<double, double> > dashes(LineType type, double length, double width, double dashLength, double dashGap)
{
    if (type == LineType::SOLID) {
        return { { 0.0, length } };
    }
    const bool isDashed = type == LineType::DASHED;
    const double dash = isDashed ? (dashLength > 0.0 ? dashLength : 5.0 * width) : width;
    const double gap = dashGap > 0.0 ? dashGap : (isDashed ? 5.0 : 1.5) * width;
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

//! From one end to the other with whole halves of a wave. \p heightAt: from its lowest to its highest point, for 0 to 1
template<typename Func>
static std::vector<PointF> wave(SymbolLineBody::WaveForm form, double x1, double x2, double waveLength, Func heightAt)
{
    static constexpr int STEPS = 12; // of half a wave
    const double length = x2 - x1;
    const int halves = std::clamp(int(std::lround(2.0 * length / waveLength)), 1, 4000);
    auto point = [&](double half, double height) {
        const double t = half / halves;
        return PointF(x1 + length * t, -height * heightAt(t) * 0.5);
    };

    std::vector<PointF> points { PointF(x1, 0.0) };
    for (int i = 0; i < halves; ++i) {
        const double side = i % 2 == 0 ? 1.0 : -1.0;
        switch (form) {
        case SymbolLineBody::WaveForm::Round:
            for (int step = 1; step <= STEPS; ++step) {
                const double t = double(step) / STEPS;
                points.push_back(point(i + t, side * std::sin(M_PI * t)));
            }
            break;
        case SymbolLineBody::WaveForm::Pointed:
            points.push_back(point(i + 0.5, side));
            break;
        case SymbolLineBody::WaveForm::Square:
            points.push_back(point(i, side));
            points.push_back(point(i + 1, side));
            break;
        }
    }
    if (form != SymbolLineBody::WaveForm::Round) {
        points.emplace_back(x2, 0.0);
    }
    return points;
}

double SymbolDrawing::bodyHalfHeight(const SymbolLineBody& body, double thickness, const Params& params)
{
    const double spatium = params.spatium;
    switch (body.type) {
    case SymbolLineBody::Type::None:
        return 0.0;
    case SymbolLineBody::Type::Single:
        return body.width * spatium * 0.5;
    case SymbolLineBody::Type::Double:
        return (body.width + body.gap * (body.lineCount - 1)) * spatium * 0.5;
    case SymbolLineBody::Type::Glyphs: {
        const SymId id = SymNames::symIdByName(body.glyph);
        const double mag = spatium / SPATIUM20 * body.glyphScale;
        return params.font && id != SymId::noSym ? params.font->bbox(id, mag).height() * 0.5 : 0.0;
    }
    case SymbolLineBody::Type::Profile:
        return thickness * spatium * 0.5;
    case SymbolLineBody::Type::Wave:
        return (thickness + body.width) * spatium * 0.5;
    }
    return 0.0;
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
    const double at = body.middleAt;
    const bool isHere = line.from <= at && (at < line.to || (at >= 1.0 && line.to >= 1.0));
    if ((body.middle.empty() && line.text.empty()) || !isHere) {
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
    const double gap = body.middleGap * params.spatium;
    const double minPiece = MIDDLE_MIN_PIECE * params.spatium;
    const bool isCentered = RealIsEqual(at, 0.5);
    double center = (x1 + x2) * 0.5;
    if (!isCentered) {
        const double here = line.to > line.from ? (at - line.from) / (line.to - line.from) : 0.5;
        center = std::clamp(x1 + (x2 - x1) * here, std::min(x1 + box.width() * 0.5, center), std::max(x2 - box.width() * 0.5, center));
    }
    const double half = box.width() * 0.5 + gap;
    PointF offset(center - box.center().x(), 0.0);

    const bool hasRoom = isCentered ? center - half - x1 >= minPiece : (x2 - x1) - box.width() - gap >= minPiece;
    if (body.middlePlace == SymbolLineBody::MiddlePlace::InLine && hasRoom) {
        middle.pieces.clear();
        if (center - half > x1) {
            middle.pieces.emplace_back(x1, center - half);
        }
        if (center + half < x2) {
            middle.pieces.emplace_back(center + half, x2);
        }
    } else {
        // Beside the line. Without room in it, away from the staff
        const bool isUnder = body.middlePlace == SymbolLineBody::MiddlePlace::Below
                             || (body.middlePlace == SymbolLineBody::MiddlePlace::InLine && line.isBelow);
        double thickness = 0.0;
        for (const PointF& point : body.profile) {
            thickness = std::max(thickness, point.y());
        }
        const double distance = gap + bodyHalfHeight(body, thickness, params);
        offset.setY(isUnder ? distance - box.top() : -distance - box.bottom());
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
        const int count = isDouble ? body.lineCount : 1;
        const bool isDotted = body.dash == LineType::DOTTED;
        painter->setNoPen();
        painter->setBrush(Brush(color));
        for (int i = 0; i < count; ++i) {
            const double y = (i - (count - 1) * 0.5) * body.gap * spatium;
            for (const auto& [from, to] : dashes(body.dash, length, width, body.dashLength * spatium, body.dashGap * spatium)) {
                const RectF piece(x1 + from, y - width * 0.5, to - from, width);
                if (isDotted) {
                    painter->drawEllipse(piece);
                } else if (body.hasRoundEnds) {
                    const double radius = std::min(piece.width(), width) * 0.5;
                    painter->drawRoundedRect(piece, radius, radius);
                } else {
                    painter->drawRect(piece);
                }
            }
        }
        painter->setBrush(BrushStyle::NoBrush);
    } break;
    case SymbolLineBody::Type::Glyphs: {
        const SymId id = SymNames::symIdByName(body.glyph);
        const double mag = spatium / SPATIUM20 * body.glyphScale;
        const double advance = params.font && id != SymId::noSym ? params.font->advance(id, mag) + body.glyphGap * spatium : 0.0;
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
    case SymbolLineBody::Type::Wave: {
        const std::vector<PointF> points = wave(body.waveForm, x1, x2, body.waveLength * spatium, [&](double t) {
            return SymbolLineBody::thicknessAt(profile, line.from + (line.to - line.from) * t) * spatium;
        });
        const bool isRound = body.waveForm == SymbolLineBody::WaveForm::Round;
        painter->setPen(Pen(color, width, PenStyle::SolidLine, body.hasRoundEnds ? PenCapStyle::RoundCap : PenCapStyle::FlatCap,
                            isRound || body.hasRoundEnds ? PenJoinStyle::RoundJoin : PenJoinStyle::MiterJoin));
        painter->setBrush(BrushStyle::NoBrush);
        painter->drawPolyline(points.data(), points.size());
    } break;
    }
}

void SymbolDrawing::drawLine(const SymbolDefinition& definition, const SymbolLineGeometry& line, const Params& params,
                             Painter* painter, const Color& itemColor, const std::vector<PointF>& profile)
{
    const double length = line.length();
    if (length <= 0.0) {
        return;
    }
    const Color color = colorOf(definition.color, params, itemColor);

    painter->save();
    painter->translate(line.start);
    painter->rotate(std::atan2(line.end.y() - line.start.y(), line.end.x() - line.start.x()) * 180.0 / M_PI);

    const End start = startOf(definition, line, params);
    const End end = endOf(definition, line, params);
    const double x1 = start.length;
    const double x2 = length - end.length;
    const Middle middle = middleOf(definition.body, line, x1, x2, params);
    for (const auto& [from, to] : middle.pieces) {
        SymbolLineGeometry piece = line;
        if (from > x1 || to < x2) {
            piece.from = line.from + (line.to - line.from) * (from - x1) / (x2 - x1);
            piece.to = line.from + (line.to - line.from) * (to - x1) / (x2 - x1);
        }
        drawBody(definition.body, profile.empty() ? definition.body.profile : profile, piece, from, to, params, painter, color);
    }
    draw(middle.layers, params, painter, color);
    draw(start.layers, params, painter, color);
    draw(end.layers, params, painter, color);
    painter->restore();
}

SymbolDrawing::LineParts SymbolDrawing::lineParts(const SymbolDefinition& definition, const SymbolLineGeometry& line, const Params& params)
{
    const SymbolLineBody& body = definition.body;
    const End start = startOf(definition, line, params);
    const End end = endOf(definition, line, params);
    const double x1 = start.length;
    const double x2 = line.length() - end.length;
    const Middle middle = middleOf(body, line, x1, x2, params);

    double thickness = 0.0;
    for (const PointF& point : body.profile) {
        thickness = std::max(thickness, point.y());
    }
    const double halfHeight = bodyHalfHeight(body, thickness, params);

    auto offsetOf = [&params](const SymbolLayers& drawn, const SymbolLayers& defined, const PointF& ifEmpty) {
        return defined.empty() || drawn.empty() ? ifEmpty : (drawn.front().pos - defined.front().pos) * params.spatium;
    };
    LineParts parts;
    parts.start = shape(start.layers, params).bbox();
    parts.end = shape(end.layers, params).bbox();
    parts.middle = shape(middle.layers, params).bbox();
    parts.body = RectF(std::min(x1, x2), -halfHeight, std::max(0.0, x2 - x1), 2.0 * halfHeight);
    parts.startOffset = offsetOf(start.layers, definition.startCap.layers, PointF());
    parts.middleOffset = offsetOf(middle.layers, body.middle, PointF((x1 + x2) * 0.5, 0.0));
    parts.endOffset = offsetOf(end.layers, definition.endCap.layers, PointF(line.length(), 0.0));
    return parts;
}

//! The space that an end takes. That of an open arrow is counted without the width of its lines, as it has always been
static RectF endBBox(const SymbolLayer& layer, const SymbolLineCap& cap, const SymbolDrawing::Params& params)
{
    const RectF box = SymbolDrawing::layerBBox(layer, params);
    if (cap.type != SymbolLineCap::Type::OpenArrow || cap.strokeWidth > 0.0) {
        return box;
    }
    const double half = layer.strokeWidth * params.spatium * 0.5;
    return box.adjusted(half, half, -half, -half);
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
    const std::vector<PointF>& thicknesses = profile.empty() ? body.profile : profile;

    auto halfHeightAt = [&](double t) {
        const double thickness = body.hasProfile() ? SymbolLineBody::thicknessAt(thicknesses, line.from + (line.to - line.from) * t) : 0.0;
        return bodyHalfHeight(body, thickness, params);
    };

    // Short pieces, so that the shape follows a slope and a changing thickness
    const bool isLevel = RealIsNull(line.end.y() - line.start.y());
    const bool isEven = !body.hasProfile();
    const End startEnd = startOf(definition, line, params);
    const End endEnd = endOf(definition, line, params);
    const double x1 = startEnd.length;
    const double x2 = length - endEnd.length;
    const Middle middle = middleOf(body, line, x1, x2, params);
    std::vector<std::pair<double, double> > parts; // of the whole length, with the ends
    for (const auto& [from, to] : middle.pieces) {
        parts.emplace_back(from <= x1 ? 0.0 : from / length, to >= x2 ? 1.0 : to / length);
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
    for (const SymbolLayer& layer : startEnd.layers) {
        result.add(turn.map(endBBox(layer, definition.startCap, params)), item);
    }
    for (const SymbolLayer& layer : endEnd.layers) {
        result.add(turn.map(endBBox(layer, definition.endCap, params)), item);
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
    // In widths of the line
    const double gap = style.dashGap > 0.0 && style.strokeWidth > 0.0 ? style.dashGap / style.strokeWidth : 0.0;
    if (style.dash == LineType::DASHED) {
        const double dash = style.dashLength > 0.0 && style.strokeWidth > 0.0 ? style.dashLength / style.strokeWidth : 5.0;
        pen.setDashPattern({ dash, gap > 0.0 ? gap : 5.0 });
    } else if (style.dash == LineType::DOTTED) {
        pen.setCapStyle(PenCapStyle::RoundCap);
        pen.setDashPattern({ 0.01, gap > 0.0 ? gap + 1.0 : 2.5 });
    }
    return pen;
}

struct BoxSides {
    bool left = true;
    bool top = true;
    bool right = true;
    bool bottom = true;
};

//! Without the edges at which the box goes on in another system
static BoxSides sidesOf(const SymbolShapeStyle& style, const SymbolShapeGeometry& geometry)
{
    return { style.hasLeft && geometry.hasLeft, style.hasTop, style.hasRight && geometry.hasRight, style.hasBottom };
}

//! Rounded corners are where two sides meet
static PainterPath boxPath(const RectF& box, const BoxSides& sides, double radius)
{
    const double r = std::max(0.0, std::min({ radius, box.width() * 0.5, box.height() * 0.5 }));
    PainterPath path;
    if (sides.left && sides.top && sides.right && sides.bottom) {
        if (r > 0.0) {
            path.addRoundedRect(box, r, r);
        } else {
            path.addRect(box);
        }
        return path;
    }

    // Clockwise, each side from corner to corner
    struct Side {
        bool isShown;
        PointF from;
        PointF to;
    };
    const std::array<Side, 4> all { Side { sides.top, box.topLeft(), box.topRight() },
                                    Side { sides.right, box.topRight(), box.bottomRight() },
                                    Side { sides.bottom, box.bottomRight(), box.bottomLeft() },
                                    Side { sides.left, box.bottomLeft(), box.topLeft() } };
    size_t first = 0;
    while (first < all.size() && (!all[first].isShown || all[(first + 3) % 4].isShown)) {
        ++first; // one that begins where nothing ends
    }
    static constexpr double KAPPA = 0.5522847498;
    for (size_t i = 0; i < all.size(); ++i) {
        const Side& side = all[(first + i) % 4];
        if (!side.isShown) {
            continue;
        }
        const bool hasBefore = i > 0 && all[(first + i + 3) % 4].isShown;
        const bool hasAfter = i + 1 < all.size() && all[(first + i + 1) % 4].isShown;
        const PointF along = (side.to - side.from) / std::max(std::hypot(side.to.x() - side.from.x(), side.to.y() - side.from.y()), 1e-9);
        if (!hasBefore) {
            path.moveTo(side.from);
        }
        path.lineTo(side.to - (hasAfter ? along * r : PointF()));
        if (hasAfter && r > 0.0) {
            const PointF turned(-along.y(), along.x());
            path.cubicTo(side.to - along * (r * (1.0 - KAPPA)), side.to + turned * (r * (1.0 - KAPPA)), side.to + turned * r);
        }
    }
    return path;
}

void SymbolDrawing::drawShape(const SymbolDefinition& definition, const SymbolShapeGeometry& geometry,
                              const SymbolDefinition& continuation, const Params& params, Painter* painter, const Color& itemColor)
{
    const SymbolShapeStyle& style = definition.shape;
    const Color color = colorOf(definition.color, params, itemColor);
    if (style.fillOpacity > 0.0) {
        Color fill = style.fillColor ? colorOf(style.fillColor, params, itemColor) : color;
        fill.setAlpha(int(std::lround(fill.alpha() * style.fillOpacity)));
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
            painter->drawPath(boxPath(geometry.box, sidesOf(style, geometry), style.cornerRadius * params.spatium));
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
        drawLine(continuation, geometry.continuation, params, painter, continuation.color ? itemColor : color);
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
        const BoxSides sides = sidesOf(definition.shape, geometry);
        if (sides.top) {
            shape.add(RectF(outer.left(), outer.top(), outer.width(), 2.0 * half), item);
        }
        if (sides.bottom) {
            shape.add(RectF(outer.left(), outer.bottom() - 2.0 * half, outer.width(), 2.0 * half), item);
        }
        if (sides.left) {
            shape.add(RectF(outer.left(), outer.top(), 2.0 * half, outer.height()), item);
        }
        if (sides.right) {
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
