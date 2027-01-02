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
#include "lineendhandles.h"

#include <algorithm>
#include <cmath>

#include "engraving/symbols/symbollineends.h"

using namespace mu::symbols;
using namespace mu::engraving;
using namespace muse;

using CapType = SymbolLineCap::Type;

static constexpr double STEP = 0.05;
static constexpr double ANGLE_STEP = 5.0;
static constexpr double MIN_SIZE = 0.1;
static constexpr double MAX_SIZE = 10.0;
static constexpr double MAX_WIDTH = 10.0;
static constexpr double MAX_NOTCH = 0.95;
static constexpr double MAX_SLANT = 80.0;

static double inSteps(double value, double step, bool isFree)
{
    return isFree ? value : std::round(value / step) * step;
}

std::vector<LineEndHandles::Handle> LineEndHandles::of(const SymbolLineCap& cap, const SymbolLineBody& body)
{
    const double size = std::abs(cap.size);
    const double half = size * cap.width * 0.5;
    switch (cap.type) {
    case CapType::None:
    case CapType::Layers:
        break;
    case CapType::Arrow:
        return { { Type::Size, PointF(-size, -half) }, { Type::Notch, PointF(-size * (1.0 - cap.notch), 0.0) } };
    case CapType::HalfArrow:
        return { { Type::Size, PointF(-size, cap.isLower ? half : -half) }, { Type::Notch, PointF(-size * (1.0 - cap.notch), 0.0) } };
    case CapType::OpenArrow:
        return { { Type::Size, PointF(-size, -half) } };
    case CapType::Circle:
    case CapType::Square:
    case CapType::Diamond:
        return { { Type::Size, PointF(-size, 0.0) }, { Type::Width, PointF(-size * 0.5, -half) } };
    case CapType::Bar:
        return { { Type::Size, PointF(-SymbolLineEnds::strokeWidth(cap, body) * 0.5, -size * 0.5) } };
    case CapType::Hook:
        return { { Type::Size, PointF(std::max(0.0, size - SymbolLineEnds::uprightHeight(body)) * std::tan(cap.slant * M_PI / 180.0)
                                      - SymbolLineEnds::strokeWidth(cap, body) * 0.5, cap.size) } };
    }
    return {};
}

void LineEndHandles::drag(SymbolLineCap& cap, const SymbolLineBody& body, Type type, const PointF& pos, bool isFree)
{
    auto sizeOf = [isFree](double value) { return std::clamp(inSteps(value, STEP, isFree), MIN_SIZE, MAX_SIZE); };
    auto widthOf = [&cap, isFree](double half) {
        return std::clamp(2.0 * inSteps(half, STEP, isFree) / std::abs(cap.size), 0.05, MAX_WIDTH);
    };

    switch (type) {
    case Type::Size:
        if (cap.type == CapType::Hook) {
            const double height = sizeOf(std::abs(pos.y()));
            cap.size = std::copysign(height, pos.y());
            const double slanted = std::max(0.01, height - SymbolLineEnds::uprightHeight(body));
            const double angle = std::atan2(pos.x() + SymbolLineEnds::strokeWidth(cap, body) * 0.5, slanted) * 180.0 / M_PI;
            cap.slant = std::clamp(inSteps(angle, ANGLE_STEP, isFree), -MAX_SLANT, MAX_SLANT);
        } else if (cap.type == CapType::Bar) {
            cap.size = sizeOf(2.0 * std::abs(pos.y()));
        } else {
            cap.size = sizeOf(-pos.x());
            if (SymbolLineEnds::isArrow(cap.type)) {
                cap.width = widthOf(std::abs(pos.y()));
                cap.isLower = cap.type == CapType::HalfArrow ? pos.y() > 0.0 : cap.isLower;
            }
        }
        break;
    case Type::Width:
        cap.width = widthOf(std::abs(pos.y()));
        break;
    case Type::Notch:
        cap.notch = std::clamp(inSteps(1.0 + pos.x() / std::abs(cap.size), STEP, isFree), 0.0, MAX_NOTCH);
        break;
    }
}
