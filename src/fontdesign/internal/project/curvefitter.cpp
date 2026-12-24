/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited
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
#include "curvefitter.h"

#include <cmath>

#include "draw/utils/curvefitting.h"

#include "outlinegeometry.h"

using namespace mu::fontdesign;
using namespace muse;
using namespace muse::draw;

namespace {
double dot(const PointF& a, const PointF& b)
{
    return a.x() * b.x() + a.y() * b.y();
}

PointF normalized(const PointF& v)
{
    const double len = std::hypot(v.x(), v.y());
    return len > 1e-12 ? PointF(v.x() / len, v.y() / len) : PointF(0.0, 0.0);
}
}

GlyphOutline::Contour CurveFitter::refitContour(const GlyphOutline::Contour& contour, double upem)
{
    const double scale = upem > 0 ? upem / 1000.0 : 1.0;
    const CurveFitting::Params params { 0.25 * scale, 0.75 * scale, 30.0 };

    //! 展平为折线环（布尔结果基本已是直线段；兜底也处理残留曲线）
    const std::vector<PointF> ring = outlinegeom::sampleContour(contour);
    if (ring.size() < 4) {
        return contour;
    }

    const CurveFitting::Segments segments = CurveFitting::fitClosed(ring, params);
    if (segments.empty()) {
        return contour;
    }

    //! 组装轮廓：接点 on-curve；切线连续处标 smooth
    GlyphOutline::Contour result;
    const int segCount = static_cast<int>(segments.size());
    for (int s = 0; s < segCount; ++s) {
        const CurveFitting::Segment& seg = segments[s];
        const CurveFitting::Segment& prev = segments[(s - 1 + segCount) % segCount];

        GlyphOutline::Point on(seg.points[0], GlyphOutline::PointType::OnCurve);
        //! smooth：入方向与出方向共线
        const PointF inDir = normalized(prev.isLine ? prev.points[3] - prev.points[0] : prev.points[3] - prev.points[2]);
        const PointF outDir = normalized(seg.isLine ? seg.points[3] - seg.points[0] : seg.points[1] - seg.points[0]);
        on.smooth = dot(inDir, outDir) > 0.985;
        result.points.push_back(on);

        if (!seg.isLine) {
            result.points.emplace_back(seg.points[1], GlyphOutline::PointType::Control);
            result.points.emplace_back(seg.points[2], GlyphOutline::PointType::Control);
        }
    }
    return result;
}

GlyphOutline CurveFitter::refit(const GlyphOutline& flattened, double upem)
{
    GlyphOutline result;
    for (const GlyphOutline::Contour& contour : flattened.contours()) {
        GlyphOutline::Contour fitted = refitContour(contour, upem);
        if (!fitted.points.empty()) {
            result.contours().push_back(fitted);
        }
    }
    return result;
}
