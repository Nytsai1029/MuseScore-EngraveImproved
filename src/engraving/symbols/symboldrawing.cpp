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
