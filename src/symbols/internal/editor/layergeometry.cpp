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
#include "layergeometry.h"

#include <algorithm>
#include <cmath>

using namespace mu::symbols;
using namespace muse;
using namespace muse::draw;

static constexpr double MIN_SCALE = 0.01;
static constexpr double MAX_SCALE = 100.0;

Transform LayerGeometry::transform(const SymbolLayer& layer)
{
    Transform transform;
    transform.translate(layer.pos.x(), layer.pos.y());
    transform.rotate(layer.angle);
    transform.scale(layer.isMirrored ? -layer.scale : layer.scale, layer.scale);
    return transform;
}

PainterPath LayerGeometry::pathOnCanvas(const SymbolLayer& layer)
{
    return transform(layer).map(layer.path);
}

void LayerGeometry::setPathOnCanvas(SymbolLayer& layer, const PainterPath& path)
{
    layer.pos = path.boundingRect().center();
    layer.path = Transform().translate(-layer.pos.x(), -layer.pos.y()).map(path);
    layer.strokeWidth *= layer.scale; // as wide as it was on the canvas
    layer.scale = 1.0;
    layer.angle = 0.0;
    layer.isMirrored = false;
}

void LayerGeometry::translate(SymbolLayer& layer, const PointF& delta)
{
    layer.pos += delta;
}

void LayerGeometry::scale(SymbolLayer& layer, double factorX, double factorY, const PointF& origin)
{
    if (layer.type != SymbolLayer::Type::Path) {
        const double factor = std::sqrt(factorX * factorY);
        layer.scale = std::clamp(layer.scale * factor, MIN_SCALE, MAX_SCALE);
        layer.pos = origin + (layer.pos - origin) * factor;
        return;
    }

    const bool isUniform = RealIsEqual(factorX, factorY);
    if (isUniform || RealIsNull(layer.angle)) {
        // It keeps its angle
        layer.path = Transform().scale(factorX, factorY).map(layer.path);
        layer.pos = PointF(origin.x() + (layer.pos.x() - origin.x()) * factorX, origin.y() + (layer.pos.y() - origin.y()) * factorY);
        return;
    }

    Transform stretch;
    stretch.translate(origin.x(), origin.y());
    stretch.scale(factorX, factorY);
    stretch.translate(-origin.x(), -origin.y());
    setPathOnCanvas(layer, stretch.map(pathOnCanvas(layer)));
}

void LayerGeometry::rotate(SymbolLayer& layer, double angle, const PointF& origin)
{
    layer.pos = origin + Transform().rotate(angle).map(layer.pos - origin);
    layer.angle = std::remainder(layer.angle + angle, 360.0);
}

void LayerGeometry::flip(SymbolLayer& layer, bool isHorizontal, const PointF& origin)
{
    layer.pos.setX(2.0 * origin.x() - layer.pos.x());
    layer.angle = -layer.angle;
    layer.isMirrored = !layer.isMirrored;
    if (!isHorizontal) {
        rotate(layer, 180.0, origin);
    }
}
