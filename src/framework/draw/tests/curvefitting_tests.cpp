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
#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <limits>

#include "draw/utils/curvefitting.h"

using namespace muse;
using namespace muse::draw;

class Draw_CurveFittingTests : public ::testing::Test
{
};

static PointF pointOf(const CurveFitting::Segment& segment, double t)
{
    const PointF& a = segment.points[0];
    const PointF& d = segment.points[3];
    if (segment.isLine) {
        return PointF(a.x() + (d.x() - a.x()) * t, a.y() + (d.y() - a.y()) * t);
    }
    const PointF& b = segment.points[1];
    const PointF& c = segment.points[2];
    const double u = 1.0 - t;
    auto at = [&](double p0, double p1, double p2, double p3) {
        return u * u * u * p0 + 3 * u * u * t * p1 + 3 * u * t * t * p2 + t * t * t * p3;
    };
    return PointF(at(a.x(), b.x(), c.x(), d.x()), at(a.y(), b.y(), c.y(), d.y()));
}

//! How far the curves pass from the point which is farthest from them
static double greatestDistance(const CurveFitting::Segments& segments, const std::vector<PointF>& points)
{
    double greatest = 0.0;
    for (const PointF& point : points) {
        double nearest = std::numeric_limits<double>::infinity();
        for (const CurveFitting::Segment& segment : segments) {
            for (int i = 0; i <= 400; ++i) {
                const PointF p = pointOf(segment, i / 400.0);
                nearest = std::min(nearest, std::hypot(p.x() - point.x(), p.y() - point.y()));
            }
        }
        greatest = std::max(greatest, nearest);
    }
    return greatest;
}

TEST_F(Draw_CurveFittingTests, wavyStrokeStaysWithinTheTolerance)
{
    std::vector<PointF> points;
    for (int i = 0; i <= 200; ++i) {
        const double x = i * 0.05;
        const double shake = (i % 3 - 1) * 0.02;
        points.emplace_back(x, std::sin(x) * 2.0 + shake);
    }

    for (double tolerance : { 0.05, 0.1, 0.3 }) {
        const CurveFitting::Segments segments = CurveFitting::fitOpen(points, { 0.0, tolerance, 60.0 });
        ASSERT_FALSE(segments.empty());
        EXPECT_LE(greatestDistance(segments, points), tolerance + 0.005);
        EXPECT_LT(segments.size(), points.size() / 4);
        EXPECT_EQ(segments.front().points[0], points.front());
        EXPECT_EQ(segments.back().points[3], points.back());
        for (size_t i = 1; i < segments.size(); ++i) {
            EXPECT_EQ(segments[i - 1].points[3], segments[i].points[0]);
        }
    }
}

TEST_F(Draw_CurveFittingTests, greaterToleranceGivesFewerCurves)
{
    std::vector<PointF> points;
    for (int i = 0; i <= 300; ++i) {
        points.emplace_back(i * 0.05, std::sin(i * 0.1) + 0.3 * std::sin(i * 0.37));
    }
    EXPECT_GT(CurveFitting::fitOpen(points, { 0.0, 0.02, 60.0 }).size(), CurveFitting::fitOpen(points, { 0.0, 0.3, 60.0 }).size());
}

TEST_F(Draw_CurveFittingTests, cornersOfAStrokeStay)
{
    // Down and up again, as the letter V, with a point every 0.05
    std::vector<PointF> points;
    for (int i = 0; i <= 40; ++i) {
        points.emplace_back(i * 0.05, i * 0.1);
    }
    for (int i = 1; i <= 40; ++i) {
        points.emplace_back(2.0 + i * 0.05, 4.0 - i * 0.1);
    }

    const CurveFitting::Segments segments = CurveFitting::fitOpen(points, { 0.0, 0.05, 60.0 });
    ASSERT_EQ(segments.size(), size_t(2));
    EXPECT_TRUE(segments[0].isLine);
    EXPECT_TRUE(segments[1].isLine);
    EXPECT_EQ(segments[0].points[3], PointF(2.0, 4.0));
}

TEST_F(Draw_CurveFittingTests, tooFewPointsGiveNothing)
{
    EXPECT_TRUE(CurveFitting::fitOpen({}, {}).empty());
    EXPECT_TRUE(CurveFitting::fitOpen({ PointF(1.0, 1.0), PointF(1.0, 1.0) }, {}).empty());
    EXPECT_EQ(CurveFitting::fitOpen({ PointF(1.0, 1.0), PointF(2.0, 1.0) }, {}).size(), size_t(1));
    EXPECT_TRUE(CurveFitting::fitClosed({ PointF(0.0, 0.0), PointF(1.0, 0.0), PointF(1.0, 1.0) }, {}).empty());
}

TEST_F(Draw_CurveFittingTests, circleBecomesFewCurves)
{
    std::vector<PointF> ring;
    for (int i = 0; i < 90; ++i) {
        const double angle = i * M_PI / 45.0;
        ring.emplace_back(10.0 * std::cos(angle), 10.0 * std::sin(angle));
    }
    const CurveFitting::Segments segments = CurveFitting::fitClosed(ring, { 0.01, 0.1, 30.0 });
    ASSERT_FALSE(segments.empty());
    EXPECT_LE(segments.size(), size_t(8));
    EXPECT_LE(greatestDistance(segments, ring), 0.15);

    const PainterPath path = CurveFitting::toPath(segments, true);
    EXPECT_NEAR(path.boundingRect().width(), 20.0, 0.3);
}
