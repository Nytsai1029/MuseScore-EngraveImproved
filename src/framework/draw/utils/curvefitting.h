/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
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
#pragma once

#include <array>
#include <vector>

#include "../types/geometry.h"
#include "../types/painterpath.h"

namespace muse::draw {
//! Turns points that lie close together into few cubic curves (Schneider, "An Algorithm for Automatically Fitting
//! Digitized Curves", Graphics Gems). Corners stay corners, and what is straight stays a line
class CurveFitting
{
public:
    struct Segment {
        bool isLine = false; // then only the first and the last point count
        std::array<PointF, 4> points;
    };

    using Segments = std::vector<Segment>;

    struct Params {
        double simplify = 0.0;     // of a ring: points closer than this to a line through others are left out first
        double tolerance = 1.0;    // how far the curves may pass from a point
        double cornerAngle = 30.0; // degrees: a larger turn is a corner
    };

    //! A closed ring: the last point is followed by the first one. Nothing if there are too few points
    static Segments fitClosed(const std::vector<PointF>& ring, const Params& params);

    //! A stroke of the hand. It starts and ends where the points do, and passes no point farther than the tolerance
    static Segments fitOpen(const std::vector<PointF>& points, const Params& params);

    static PainterPath toPath(const Segments& segments, bool isClosed);
};
}
