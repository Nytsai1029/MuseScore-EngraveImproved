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
#include "svgimport.h"

#include <algorithm>
#include <map>
#include <utility>

#include "draw/types/transform.h"
#include "draw/utils/pathrecorder.h"

#include "layergeometry.h"

using namespace mu::symbols;
using namespace muse;
using namespace muse::draw;

static bool isVisible(const PathRecorder::Item& item)
{
    static constexpr int WHITE = 245;
    const Color& color = item.color;
    const bool isWhite = color.red() >= WHITE && color.green() >= WHITE && color.blue() >= WHITE;
    return !isWhite && color.alpha() > 0 && !item.path.isEmpty() && (item.filled || item.strokeWidth > 0.0);
}

static void append(PainterPath& path, const PainterPath& other)
{
    for (size_t i = 0; i < other.elementCount(); ++i) {
        const PainterPath::Element element = other.elementAt(i);
        if (element.isMoveTo()) {
            path.moveTo(element);
        } else if (element.isLineTo()) {
            path.lineTo(element);
        } else if (element.isCurveTo() && i + 2 < other.elementCount()) {
            path.cubicTo(element, other.elementAt(i + 1), other.elementAt(i + 2));
            i += 2;
        }
    }
}

SymbolLayers SvgImport::layers(const ByteArray& svg)
{
    PathRecorder::Items items = PathRecorder::fromSvg(svg);
    items.erase(std::remove_if(items.begin(), items.end(), [](const PathRecorder::Item& item) { return !isVisible(item); }), items.end());

    const RectF box = PathRecorder::boundingRect(items);
    const double longerSide = std::max(box.width(), box.height());
    if (items.empty() || longerSide <= 0.0) {
        return {};
    }

    const double scale = SIZE / longerSide;
    Transform toCanvas;
    toCanvas.scale(scale, scale);
    toCanvas.translate(-box.center().x(), -box.bottom());

    // Too many parts to work with: those that are drawn in the same way become one
    if (items.size() > MAX_LAYERS) {
        std::map<std::pair<bool, double>, PathRecorder::Item> joined;
        for (const PathRecorder::Item& item : items) {
            auto [it, isNew] = joined.insert({ { item.filled, item.strokeWidth }, item });
            if (!isNew) {
                append(it->second.path, item.path);
            }
        }
        items.clear();
        for (auto& pair : joined) {
            items.push_back(std::move(pair.second));
        }
    }

    SymbolLayers layers;
    for (const PathRecorder::Item& item : items) {
        SymbolLayer layer;
        layer.type = SymbolLayer::Type::Path;
        layer.strokeWidth = item.strokeWidth * scale;
        layer.filled = item.filled;
        LayerGeometry::setPathOnCanvas(layer, toCanvas.map(item.path));
        layers.push_back(std::move(layer));
    }
    return layers;
}
