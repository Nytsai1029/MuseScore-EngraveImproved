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
#include "symbollineends.h"

#include <algorithm>
#include <cmath>

#include "draw/types/transform.h"

using namespace muse::draw;
using namespace mu::engraving;

using Type = SymbolLineCap::Type;

static constexpr double INTO_HEAD = 0.9; // a line goes a little into a filled head, so that there is no gap

static SymbolLayer outline(const PainterPath& path)
{
    SymbolLayer layer;
    layer.type = SymbolLayer::Type::Path;
    layer.path = path;
    layer.strokeWidth = 0.0;
    layer.filled = true;
    return layer;
}

static SymbolLayer stroke(const PainterPath& path, double width)
{
    SymbolLayer layer;
    layer.type = SymbolLayer::Type::Path;
    layer.path = path;
    layer.strokeWidth = width;
    layer.hasRoundEnds = false;
    layer.hasRoundCorners = false;
    return layer;
}

static PainterPath polygon(const std::vector<PointF>& points)
{
    PainterPath path;
    path.moveTo(points.front());
    for (size_t i = 1; i < points.size(); ++i) {
        path.lineTo(points[i]);
    }
    path.closeSubpath();
    return path;
}

bool SymbolLineEnds::isArrow(Type type)
{
    return type == Type::Arrow || type == Type::OpenArrow || type == Type::HalfArrow;
}

bool SymbolLineEnds::hasWidth(Type type)
{
    return isArrow(type) || type == Type::Circle || type == Type::Square || type == Type::Diamond;
}

double SymbolLineEnds::strokeWidth(const SymbolLineCap& cap, const SymbolLineBody& body)
{
    return cap.strokeWidth > 0.0 ? cap.strokeWidth : body.width;
}

double SymbolLineEnds::lineHeight(const SymbolLineBody& body)
{
    return body.type == SymbolLineBody::Type::Double ? body.width + body.gap * (body.lineCount - 1) : body.width;
}

SymbolLineCap SymbolLineEnds::ofType(Type type)
{
    SymbolLineCap cap;
    cap.type = type;
    switch (type) {
    case Type::Circle:
    case Type::Square:
        cap.size = 0.6;
        cap.width = 1.0;
        break;
    case Type::Diamond:
        cap.width = 1.0;
        break;
    default:
        break;
    }
    return cap;
}

double SymbolLineEnds::uprightHeight(const SymbolLineBody& body)
{
    return (lineHeight(body) - body.width) * 0.5;
}

SymbolLayers SymbolLineEnds::layers(const SymbolLineCap& cap, const SymbolLineBody& body)
{
    const double size = std::abs(cap.size);
    const double half = size * cap.width * 0.5;
    const double width = strokeWidth(cap, body);
    const double inner = -size * (1.0 - cap.notch);

    //! The outline lies within the size, whatever its width is. \p tip: how far a pointed corner sticks out of its line
    auto head = [&](const std::vector<PointF>& points, double tip) {
        if (cap.isFilled) {
            return outline(polygon(points));
        }
        const double scale = std::max(0.1, (size - tip - width * 0.5) / std::max(size, 0.01));
        std::vector<PointF> within;
        for (const PointF& point : points) {
            within.emplace_back(point.x() * scale - tip, point.y() * scale);
        }
        return stroke(polygon(within), width);
    };
    auto tipOf = [&](double length, double halfWidth) {
        return std::min(size * 0.5, width * 0.5 * std::hypot(length, halfWidth) / std::max(halfWidth, 0.01));
    };

    switch (cap.type) {
    case Type::None:
    case Type::Layers:
        break;
    case Type::Arrow: {
        std::vector<PointF> points { PointF(0.0, 0.0), PointF(-size, -half) };
        if (cap.notch > 0.0) {
            points.emplace_back(inner, 0.0);
        }
        points.emplace_back(-size, half);
        return { head(points, tipOf(size, half)) };
    }
    case Type::HalfArrow: {
        // Its straight side is the outer edge of the line
        const double side = cap.isLower ? -1.0 : 1.0;
        const double edge = lineHeight(body) * 0.5 * side;
        return { outline(polygon({ PointF(0.0, edge), PointF(-size, -half * side), PointF(inner, edge) })) };
    }
    case Type::OpenArrow: {
        PainterPath path;
        path.moveTo(-size, -half);
        path.lineTo(0.0, 0.0);
        path.lineTo(-size, half);
        SymbolLayer layer = stroke(path, width);
        layer.hasRoundEnds = true;
        return { layer };
    }
    case Type::Hook: {
        const double side = std::copysign(1.0, cap.size);
        const double x = -width * 0.5;
        const double upright = uprightHeight(body);
        PainterPath path;
        path.moveTo(x, -side * lineHeight(body) * 0.5); // closes the corner
        path.lineTo(x, side * upright);
        if (size > upright) {
            path.lineTo(x + (size - upright) * std::tan(cap.slant * M_PI / 180.0), side * size);
        }
        return { stroke(path, width) };
    }
    case Type::Bar: {
        PainterPath path;
        path.moveTo(-width * 0.5, -size * 0.5);
        path.lineTo(-width * 0.5, size * 0.5);
        return { stroke(path, width) };
    }
    case Type::Circle: {
        const double inset = cap.isFilled ? 0.0 : std::min({ width * 0.5, size * 0.45, half * 0.9 });
        PainterPath path;
        path.addEllipse(RectF(-size, -half, size, 2.0 * half).adjusted(inset, inset, -inset, -inset));
        return { cap.isFilled ? outline(path) : stroke(path, width) };
    }
    case Type::Square: {
        const double inset = cap.isFilled ? 0.0 : std::min({ width * 0.5, size * 0.45, half * 0.9 });
        const RectF box = RectF(-size, -half, size, 2.0 * half).adjusted(inset, inset, -inset, -inset);
        const PainterPath path = polygon({ box.topLeft(), box.topRight(), box.bottomRight(), box.bottomLeft() });
        return { cap.isFilled ? outline(path) : stroke(path, width) };
    }
    case Type::Diamond: {
        std::vector<PointF> points { PointF(0.0, 0.0), PointF(-size * 0.5, -half), PointF(-size, 0.0), PointF(-size * 0.5, half) };
        if (cap.isFilled) {
            return { outline(polygon(points)) };
        }
        const double tip = tipOf(size * 0.5, half);
        const double scale = std::max(0.1, (size - 2.0 * tip) / std::max(size, 0.01));
        for (PointF& point : points) {
            point = PointF(point.x() * scale - tip, point.y() * scale);
        }
        return { stroke(polygon(points), width) };
    }
    }
    return {};
}

SymbolLayers SymbolLineEnds::layers(const SymbolLineCap& cap, const SymbolLineBody& body, bool isStart, bool isBelow)
{
    SymbolLayers result = layers(cap, body);
    const Transform mirror = Transform().scale(isStart ? -1.0 : 1.0, isBelow && cap.type == Type::Hook ? -1.0 : 1.0);
    for (SymbolLayer& layer : result) {
        layer.path = mirror.map(layer.path);
    }
    return result;
}

double SymbolLineEnds::length(const SymbolLineCap& cap, const SymbolLineBody& body)
{
    const double size = std::abs(cap.size);
    const double half = size * cap.width * 0.5;
    const double width = strokeWidth(cap, body);
    const bool isApart = cap.gap > 0.0;
    // What goes up and down would be seen beside the end
    const bool isBehind = !isApart && (body.type == SymbolLineBody::Type::Single || body.type == SymbolLineBody::Type::Double);

    double length = 0.0;
    switch (cap.type) {
    case Type::None:
    case Type::Layers:
    case Type::Hook:
        return 0.0;
    case Type::Arrow:
        length = size * (1.0 - cap.notch) * (isApart || !cap.isFilled ? 1.0 : INTO_HEAD);
        break;
    case Type::HalfArrow:
        // Where the line would stick out of the slanted side
        length = !isBehind ? size * (1.0 - cap.notch) : size * lineHeight(body) / std::max(half + lineHeight(body) * 0.5, 0.01);
        length = std::min(length, size * (1.0 - cap.notch));
        break;
    case Type::OpenArrow:
        // Several lines end where they meet the sides of the head
        if (body.type == SymbolLineBody::Type::Double && !isApart) {
            length = body.gap * (body.lineCount - 1) * 0.5 / (cap.width * 0.5);
        }
        break;
    case Type::Bar:
        length = isApart ? width : width * 0.5;
        break;
    case Type::Circle:
    case Type::Square:
    case Type::Diamond:
        length = !isBehind || !cap.isFilled ? size : size * 0.5;
        break;
    }
    return length + cap.gap;
}
