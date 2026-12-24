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
#include "curvefitting.h"

#include <algorithm>
#include <cmath>

using namespace muse;
using namespace muse::draw;

namespace {
constexpr int MAX_DEPTH = 24;

using Bezier = std::array<PointF, 4>;
using Segment = CurveFitting::Segment;

double dot(const PointF& a, const PointF& b)
{
    return a.x() * b.x() + a.y() * b.y();
}

double length(const PointF& v)
{
    return std::hypot(v.x(), v.y());
}

PointF scaled(const PointF& v, double f)
{
    return PointF(v.x() * f, v.y() * f);
}

PointF normalized(const PointF& v)
{
    const double len = length(v);
    return len > 1e-12 ? scaled(v, 1.0 / len) : PointF(0.0, 0.0);
}

PointF bezierEval(const Bezier& b, double t)
{
    const double u = 1.0 - t;
    const double b0 = u * u * u;
    const double b1 = 3 * u * u * t;
    const double b2 = 3 * u * t * t;
    const double b3 = t * t * t;
    return PointF(b0 * b[0].x() + b1 * b[1].x() + b2 * b[2].x() + b3 * b[3].x(),
                  b0 * b[0].y() + b1 * b[1].y() + b2 * b[2].y() + b3 * b[3].y());
}

// ---------------------------------------------------------------------------
// Ramer-Douglas-Peucker: leaves out what lies on a line anyway
// ---------------------------------------------------------------------------

double pointLineDistance(const PointF& p, const PointF& a, const PointF& b)
{
    const PointF ab = b - a;
    const double len2 = dot(ab, ab);
    if (len2 < 1e-12) {
        return length(p - a);
    }
    const double t = std::clamp(dot(p - a, ab) / len2, 0.0, 1.0);
    return length(p - (a + scaled(ab, t)));
}

void rdpRecurse(const std::vector<PointF>& pts, int first, int last, double eps, std::vector<bool>& keep)
{
    if (last - first < 2) {
        return;
    }
    double maxDist = -1.0;
    int maxIdx = first;
    for (int i = first + 1; i < last; ++i) {
        const double d = pointLineDistance(pts[i], pts[first], pts[last]);
        if (d > maxDist) {
            maxDist = d;
            maxIdx = i;
        }
    }
    if (maxDist > eps) {
        keep[maxIdx] = true;
        rdpRecurse(pts, first, maxIdx, eps, keep);
        rdpRecurse(pts, maxIdx, last, eps, keep);
    }
}

//! Of a ring, both halves between the first point and the one farthest from it
std::vector<PointF> simplifyRing(const std::vector<PointF>& ring, double eps)
{
    const int n = static_cast<int>(ring.size());
    if (n < 4) {
        return ring;
    }

    int farIdx = n / 2;
    double farDist = -1.0;
    for (int i = 1; i < n; ++i) {
        const double d = length(ring[i] - ring[0]);
        if (d > farDist) {
            farDist = d;
            farIdx = i;
        }
    }

    std::vector<bool> keep(n, false);
    keep[0] = true;
    keep[farIdx] = true;
    rdpRecurse(ring, 0, farIdx, eps, keep);
    {
        std::vector<PointF> tail(ring.begin() + farIdx, ring.end());
        tail.push_back(ring[0]);
        std::vector<bool> tailKeep(tail.size(), false);
        tailKeep.front() = true;
        tailKeep.back() = true;
        rdpRecurse(tail, 0, static_cast<int>(tail.size()) - 1, eps, tailKeep);
        for (size_t i = 1; i + 1 < tail.size(); ++i) {
            if (tailKeep[i]) {
                keep[farIdx + i] = true;
            }
        }
    }

    std::vector<PointF> result;
    for (int i = 0; i < n; ++i) {
        if (keep[i]) {
            result.push_back(ring[i]);
        }
    }
    return result;
}

// ---------------------------------------------------------------------------
// Schneider
// ---------------------------------------------------------------------------

std::vector<double> chordLengthParameterize(const std::vector<PointF>& pts, int first, int last)
{
    std::vector<double> u(last - first + 1, 0.0);
    for (int i = first + 1; i <= last; ++i) {
        u[i - first] = u[i - first - 1] + length(pts[i] - pts[i - 1]);
    }
    const double total = u.back();
    if (total > 1e-12) {
        for (double& v : u) {
            v /= total;
        }
    }
    return u;
}

Bezier generateBezier(const std::vector<PointF>& pts, int first, int last,
                      const std::vector<double>& uPrime, const PointF& tHat1, const PointF& tHat2)
{
    const int nPts = last - first + 1;
    const PointF p0 = pts[first];
    const PointF p3 = pts[last];

    double c00 = 0.0, c01 = 0.0, c11 = 0.0;
    double x0 = 0.0, x1 = 0.0;

    for (int i = 0; i < nPts; ++i) {
        const double u = uPrime[i];
        const double omu = 1.0 - u;
        const double b0 = omu * omu * omu;
        const double b1 = 3 * u * omu * omu;
        const double b2 = 3 * u * u * omu;
        const double b3 = u * u * u;

        const PointF a0 = scaled(tHat1, b1);
        const PointF a1 = scaled(tHat2, b2);

        c00 += dot(a0, a0);
        c01 += dot(a0, a1);
        c11 += dot(a1, a1);

        const PointF tmp = pts[first + i]
                           - (scaled(p0, b0 + b1) + scaled(p3, b2 + b3));
        x0 += dot(a0, tmp);
        x1 += dot(a1, tmp);
    }

    const double detC0C1 = c00 * c11 - c01 * c01;
    const double detC0X = c00 * x1 - c01 * x0;
    const double detXC1 = x0 * c11 - x1 * c01;

    double alphaL = std::abs(detC0C1) > 1e-12 ? detXC1 / detC0C1 : 0.0;
    double alphaR = std::abs(detC0C1) > 1e-12 ? detC0X / detC0C1 : 0.0;

    // Wu/Barsky: a third of the chord where the least squares give nothing usable
    const double segLength = length(p3 - p0);
    const double epsilon = 1e-6 * segLength;
    if (alphaL < epsilon || alphaR < epsilon) {
        alphaL = alphaR = segLength / 3.0;
    }

    return { p0, p0 + scaled(tHat1, alphaL), p3 + scaled(tHat2, alphaR), p3 };
}

double computeMaxError(const std::vector<PointF>& pts, int first, int last,
                       const Bezier& bez, const std::vector<double>& u, int& splitPoint)
{
    splitPoint = (last + first + 1) / 2;
    double maxDist = 0.0;
    for (int i = first + 1; i < last; ++i) {
        const PointF p = bezierEval(bez, u[i - first]);
        const PointF diff = p - pts[i];
        const double dist = dot(diff, diff);
        if (dist >= maxDist) {
            maxDist = dist;
            splitPoint = i;
        }
    }
    return maxDist;
}

double newtonRaphsonRootFind(const Bezier& q, const PointF& p, double u)
{
    Bezier q1;
    for (int i = 0; i < 3; ++i) {
        q1[i] = scaled(q[i + 1] - q[i], 3.0);
    }
    std::array<PointF, 2> q2;
    for (int i = 0; i < 2; ++i) {
        q2[i] = scaled(q1[i + 1] - q1[i], 2.0);
    }

    const PointF qu = bezierEval(q, u);
    const double omu = 1.0 - u;
    const PointF q1u = scaled(q1[0], omu * omu) + scaled(q1[1], 2 * u * omu) + scaled(q1[2], u * u);
    const PointF q2u = scaled(q2[0], omu) + scaled(q2[1], u);

    const PointF diff = qu - p;
    const double numerator = dot(diff, q1u);
    const double denominator = dot(q1u, q1u) + dot(diff, q2u);
    if (std::abs(denominator) < 1e-12) {
        return u;
    }
    return u - numerator / denominator;
}

void fitCubicRecurse(const std::vector<PointF>& pts, int first, int last,
                     PointF tHat1, PointF tHat2, double errorSq, std::vector<Segment>& out, int depth)
{
    if (last - first == 1) {
        Segment seg;
        seg.isLine = true;
        seg.points = { pts[first], PointF(), PointF(), pts[last] };
        out.push_back(seg);
        return;
    }

    std::vector<double> u = chordLengthParameterize(pts, first, last);
    Bezier bez = generateBezier(pts, first, last, u, tHat1, tHat2);

    int splitPoint = 0;
    double maxError = computeMaxError(pts, first, last, bez, u, splitPoint);
    if (maxError < errorSq) {
        Segment seg;
        seg.points = bez;
        out.push_back(seg);
        return;
    }

    // Not far off: the parameters may only need to move along the curve
    if (maxError < errorSq * 16.0) {
        for (int iteration = 0; iteration < 4; ++iteration) {
            for (int i = 0; i <= last - first; ++i) {
                u[i] = std::clamp(newtonRaphsonRootFind(bez, pts[first + i], u[i]), 0.0, 1.0);
            }
            bez = generateBezier(pts, first, last, u, tHat1, tHat2);
            maxError = computeMaxError(pts, first, last, bez, u, splitPoint);
            if (maxError < errorSq) {
                Segment seg;
                seg.points = bez;
                out.push_back(seg);
                return;
            }
        }
    }

    if (depth > MAX_DEPTH) {
        Segment seg;
        seg.points = bez;
        out.push_back(seg);
        return;
    }

    // Both parts share the tangent at the point between them, so the curve stays smooth there
    splitPoint = std::clamp(splitPoint, first + 1, last - 1);
    PointF centerTangent = normalized(pts[splitPoint - 1] - pts[splitPoint + 1]);
    if (length(centerTangent) < 1e-9) {
        centerTangent = normalized(pts[splitPoint - 1] - pts[splitPoint]);
    }
    fitCubicRecurse(pts, first, splitPoint, tHat1, centerTangent, errorSq, out, depth + 1);
    fitCubicRecurse(pts, splitPoint, last, scaled(centerTangent, -1.0), tHat2, errorSq, out, depth + 1);
}

void fitSection(const std::vector<PointF>& pts, double errorSq, std::vector<Segment>& out)
{
    const int n = static_cast<int>(pts.size());
    if (n < 2) {
        return;
    }
    if (n == 2) {
        Segment seg;
        seg.isLine = true;
        seg.points = { pts[0], PointF(), PointF(), pts[1] };
        out.push_back(seg);
        return;
    }
    const PointF tHat1 = normalized(pts[1] - pts[0]);
    const PointF tHat2 = normalized(pts[n - 2] - pts[n - 1]);
    fitCubicRecurse(pts, 0, n - 1, tHat1, tHat2, errorSq, out, 0);
}
}

CurveFitting::Segments CurveFitting::fitClosed(const std::vector<PointF>& points, const Params& params)
{
    if (points.size() < 4) {
        return {};
    }

    const std::vector<PointF> ring = simplifyRing(points, params.simplify);
    const int n = static_cast<int>(ring.size());
    if (n < 3) {
        return {};
    }

    std::vector<int> corners;
    const double cornerCos = std::cos(params.cornerAngle * M_PI / 180.0);
    for (int i = 0; i < n; ++i) {
        const PointF inDir = normalized(ring[i] - ring[(i - 1 + n) % n]);
        const PointF outDir = normalized(ring[(i + 1) % n] - ring[i]);
        if (dot(inDir, outDir) < cornerCos) {
            corners.push_back(i);
        }
    }
    // Smooth all around, as a circle: it is cut in two, with the tangents of the ring where the parts meet
    const bool isSmoothRing = corners.empty();
    if (isSmoothRing) {
        corners.push_back(0);
        corners.push_back(n / 2);
    }

    const double errorSq = params.tolerance * params.tolerance;
    Segments segments;
    const int cornerCount = static_cast<int>(corners.size());
    for (int c = 0; c < cornerCount; ++c) {
        const int start = corners[c];
        const int end = corners[(c + 1) % cornerCount];

        std::vector<PointF> section;
        for (int i = start;; i = (i + 1) % n) {
            section.push_back(ring[i]);
            if (i == end) {
                break;
            }
        }
        if (section.size() < 2) {
            continue;
        }

        if (isSmoothRing) {
            const PointF tHat1 = normalized(ring[(start + 1) % n] - ring[(start - 1 + n) % n]);
            const PointF tHat2 = normalized(ring[(end - 1 + n) % n] - ring[(end + 1) % n]);
            fitCubicRecurse(section, 0, static_cast<int>(section.size()) - 1, tHat1, tHat2, errorSq, segments, 0);
        } else {
            fitSection(section, errorSq, segments);
        }
    }
    return segments;
}

//---------------------------------------------------------
//   Strokes of the hand
//---------------------------------------------------------

//! Where the stroke is after the given distance from a point, to either side: its direction there, without the
//! small shakes between neighbouring points
static PointF directionFrom(const std::vector<PointF>& points, int from, int step, double distance)
{
    const int count = static_cast<int>(points.size());
    int i = from + step;
    while (i + step >= 0 && i + step < count && length(points[i] - points[from]) < distance) {
        i += step;
    }
    return normalized(points[i] - points[from]);
}

static bool isStraight(const std::vector<PointF>& points, double tolerance)
{
    return std::all_of(points.cbegin(), points.cend(), [&](const PointF& point) {
        return pointLineDistance(point, points.front(), points.back()) <= tolerance;
    });
}

static std::vector<int> cornersOf(const std::vector<PointF>& points, double cornerAngle, double reach)
{
    const double cornerCos = std::cos(cornerAngle * M_PI / 180.0);
    const int last = static_cast<int>(points.size()) - 1;

    std::vector<int> corners { 0 };
    double sharpest = 1.0;
    for (int i = 1; i < last; ++i) {
        const double turn = -dot(directionFrom(points, i, -1, reach), directionFrom(points, i, 1, reach));
        if (turn >= cornerCos) {
            continue;
        }
        // All the points around a corner see it: the sharpest of them is the corner
        const bool isSameCorner = corners.size() > 1 && length(points[i] - points[corners.back()]) < 2.0 * reach;
        if (!isSameCorner) {
            corners.push_back(i);
            sharpest = turn;
        } else if (turn < sharpest) {
            corners.back() = i;
            sharpest = turn;
        }
    }
    corners.push_back(last);
    return corners;
}

CurveFitting::Segments CurveFitting::fitOpen(const std::vector<PointF>& points, const Params& params)
{
    std::vector<PointF> stroke;
    for (const PointF& point : points) {
        if (stroke.empty() || length(point - stroke.back()) > 1e-9) {
            stroke.push_back(point);
        }
    }
    if (stroke.size() < 2) {
        return {};
    }

    const double reach = 4.0 * params.tolerance;
    const double errorSq = params.tolerance * params.tolerance;
    const std::vector<int> corners = cornersOf(stroke, params.cornerAngle, reach);

    Segments segments;
    for (size_t i = 1; i < corners.size(); ++i) {
        const std::vector<PointF> section(stroke.begin() + corners[i - 1], stroke.begin() + corners[i] + 1);
        const int last = static_cast<int>(section.size()) - 1;
        if (isStraight(section, params.tolerance)) {
            segments.push_back({ true, { section.front(), PointF(), PointF(), section.back() } });
            continue;
        }
        fitCubicRecurse(section, 0, last, directionFrom(section, 0, 1, reach), directionFrom(section, last, -1, reach),
                        errorSq, segments, 0);
    }
    return segments;
}

PainterPath CurveFitting::toPath(const Segments& segments, bool isClosed)
{
    PainterPath path;
    if (segments.empty()) {
        return path;
    }

    path.moveTo(segments.front().points[0]);
    for (const Segment& segment : segments) {
        if (segment.isLine) {
            path.lineTo(segment.points[3]);
        } else {
            path.cubicTo(segment.points[1], segment.points[2], segment.points[3]);
        }
    }
    if (isClosed) {
        path.closeSubpath();
    }
    return path;
}
