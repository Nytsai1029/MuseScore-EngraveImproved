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
#include "symbolcapture.h"

#include <algorithm>
#include <cmath>

#include "draw/types/transform.h"
#include "draw/utils/pathrecorder.h"

#include "../dom/articulation.h"
#include "../dom/mscore.h"
#include "../dom/score.h"
#include "../dom/symbol.h"
#include "../rendering/score/tdraw.h"
#include "../types/symnames.h"

#include "symboldrawing.h"
#include "symbolpath.h"

using namespace mu::engraving;
using namespace muse::draw;

//! \p scale: how large the layer is drawn where it is now
static void addMoved(SymbolLayers& layers, const SymbolLayer& layer, const PointF& pos, double scale, double angle)
{
    SymbolLayer moved = layer;
    moved.pos = pos + Transform().rotate(angle).map(layer.pos * scale);
    moved.scale *= scale;
    moved.angle = std::remainder(layer.angle + angle, 360.0);
    layers.push_back(moved);
}

SymbolLayers SymbolCapture::layersOf(const std::vector<EngravingItem*>& items)
{
    SymbolLayers layers;
    if (items.empty()) {
        return layers;
    }
    const double spatium = items.front()->score()->style().spatium();

    std::vector<EngravingItem*> others;
    for (EngravingItem* item : items) {
        if (!item->visible()) {
            continue;
        }
        const PointF pos = item->pagePos() / spatium;
        const Symbol* symbol = item->isSymbol() ? toSymbol(item) : nullptr;
        const SymbolDefinitionPtr definition = symbol ? symbol->definition() : nullptr;
        const double scale = SymbolDrawing::params(item).spatium / spatium;
        if (definition && definition->kind == SymbolKind::Symbol) {
            for (SymbolLayer layer : definition->layers) {
                layer.color = layer.color ? layer.color : definition->color;
                addMoved(layers, layer, pos, scale, symbol->symAngle());
            }
            continue;
        }

        const SymId id = symbol ? symbol->sym() : item->isArticulation() ? toArticulation(item)->symId() : SymId::noSym;
        const bool isPlainGlyph = id != SymId::noSym
                                  && !(symbol && (symbol->isKeyboardHandBracketSymbol() || symbol->isTimeSigBracketSymbol()));
        if (isPlainGlyph) {
            SymbolLayer layer;
            layer.glyph = String::fromAscii(SymNames::nameForSymId(id).ascii());
            addMoved(layers, layer, pos, scale, symbol ? symbol->symAngle() : 0.0);
        } else {
            others.push_back(item);
        }
    }

    const double pixelRatio = MScore::pixelRatio;
    MScore::pixelRatio = 1.0;
    const PathRecorder::Items drawing = PathRecorder::record([&others](Painter* painter) {
        for (const EngravingItem* item : others) {
            painter->translate(item->pagePos());
            rendering::score::TDraw::drawItem(item, painter);
            painter->translate(-item->pagePos());
        }
    }, DPI);
    MScore::pixelRatio = pixelRatio;

    // What is drawn alike is one layer
    const size_t firstOutline = layers.size();
    for (const PathRecorder::Item& item : drawing) {
        if (item.path.isEmpty()) {
            continue;
        }
        const double strokeWidth = item.strokeWidth / spatium;
        auto same = std::find_if(layers.begin() + firstOutline, layers.end(), [&](const SymbolLayer& layer) {
            return layer.filled == item.filled && std::abs(layer.strokeWidth - strokeWidth) < 0.005
                   && layer.path.elementCount() + item.path.elementCount() <= SymbolPath::MAX_ELEMENTS;
        });
        if (same == layers.end()) {
            SymbolLayer layer;
            layer.type = SymbolLayer::Type::Path;
            layer.filled = item.filled;
            layer.strokeWidth = strokeWidth;
            same = layers.insert(layers.end(), layer);
        }
        const PainterPath path = SymbolDrawing::scaledPath(item.path, 1.0 / spatium);
        for (size_t i = 0; i < path.elementCount(); ++i) {
            const PainterPath::Element element = path.elementAt(i);
            if (element.isMoveTo()) {
                same->path.moveTo(element.x, element.y);
            } else if (element.isLineTo()) {
                same->path.lineTo(element.x, element.y);
            } else if (element.isCurveTo() && i + 2 < path.elementCount()) {
                same->path.cubicTo(PointF(element.x, element.y), PointF(path.elementAt(i + 1).x, path.elementAt(i + 1).y),
                                   PointF(path.elementAt(i + 2).x, path.elementAt(i + 2).y));
                i += 2;
            }
        }
    }

    // On the axis, and in the middle of it
    SymbolDrawing::Params params = SymbolDrawing::params(items.front());
    params.spatium = spatium;
    RectF box;
    for (const SymbolLayer& layer : layers) {
        box.unite(SymbolDrawing::layerBBox(layer, params));
    }
    const PointF origin = PointF(box.center().x(), box.bottom()) / spatium;
    for (size_t i = 0; i < layers.size(); ++i) {
        if (i < firstOutline) {
            layers[i].pos -= origin;
        } else {
            layers[i].path.translate(-origin.x(), -origin.y()); // these are where they were on the page
        }
    }
    return layers;
}
