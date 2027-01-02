/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2023 MuseScore Limited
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
#include "slurtielayout.h"

#include <algorithm>
#include <array>
#include <cmath>

#include "iengravingfont.h"

#include "dom/slur.h"
#include "dom/chord.h"
#include "dom/score.h"
#include "dom/system.h"
#include "dom/staff.h"
#include "dom/stafftype.h"
#include "dom/ledgerline.h"
#include "dom/note.h"
#include "dom/hook.h"
#include "dom/stem.h"
#include "dom/tremolotwochord.h"
#include "dom/tie.h"
#include "dom/engravingitem.h"
#include "dom/measure.h"
#include "dom/guitarbend.h"
#include "dom/laissezvib.h"
#include "dom/parenthesis.h"
#include "dom/partialtie.h"

#include "tlayout.h"
#include "chordlayout.h"
#include "stemlayout.h"
#include "tremololayout.h"

#include "draw/types/transform.h"

using namespace muse::draw;
using namespace mu::engraving;
using namespace mu::engraving::rendering::score;

namespace {
struct SlurCubicChainSegment
{
    PointF start;
    PointF c1;
    PointF c2;
    PointF end;
};

struct SlurSamplePoint
{
    PointF point;
    PointF tangent;
    double arcLength = 0.0;
};

constexpr int kCubicSamplesPerSegment = 32;

double slurAngleFromEndpoints(const PointF& start, const PointF& end)
{
    double angle = std::atan2(end.y() - start.y(), end.x() - start.x());
    if (angle > M_PI_2) {
        angle -= M_PI;
    } else if (angle < -M_PI_2) {
        angle += M_PI;
    }
    return angle;
}

PointF cubicPointAt(const SlurCubicChainSegment& segment, double t)
{
    const double r = 1.0 - t;
    const PointF b123 = r * (r * segment.start + t * segment.c1) + t * (r * segment.c1 + t * segment.c2);
    const PointF b234 = r * (r * segment.c1 + t * segment.c2) + t * (r * segment.c2 + t * segment.end);
    return r * b123 + t * b234;
}

PointF cubicDerivativeAt(const SlurCubicChainSegment& segment, double t)
{
    const double r = 1.0 - t;
    return 3.0 * r * r * (segment.c1 - segment.start)
           + 6.0 * r * t * (segment.c2 - segment.c1)
           + 3.0 * t * t * (segment.end - segment.c2);
}

std::vector<SlurSamplePoint> sampleCubicChain(const std::vector<SlurCubicChainSegment>& chain)
{
    std::vector<SlurSamplePoint> samples;
    // Dense, fixed-rate pass per segment (independent of knot/segment count) so
    // the arc-length resampling that follows always has enough source points.
    samples.reserve((chain.size() * kCubicSamplesPerSegment) + 1);

    double accumulatedLength = 0.0;
    PointF previousPoint;
    bool hasPreviousPoint = false;

    for (size_t segmentIdx = 0; segmentIdx < chain.size(); ++segmentIdx) {
        const SlurCubicChainSegment& segment = chain[segmentIdx];
        for (int i = 0; i <= kCubicSamplesPerSegment; ++i) {
            if (segmentIdx > 0 && i == 0) {
                continue;
            }

            const double t = double(i) / double(kCubicSamplesPerSegment);
            const PointF point = cubicPointAt(segment, t);
            const PointF tangent = cubicDerivativeAt(segment, t);

            if (hasPreviousPoint) {
                accumulatedLength += std::hypot(point.x() - previousPoint.x(), point.y() - previousPoint.y());
            } else {
                hasPreviousPoint = true;
            }
            previousPoint = point;

            samples.push_back({ point, tangent, accumulatedLength });
        }
    }

    return samples;
}

// Resample a dense cubic-chain sampling to `count` points spaced evenly along
// the arc length, interpolating position and tangent. Endpoints are preserved
// exactly. This keeps the outline offset and the thickness profile uniform no
// matter how fast individual cubic segments move.
std::vector<SlurSamplePoint> resampleByArcLength(const std::vector<SlurSamplePoint>& dense, double totalLength, int count)
{
    if (dense.size() < 2 || count < 1) {
        return dense;
    }

    std::vector<SlurSamplePoint> out;
    out.reserve(size_t(count) + 1);
    out.push_back(dense.front());

    size_t j = 1;
    for (int k = 1; k < count; ++k) {
        const double targetLen = totalLength * double(k) / double(count);
        while (j < dense.size() && dense[j].arcLength < targetLen) {
            ++j;
        }
        if (j >= dense.size()) {
            break;
        }
        const SlurSamplePoint& a = dense[j - 1];
        const SlurSamplePoint& b = dense[j];
        const double span = b.arcLength - a.arcLength;
        const double u = span > 1e-9 ? (targetLen - a.arcLength) / span : 0.0;
        out.push_back({ a.point + (b.point - a.point) * u,
                        a.tangent + (b.tangent - a.tangent) * u,
                        targetLen });
    }

    out.push_back(dense.back());
    return out;
}

double slurThicknessAt(const SlurSegment* slurSeg, double totalLength, double arcLength)
{
    const double t = std::clamp(arcLength / std::max(totalLength, 1e-6), 0.0, 1.0);
    // Smooth bell profile: full thickness at the centre, tapering to zero at the
    // tips with continuous slope (sin^2 is C-infinity). The previous triangular
    // envelope (1 - 2*|0.5 - t|) had a slope discontinuity at the mid-point that
    // showed up as a bulge/kink at the slur apex.
    const double s = std::sin(M_PI * t);
    const double envelope = s * s;
    return envelope * 2.0 * slurSeg->ldata()->midThickness();
}

void splitCubic(const SlurCubicChainSegment& segment, double t, SlurCubicChainSegment& left, SlurCubicChainSegment& right)
{
    const double r = 1.0 - t;
    const PointF p01 = r * segment.start + t * segment.c1;
    const PointF p12 = r * segment.c1 + t * segment.c2;
    const PointF p23 = r * segment.c2 + t * segment.end;
    const PointF p012 = r * p01 + t * p12;
    const PointF p123 = r * p12 + t * p23;
    const PointF mid = r * p012 + t * p123;
    left = { segment.start, p01, p012, mid };
    right = { mid, p123, p23, segment.end };
}

// Equal-parameter de Casteljau split of one cubic into knotCount+1 cubics. The
// concatenated chain is the original curve, so unedited multi-bezier slurs stay
// C-infinity at the knots instead of approximating a parabola with short handles.
std::vector<SlurCubicChainSegment> subdivideCubic(const SlurCubicChainSegment& cubic, int knotCount)
{
    std::vector<SlurCubicChainSegment> segments;
    segments.reserve(size_t(knotCount + 1));
    SlurCubicChainSegment remaining = cubic;
    for (int i = 0; i < knotCount; ++i) {
        SlurCubicChainSegment left;
        SlurCubicChainSegment right;
        splitCubic(remaining, 1.0 / double(knotCount + 1 - i), left, right);
        segments.push_back(left);
        remaining = right;
    }
    segments.push_back(remaining);
    return segments;
}

void makeHandlesCollinear(PointF& inHandle, PointF& outHandle, const PointF& knot, const PointF& fallbackTangent)
{
    PointF inVector = inHandle - knot;
    PointF outVector = outHandle - knot;
    double inLen = std::hypot(inVector.x(), inVector.y());
    double outLen = std::hypot(outVector.x(), outVector.y());
    PointF axis;
    if (outLen > 1e-6) {
        axis = outVector / outLen;
    } else if (inLen > 1e-6) {
        axis = -inVector / inLen;
    } else {
        const double fallbackLen = std::hypot(fallbackTangent.x(), fallbackTangent.y());
        axis = fallbackLen > 1e-6 ? (fallbackTangent / fallbackLen) : PointF(1.0, 0.0);
        inLen = fallbackLen;
        outLen = fallbackLen;
    }

    inHandle = knot - axis * inLen;
    outHandle = knot + axis * outLen;
}

double lensHalfThicknessAt(double t, double midThickness)
{
    const double s = std::clamp(t, 0.0, 1.0);
    return 3.0 * s * (1.0 - s) * midThickness;
}

// Half of the thickness a solid slur or tie keeps at its ends. It is built into the outline instead of being
// drawn with a pen: PDF viewers widen thin strokes to at least one device pixel when zoomed out, which makes a
// stroked outline look heavy and lose its taper, while a fill keeps its true proportions.
double solidEndHalfWidth(const SlurTieSegment* segment)
{
    const Staff* staff = segment->staff();
    const double mag = staff ? staff->staffMag(segment->slurTie()->tick()) : 1.0;
    return 0.5 * segment->endWidth() * mag;
}

// Unit normal of the direction from -> to, on the negative y side, where the "- thickness" edge of a lens lies
PointF lensEndNormal(const PointF& from, const PointF& to)
{
    const PointF d = to - from;
    const double len = std::hypot(d.x(), d.y());
    if (len < 1e-9) {
        return PointF(0.0, -1.0);
    }
    const PointF normal(d.y() / len, -d.x() / len);
    return normal.y() > 0.0 ? -normal : normal;
}

// Semicircular cap from `from` to `to` (opposite points across their midpoint), bulging in the
// direction of `outwardHint` perpendicular to the chord `from -> to`. Built from two quarter-circle
// cubic Beziers so the cap joins both edges tangentially.
void appendRoundCap(PainterPath& path, const PointF& from, const PointF& to, const PointF& outwardHint)
{
    const PointF center = 0.5 * (from + to);
    const PointF radial = from - center;
    const double radius = std::hypot(radial.x(), radial.y());
    if (radius < 1e-9) {
        path.lineTo(to);
        return;
    }

    // Remove any component along `radial` so the cap stays a true semicircle tangent to the edges.
    const PointF radialUnit = radial / radius;
    const double proj = outwardHint.x() * radialUnit.x() + outwardHint.y() * radialUnit.y();
    const PointF orthoOut = outwardHint - radialUnit * proj;
    const double outLen = std::hypot(orthoOut.x(), orthoOut.y());
    if (outLen < 1e-9) {
        path.lineTo(to);
        return;
    }

    constexpr double QUARTER_CIRCLE_KAPPA = 0.5522847498307933984; // 4 * (sqrt(2) - 1) / 3
    const PointF outVec = (orthoOut / outLen) * radius;
    const PointF apex = center + outVec;

    path.cubicTo(from + outVec * QUARTER_CIRCLE_KAPPA, apex + radial * QUARTER_CIRCLE_KAPPA, apex);
    path.cubicTo(apex - radial * QUARTER_CIRCLE_KAPPA, to + outVec * QUARTER_CIRCLE_KAPPA, to);
}

// Closed two-cubic lens between start and end, widened by endHalfWidth on each side and closed at both
// ends either square to the curve (FLAT) or with half-circle caps (ROUND), to be filled without a pen.
PainterPath buildSolidLensPath(const PointF& start, const PointF& c1, const PointF& c2, const PointF& end,
                               const PointF& thickness, double endHalfWidth,
                               SlurTieEndStyle endStyle = SlurTieEndStyle::FLAT)
{
    const PointF startOffset = lensEndNormal(start, c1) * endHalfWidth;
    const PointF endOffset = lensEndNormal(c2, end) * endHalfWidth;
    const PointF widened = thickness + PointF(0.0, endHalfWidth);

    PainterPath path;
    path.setFillRule(PainterPath::FillRule::WindingFill);
    path.moveTo(start + startOffset);
    path.cubicTo(c1 - widened, c2 - widened, end + endOffset);
    if (endStyle == SlurTieEndStyle::ROUND) {
        appendRoundCap(path, end + endOffset, end - endOffset, end - c2);
    } else {
        path.lineTo(end - endOffset);
    }
    path.cubicTo(c2 + widened, c1 + widened, start - startOffset);
    if (endStyle == SlurTieEndStyle::ROUND) {
        appendRoundCap(path, start - startOffset, start + startOffset, start - c1);
    }
    path.closeSubpath();
    return path;
}

struct TieCurveShape
{
    double shoulderHeight = 0.0;
    double controlDistance = 0.0;
};

struct ReferenceSpanSample
{
    double span = 0.0;
    double value = 0.0;
};

// Piecewise linear evaluation through the three (span, value) samples sorted by span.
// Equal spans collapse so the later entry wins without dividing by zero. Shorter than the
// shortest span scales proportionally to length; longer than the longest keeps the last slope.
double evaluateReferenceSpans(double lengthSp, std::array<ReferenceSpanSample, 3> samples)
{
    if (lengthSp <= 0.0) {
        return 0.0;
    }

    std::stable_sort(samples.begin(), samples.end(), [](const ReferenceSpanSample& a, const ReferenceSpanSample& b) {
        return a.span < b.span;
    });

    std::array<ReferenceSpanSample, 3> unique {};
    size_t count = 0;
    for (const ReferenceSpanSample& sample : samples) {
        if (count > 0 && std::abs(sample.span - unique[count - 1].span) <= 1e-9) {
            unique[count - 1] = sample;
        } else {
            unique[count++] = sample;
        }
    }

    if (count == 1 || lengthSp <= unique[0].span) {
        return unique[0].span > 1e-9 ? unique[0].value * (lengthSp / unique[0].span) : unique[0].value;
    }

    size_t piece = count - 2;
    for (size_t i = 0; i + 1 < count; ++i) {
        if (lengthSp <= unique[i + 1].span) {
            piece = i;
            break;
        }
    }

    const ReferenceSpanSample& a = unique[piece];
    const ReferenceSpanSample& b = unique[piece + 1];
    const double t = (lengthSp - a.span) / (b.span - a.span);
    return a.value + t * (b.value - a.value);
}

TieCurveShape tieCurveByFormula(const TieSegment* tieSeg, double tieWidth, double tieLengthInSp)
{
    const double spatium = tieSeg->spatium();
    const MStyle& style = tieSeg->style();
    const double minShoulderHeight = tieSeg->minShoulderHeight();
    const double maxShoulderHeight = std::max(minShoulderHeight, tieSeg->maxShoulderHeight());
    const double shoulderHeightFactor = style.styleD(Sid::tieShoulderHeightFactor);
    const double shoulderHeightRefLength = style.styleS(Sid::tieShoulderHeightReferenceLength).val();

    double shoulderH = minShoulderHeight
                       + spatium * shoulderHeightFactor * std::sqrt(std::abs(tieLengthInSp - shoulderHeightRefLength));
    shoulderH = std::clamp(shoulderH, minShoulderHeight, maxShoulderHeight);

    const double controlDistance = tieWidth * style.styleD(Sid::tieShoulderWidth);
    return { shoulderH, controlDistance };
}

TieCurveShape tieCurveByReferenceSpans(const TieSegment* tieSeg, double tieWidth, double tieLengthInSp)
{
    const double spatium = tieSeg->spatium();
    const MStyle& style = tieSeg->style();
    const double minShoulderHeight = tieSeg->minShoulderHeight();
    const double maxShoulderHeight = std::max(minShoulderHeight, tieSeg->maxShoulderHeight());

    const double shortSpan = style.styleS(Sid::tieShortSpan).val();
    const double mediumSpan = style.styleS(Sid::tieMediumSpan).val();
    const double longSpan = style.styleS(Sid::tieLongSpan).val();

    const double heightSp = evaluateReferenceSpans(tieLengthInSp, { {
        { shortSpan, style.styleS(Sid::tieShortHeight).val() },
        { mediumSpan, style.styleS(Sid::tieMediumHeight).val() },
        { longSpan, style.styleS(Sid::tieLongHeight).val() },
    } });
    const double distanceSp = evaluateReferenceSpans(tieLengthInSp, { {
        { shortSpan, style.styleS(Sid::tieShortControlDistance).val() },
        { mediumSpan, style.styleS(Sid::tieMediumControlDistance).val() },
        { longSpan, style.styleS(Sid::tieLongControlDistance).val() },
    } });

    const double shoulderH = std::clamp(heightSp * spatium, minShoulderHeight, maxShoulderHeight);
    const double controlDistance = std::clamp(distanceSp * spatium, 0.0, std::max(0.0, tieWidth));
    return { shoulderH, controlDistance };
}

TieCurveShape computeTieCurveShape(const TieSegment* tieSeg, double tieWidth, double tieLengthInSp)
{
    if (tieSeg->style().styleB(Sid::tieCurveByReferenceSpans)) {
        return tieCurveByReferenceSpans(tieSeg, tieWidth, tieLengthInSp);
    }
    return tieCurveByFormula(tieSeg, tieWidth, tieLengthInSp);
}

PointF unitNormalFromTangent(const PointF& tangent, PointF& previousNormal, bool& hasPrevious)
{
    const double length = std::hypot(tangent.x(), tangent.y());
    const PointF unit = length > 1e-6 ? (tangent / length) : PointF(1.0, 0.0);
    PointF normal(-unit.y(), unit.x());
    if (hasPrevious && (normal.x() * previousNormal.x() + normal.y() * previousNormal.y()) < 0.0) {
        normal = -normal;
    }
    previousNormal = normal;
    hasPrevious = true;
    return normal;
}

void appendCatmullRom(PainterPath& path, const std::vector<PointF>& points, bool reverse)
{
    const int count = int(points.size());
    if (count < 2) {
        return;
    }

    const auto pointAt = [count, reverse, &points](int idx) -> PointF {
        return reverse ? points[size_t(count - 1 - idx)] : points[size_t(idx)];
    };

    for (int i = 0; i < count - 1; ++i) {
        const PointF p0 = pointAt(std::max(i - 1, 0));
        const PointF p1 = pointAt(i);
        const PointF p2 = pointAt(i + 1);
        const PointF p3 = pointAt(std::min(i + 2, count - 1));
        path.cubicTo(p1 + (p2 - p0) / 6.0, p2 - (p3 - p1) / 6.0, p2);
    }
}

// Offset every arc-length sample along its centerline normal. Knot-only offsets
// collapse on Z-curves, where a cubic's normal rotates a lot between joints.
// The envelope keeps endHalfWidth on each side at the tips and is closed there, to be filled without a pen.
PainterPath buildSolidWithEnvelope(const std::vector<SlurSamplePoint>& denseSamples,
                                   double totalLength, double midThickness, double endHalfWidth, double spatium,
                                   SlurTieEndStyle endStyle = SlurTieEndStyle::FLAT)
{
    PainterPath path;
    if (denseSamples.size() < 2) {
        return path;
    }

    int sampleCount = int(std::round(16.0 * totalLength / std::max(spatium, 1e-6)));
    sampleCount = std::clamp(sampleCount, 96, 256);
    const std::vector<SlurSamplePoint> samples = resampleByArcLength(denseSamples, totalLength, sampleCount);
    if (samples.size() < 2) {
        return path;
    }

    std::vector<PointF> upper;
    std::vector<PointF> lower;
    upper.reserve(samples.size());
    lower.reserve(samples.size());

    PointF previousNormal;
    bool hasPreviousNormal = false;
    for (size_t i = 0; i < samples.size(); ++i) {
        PointF tangent;
        if (i == 0) {
            tangent = samples[1].point - samples[0].point;
        } else if (i + 1 == samples.size()) {
            tangent = samples[i].point - samples[i - 1].point;
        } else {
            tangent = samples[i + 1].point - samples[i - 1].point;
        }

        const PointF normal = unitNormalFromTangent(tangent, previousNormal, hasPreviousNormal);
        const double s = samples[i].arcLength / std::max(totalLength, 1e-6);
        const double half = lensHalfThicknessAt(s, midThickness) + endHalfWidth;
        upper.push_back(samples[i].point - normal * half);
        lower.push_back(samples[i].point + normal * half);
    }

    path.setFillRule(PainterPath::FillRule::WindingFill);
    path.moveTo(upper.front());
    appendCatmullRom(path, upper, false);
    if (endStyle == SlurTieEndStyle::ROUND) {
        appendRoundCap(path, upper.back(), lower.back(), samples.back().point - samples[samples.size() - 2].point);
    } else {
        path.lineTo(lower.back());
    }
    appendCatmullRom(path, lower, true);
    if (endStyle == SlurTieEndStyle::ROUND) {
        appendRoundCap(path, lower.front(), upper.front(), samples.front().point - samples[1].point);
    }
    path.closeSubpath();
    return path;
}

PainterPath buildOpenMultiBezierPath(const std::vector<SlurCubicChainSegment>& chain)
{
    PainterPath path;
    path.moveTo(PointF());
    for (const SlurCubicChainSegment& segment : chain) {
        path.cubicTo(segment.c1, segment.c2, segment.end);
    }
    return path;
}

Shape buildMultiBezierShape(const SlurSegment* slurSeg, const std::vector<SlurSamplePoint>& samples,
                            const Transform& toSystemCoordinates, double totalLength)
{
    Shape shape(Shape::Type::Composite);
    for (size_t i = 1; i < samples.size(); ++i) {
        const PointF pStart = toSystemCoordinates.map(samples[i - 1].point);
        const PointF pEnd = toSystemCoordinates.map(samples[i].point);
        RectF rect(pStart, pEnd);
        rect = rect.normalized();

        const double thickness = std::max(slurThicknessAt(slurSeg, totalLength, samples[i - 1].arcLength),
                                          slurThicknessAt(slurSeg, totalLength, samples[i].arcLength));
        if (rect.width() < thickness) {
            const double adjust = (thickness - rect.width()) * 0.5;
            rect.adjust(-adjust, 0.0, adjust, 0.0);
        }
        if (rect.height() < thickness) {
            const double adjust = (thickness - rect.height()) * 0.5;
            rect.adjust(0.0, -adjust, 0.0, adjust);
        }

        shape.add(rect, slurSeg);
    }

    return shape;
}

bool computeMultiBezierPath(SlurSegment* slurSeg, const PointF& p2, const PointF& baseBezier1,
                            const PointF& baseBezier2,
                            const Transform& rotate, const Transform& toSystemCoordinates)
{
    const bool isFlatCurve = slurSeg->useFlatCurve();
    slurSeg->ensureMultiBezierKnotData();
    const int knotCount = slurSeg->multiBezierKnotCount();
    auto& knotData = slurSeg->multiBezierKnotData();
    if (knotCount <= 0 || int(knotData.size()) != knotCount) {
        return false;
    }

    const double c = p2.x();
    const double arcY = 0.5 * (baseBezier1.y() + baseBezier2.y());
    const double tangentLen = c / double(knotCount + 1) * slurSeg->style().styleD(Sid::slurFlatCurveHandleRatio);

    std::vector<PointF> knotPoints(knotCount);
    std::vector<PointF> inHandlePoints(knotCount);
    std::vector<PointF> outHandlePoints(knotCount);

    std::vector<SlurCubicChainSegment> defaultCubicSegments;
    if (!isFlatCurve) {
        defaultCubicSegments = subdivideCubic({ PointF(), baseBezier1, baseBezier2, p2 }, knotCount);
    }

    for (int i = 0; i < knotCount; ++i) {
        PointF defaultKnot;
        PointF defaultIn;
        PointF defaultOut;
        PointF fallbackTangent;

        if (isFlatCurve) {
            const double t = double(i + 1) / double(knotCount + 1);
            defaultKnot = PointF(c * t, arcY);

            const double previousT = (i == 0) ? 0.0 : double(i) / double(knotCount + 1);
            const double nextT = (i + 1 == knotCount) ? 1.0 : double(i + 2) / double(knotCount + 1);
            const PointF previousPoint(c * previousT, arcY);
            const PointF nextPoint(c * nextT, arcY);
            PointF axis = nextPoint - previousPoint;
            const double axisLen = std::hypot(axis.x(), axis.y());
            axis = axisLen > 1e-6 ? (axis / axisLen) : PointF(1.0, 0.0);
            fallbackTangent = axis * tangentLen;
            defaultIn = defaultKnot - fallbackTangent;
            defaultOut = defaultKnot + fallbackTangent;
        } else {
            defaultKnot = defaultCubicSegments[size_t(i)].end;
            defaultIn = defaultCubicSegments[size_t(i)].c2;
            defaultOut = defaultCubicSegments[size_t(i + 1)].c1;
            fallbackTangent = defaultOut - defaultKnot;
        }

        knotPoints[i] = defaultKnot + rotate.map(knotData[i].knot.off);
        inHandlePoints[i] = defaultIn + rotate.map(knotData[i].inHandle.off);
        outHandlePoints[i] = defaultOut + rotate.map(knotData[i].outHandle.off);
        makeHandlesCollinear(inHandlePoints[i], outHandlePoints[i], knotPoints[i], fallbackTangent);

        knotData[i].knot.p = toSystemCoordinates.map(knotPoints[i]) - knotData[i].knot.off;
        knotData[i].inHandle.p = toSystemCoordinates.map(inHandlePoints[i]) - knotData[i].inHandle.off;
        knotData[i].outHandle.p = toSystemCoordinates.map(outHandlePoints[i]) - knotData[i].outHandle.off;
    }

    if (isFlatCurve && knotCount >= 2) {
        PointF middleVector = knotPoints[1] - knotPoints[0];
        const double middleLen = std::hypot(middleVector.x(), middleVector.y());
        middleVector = middleLen > 1e-6 ? (middleVector / middleLen) : PointF(1.0, 0.0);

        const auto projectedLen = [middleVector](const PointF& value) -> double {
            return std::abs(value.x() * middleVector.x() + value.y() * middleVector.y());
        };

        const double defaultMiddleLen = std::max(0.01, tangentLen * 0.6);
        const double knot1Len = std::max({ defaultMiddleLen,
                                           projectedLen(inHandlePoints[0] - knotPoints[0]),
                                           projectedLen(outHandlePoints[0] - knotPoints[0]) });
        const double knot2Len = std::max({ defaultMiddleLen,
                                           projectedLen(inHandlePoints[1] - knotPoints[1]),
                                           projectedLen(outHandlePoints[1] - knotPoints[1]) });

        inHandlePoints[0] = knotPoints[0] - middleVector * knot1Len;
        outHandlePoints[0] = knotPoints[0] + middleVector * knot1Len;
        inHandlePoints[1] = knotPoints[1] - middleVector * knot2Len;
        outHandlePoints[1] = knotPoints[1] + middleVector * knot2Len;

        for (int i = 0; i < knotCount; ++i) {
            knotData[i].knot.p = toSystemCoordinates.map(knotPoints[i]) - knotData[i].knot.off;
            knotData[i].inHandle.p = toSystemCoordinates.map(inHandlePoints[i]) - knotData[i].inHandle.off;
            knotData[i].outHandle.p = toSystemCoordinates.map(outHandlePoints[i]) - knotData[i].outHandle.off;
        }
    }

    PointF startHandle;
    PointF endHandle;
    if (isFlatCurve && !knotPoints.empty()) {
        PointF startAxis = knotPoints.front();
        const double startAxisLen = std::hypot(startAxis.x(), startAxis.y());
        startAxis = startAxisLen > 1e-6 ? (startAxis / startAxisLen) : PointF(1.0, 0.0);

        PointF endAxis = p2 - knotPoints.back();
        const double endAxisLen = std::hypot(endAxis.x(), endAxis.y());
        endAxis = endAxisLen > 1e-6 ? (endAxis / endAxisLen) : PointF(1.0, 0.0);

        startHandle = startAxis * tangentLen + rotate.map(slurSeg->ups(Grip::BEZIER1).off);
        endHandle = p2 - endAxis * tangentLen + rotate.map(slurSeg->ups(Grip::BEZIER2).off);
    } else {
        startHandle = defaultCubicSegments.front().c1 + rotate.map(slurSeg->ups(Grip::BEZIER1).off);
        endHandle = defaultCubicSegments.back().c2 + rotate.map(slurSeg->ups(Grip::BEZIER2).off);
    }

    slurSeg->ups(Grip::BEZIER1).p = toSystemCoordinates.map(startHandle) - slurSeg->ups(Grip::BEZIER1).off;
    slurSeg->ups(Grip::BEZIER2).p = toSystemCoordinates.map(endHandle) - slurSeg->ups(Grip::BEZIER2).off;

    std::vector<SlurCubicChainSegment> chain;
    chain.reserve(size_t(knotCount + 1));

    PointF segmentStart = PointF();
    for (int i = 0; i <= knotCount; ++i) {
        const PointF segmentEnd = (i < knotCount) ? knotPoints[i] : p2;
        const PointF c1 = (i == 0) ? startHandle : outHandlePoints[i - 1];
        const PointF c2 = (i == knotCount) ? endHandle : inHandlePoints[i];
        chain.push_back({ segmentStart, c1, c2, segmentEnd });
        segmentStart = segmentEnd;
    }

    const std::vector<SlurSamplePoint> denseSamples = sampleCubicChain(chain);
    if (denseSamples.size() < 2) {
        return false;
    }

    const double totalLength = std::max(denseSamples.back().arcLength, 1e-6);
    int sampleCount = int(std::round(3.0 * totalLength / std::max(slurSeg->spatium(), 1e-6)));
    sampleCount = std::clamp(sampleCount, 24, 96);
    const std::vector<SlurSamplePoint> samples = resampleByArcLength(denseSamples, totalLength, sampleCount);
    if (samples.size() < 2) {
        return false;
    }

    const bool solidStyle = slurSeg->slur()->styleType() == SlurStyleType::Solid;
    const SlurTieEndStyle endStyle = SlurTieEndStyle(slurSeg->style().styleI(Sid::slurEndStyle));
    PainterPath path = solidStyle
                       ? buildSolidWithEnvelope(denseSamples, totalLength, slurSeg->ldata()->midThickness(),
                                                solidEndHalfWidth(slurSeg), slurSeg->spatium(), endStyle)
                       : buildOpenMultiBezierPath(chain);
    path = toSystemCoordinates.map(path);
    slurSeg->mutldata()->path.set_value(path);

    const double halfArcLength = totalLength * 0.5;
    size_t midIndex = 0;
    while (midIndex + 1 < samples.size() && samples[midIndex].arcLength < halfArcLength) {
        ++midIndex;
    }

    const PointF dragPoint = isFlatCurve ? (0.5 * p2) : samples[midIndex].point;
    PointF shoulderPoint = dragPoint;
    if (!knotPoints.empty()) {
        if (isFlatCurve && knotPoints.size() >= 2) {
            shoulderPoint = 0.5 * (knotPoints[0] + knotPoints[1]);
        } else {
            shoulderPoint = knotPoints[size_t(knotCount / 2)];
        }
    }
    slurSeg->ups(Grip::DRAG).p = toSystemCoordinates.map(dragPoint);
    slurSeg->ups(Grip::SHOULDER).p = toSystemCoordinates.map(shoulderPoint);

    slurSeg->mutldata()->setShape(buildMultiBezierShape(slurSeg, samples, toSystemCoordinates, totalLength));
    return true;
}
}

static double systemEndBarlineX(const System* system)
{
    // Not upstream's rule: see MasterScore::officialCompat
    if (system->score()->officialCompat() || !system->score()->style().styleB(Sid::slurTieExtendToSystemEndBarline)) {
        return system->endingXForOpenEndedLines();
    }

    // a slur/tie continuing on the next system ends flush with the last barline
    // of this system, not lineEndToBarlineDistance before it
    const Measure* lastMeas = system->lastMeasure();
    Segment* barlineSeg = lastMeas ? lastMeas->last() : nullptr;
    while (barlineSeg && !barlineSeg->isType(SegmentType::BarLineType)) {
        barlineSeg = barlineSeg->prevEnabled();
    }
    if (!barlineSeg) {
        return system->endingXForOpenEndedLines();
    }

    return barlineSeg->x() + lastMeas->x();
}

SpannerSegment* SlurTieLayout::layoutSystem(Slur* item, System* system, LayoutContext& ctx)
{
    const double horizontalTieClearance = ctx.conf().styleS(Sid::slurEndpointTieShiftX).val() * item->spatium();
    const double tieClearance = ctx.conf().styleS(Sid::slurEndpointTieClearance).val() * item->spatium();
    const double continuedSlurOffsetY = item->spatium() * ctx.conf().styleS(Sid::slurContinuedEndOffset).val();
    const double continuedSlurMaxDiff = ctx.conf().styleS(Sid::slurContinuedMaxHeightDiff).val() * item->spatium();
    const double singleChordRise = ctx.conf().styleS(Sid::slurContinuedSingleChordRise).val();
    Fraction stick = system->firstMeasure()->tick();
    Fraction etick = system->lastMeasure()->endTick();

    SlurSegment* slurSegment = toSlurSegment(TLayout::getNextLayoutSystemSegment(item, system, [item](System* parent) {
        return item->newSlurTieSegment(parent);
    }));

    SpannerSegmentType sst;
    if (item->tick() >= stick) {
        //
        // this is the first call to layoutSystem,
        // processing the first line segment
        //
        if (item->track2() == muse::nidx) {
            item->setTrack2(item->track());
        }
        if (item->startCR() == 0 || item->startCR()->measure() == 0) {
            LOGD("Slur::layout(): track %zu-%zu  %p - %p tick %d-%d null start anchor",
                 item->track(), item->track2(), item->startCR(), item->endCR(), item->tick().ticks(), item->tick2().ticks());
            return slurSegment;
        }
        if (item->endCR() == 0) {         // sanity check
            item->setEndElement(item->startCR());
            item->setTick2(item->tick());
        }
        computeUp(item, ctx);
        sst = item->tick2() < etick ? SpannerSegmentType::SINGLE : SpannerSegmentType::BEGIN;
    } else if (item->tick() < stick && item->tick2() >= etick) {
        sst = SpannerSegmentType::MIDDLE;
    } else {
        sst = SpannerSegmentType::END;
    }
    slurSegment->setSpannerSegmentType(sst);

    SlurTiePos sPos;
    slurPos(item, &sPos, ctx);
    PointF p1, p2;
    // adjust for ties
    p1 = sPos.p1;
    p2 = sPos.p2;
    bool constrainLeftAnchor = false;

    const bool incomingPartialSlur = item->isIncoming();
    const bool outgoingPartialSlur = item->isOutgoing();

    // start anchor, either on the start chordrest or at the beginning of the system
    if ((sst == SpannerSegmentType::SINGLE || sst == SpannerSegmentType::BEGIN) && !incomingPartialSlur) {
        Chord* sc = item->startCR()->isChord() ? toChord(item->startCR()) : nullptr;

        // on chord
        if (sc) {
            Tie* tie = (item->up() ? sc->upNote() : sc->downNote())->tieFor();
            PointF endPoint = PointF();
            if (tie && (tie->isInside() || tie->up() != item->up() || tieSegmentShouldBeSkipped(tie))) {
                // there is a tie that starts on this chordrest
                tie = nullptr;
            }
            if (tie && !tie->segmentsEmpty()) {
                endPoint = tie->segmentAt(0)->ups(Grip::START).pos();
            }
            bool adjustedVertically = false;
            if (tie) {
                if (item->up() && tie->up()) {
                    if (endPoint.y() - p1.y() < tieClearance) {
                        p1.ry() = endPoint.y() - tieClearance;
                        adjustedVertically = true;
                    }
                } else if (!item->up() && !tie->up()) {
                    if (p1.y() - endPoint.y() < tieClearance) {
                        p1.ry() = endPoint.y() + tieClearance;
                        adjustedVertically = true;
                    }
                }
            }
            Tie* tieBack = sc->upNote()->tieBack();
            if (!adjustedVertically && tieBack && (!tieBack->isInside() || tieBack->isPartialTie())
                && tieBack->up() == item->up() && !tieSegmentShouldBeSkipped(tieBack)) {
                // there is a tie that ends on this chordrest
                tie = tieBack;
                if (!tie->segmentsEmpty()) {
                    endPoint = tie->segmentAt(static_cast<int>(tie->nsegments()) - 1)->ups(Grip::END).pos();
                    if (std::abs(endPoint.y() - p1.y()) < tieClearance) {
                        p1.rx() += horizontalTieClearance;
                    }
                }
            }
        }
    } else if (sst == SpannerSegmentType::END || sst == SpannerSegmentType::MIDDLE || incomingPartialSlur) {
        // beginning of system
        Measure* measure = item->startCR()->measure();
        ChordRest* firstCr = incomingPartialSlur ? measure->firstChordRest(item->track()) : system->firstChordRest(item->track2());
        const bool sameStaff = firstCr && firstCr->vStaffIdx() == slurSegment->vStaffIdx();
        double y = p1.y();
        if (firstCr && firstCr == item->endCR()) {
            constrainLeftAnchor = true;
        }
        if (firstCr && firstCr->isChord() && sameStaff) {
            Chord* chord = toChord(firstCr);
            Shape chordShape = chord->shape();
            chordShape.removeTypes({ ElementType::ACCIDENTAL });
            y = item->up() ? chordShape.top() : chordShape.bottom();
            bool isAboveStem = chord->stem() && chord->up() == item->up();
            if (!isAboveStem) {
                y += continuedSlurOffsetY * (item->up() ? -1 : 1);
            }
        }

        double segmentX = incomingPartialSlur ? measure->firstNoteRestSegmentX(true) : system->firstNoteRestSegmentX(true);
        p1 = PointF(segmentX, y);

        // adjust for ties at the start of the system
        ChordRest* cr = incomingPartialSlur ? measure->firstChordRest(item->track()) : system->firstChordRest(item->track());
        const bool tieSameStaff = cr && cr->vStaffIdx() == item->staffIdx();
        if (cr && cr->isChord() && cr->tick() >= stick && cr->tick() <= etick && tieSameStaff) {
            Chord* c = toChord(cr);
            Tie* tie = nullptr;
            PointF endPoint;
            Tie* tieBack = c->upNote()->tieBack();
            if (tieBack && (tieBack->isPartialTie() || !tieBack->isInside()) && tieBack->up() == item->up()
                && !tieSegmentShouldBeSkipped(tieBack)) {
                // there is a tie that ends on this chordrest
                if (!tieBack->segmentsEmpty()) { //Checks for spanner segment esxists
                    tie = tieBack;
                    endPoint = tie->backSegment()->ups(Grip::START).pos();
                }
            }
            if (tie) {
                if (tie->isPartialTie()) {
                    p1.rx() = endPoint.rx();
                }
                if (item->up() && tie->up()) {
                    if (endPoint.y() - p1.y() < tieClearance) {
                        p1.ry() = endPoint.y() - tieClearance;
                    }
                } else if (!item->up() && !tie->up()) {
                    if (p1.y() - endPoint.y() < tieClearance) {
                        p1.ry() = endPoint.y() + tieClearance;
                    }
                }
            }
        }
    }

    // end anchor
    if ((sst == SpannerSegmentType::SINGLE || sst == SpannerSegmentType::END) && !outgoingPartialSlur) {
        Chord* ec = item->endCR()->isChord() ? toChord(item->endCR()) : nullptr;

        // on chord
        if (ec) {
            Tie* tie = (item->up() ? ec->upNote() : ec->downNote())->tieBack();
            PointF endPoint;
            if (tie && (tie->isInside() || tie->up() != item->up() || tieSegmentShouldBeSkipped(tie))) {
                tie = nullptr;
            }
            bool adjustedVertically = false;
            if (tie && !tie->segmentsEmpty()) {
                endPoint = tie->segmentAt(0)->ups(Grip::END).pos();
                if (item->up() && tie->up()) {
                    if (endPoint.y() - p2.y() < tieClearance) {
                        p2.ry() = endPoint.y() - tieClearance;
                        adjustedVertically = true;
                    }
                } else if (!item->up() && !tie->up()) {
                    if (p2.y() - endPoint.y() < tieClearance) {
                        p2.ry() = endPoint.y() + tieClearance;
                        adjustedVertically = true;
                    }
                }
            }
            Tie* tieFor = ec->upNote()->tieFor();
            if (!adjustedVertically && tieFor && (tieFor->isPartialTie() || !tieFor->isInside()) && tieFor->up() == item->up()
                && !tieSegmentShouldBeSkipped(tieFor)) {
                // there is a tie that starts on this chordrest
                if (!tieFor->segmentsEmpty() && std::abs(tieFor->frontSegment()->ups(Grip::START).pos().y() - p2.y()) < tieClearance) {
                    p2.rx() -= horizontalTieClearance;
                }
            }
        }
    } else {
        // at end of system
        Measure* measure = item->endCR()->measure();
        ChordRest* lastCr = outgoingPartialSlur ? measure->lastChordRest(item->track()) : system->lastChordRest(item->track());
        double y = p1.y();
        const bool sameStaff = lastCr && lastCr->vStaffIdx() == slurSegment->vStaffIdx();
        if (lastCr && lastCr == item->startCR()) {
            y += singleChordRise * item->spatium() * (item->up() ? -1 : 1);
        } else if (lastCr && lastCr->isChord() && sameStaff) {
            Chord* chord = toChord(lastCr);
            Shape chordShape = chord->shape();
            chordShape.removeTypes({ ElementType::ACCIDENTAL });
            y = item->up() ? chordShape.top() : chordShape.bottom();
            bool isAboveStem = chord->stem() && chord->up() == item->up();
            if (!isAboveStem) {
                y += continuedSlurOffsetY * (item->up() ? -1 : 1);
            }
            double diff = item->up() ? y - p1.y() : p1.y() - y;
            if (diff > continuedSlurMaxDiff) {
                y = p1.y() + (y > p1.y() ? continuedSlurMaxDiff : -continuedSlurMaxDiff);
            }
        }

        double endingX = outgoingPartialSlur ? measure->endingXForOpenEndedLines() : systemEndBarlineX(system);
        p2 = PointF(endingX, y);

        // adjust for ties at the end of the system
        ChordRest* cr = outgoingPartialSlur ? measure->lastChordRest(item->track()) : system->lastChordRest(item->track());
        const bool tieSameStaff = cr && cr->vStaffIdx() == item->staffIdx();

        if (cr && cr->isChord() && cr->tick() >= stick && cr->tick() <= etick && tieSameStaff) {
            Chord* c = toChord(cr);
            Tie* tie = nullptr;
            PointF endPoint;
            Tie* tieFor = c->upNote()->tieFor();
            if (tieFor && (tieFor->isPartialTie() || !tieFor->isInside()) && tieFor->up() == item->up()
                && !tieSegmentShouldBeSkipped(tieFor)) {
                // there is a tie that starts on this chordrest
                if (!tieFor->segmentsEmpty()) { //Checks is spanner segment exists
                    tie = tieFor;
                    endPoint = tie->segmentAt(0)->ups(Grip::END).pos();
                }

                if (outgoingPartialSlur && tie->type() == ElementType::TIE && tie->nsegments() == 1) {
                    // For partial slurs ending midway through a tie, get top of the tie shape at the slur's end X
                    const TieSegment* tieSeg = tie->frontSegment();
                    const Shape tieShape = tieSeg->shape().translate(tieSeg->pos());
                    if (item->up() && tie->up()) {
                        endPoint.ry() = p2.y() + tieShape.topDistance(p2);
                    } else if (!item->up() && !tie->up()) {
                        endPoint.ry() = p2.y() - tieShape.bottomDistance(p2);
                    }
                }
            }
            if (tie) {
                if (item->up() && tie->up()) {
                    if (endPoint.y() - p2.y() < tieClearance) {
                        p2.ry() = endPoint.y() - tieClearance;
                    }
                } else if (!item->up() && !tie->up()) {
                    if (p2.y() - endPoint.y() < tieClearance) {
                        p2.ry() = endPoint.y() + tieClearance;
                    }
                }
            }
        }
    }
    if (constrainLeftAnchor) {
        p1.ry() = p2.y() + (singleChordRise * item->spatium() * (item->up() ? -1 : 1));
    }

    if (item->isTappingHalfSlur()) {
        p1 = p2 - PointF(ctx.conf().styleS(Sid::tappingHalfSlurLength).val() * item->spatium(), 0.0);
    }

    bool isHangingSlur = sst == SpannerSegmentType::BEGIN || sst == SpannerSegmentType::END || incomingPartialSlur
                         || outgoingPartialSlur;
    if (isHangingSlur && ctx.conf().styleB(Sid::angleHangingSlursAwayFromStaff)) {
        adjustSlurFloatingEndPointAngles(slurSegment, p1, p2, incomingPartialSlur, outgoingPartialSlur);
    }

    layoutSegment(slurSegment,  p1, p2);

    return slurSegment;
}

void SlurTieLayout::adjustSlurFloatingEndPointAngles(SlurSegment* slurSeg, PointF& p1, PointF& p2, bool incomingPartial,
                                                     bool outgoingPartial)
{
    bool startIsHanging = slurSeg->spannerSegmentType() == SpannerSegmentType::END || incomingPartial;
    bool endIsHanging = slurSeg->spannerSegmentType() == SpannerSegmentType::BEGIN || outgoingPartial;

    IF_ASSERT_FAILED(startIsHanging != endIsHanging) {
        return;
    }

    bool up = slurSeg->slur()->up();
    const double heightDiff = slurSeg->style().styleS(Sid::slurHangingEndHeight).val() * slurSeg->spatium();

    if (startIsHanging) {
        double yCur = p1.y();
        p1.setY(up ? std::min(yCur, p2.y() - heightDiff) : std::max(yCur, p2.y() + heightDiff));
    } else if (endIsHanging) {
        double yCur = p2.y();
        p2.setY(up ? std::min(yCur, p1.y() - heightDiff) : std::max(yCur, p1.y() + heightDiff));
    }
}

//---------------------------------------------------------
//   slurPos
//    calculate position of start- and endpoint of slur
//    relative to System() position
//---------------------------------------------------------

void SlurTieLayout::slurPos(Slur* item, SlurTiePos* sp, LayoutContext& ctx)
{
    item->stemFloated().reset();
    double _spatium = (item->staffType() ? item->staffType()->lineDistance().val() : 1.0) * item->spatium();
    const double stemSideInset = ctx.conf().styleS(Sid::slurStemSideInset).val();
    const double stemOffsetX = ctx.conf().styleS(Sid::slurStemOffsetX).val();
    const double beamClearance = ctx.conf().styleS(Sid::slurBeamClearance).val();
    const double beamAnchorInset = ctx.conf().styleS(Sid::slurBeamAnchorInset).val();
    const double straightStemXOffset = 0.5; // how far down a straight stem a slur attaches (percent)
    const double minOffset = ctx.conf().styleS(Sid::slurMinStemBeamOffset).val();
    const double noteDistance = ctx.conf().styleS(Sid::slurEndpointNoteDistance).val();
    const double noteDistanceTab = ctx.conf().styleS(Sid::slurEndpointNoteDistanceTab).val();
    const double stemFloatRatio = ctx.conf().styleD(Sid::slurStemFloatRatio);
    const double stemFloatLimit = ctx.conf().styleS(Sid::slurStemFloatMaxOvershoot).val() * _spatium;
    // hack alert!! -- fakeCutout
    // The fakeCutout const describes the slope of a line from the top of the stem to the full width of the hook.
    // this is necessary because hooks don't have SMuFL cutouts
    // Gonville and MuseJazz have really weirdly-shaped hooks compared to Leland and Bravura and Emmentaler,
    // so we need to adjust the slope of our hook-avoidance line. this will be unnecessary when hooks have
    // SMuFL anchors
    bool bulkyHook = ctx.engravingFont()->family() == "Gonville" || ctx.engravingFont()->family() == "MuseJazz";
    const double fakeCutoutSlope = bulkyHook ? 1.5 : 1.0;

    if (item->endCR() == 0) {
        sp->p1 = item->startCR()->pagePos();
        sp->p1.rx() += item->startCR()->width();
        sp->p2 = sp->p1;
        sp->p2.rx() += 5 * _spatium;
        sp->system1 = item->startCR()->measure()->system();
        sp->system2 = sp->system1;
        return;
    }

    bool useTablature = item->staff() && item->staff()->isTabStaff(item->endCR()->tick());
    bool staffHasStems = true;       // assume staff uses stems
    const StaffType* stt = 0;
    if (useTablature) {
        stt = item->staff()->staffType(item->tick());
        staffHasStems = stt->stemThrough();       // if tab with stems beside, stems do not count for slur pos
    }

    // start and end cr, chord, and note
    ChordRest* scr = item->startCR();
    ChordRest* ecr = item->endCR();
    Chord* sc = 0;
    Note* note1 = 0;
    if (scr->isChord()) {
        sc = toChord(scr);
        note1 = item->up() ? sc->upNote() : sc->downNote();
    }
    Chord* ec = 0;
    Note* note2 = 0;
    if (ecr->isChord()) {
        ec = toChord(ecr);
        note2 = item->up() ? ec->upNote() : ec->downNote();
    }

    sp->system1 = scr->measure()->system();
    sp->system2 = ecr->measure()->system();

    if (sp->system1 == 0) {
        LOGD("no system1");
        return;
    }

    sp->p1 = scr->pos() + scr->segment()->pos() + scr->measure()->pos();
    sp->p2 = ecr->pos() + ecr->segment()->pos() + ecr->measure()->pos();

    // adjust for cross-staff
    if (scr->vStaffIdx() != item->vStaffIdx() && sp->system1) {
        double diff = sp->system1->staff(scr->vStaffIdx())->y() - sp->system1->staff(item->vStaffIdx())->y();
        sp->p1.ry() += diff;
    }
    if (ecr->vStaffIdx() != item->vStaffIdx() && sp->system2) {
        double diff = sp->system2->staff(ecr->vStaffIdx())->y() - sp->system2->staff(item->vStaffIdx())->y();
        sp->p2.ry() += diff;
    }

    // account for centering or other adjustments (other than mirroring)
    if (note1 && !note1->ldata()->mirror.value()) {
        sp->p1.rx() += note1->x();
    }
    if (note2 && !note2->ldata()->mirror.value()) {
        sp->p2.rx() += note2->x();
    }

    PointF po = PointF();

    Stem* stem1 = sc && staffHasStems ? sc->stem() : 0;
    Stem* stem2 = ec && staffHasStems ? ec->stem() : 0;

    enum class SlurAnchor : char {
        NONE, STEM
    };
    SlurAnchor sa1 = SlurAnchor::NONE;
    SlurAnchor sa2 = SlurAnchor::NONE;
    if (staffHasStems) {
        if (sc && sc->hook() && sc->up() == item->up()) {
            sa1 = SlurAnchor::STEM;
        }
        if (scr->up() == ecr->up() && scr->up() == item->up()) {
            if (stem1 && !stemSideStartForBeam(item)) {
                sa1 = SlurAnchor::STEM;
            }
            if (stem2 && !stemSideEndForBeam(item)) {
                sa2 = SlurAnchor::STEM;
            }
        } else if (ecr->segment()->system() != scr->segment()->system()) {
            // in the case of continued slurs, we anchor to stem when necessary
            if (scr->up() == item->up() && stem1 && !scr->beam()) {
                sa1 = SlurAnchor::STEM;
            }
            if (ecr->up() == item->up() && stem2 && !ecr->beam()) {
                sa2 = SlurAnchor::STEM;
            }
        }
    }

    double __up = item->up() ? -1.0 : 1.0;
    double hw1 = note1 ? note1->tabHeadWidth(stt) : scr->width() * scr->mag();        // if stt == 0, tabHeadWidth()
    double hw2 = note2 ? note2->tabHeadWidth(stt) : ecr->width() * ecr->mag();        // defaults to headWidth()
    PointF pt;
    switch (sa1) {
    case SlurAnchor::STEM:                //sc can't be null
    {
        // place slur starting point at stem end point
        pt = StemLayout::stemPos(sc) - sc->pagePos() + sc->stem()->ldata()->line.p2();
        if (useTablature) {                           // in tabs, stems are centred on note:
            pt.rx() = hw1 * 0.5 + (note1 ? note1->bboxXShift() : 0.0);                      // skip half notehead to touch stem, anatoly-os: incorrect. half notehead width is not always the stem position
        }
        // clear the stem (x)
        // allow slight overlap (y)
        // don't allow overlap with hook if not disabling the autoplace checks against start/end segments in SlurSegment::layoutSegment()
        double yadj = -stemSideInset* sc->intrinsicMag();
        yadj *= _spatium * __up;
        double offset = std::max(stemOffsetX * sc->intrinsicMag(), minOffset);
        pt += PointF(offset * _spatium, yadj);
        // account for articulations
        fixArticulations(item, pt, sc, __up, true);
        // adjust for hook
        double fakeCutout = 0.0;
        if (!ctx.conf().styleB(Sid::useStraightNoteFlags)) {
            Hook* hook = sc->hook();
            // regular flags

            if (hook && hook->ldata()->bbox().translated(hook->pos()).contains(pt)) {
                // TODO: in the utopian far future where all hooks have SMuFL cutouts, this fakeCutout business will no
                // longer be used. for the time being fakeCutout describes a point on the line y=mx+b, out from the top of the stem
                // where y = yadj, m = fakeCutoutSlope, and x = y/m + fakeCutout
                fakeCutout = std::min(0.0, std::abs(yadj) - (hook->width() / fakeCutoutSlope));
                pt.rx() = StemLayout::stemPosX(sc) - fakeCutout;
            }
        } else {
            Hook* hook = sc->hook();
            // straight flags
            if (hook && hook->ldata()->bbox().translated(hook->pos()).contains(pt)) {
                double hookWidth = hook->width() * hook->mag();
                pt.rx() = (hookWidth * straightStemXOffset) + (hook->pos().x() + sc->x());
                if (item->up()) {
                    pt.ry() = sc->downNote()->pos().y() - stem1->height() - (beamClearance * _spatium * .7);
                } else {
                    pt.ry() = sc->upNote()->pos().y() + stem1->height() + (beamClearance * _spatium * .7);
                }
            }
        }
        sp->p1 += pt;
    }
    break;
    case SlurAnchor::NONE:
        break;
    }
    switch (sa2) {
    case SlurAnchor::STEM:                //ec can't be null
    {
        pt = StemLayout::stemPos(ec) - ec->pagePos() + ec->stem()->ldata()->line.p2();
        if (useTablature) {
            pt.rx() = hw2 * 0.5;
        }
        // don't allow overlap with beam
        double yadj;
        if (ec->beam() && ec->beam()->elements().front() != ec) {
            yadj = 0.75;
        } else if (ec->tremoloTwoChord() && ec->tremoloTwoChord()->chord2() == ec) {
            yadj = 0.75;
        } else {
            yadj = -stemSideInset;
        }
        yadj *= _spatium * __up;
        double offset = std::max(stemOffsetX * ec->intrinsicMag(), minOffset);
        pt += PointF(-offset * _spatium, yadj);
        // account for articulations
        fixArticulations(item, pt, ec, __up, true);
        sp->p2 += pt;
    }
    break;
    case SlurAnchor::NONE:
        break;
    }

    //
    // default position:
    //    horizontal: middle of notehead
    //    vertical:   _spatium * .4 above/below notehead
    //
    //------p1
    // Compute x0, y0 and stemPos
    if (sa1 == SlurAnchor::NONE || sa2 == SlurAnchor::NONE) {   // need stemPos if sa2 == SlurAnchor::NONE
        bool stemPos = false;       // p1 starts at chord stem side

        // default positions
        po.rx() = hw1 * .5 + (note1 ? note1->bboxXShift() : 0.0);
        if (note1) {
            po.ry() = note1->pos().y();
        } else if (item->up()) {
            po.ry() = scr->ldata()->bbox().top();
        } else {
            po.ry() = scr->ldata()->bbox().top() + scr->height();
        }
        double offset = useTablature ? noteDistanceTab : noteDistance;
        po.ry() += scr->intrinsicMag() * _spatium * offset * __up;

        // adjustments for stem and/or beam
        TremoloTwoChord* trem = sc ? sc->tremoloTwoChord() : nullptr;
        if (stem1 || trem) {     //sc not null
            Beam* beam1 = sc->beam();
            if (stem1 && beam1 && (beam1->elements().back() != sc) && (sc->up() == item->up())) {
                TLayout::layoutBeam(beam1, ctx);
                // start chord is beamed but not the last chord of beam group
                // and slur direction is same as start chord (stem side)

                // in these cases, layout start of slur to stem
                double beamWidthSp = ctx.conf().styleS(Sid::beamWidth).val() * beam1->magS();
                double offset2 = std::max(beamClearance * sc->intrinsicMag(), minOffset) * _spatium;
                double sh = stem1->length() + (beamWidthSp / 2) + offset2;
                if (item->up()) {
                    po.ry() = StemLayout::stemPos(sc).y() - sc->pagePos().y() - sh;
                } else {
                    po.ry() = StemLayout::stemPos(sc).y() - sc->pagePos().y() + sh;
                }
                po.rx() = StemLayout::stemPosX(sc) + (beamAnchorInset * _spatium * sc->intrinsicMag()) + (stem1->lineWidthMag() / 2 * __up);

                // account for articulations
                fixArticulations(item, po, sc, __up, true);

                // force end of slur to layout to stem as well,
                // if start and end chords have same stem direction
                stemPos = true;
            } else if (trem && trem->chord2() != sc && sc->up() == item->up()) {
                TremoloLayout::layout(trem, ctx);
                Note* note = item->up() ? sc->upNote() : sc->downNote();
                double stemHeight = stem1 ? stem1->length() : defaultStemLengthStart(trem);
                double offset2 = std::max(beamClearance * sc->intrinsicMag(), minOffset) * _spatium;
                double sh = stemHeight + offset2;

                if (item->up()) {
                    po.ry() = StemLayout::stemPos(sc).y() - sc->pagePos().y() - sh;
                } else {
                    po.ry() = StemLayout::stemPos(sc).y() - sc->pagePos().y() + sh;
                }
                if (!stem1) {
                    po.rx() = note->noteheadCenterX();
                } else {
                    po.rx() = StemLayout::stemPosX(sc) + (beamAnchorInset * _spatium * sc->intrinsicMag())
                              + (stem1->lineWidthMag() / 2. * __up);
                }
                fixArticulations(item, po, sc, __up, true);

                stemPos = true;
            } else {
                // start chord is not beamed or is last chord of beam group
                // or slur direction is opposite that of start chord

                // at this point slur is in default position relative to note on slur side
                // but we may need to make further adjustments

                // if stem and slur are both up
                // we need to clear stem horizontally
                double stemOffsetMag = stemOffsetX * sc->intrinsicMag();
                if (sc->up() && item->up()) {
                    // stems in tab staves come from the middle of the head, which means it's much easier
                    // to just subtract an offset from the notehead center (which po already is)
                    if (useTablature) {
                        po.rx() += stemOffsetMag * _spatium;
                    } else {
                        po.rx() = hw1 + _spatium * stemOffsetMag;
                    }
                }

                //
                // handle case: stem up   - stem down
                //              stem down - stem up
                //
                if ((sc->up() != ecr->up()) && (sc->up() == item->up())) {
                    item->stemFloated().left = true;
                    // start and end chord have opposite direction
                    // and slur direction is same as start chord
                    // (so slur starts on stem side)

                    // float the start point along the stem to follow direction of movement
                    // see for example Gould p. 111

                    // get position of note on slur side for start & end chords
                    Note* n1  = sc->up() ? sc->upNote() : sc->downNote();
                    Note* n2  = 0;
                    if (ec) {
                        n2 = ec->up() ? ec->upNote() : ec->downNote();
                    }

                    // differential in note positions
                    double yd  = (n2 ? n2->pos().y() : ecr->pos().y()) - n1->pos().y();
                    yd *= stemFloatRatio;

                    // float along stem according to differential
                    double sh = stem1 ? stem1->height() : 0.0;
                    if (item->up() && yd < 0.0) {
                        po.ry() = std::max(po.y() + yd, sc->downNote()->pos().y() - sh - stemFloatLimit);
                    } else if (!item->up() && yd > 0.0) {
                        po.ry() = std::min(po.y() + yd, sc->upNote()->pos().y() + sh + stemFloatLimit);
                    }

                    // account for articulations
                    fixArticulations(item, po, sc, __up, true);

                    // we may wish to force end to align to stem as well,
                    // if it is in same direction
                    // (but it won't be, so this assignment should have no effect)
                    stemPos = true;
                } else {
                    // avoid articulations
                    fixArticulations(item, po, sc, __up, sc->up() == item->up());
                }
            }
        } else if (sc) {
            // avoid articulations
            fixArticulations(item, po, sc, __up, sc->up() == item->up());
        }

        // TODO: offset start position if there is another slur ending on this cr

        if (sa1 == SlurAnchor::NONE) {
            sp->p1 += po;
        }

        //------p2
        if (sa2 == SlurAnchor::NONE) {
            // default positions
            po.rx() = hw2 * .5 + (note2 ? note2->bboxXShift() : 0.0);
            if (note2) {
                po.ry() = note2->pos().y();
            } else if (item->up()) {
                po.ry() = item->endCR()->ldata()->bbox().top();
            } else {
                po.ry() = item->endCR()->ldata()->bbox().top() + item->endCR()->height();
            }
            double offset2 = useTablature ? noteDistanceTab : noteDistance;
            po.ry() += ecr->intrinsicMag() * _spatium * offset2 * __up;

            // adjustments for stem and/or beam
            TremoloTwoChord* trem2 = ec ? ec->tremoloTwoChord() : nullptr;
            if (stem2 || trem2) {       //ec can't be null
                Beam* beam2 = ec->beam();
                if ((stemPos && (scr->up() == ec->up()))
                    || (beam2
                        && (!beam2->elements().empty())
                        && (beam2->elements().front() != ec)
                        && (ec->up() == item->up())
                        && sc && (sc->noteType() == NoteType::NORMAL)
                        )
                    || (trem2 && ec->up() == item->up())
                    ) {
                    if (beam2) {
                        TLayout::layoutBeam(beam2, ctx);
                    }
                    if (trem2) {
                        TremoloLayout::layout(trem2, ctx);
                    }
                    // slur start was laid out to stem and start and end have same direction
                    // OR
                    // end chord is beamed but not the first chord of beam group
                    // and slur direction is same as end chord (stem side)
                    // and start chordrest is not a grace chord

                    // in these cases, layout end of slur to stem
                    double beamWidthSp = beam2 ? ctx.conf().styleS(Sid::beamWidth).val() : 0;
                    Note* note = item->up() ? ec->upNote() : ec->downNote();
                    double stemHeight = stem2 ? stem2->length() + (beamWidthSp / 2) : defaultStemLengthEnd(trem2);
                    double offset3 = std::max(beamClearance * ec->intrinsicMag(), minOffset) * _spatium;
                    double sh = stemHeight + offset3;

                    if (item->up()) {
                        po.ry() = StemLayout::stemPos(ec).y() - ec->pagePos().y() - sh;
                    } else {
                        po.ry() = StemLayout::stemPos(ec).y() - ec->pagePos().y() + sh;
                    }
                    if (!stem2) {
                        // tremolo whole notes
                        po.setX(note->noteheadCenterX());
                    } else {
                        po.setX(StemLayout::stemPosX(ec) + (stem2->lineWidthMag() / 2 * __up)
                                - (beamAnchorInset * _spatium * ec->intrinsicMag()));
                    }

                    // account for articulations
                    fixArticulations(item, po, ec, __up, true);
                } else {
                    // slur was not aligned to stem or start and end have different direction
                    // AND
                    // end chord is not beamed or is first chord of beam group
                    // or slur direction is opposite that of end chord

                    // if stem and slur are both down,
                    // we need to clear stem horizontally
                    double stemOffsetMag = stemOffsetX * ec->intrinsicMag();
                    if (!ec->up() && !item->up()) {
                        // stems in tab staves come from the middle of the head, which means it's much easier
                        // to just subtract an offset from the notehead center (which po already is)
                        if (useTablature) {
                            po.rx() -= stemOffsetMag * _spatium;
                        } else {
                            po.rx() = -_spatium * stemOffsetMag + note2->x();
                        }
                    } else if (useTablature && item->up() && ec->up()) {
                        // same as above
                        po.rx() -= _spatium * stemOffsetMag;
                    }

                    //
                    // handle case: stem up   - stem down
                    //              stem down - stem up
                    //
                    if ((scr->up() != ec->up()) && (ec->up() == item->up())) {
                        item->stemFloated().right = true;
                        // start and end chord have opposite direction
                        // and slur direction is same as end chord
                        // (so slur end on stem side)

                        // float the end point along the stem to follow direction of movement
                        // see for example Gould p. 111

                        Note* n1 = 0;
                        if (sc) {
                            n1 = sc->up() ? sc->upNote() : sc->downNote();
                        }
                        Note* n2 = ec->up() ? ec->upNote() : ec->downNote();

                        double yd = n2->pos().y() - (n1 ? n1->pos().y() : item->startCR()->pos().y());
                        yd *= stemFloatRatio;

                        double mh = stem2 ? stem2->height() : 0.0;
                        if (item->up() && yd > 0.0) {
                            po.ry() = std::max(po.y() - yd, ec->downNote()->pos().y() - mh - stemFloatLimit);
                        } else if (!item->up() && yd < 0.0) {
                            po.ry() = std::min(po.y() - yd, ec->upNote()->pos().y() + mh + stemFloatLimit);
                        }

                        // account for articulations
                        fixArticulations(item, po, ec, __up, true);
                    } else {
                        // avoid articulations
                        fixArticulations(item, po, ec, __up, ec->up() == item->up());
                    }
                }
            } else if (ec) {
                // avoid articulations
                fixArticulations(item, po, ec, __up, ec->up() == item->up());
            }
            // TODO: offset start position if there is another slur ending on this cr
            sp->p2 += po;
        }
    }

    if (item->staffType()->isTabStaff()) {
        SlurTieLayout::avoidPreBendsOnTab(sc, ec, sp);
    }

    if (item->isTappingHalfSlur()) {
        adjustForTappingHalfSlurs(toTappingHalfSlur(item), sp, note2);
    }
}

void SlurTieLayout::adjustForTappingHalfSlurs(TappingHalfSlur* item, SlurTiePos* sp, Note* endNote)
{
    if (item->staffType()->isTabStaff()) {
        return;
    }

    int staffLines = endNote->staff()->lines(endNote->tick());
    bool noteIsInsideStaff = endNote->line() > 1 && endNote->line() < 2 * (staffLines - 1) - 1;
    bool noteIsOnSpace = endNote->line() % 2 != 0;
    if (noteIsInsideStaff && noteIsOnSpace) {
        sp->p2.ry() += (item->up() ? 0.2 : -0.2) * item->spatium();
    }
}

void SlurTieLayout::fixArticulations(Slur* item, PointF& pt, Chord* c, double up, bool stemSide)
{
    //
    // handle special case of tenuto and staccato
    // yo = current offset of slur from chord position
    // return unchanged position, or position of outmost "close" articulation
    //
    double slurTipToArticVertDist = c->spatium() * item->style().styleS(Sid::slurArticulationDistance).val() * up;
    double slurTipInwardAdjust = item->style().styleS(Sid::slurArticulationInset).val() * item->spatium();
    bool start = item->startCR() && item->startCR() == c;
    bool end = item->endCR() && item->endCR() == c;
    for (Articulation* a : c->articulations()) {
        if (!a->layoutCloseToNote() || !a->addToSkyline()) {
            continue;
        }
        // skip if articulation on stem side but slur is not or vice versa
        if ((a->up() == c->up()) != stemSide) {
            continue;
        }
        // Correct x-position inwards
        Note* note = c->up() ? c->downNote() : c->upNote();
        pt.rx() = a->x() + 0.5 * a->width() - note->x();
        if (start) {
            pt.rx() += slurTipInwardAdjust;
        } else if (end) {
            pt.rx() -= slurTipInwardAdjust;
        }
        // Adjust y-position
        if (a->up()) {
            pt.ry() = std::min(pt.y(), a->y() + a->height() / 2 * up + slurTipToArticVertDist);
        } else {
            pt.ry() = std::max(pt.y(), a->y() + a->height() / 2 * up + slurTipToArticVertDist);
        }
    }
}

void SlurTieLayout::adjustEndPoints(SlurSegment* slurSeg)
{
    double spatium = slurSeg->spatium();
    double lw = (slurSeg->staffType() ? slurSeg->staffType()->lineDistance().val() : 1.0) * spatium;
    const double staffLineMargin = slurSeg->style().styleS(Sid::slurEndpointStaffLineMargin).val()
                                   + (0.5 * slurSeg->style().styleS(Sid::staffLineWidth).val() * (spatium / lw));
    PointF p1 = slurSeg->ups(Grip::START).p;
    PointF p2 = slurSeg->ups(Grip::END).p;

    double y1sp = p1.y() / lw;
    double y2sp = p2.y() / lw;

    // point 1
    const Staff* staff = slurSeg->staff();
    int lines = staff ? staff->lines(slurSeg->tick()) : 0;
    auto adjustPoint = [staffLineMargin](bool up, double ysp) {
        double y1offset = ysp - floor(ysp);
        double adjust = 0;
        if (up) {
            if (y1offset < staffLineMargin) {
                // endpoint too close to the line above
                adjust = -(y1offset + staffLineMargin);
            } else if (y1offset > 1 - staffLineMargin) {
                // endpoint too close to the line below
                adjust = -(y1offset - (1 - staffLineMargin));
            }
        } else {
            if (y1offset < staffLineMargin) {
                // endpoint too close to the line above
                adjust = staffLineMargin - y1offset;
            }
            if (y1offset > 1 - staffLineMargin) {
                // endpoint too close to the line below
                adjust = (1 - y1offset) + staffLineMargin;
            }
        }
        return adjust;
    };
    if (y1sp > -staffLineMargin && y1sp < (lines - 1) + staffLineMargin) {
        slurSeg->ups(Grip::START).p.ry() += adjustPoint(slurSeg->slur()->up(), y1sp) * lw;
    }
    if (y2sp > -staffLineMargin && y2sp < (lines - 1) + staffLineMargin) {
        slurSeg->ups(Grip::END).p.ry() += adjustPoint(slurSeg->slur()->up(), y2sp) * lw;
    }
}

void SlurTieLayout::avoidCollisions(SlurSegment* slurSeg, PointF& pp1, PointF& p2, PointF& p3, PointF& p4,
                                    Transform& toSystemCoordinates, double& slurAngle)
{
    TRACEFUNC;
    Slur* slur = slurSeg->slur();
    double spatium = slurSeg->spatium();
    double slurLength = std::abs(p2.x() / spatium);
    bool slurUp = slur->up();
    int upSign = slurUp ? -1 : 1;

    ChordRest* startCR = slur->startCR();
    ChordRest* endCR = slur->endCR();

    if (!startCR || !endCR) {
        return;
    }

    Shape segShapes = getSegmentShapes(slurSeg, startCR, endCR); // Shape of the music under this slur
    addMinClearanceToShapes(segShapes, spatium, slurUp, startCR, endCR);

    if (segShapes.empty()) {
        return;
    }

    const double arcClearance = -upSign* computeArcClearance(slurSeg, slurLength, slurAngle);  // Collision clearance at the center of the slur

    // balance: determines how much endpoint adjustment VS shape adjustment we will do.
    // 0 = end point is fixed, only the shape can be adjusted,
    // 1 = shape is fixed, only end the point can be adjusted.
    double leftBalance = 0.0;
    double rightBalance = 0.0;
    computeAdjustmentBalance(slurSeg, startCR, endCR, leftBalance, rightBalance);

    // Keep collision pass responsive during frequent relayout (dragging/note entry),
    // while still allowing enough iterations for long slurs.
    // Upstream's numbers here, in the sampling below and in fillShape: see MasterScore::officialCompat
    const bool upstreamRules = slurSeg->score()->officialCompat();
    const unsigned maxIter = upstreamRules ? 30u : slurLength > 12.0 ? 18u : 12u;

    double step = computeAdjustmentStep(slurSeg->style(), upSign, spatium, slurLength);

    // Divide slur in several rectangles to localize collisions
    // Adaptive sampling: long slurs get more samples, short slurs fewer.
    const unsigned npoints = upstreamRules
                             ? 20u : std::clamp<unsigned>(unsigned(std::round(8.0 + slurLength * 0.8)), 10u, 18u);
    std::vector<RectF> slurRects;
    slurRects.reserve(npoints);

    // Define separate collision areas (left-mid-center)
    struct SlurCollision
    {
        bool left = false;
        bool mid = false;
        bool right = false;

        void reset()
        {
            left = false;
            mid = false;
            right = false;
        }
    };
    SlurCollision collision;

    const MStyle& style = slurSeg->style();
    // Slurs steeper than this are gently compensated
    const double steepLimit = style.styleD(Sid::slurSteepAngleLimit) * M_PI / 180;
    // If the collision is in mid region, move more the endpoint which reduces the slur slant
    static constexpr double MIN_SLANT_REDUCTION_ANGLE = 0.5; // the slant is divided by it
    const double slantReductionAngle = std::max(style.styleD(Sid::slurSlantReductionAngle), MIN_SLANT_REDUCTION_ANGLE) * M_PI / 180;
    const double slantReductionLength = style.styleS(Sid::slurSlantReductionMinLength).val();
    const double maxHeightToLengthRatio = style.styleD(Sid::slurMaxHeightToLengthRatio);

    // CHECK FOR COLLISIONS
    unsigned iter = 0;
    do {
        collision.reset();
        // Update tranform because pp1 may change
        toSystemCoordinates.reset();
        toSystemCoordinates.translate(pp1.x(), pp1.y());
        toSystemCoordinates.rotateRadians(slurAngle);
        // Create rectangles
        slurRects.clear();
        CubicBezier clearanceBezier(PointF(0, 0), p3 + PointF(0.0, arcClearance), p4 + PointF(0.0, arcClearance), p2);
        for (unsigned i = 0; i < npoints - 1; i++) {
            PointF clearancePoint1 = clearanceBezier.pointAtPercent(double(i) / double(npoints));
            PointF clearancePoint2 = clearanceBezier.pointAtPercent(double(i + 1) / double(npoints));
            clearancePoint1 = toSystemCoordinates.map(clearancePoint1);
            clearancePoint2 = toSystemCoordinates.map(clearancePoint2);
            slurRects.push_back(RectF(clearancePoint1, clearancePoint2));
        }
        // Check collisions
        for (unsigned i=0; i < slurRects.size(); i++) {
            bool leftSection = i < slurRects.size() / 3;
            bool midSection = i >= slurRects.size() / 3 && i < 2 * slurRects.size() / 3;
            bool rightSection = i >= 2 * slurRects.size() / 3;
            if ((leftSection && collision.left)
                || (midSection && collision.mid)
                || (rightSection && collision.right)) {         // If a collision is already found in this section, no need to check again
                continue;
            }
            bool intersection = slur->up() ? !Shape(slurRects[i]).clearsVertically(segShapes)
                                : !segShapes.clearsVertically(slurRects[i]);
            if (intersection) {
                if (leftSection) {
                    collision.left = true;
                }
                if (midSection) {
                    collision.mid = true;
                }
                if (rightSection) {
                    collision.right = true;
                }
            }
        }

        // In the even iterations, adjust the shape
        if (iter % 2 == 0) {
            static constexpr double SHAPE_PREFER_CENTER_FACTOR = 2.0;
            if (collision.left) {
                double shapeLeftStep = (1 - leftBalance) * step / SHAPE_PREFER_CENTER_FACTOR;
                // Move left Bezier point up(/down) and outwards
                p3 += PointF(-abs(shapeLeftStep), shapeLeftStep);
                // and a bit also the right point to compensate asymmetry
                p4 += PointF(std::abs(shapeLeftStep), shapeLeftStep) / 2.0;
            }
            if (collision.mid) {     // Move both Bezier points up(/down)
                double shapeLeftStep = (1 - leftBalance) * step;
                double shapeRightStep = (1 - rightBalance) * step;
                p3 += PointF(0.0, (shapeLeftStep + shapeRightStep) / 2);
                p4 += PointF(0.0, (shapeLeftStep + shapeRightStep) / 2);
            }
            if (collision.right) {
                double shapeRightStep = (1 - rightBalance) * step / SHAPE_PREFER_CENTER_FACTOR;
                // Move right Bezier point up(/down) and outwards
                p4 += PointF(std::abs(shapeRightStep), shapeRightStep);
                // and a bit also the left point to compensate asymmetry
                p3 += PointF(-abs(shapeRightStep), shapeRightStep) / 2.0;
            }
        } else if (!slurSeg->isEndPointsEdited()) {
            // In the odd iterations, adjust the end points
            PointF p2SysCoords = toSystemCoordinates.map(p2);
            double curSlant = (p2SysCoords.y() - pp1.y()) / (p2SysCoords.x() - pp1.x());
            if (collision.left || collision.mid || slurAngle < -steepLimit) {
                double endPointLeftStep = leftBalance * step;
                if (!collision.left && collision.mid && std::abs(curSlant) > slantReductionAngle
                    && slurLength > slantReductionLength) {
                    double slantReductionRatio = std::abs(curSlant) / slantReductionAngle;
                    bool leftIsOuter = (slurUp && curSlant > 0) || (!slurUp && curSlant < 0);
                    endPointLeftStep *= leftIsOuter ? (1 / slantReductionRatio) : slantReductionRatio;
                }
                // Lift the left end point, i.e. tilt the slur around p2
                double stepX = sin(slurAngle) * endPointLeftStep;
                double stepY = cos(slurAngle) * endPointLeftStep;
                PointF pp1delta = PointF(stepX, stepY);
                pp1 += PointF(0.0, endPointLeftStep);
                p3 += pp1delta * (p2.x() - p3.x()) / p2.x();
                p4 += pp1delta * (p2.x() - p4.x()) / p2.x();
                // All points are expressed with respect to pp1, so we need
                // to subtract pp1delta to avoid the whole slur moving up
                p2 -= pp1delta;
                p3 -= pp1delta;
                p4 -= pp1delta;
            }
            if (collision.right || collision.mid || slurAngle > steepLimit) {
                double endPointRightStep = rightBalance * step;
                if (!collision.right && collision.mid && std::abs(curSlant) > slantReductionAngle
                    && slurLength > slantReductionLength) {
                    double slantReductionRatio = std::abs(curSlant) / slantReductionAngle;
                    bool rightIsOuter = (slurUp && curSlant < 0) || (!slurUp && curSlant > 0);
                    endPointRightStep *= rightIsOuter ? (1 / slantReductionRatio) : slantReductionRatio;
                }
                // Lift the right end point, i.e. tilt the slur around p1
                double stepX = sin(slurAngle) * endPointRightStep;
                double stepY = cos(slurAngle) * endPointRightStep;
                PointF p2delta = PointF(stepX, stepY);
                p2 += p2delta;
                p3 += p2delta * p3.x() / p2.x();
                p4 += p2delta * p4.x() / p2.x();
            }
        }
        enforceSlurShapeRules(slur->up(), pp1, p2, p3, p4, toSystemCoordinates, maxHeightToLengthRatio);

        ++iter;
    } while ((collision.left || collision.mid || collision.right) && iter < maxIter);
}

void SlurTieLayout::enforceSlurShapeRules(bool up, const PointF& pp1, const PointF& p2, PointF& p3, PointF& p4,
                                          const Transform& toSystemCoordinates, double maxHeightToLengthRatio)
{
    // Enforce non-ugliness rules
    // 1) Slur cannot be taller than it is wide
    const double maxRelativeHeight = std::abs(p2.x()) * maxHeightToLengthRatio;
    p3 = up ? PointF(p3.x(), std::max(p3.y(), -maxRelativeHeight)) : PointF(p3.x(), std::min(p3.y(), maxRelativeHeight));
    p4 = up ? PointF(p4.x(), std::max(p4.y(), -maxRelativeHeight)) : PointF(p4.x(), std::min(p4.y(), maxRelativeHeight));
    // 2) Tangent rule: p3 and p4 cannot be further left than p1 nor further right than p2
    PointF p3SysCoord = toSystemCoordinates.map(p3);
    PointF p4SysCoord = toSystemCoordinates.map(p4);
    PointF p2SysCoord = toSystemCoordinates.map(p2);
    p3SysCoord = PointF(std::max(pp1.x(), p3SysCoord.x()), p3SysCoord.y());
    p3SysCoord = PointF(std::min(p2SysCoord.x(), p3SysCoord.x()), p3SysCoord.y());
    p4SysCoord = PointF(std::max(pp1.x(), p4SysCoord.x()), p4SysCoord.y());
    p4SysCoord = PointF(std::min(p2SysCoord.x(), p4SysCoord.x()), p4SysCoord.y());
    p3 = toSystemCoordinates.inverted().map(p3SysCoord);
    p4 = toSystemCoordinates.inverted().map(p4SysCoord);
}

Shape SlurTieLayout::getSegmentShapes(SlurSegment* slurSeg, ChordRest* startCR, ChordRest* endCR)
{
    Shape segShapes;

    // Determine start and end segments for collision checks
    Segment* startSeg = nullptr;
    if (slurSeg->isSingleBeginType()) {
        if (startCR->isChord() && toChord(startCR)->isGraceAfter()) {
            // if this is a grace-note-after, the shape is stored the *appended* segment
            Chord* parent = toChord(startCR->parentItem());
            if (parent) {
                startSeg = parent->graceNotesAfter().appendedSegment();
            }
        } else {
            startSeg = startCR->segment(); // first of the slur
        }
    } else {
        startSeg = slurSeg->system()->firstMeasure()->findFirstR(SegmentType::ChordRest, Fraction(0, 0)); // first of the system
    }

    Segment* endSeg = nullptr;
    if (slurSeg->isSingleEndType()) {
        if (endCR->isChord() && toChord(endCR)->isGraceAfter()) {
            // if this is a grace-note-after, the shape is stored the *appended* segment
            Chord* parent = toChord(endCR->parentItem());
            if (parent) {
                endSeg = parent->graceNotesAfter().appendedSegment();
            }
        } else {
            endSeg = endCR->segment(); // last of the slur
        }
    } else {
        endSeg = slurSeg->system()->lastMeasure()->last(); // last of the system
    }

    if (!startSeg || !endSeg) {
        return segShapes;
    }

    for (Segment* seg = startSeg; seg && (seg->isBefore(endSeg) || seg == endSeg); seg = seg->next1enabled()) {
        if (seg->isType(SegmentType::BarLineType) || seg->isBreathType() || seg->hasTimeSigAboveStaves() || seg->isTimeTickType()) {
            continue;
        }
        segShapes.add(getSegmentShape(slurSeg, seg, startCR, endCR));
    }

    return segShapes;
}

Shape SlurTieLayout::getSegmentShape(SlurSegment* slurSeg, Segment* seg, ChordRest* startCR, ChordRest* endCR)
{
    Slur* slur = slurSeg->slur();
    staff_idx_t startStaffIdx = startCR->staffIdx();
    staff_idx_t endStaffIdx = endCR->staffIdx();
    Shape segShape = seg->staffShape(startStaffIdx).translated(seg->pos() + seg->measure()->pos());

    bool crossStaffSlur = slur->isCrossStaff() && seg != startCR->segment();

    // If cross-staff, also add the shape of second staff
    if (crossStaffSlur) {
        endStaffIdx = (endCR->staffIdx() != startStaffIdx) ? endCR->staffIdx() : endCR->vStaffIdx();
        SysStaff* startStaff = slurSeg->system()->staves().at(startStaffIdx);
        SysStaff* endStaff = slurSeg->system()->staves().at(endStaffIdx);
        double dist = endStaff->y() - startStaff->y();
        Shape secondStaffShape = seg->staffShape(endStaffIdx).translated(seg->pos() + seg->measure()->pos()); // translate horizontally
        secondStaffShape.translate(PointF(0.0, dist)); // translate vertically
        segShape.add(secondStaffShape);
    }

    for (track_idx_t track = staff2track(startStaffIdx); track < staff2track(endStaffIdx, VOICES); ++track) {
        EngravingItem* e = seg->elementAt(track);
        if (!e || !e->isChordRest()) {
            continue;
        }
        if (e->vStaffIdx() != slurSeg->vStaffIdx() && !crossStaffSlur) {
            continue;
        }
        // Gets tie and 2 note tremolo shapes
        if (e->isChord()) {
            Chord* chord = toChord(e);
            if (chord->tremoloTwoChord()) {
                segShape.add(chord->tremoloTwoChord()->shape());
            }
            for (Note* note : toChord(e)->notes()) {
                Tie* tieFor = note->tieFor();
                Tie* tieBack = note->tieBack();
                if (tieFor && tieFor->up() == slur->up() && !tieFor->segmentsEmpty()) {
                    TieSegment* tieSegment = tieFor->frontSegment();
                    if (tieSegment->isSingleBeginType()) {
                        segShape.add(tieSegment->shape());
                    }
                }
                if (tieBack && tieBack->up() == slur->up() && !tieBack->segmentsEmpty()) {
                    TieSegment* tieSegment = tieBack->backSegment();
                    if (tieSegment->isEndType()) {
                        segShape.add(tieSegment->shape());
                    }
                }
            }
        }
    }

    // Remove items that the slur shouldn't try to avoid
    segShape.remove_if([&](ShapeElement& shapeEl) {
        if (!shapeEl.item() || !shapeEl.item()->parentItem() || !shapeEl.item()->visible()) {
            return true;
        }
        const EngravingItem* item = shapeEl.item();
        const EngravingItem* parent = item->parentItem();
        // Don't remove arpeggio starting on a different voice and ending on the same voice as endCR when slur is on the outside
        if (item->isArpeggio() && (endCR->track() == toArpeggio(item)->endTrack()) && endCR->tick() == item->tick()
            && (!slur->up() && toArpeggio(item)->span() > 1)) {
            return false;
        }

        // Its own startCR or items belonging to it, lyrics, fingering, ledger lines, articulation on endCR
        if (item == startCR || parent == startCR || item->isTextBase() || item->isLedgerLine()
            || (item->isArticulationFamily() && parent == endCR) || item->isBend() || item->isTappingHalfSlurSegment()) {
            return true;
        }
        // Ornament accidentals on start or end chord
        if (item->isAccidental() && parent->isOrnament()) {
            EngravingItem* parentParent = parent->parentItem();
            if (parentParent && (parentParent == startCR || parentParent == endCR)) {
                return true;
            }
        }
        // Items that are on the start segment but in a different voice
        if ((item->tick() == startCR->tick() && item->track() != startCR->track())
            || (item->tick() == endCR->tick() && item->track() != endCR->track())) {
            return true;
        }
        // Edge-case: multiple voices and slur is on the inside
        if (item->vStaffIdx() == startCR->staffIdx()
            && ((!slur->up() && item->track() > startCR->track()) // slur-down: ignore lower voices
                || (slur->up() && item->track() < startCR->track()))) { // slur-up: ignore higher voices
            return true;
        }
        // Remove arpeggios spanning more than 1 voice starting on endCR's voice when the slur is on the inside
        if (item->isArpeggio() && (endCR->track() != item->track() || (!slur->up() && toArpeggio(item)->span() > 1))) {
            return true;
        }
        // Ignore big time signatures
        if (item->isTimeSig() && toTimeSig(item)->timeSigPlacement() != TimeSigPlacement::NORMAL) {
            return true;
        }
        // Ignore fermatas
        if (item->isFermata()) {
            return true;
        }
        // Hairpins and other staff lines are laid out after slurs; they must not feed back
        // into slur collision avoidance if they ever appear in staffShape.
        if (item->isTextLineBaseSegment() && !item->score()->officialCompat()) {
            return true;
        }
        // Ignore fret diagrams
        if (item->isFretDiagram()) {
            return true;
        }

        if (item->isNote() && toNote(item)->shouldHideFret()) {
            return true;
        }

        return false;
    });

    return segShape;
}

void SlurTieLayout::addMinClearanceToShapes(Shape& segShapes, double spatium, bool slurUp, const ChordRest* startCR, const ChordRest* endCR)
{
    const MStyle& style = startCR->style();
    const double noteClearance = style.styleS(Sid::slurNoteClearance).val() * spatium;
    const double articulationClearance = style.styleS(Sid::slurArticulationClearance).val() * spatium;
    const double itemClearance = style.styleS(Sid::slurItemClearance).val() * spatium;

    for (ShapeElement& shapeEl : segShapes.elements()) {
        const EngravingItem* item = shapeEl.item();
        if (!item || item->parent() == startCR || item->parent() == endCR) {
            continue;
        }

        double clearance = 0.0;
        switch (item->type()) {
        case ElementType::NOTE:
            clearance = noteClearance;
            break;
        case ElementType::ARTICULATION:
        case ElementType::ORNAMENT:
        case ElementType::TAPPING:
            clearance = articulationClearance;
            break;
        default:
            clearance = itemClearance;
            break;
        }

        slurUp ? shapeEl.adjust(0.0, -clearance, 0.0, 0.0) : shapeEl.adjust(0.0, 0.0, 0.0, clearance);
    }
}

double SlurTieLayout::computeArcClearance(const SlurSegment* slurSeg, double slurLength, double slurAngle)
{
    const MStyle& style = slurSeg->style();
    const double clearanceToLengthRatio = style.styleD(Sid::slurArcClearanceLengthRatio);
    const double minClearance = style.styleS(Sid::slurArcClearanceMin).val();
    const double maxClearance = std::max(style.styleS(Sid::slurArcClearanceMax).val(), minClearance);

    double clearance = clearanceToLengthRatio * slurLength * std::pow(cos(slurAngle), 2);
    clearance = std::clamp(clearance, minClearance, maxClearance);

    return clearance * slurSeg->spatium();
}

void SlurTieLayout::computeAdjustmentBalance(SlurSegment* slurSeg, const ChordRest* startCR, const ChordRest* endCR,  double& leftBalance,
                                             double& rightBalance)
{
    Slur* slur = slurSeg->slur();
    const double constrainedBalance = slurSeg->style().styleD(Sid::slurCollisionBalanceConstrained);
    const double normalBalance = slurSeg->style().styleD(Sid::slurCollisionBalanceNormal);
    const double freeBalance = slurSeg->style().styleD(Sid::slurCollisionBalanceFree);
    if (slurSeg->isSingleBeginType() && !slur->stemFloated().left) {
        if (slurSeg->isBeginType() || hasArticulationAbove(slurSeg, startCR) || slur->isCrossStaff()) {
            leftBalance = constrainedBalance;
        } else {
            leftBalance = normalBalance;
        }
    } else {
        leftBalance = freeBalance;
    }

    if (slurSeg->isSingleEndType() && !slur->stemFloated().right) {
        if (slurSeg->isEndType() || hasArticulationAbove(slurSeg, endCR) || slur->isCrossStaff()) {
            rightBalance = constrainedBalance;
        } else {
            rightBalance = normalBalance;
        }
    } else {
        rightBalance = freeBalance;
    }
}

bool SlurTieLayout::hasArticulationAbove(SlurSegment* slurSeg, const ChordRest* chordRest)
{
    IF_ASSERT_FAILED(chordRest) {
        return false;
    }

    if (!chordRest->isChord()) {
        return false;
    }

    const Chord* chord = toChord(chordRest);

    bool slurUp = slurSeg->slur()->up();
    for (const Articulation* artic : chord->articulations()) {
        if (!artic->layoutCloseToNote() && artic->up() == slurUp) {
            return true;
        }
    }

    if (Ornament* ornament = chord->findOrnament()) {
        if (ornament->up() == slurUp) {
            return true;
        }
    }

    return false;
}

double SlurTieLayout::computeAdjustmentStep(const MStyle& style, int upSign, double spatium, double slurLength)
{
    double absStep = style.styleS(Sid::slurCollisionStep).val() * spatium;

    const double longSlurLimit = style.styleS(Sid::slurCollisionLongSlurLength).val(); // in spaces
    if (longSlurLimit > 0.0 && slurLength > longSlurLimit) {
        absStep *= slurLength / longSlurLimit;
        absStep = std::min(absStep, style.styleS(Sid::slurCollisionMaxStep).val() * spatium);
    }

    return upSign * absStep;
}

bool SlurTieLayout::stemSideForBeam(Slur* slur, bool start)
{
    // determines if the anchor point is exempted from the stem inset due to beams or tremolos.
    if (!slur) {
        return false;
    }

    ChordRest* cr = start ? slur->startCR() : slur->endCR();
    Chord* c = toChord(cr);
    bool adjustForBeam = cr && cr->beam() && cr->up() == slur->up();
    if (start) {
        adjustForBeam = adjustForBeam && cr->beam()->elements().back() != cr;
    } else {
        adjustForBeam = adjustForBeam && cr->beam()->elements().front() != cr;
    }
    if (adjustForBeam) {
        return true;
    }

    bool adjustForTrem = false;
    TremoloTwoChord* trem = c ? c->tremoloTwoChord() : nullptr;
    adjustForTrem = trem && trem->up() == slur->up();
    if (start) {
        adjustForTrem = adjustForTrem && trem->chord2() != c;
    } else {
        adjustForTrem = adjustForTrem && trem->chord1() != c;
    }
    return adjustForTrem;
}

bool SlurTieLayout::isOverBeams(Slur* slur)
{
    // returns true if all the chords spanned by the slur are beamed, and all beams are on the same side of the slur
    const ChordRest* startCR = slur->startCR();
    const ChordRest* endCR = slur->endCR();
    if (!startCR || !endCR) {
        return false;
    }
    if (startCR->track() != endCR->track()
        || startCR->tick() >= endCR->tick()) {
        return false;
    }
    size_t track = startCR->track();
    Segment* seg = startCR->segment();
    while (seg && seg->tick() <= endCR->tick()) {
        if (!seg->isChordRestType()
            || !seg->elist().at(track)
            || !seg->elist().at(track)->isChordRest()) {
            return false;
        }
        ChordRest* cr = toChordRest(seg->elist().at(track));
        bool hasBeam = cr->beam() && cr->up() == slur->up();
        bool hasTrem = false;
        if (cr->isChord()) {
            Chord* c = toChord(cr);
            hasTrem = c->tremoloTwoChord() && c->up() == slur->up();
        }
        if (!(hasBeam || hasTrem)) {
            return false;
        }
        if ((!seg->next() || seg->next()->isEndBarLineType()) && seg->measure()->nextMeasure()) {
            seg = seg->measure()->nextMeasure()->first();
        } else {
            seg = seg->next();
        }
    }
    return true;
}

void SlurTieLayout::avoidPreBendsOnTab(const Chord* sc, const Chord* ec, SlurTiePos* sp)
{
    GuitarBend* bendOnStart = nullptr;
    GuitarBend* bendOnEnd = nullptr;
    if (sc) {
        for (Note* note : sc->notes()) {
            GuitarBend* bf = note->bendFor();
            GuitarBend* bb = note->bendBack();
            if (bf && !bf->segmentsEmpty() && bf->type() == GuitarBendType::PRE_BEND && !bf->angledPreBend()) {
                bendOnStart = bf;
            } else if (bb && !bb->segmentsEmpty() && bb->type() == GuitarBendType::PRE_BEND && !bb->angledPreBend()) {
                bendOnStart = bb;
            }
            if (bendOnStart) {
                break;
            }
        }
    }
    if (ec) {
        for (Note* note : ec->notes()) {
            GuitarBend* bf = note->bendFor();
            GuitarBend* bb = note->bendBack();
            if (bf && !bf->segmentsEmpty() && bf->type() == GuitarBendType::PRE_BEND && !bf->angledPreBend()) {
                bendOnEnd = bf;
            } else if (bb && !bb->segmentsEmpty() && bb->type() == GuitarBendType::PRE_BEND && !bb->angledPreBend()) {
                bendOnEnd = bb;
            }
            if (bendOnEnd) {
                break;
            }
        }
    }

    if (bendOnStart) {
        sp->p1.rx() = std::max(sp->p1.x(), bendOnStart->frontSegment()->pos().x() + 0.33 * sc->spatium());
    }
    if (bendOnEnd) {
        sp->p2.rx() = std::min(sp->p2.x(), bendOnEnd->frontSegment()->pos().x() - 0.33 * ec->spatium());
    }
}

bool SlurTieLayout::tieSegmentShouldBeSkipped(const Tie* item)
{
    Note* startNote = item->startNote();
    StaffType* st = item->staff()->staffType(startNote ? startNote->tick() : Fraction(0, 1));
    if (!st || !st->isTabStaff()) {
        return false;
    }

    if (startNote && startNote->isContinuationOfBend()) {
        return true;
    }

    ShowTiedFret showTiedFret = item->style().value(Sid::tabShowTiedFret).value<ShowTiedFret>();

    return showTiedFret == ShowTiedFret::NONE;
}

TieSegment* SlurTieLayout::layoutTieFor(Tie* item, System* system)
{
    item->setPos(0, 0);

    if (!item->startNote()) {
        LOGD("no start note");
        return nullptr;
    }

    // do not layout ties in tablature if not showing back-tied fret marks
    if (tieSegmentShouldBeSkipped(item)) {
        if (!item->segmentsEmpty()) {
            item->eraseSpannerSegments();
        }

        return nullptr;
    }

    if (item->isPartialTie()) {
        return layoutPartialTie(toPartialTie(item));
    }

    calculateDirection(item);
    calculateIsInside(item);

    SlurTiePos sPos;
    sPos.p1 = computeDefaultStartOrEndPoint(item, Grip::START);

    computeStartAndEndSystem(item, sPos);

    int segmentCount = sPos.system1 == sPos.system2 ? 1 : 2;
    if (segmentCount == 2) {
        sPos.p2 = PointF(systemEndBarlineX(system), sPos.p1.y());
    } else {
        sPos.p2 = computeDefaultStartOrEndPoint(item, Grip::END);
    }

    correctForCrossStaff(item, sPos, sPos.system1 != sPos.system2 ? SpannerSegmentType::BEGIN : SpannerSegmentType::SINGLE);
    forceHorizontal(item, sPos);

    item->fixupSegments(segmentCount);
    TieSegment* segment = item->segmentAt(0);
    segment->setTrack(item->track());
    segment->setSpannerSegmentType(sPos.system1 != sPos.system2 ? SpannerSegmentType::BEGIN : SpannerSegmentType::SINGLE);
    segment->setSystem(system);   // Needed to populate System.spannerSegments
    segment->resetAdjustmentOffset();
    segment->mutldata()->allJumpPointsInactive = item->allJumpPointsInactive();

    const Chord* startChord = item->startNote()->chord();
    item->setTick(startChord->tick()); // Why is this here?? (M.S.)

    if (segment->autoplace() && !segment->isEdited()) {
        adjustX(segment, sPos, Grip::START);
        applyEndPointOffsetX(segment, sPos, Grip::START);
        if (segment->isSingleType()) {
            adjustX(segment, sPos, Grip::END);
            applyEndPointOffsetX(segment, sPos, Grip::END);
        }
    }

    adjustYforLedgerLines(segment, sPos);

    segment->ups(Grip::START).p = sPos.p1;
    segment->ups(Grip::END).p = sPos.p2;

    if (segment->autoplace() && !segment->isEdited()) {
        adjustY(segment);
    } else {
        computeBezier(segment);
    }

    addLineAttachPoints(segment); // add attach points to start and end note
    return segment;
}

TieSegment* SlurTieLayout::layoutTieBack(Tie* item, System* system, LayoutContext& ctx)
{
    Chord* chord = item->endNote() ? item->endNote()->chord() : nullptr;

    if (item->staffType() && item->staffType()->isTabStaff()) {
        // On TAB, the presence of this tie may require to add a parenthesis
        ChordLayout::layout(chord, ctx);
    }
    // do not layout ties in tablature if not showing back-tied fret marks
    if (tieSegmentShouldBeSkipped(item)) {
        if (!item->segmentsEmpty()) {
            item->eraseSpannerSegments();
        }

        return nullptr;
    }

    if (item->isPartialTie()) {
        return layoutPartialTie(toPartialTie(item));
    }

    SlurTiePos sPos;
    computeStartAndEndSystem(item, sPos);
    sPos.p2 = computeDefaultStartOrEndPoint(item, Grip::END);

    double x = system ? system->firstNoteRestSegmentX(true) : 0;
    double y = sPos.p2.y();
    sPos.p1 = PointF(x, y);

    item->fixupSegments(2);
    TieSegment* segment = item->segmentAt(1);
    segment->setTrack(item->track());
    segment->setSystem(system);
    segment->resetAdjustmentOffset();

    if (chord) {
        segment->setStaffMove(static_cast<int>(chord->vStaffIdx() - segment->staffIdx()));
    }

    if (segment->autoplace() || segment->score()->officialCompat()) {
        adjustY(segment);
    } else {
        // adjustY() would run on the previous layout's end points and leave adjustment
        // offsets behind, which the next drag turns into user offsets, so the handles
        // of a tie without autoplace could not be moved freely. Only reset the position.
        TieSegment::LayoutData* ldata = segment->mutldata();
        ldata->setPos(PointF());
        ldata->moveY(segment->staffOffsetY());
    }
    segment->setSpannerSegmentType(SpannerSegmentType::END);

    if (segment->autoplace() && !segment->isEdited()) {
        adjustX(segment, sPos, Grip::END);
        applyEndPointOffsetX(segment, sPos, Grip::END);
    }

    adjustYforLedgerLines(segment, sPos);

    segment->ups(Grip::START).p = sPos.p1;
    segment->ups(Grip::END).p = sPos.p2;

    if (segment->autoplace() && !segment->isEdited()) {
        adjustY(segment);
    } else {
        computeBezier(segment);
    }

    addLineAttachPoints(segment);
    return segment;
}

void SlurTieLayout::computeStartAndEndSystem(Tie* item, SlurTiePos& slurTiePos)
{
    Chord* startChord = item->startNote() ? item->startNote()->chord() : nullptr;
    Chord* endChord = item->endNote() ? item->endNote()->chord() : nullptr;

    System* startSystem = startChord ? startChord->measure()->system() : nullptr;

    System* endSystem = endChord ? endChord->measure()->system() : startSystem;

    if (!startSystem && !endSystem) {
        if (startChord) {
            Measure* m = startChord->measure();
            LOGD("No system: measure is %d has %d count %d", m->isMMRest(), m->hasMMRest(), m->mmRestCount());
        } else {
            LOGD("No start or end system for tie at ") << item->tick().toString();
        }
    }

    slurTiePos.system1 = startSystem;
    slurTiePos.system2 = endSystem;
}

//! NOTE Pure direction computation shared by calculateDirection() and neighbour tie checks so
//! auto-direction lookups do not depend on note layout traversal order.
static bool computeTieDirection(const Tie* item)
{
    if (!item->startNote() && !item->endNote()) {
        return item->up();
    }
    if (item->slurDirection() != DirectionV::AUTO) {
        return item->slurDirection() == DirectionV::UP;
    }

    const bool tieHasBothNotes = item->startNote() && item->endNote();

    const Note* primaryNote = item->startNote() ? item->startNote() : item->endNote();
    const Chord* primaryChord = primaryNote->chord();
    const Measure* primaryMeasure = primaryChord->measure();

    const Note* secondaryNote = tieHasBothNotes ? item->endNote() : nullptr;
    const Chord* secondaryChord = secondaryNote ? secondaryNote->chord() : nullptr;
    const Measure* secondaryMeasure = secondaryChord ? secondaryChord->measure() : nullptr;

    const std::vector<Note*>& notes = primaryChord->notes();
    const size_t n = notes.size();
    const StaffType* st = item->staff()->staffType(primaryNote ? primaryNote->tick() : Fraction(0, 1));
    const bool simpleException = st && st->isSimpleTabStaff();
    // if there are multiple voices, the tie direction goes on stem side
    if (primaryMeasure->hasVoices(primaryChord->staffIdx(), primaryChord->tick(), primaryChord->actualTicks())) {
        return simpleException ? isUpVoice(primaryChord->voice()) : primaryChord->up();
    }
    if (tieHasBothNotes && secondaryMeasure->hasVoices(secondaryChord->staffIdx(), secondaryChord->tick(),
                                                       secondaryChord->actualTicks())) {
        return simpleException ? isUpVoice(secondaryChord->voice()) : secondaryChord->up();
    }
    if (n == 1) {
        // single note
        if (tieHasBothNotes && primaryChord->up() != secondaryChord->up()) {
            // if stem direction is mixed, always up
            return true;
        }
        return !primaryChord->up();
    }

    // chords: first, find pivot point in chord (below which all ties curve down and above which all ties curve up)
    const Note* pivotPoint = nullptr;
    bool multiplePivots = false;
    for (size_t i = 0; i < n - 1; ++i) {
        if (!notes[i]->tieFor()) {
            continue; // don't include notes that don't have ties
        }
        for (size_t j = i + 1; j < n; ++j) {
            if (!notes[j]->tieFor()) {
                continue;
            }
            const int noteDiff = compareNotesPos(notes[i], notes[j]);
            if (!multiplePivots && std::abs(noteDiff) <= 1) {
                if (pivotPoint) {
                    multiplePivots = true;
                    pivotPoint = nullptr;
                } else {
                    pivotPoint = noteDiff < 0 ? notes[i] : notes[j];
                }
            }
        }
    }
    if (!pivotPoint) {
        // if the pivot point was not found (either there are no unisons/seconds or there are more than one),
        // determine if this note is in the lower or upper half of this chord
        int notesAbove = 0;
        int tiesAbove = 0;
        int notesBelow = 0;
        int tiesBelow = 0;
        int unisonTies = 0;
        for (size_t i = 0; i < n; ++i) {
            if (notes[i] == primaryNote) {
                continue;
            }
            const int noteDiff = compareNotesPos(primaryNote, notes[i]);
            if (noteDiff == 0) { // unison
                if (notes[i]->tieFor()) {
                    unisonTies++;
                }
            }
            if (noteDiff < 0) { // the note is above startNote
                notesAbove++;
                if (notes[i]->tieFor()) {
                    tiesAbove++;
                }
            }
            if (noteDiff > 0) { // the note is below startNote
                notesBelow++;
                if (notes[i]->tieFor()) {
                    tiesBelow++;
                }
            }
        }

        if (tiesAbove == 0 && tiesBelow == 0 && unisonTies == 0) {
            // this is the only tie in the chord.
            if (notesAbove == notesBelow) {
                return !primaryChord->up();
            }
            return notesAbove < notesBelow;
        }
        if (tiesAbove == tiesBelow) {
            // this note is dead center, so its tie should go counter to the stem direction
            return !primaryChord->up();
        }
        return tiesAbove < tiesBelow;
    }
    if (pivotPoint == primaryNote) {
        // the current note is the lower of the only second or unison in the chord; tie goes down.
        return false;
    }
    // if lower than the pivot, tie goes down, otherwise up
    return compareNotesPos(primaryNote, pivotPoint) >= 0;
}

//! NOTE In staff spaces. The case is the place of the note in its chord (the outer note on the side the tie
//! curves to, a note a second apart from a neighbour, any other inner note) and whether it is on a line
static double tieEndPointOffsetSp(const Tie* tie, const Note* note, Grip startOrEnd, bool vertical)
{
    const StaffType* staffType = note->staffType();
    if ((staffType && staffType->isTabStaff()) || tie->isLaissezVib() || tie->isPartialTie()) {
        return 0.0;
    }

    const Chord* chord = note->chord();
    const bool isOuter = tie->isOuterTieOfChord(startOrEnd);
    bool isSecond = false;
    if (!isOuter) {
        const int secondInsideLine = tie->up() ? note->line() + 1 : note->line() - 1;
        for (const Note* other : chord->notes()) {
            const Tie* otherTie = startOrEnd == Grip::START ? other->tieFor() : other->tieBack();
            if (other->line() == secondInsideLine && otherTie && computeTieDirection(otherTie) == tie->up()) {
                isSecond = true;
                break;
            }
        }
    }

    const bool onLine = note->line() % 2 == 0;

    Sid sid = Sid::NOSTYLE;
    if (isOuter) {
        sid = vertical ? (onLine ? Sid::tieOuterLineNoteOffsetY : Sid::tieOuterSpaceNoteOffsetY)
              : (onLine ? Sid::tieOuterLineNoteOffsetX : Sid::tieOuterSpaceNoteOffsetX);
    } else if (isSecond) {
        sid = vertical ? (onLine ? Sid::tieSecondLineNoteOffsetY : Sid::tieSecondSpaceNoteOffsetY)
              : (onLine ? Sid::tieSecondLineNoteOffsetX : Sid::tieSecondSpaceNoteOffsetX);
    } else {
        sid = vertical ? (onLine ? Sid::tieInnerLineNoteOffsetY : Sid::tieInnerSpaceNoteOffsetY)
              : (onLine ? Sid::tieInnerLineNoteOffsetX : Sid::tieInnerSpaceNoteOffsetX);
    }

    return tie->style().styleS(sid).val();
}

PointF SlurTieLayout::computeDefaultStartOrEndPoint(const Tie* tie, Grip startOrEnd)
{
    if (startOrEnd != Grip::START && startOrEnd != Grip::END) {
        return PointF();
    }

    bool start = startOrEnd == Grip::START;

    Note* note = start ? tie->startNote() : tie->endNote();
    Chord* chord = note ? note->chord() : nullptr;

    if (!chord) {
        return PointF();
    }

    PointF result = note->pos() + chord->pos() + chord->segment()->pos() + chord->measure()->pos();

    const bool up = tie->up();
    const bool inside = tie->isInside();
    const bool noteIsHiddenFret = note->shouldHideFret();
    const int upSign = up ? -1 : 1;
    const int leftRightSign = start ? +1 : -1;
    const double noteWidth = note->width();
    const double noteHeight = note->height();
    const double spatium = tie->spatium();

    double baseX = (inside && !noteIsHiddenFret) ? (start ? noteWidth : 0.0) : noteOpticalCenterForTie(note, up);
    double baseY = inside ? 0.0 : upSign * noteHeight / 2;

    result += PointF(baseX, baseY);

    double visualInsetSp = 0.0;
    if (inside || note->headGroup() == NoteHeadGroup::HEAD_SLASH || noteIsHiddenFret) {
        visualInsetSp = tie->style().styleS(Sid::tieInsideInset).val();
    } else if (note->hasAnotherStraightAboveOrBelow(up)) {
        visualInsetSp = tie->style().styleS(Sid::tieOutsideInsetChord).val();
    } else {
        visualInsetSp = tie->style().styleS(Sid::tieOutsideInset).val();
    }

    double visualInset = visualInsetSp * spatium * leftRightSign;
    const double yOffsetSp = tie->style().styleS(Sid::tieEndpointYOffset).val()
                             + tieEndPointOffsetSp(tie, note, startOrEnd, true);
    const double yOffset = yOffsetSp * spatium * upSign;

    result += PointF(visualInset, yOffset);

    return result;
}

//! NOTE After adjustX(), which replaces the x of an inner tie end by the clearance of the chord
void SlurTieLayout::applyEndPointOffsetX(TieSegment* tieSegment, SlurTiePos& sPos, Grip startOrEnd)
{
    const bool start = startOrEnd == Grip::START;

    const Tie* tie = tieSegment->tie();
    const Note* note = start ? tie->startNote() : tie->endNote();
    if (!note || note->shouldHideFret()) {
        return;
    }

    const double offset = tieEndPointOffsetSp(tie, note, startOrEnd, false) * tieSegment->spatium() * (start ? 1 : -1);
    if (muse::RealIsNull(offset)) {
        return;
    }

    PointF& tiePoint = start ? sPos.p1 : sPos.p2;
    tiePoint.setX(tiePoint.x() + offset);
}

double SlurTieLayout::noteOpticalCenterForTie(const Note* note, bool up)
{
    if (note->headGroup() == NoteHeadGroup::HEAD_SLASH) {
        double singleSlashWidth = note->symBbox(SymId::noteheadSlashHorizontalEnds).width();
        double noteWidth = note->headWidth();
        double center = note->style().styleS(Sid::tieSlashNoteheadCenterOffset).val() * note->spatium()
                        + 0.5 * (noteWidth - singleSlashWidth);
        return up ? note->ldata()->bbox().right() - center : note->ldata()->bbox().left() + center;
    }
    if (note->headDefinition()) {
        return note->headBBox().center().x();
    }
    SymId symId = note->ldata()->cachedNoteheadSym.value();
    PointF cutOutLeft = note->symSmuflAnchor(symId, up ? SmuflAnchorId::cutOutNW : SmuflAnchorId::cutOutSW);
    PointF cutOutRight = note->symSmuflAnchor(symId, up ? SmuflAnchorId::cutOutNE : SmuflAnchorId::cutOutSE);

    if (cutOutLeft.isNull() || cutOutRight.isNull()) {
        return 0.5 * note->width();
    }

    return 0.5 * (cutOutLeft.x() + cutOutRight.x());
}

void SlurTieLayout::createSlurSegments(Slur* item, LayoutContext& ctx)
{
    const ChordRest* startCR = item->startCR();
    const ChordRest* endCR = item->endCR();
    assert(startCR && endCR);

    const System* startSys = startCR->measure()->system();
    const System* endSys = endCR->measure()->system();

    const std::vector<System*>& systems = ctx.dom().systems();
    system_idx_t startSysIdx = muse::indexOf(systems, startSys);
    system_idx_t endSysIdx = muse::indexOf(systems, endSys);
    if (startSysIdx == muse::nidx || endSysIdx == muse::nidx) {
        return;
    }

    int segmentsNeeded = 0;
    for (system_idx_t i = startSysIdx; i <= endSysIdx; ++i) {
        if (systems.at(i)->vbox()) {
            continue;
        }
        ++segmentsNeeded;
    }
    int currentSegments = int(item->spannerSegments().size());

    if (currentSegments != segmentsNeeded) {
        item->fixupSegments(segmentsNeeded);
    }

    int segIdx = 0;
    for (system_idx_t i = startSysIdx; i <= endSysIdx; ++i) {
        System* system = systems.at(i);
        if (system->vbox()) {
            continue;
        }
        SlurSegment* lineSegm = item->segmentAt(segIdx++);
        lineSegm->setSystem(system);
        if (startSysIdx == endSysIdx) {
            lineSegm->setSpannerSegmentType(SpannerSegmentType::SINGLE);
        } else if (i == startSysIdx) {
            lineSegm->setSpannerSegmentType(SpannerSegmentType::BEGIN);
        } else if (i > 0 && i != endSysIdx) {
            lineSegm->setSpannerSegmentType(SpannerSegmentType::MIDDLE);
        } else if (i == endSysIdx) {
            lineSegm->setSpannerSegmentType(SpannerSegmentType::END);
        }
    }
}

void SlurTieLayout::adjustOverlappingSlurs(const std::list<SpannerSegment*>& spannerSegments)
{
    std::vector<SlurSegment*> segments;
    for (SpannerSegment* seg : spannerSegments) {
        if (seg->isSlurSegment()) {
            segments.push_back(toSlurSegment(seg));
        }
    }
    if (segments.size() <= 1) {
        return;
    }

    //how far vertically an endpoint should adjust to avoid other slur endpoints:
    const double spatium = segments.front()->spatium();
    const double slurCollisionVertOffset = segments.front()->style().styleS(Sid::slurOverlapOffsetY).val() * spatium;
    const double slurCollisionHorizOffset = segments.front()->style().styleS(Sid::slurOverlapOffsetX).val() * spatium;
    const double fuzzyHorizCompare = 0.25 * spatium;
    auto compare = [fuzzyHorizCompare](double x1, double x2) { return std::abs(x1 - x2) < fuzzyHorizCompare; };
    for (SlurSegment* slur1 : segments) {
        for (SlurSegment* slur2 : segments) {
            if (slur2 == slur1) {
                continue;
            }
            if (slur1->slur()->endChord() == slur2->slur()->startChord()
                && compare(slur1->ups(Grip::END).p.y(), slur2->ups(Grip::START).p.y())) {
                // A frozen (edited) slur keeps its shape; only the other one moves
                if (!slur1->isShapeFrozen()) {
                    slur1->ups(Grip::END).p.rx() -= slurCollisionHorizOffset;
                    SlurTieLayout::computeBezier(slur1);
                }
                if (!slur2->isShapeFrozen()) {
                    slur2->ups(Grip::START).p.rx() += slurCollisionHorizOffset;
                    SlurTieLayout::computeBezier(slur2);
                }
                continue;
            }

            SlurTieSegment* slurTie2 = toSlurTieSegment(slur2);

            // slurs don't collide with themselves or slurs on other staves
            if (slur1->vStaffIdx() != slurTie2->vStaffIdx()) {
                continue;
            }
            // slurs which don't overlap don't need to be checked
            if (slur1->ups(Grip::END).p.x() < slurTie2->ups(Grip::START).p.x()
                || slurTie2->ups(Grip::END).p.x() < slur1->ups(Grip::START).p.x()
                || slur1->slur()->up() != slurTie2->slurTie()->up()) {
                continue;
            }
            if (slur1->isShapeFrozen()) {
                continue;
            }
            // START POINT
            if (compare(slur1->ups(Grip::START).p.x(), slurTie2->ups(Grip::START).p.x())) {
                if (slur1->ups(Grip::END).p.x() > slurTie2->ups(Grip::END).p.x() || slurTie2->isTieSegment()) {
                    // slur1 is the "outside" slur
                    slur1->ups(Grip::START).p.ry() += slurCollisionVertOffset * (slur1->slur()->up() ? -1 : 1);
                    SlurTieLayout::computeBezier(slur1);
                }
            }
            // END POINT
            if (compare(slur1->ups(Grip::END).p.x(), slurTie2->ups(Grip::END).p.x())) {
                // slurs have the same endpoint
                if (slur1->ups(Grip::START).p.x() < slurTie2->ups(Grip::START).p.x() || slurTie2->isTieSegment()) {
                    // slur1 is the "outside" slur
                    slur1->ups(Grip::END).p.ry() += slurCollisionVertOffset * (slur1->slur()->up() ? -1 : 1);
                    SlurTieLayout::computeBezier(slur1);
                }
            }
        }
    }
}

LaissezVibSegment* SlurTieLayout::createLaissezVibSegment(LaissezVib* item)
{
    Chord* startChord = item->startNote()->chord();
    item->setTick(startChord->tick());

    calculateDirection(item);
    calculateIsInside(item);

    item->fixupSegments(1);
    LaissezVibSegment* segment = item->segmentAt(0);
    segment->setSpannerSegmentType(SpannerSegmentType::SINGLE);
    segment->setTrack(item->track());
    segment->setSystem(item->startNote()->chord()->segment()->measure()->system());
    segment->resetAdjustmentOffset();

    return segment;
}

void SlurTieLayout::calculateLaissezVibX(LaissezVibSegment* segment, SlurTiePos& sPos, bool smufl)
{
    LaissezVib* lv = segment->laissezVib();
    const bool useSmuflSymbol = smufl && (!segment->isEdited() || segment->score()->officialCompat());

    computeStartAndEndSystem(lv, sPos);
    sPos.p1 = computeDefaultStartOrEndPoint(lv, Grip::START);

    correctForCrossStaff(lv, sPos, SpannerSegmentType::SINGLE);

    if (segment->autoplace() && !segment->isEdited()) {
        adjustX(segment, sPos, Grip::START);
    }

    if (useSmuflSymbol) {
        LaissezVibSegment::LayoutData* ldata = segment->mutldata();
        ldata->symbol = lv->symId();
        ldata->setBbox(segment->symBbox(ldata->symbol));
        ldata->setShape(Shape(ldata->bbox(), segment));
        ldata->setMag(segment->laissezVib()->startNote()->mag());
    }

    const double width = useSmuflSymbol ? segment->width() : lv->absoluteFromSpatium(lv->minLength());

    sPos.p2 = PointF(sPos.p1.x() + width, sPos.p1.y());
}

void SlurTieLayout::calculateLaissezVibY(LaissezVibSegment* segment, SlurTiePos& sPos)
{
    LaissezVib* lv = segment->laissezVib();

    adjustYforLedgerLines(segment, sPos);

    Parenthesis* paren = lv->parentItem()->leftParen();
    Chord* chord = lv->startNote()->chord();
    const bool avoidStem = chord->stem() && chord->stem()->visible() && chord->up() == lv->up();
    if (paren && (!lv->isOuterTieOfChord(Grip::START) || avoidStem)) {
        RectF parenBbox = paren->ldata()->bbox().translated(paren->systemPos());
        double adj = sPos.p1.y() - (lv->up() ? parenBbox.top() : parenBbox.bottom());
        const double PAREN_LV_PADDING = segment->style().styleS(Sid::laissezVibParenthesisPadding).val()
                                        * segment->spatium();
        adj += PAREN_LV_PADDING * (lv->up() ? 1.0 : -1.0);
        sPos.p1.ry() -= adj;
        sPos.p2.ry() -= adj;
    }

    segment->ups(Grip::START).p = sPos.p1;
    segment->ups(Grip::END).p = sPos.p2;

    if (segment->autoplace() && !segment->isEdited()) {
        adjustY(segment);
    } else {
        computeBezier(segment);
    }
}

PartialTieSegment* SlurTieLayout::createPartialTieSegment(PartialTie* item)
{
    Chord* chord = item->isOutgoing() ? item->startNote()->chord() : item->endNote()->chord();
    item->setTick(chord->tick());

    calculateDirection(item);
    calculateIsInside(item);

    item->fixupSegments(1);
    PartialTieSegment* segment = item->segmentAt(0);
    segment->setSpannerSegmentType(SpannerSegmentType::SINGLE);
    segment->setSystem(chord->segment()->measure()->system());
    segment->setTrack(item->track());
    segment->resetAdjustmentOffset();
    segment->mutldata()->allJumpPointsInactive = item->allJumpPointsInactive();

    return segment;
}

PartialTieSegment* SlurTieLayout::layoutPartialTie(PartialTie* item)
{
    const bool outgoing = item->isOutgoing();
    PartialTieSegment* segment = createPartialTieSegment(item);
    SlurTiePos sPos;

    computeStartAndEndSystem(item, sPos);
    if (outgoing) {
        sPos.p1 = computeDefaultStartOrEndPoint(item, Grip::START);
    } else {
        sPos.p2 = computeDefaultStartOrEndPoint(item, Grip::END);
    }

    if (segment->autoplace() && !segment->isEdited()) {
        adjustX(segment, sPos, outgoing ? Grip::START : Grip::END);
    }

    setPartialTieEndPos(item, sPos);

    correctForCrossStaff(item, sPos, SpannerSegmentType::SINGLE);

    adjustYforLedgerLines(segment, sPos);

    segment->ups(Grip::START).p = sPos.p1;
    segment->ups(Grip::END).p = sPos.p2;

    if (segment->autoplace() && !segment->isEdited()) {
        adjustY(segment);
    } else {
        computeBezier(segment);
    }

    addLineAttachPoints(segment);

    return segment;
}

void SlurTieLayout::setPartialTieEndPos(PartialTie* item, SlurTiePos& sPos)
{
    const bool outgoing = item->isOutgoing();

    const Chord* chord = item->parentNote()->chord();
    const Segment* seg = chord->segment();
    const Measure* measure = seg->measure();
    const System* system = measure->system();

    if (seg->measure()->isFirstInSystem() && !outgoing) {
        sPos.p1 = PointF((system ? system->firstNoteRestSegmentX(true) : 0), sPos.p2.y());
        return;
    }

    auto shouldSkipSegment = [](const Segment* adjSeg, staff_idx_t staff) {
        bool inactiveOrInvisible = !adjSeg->isActive() || !adjSeg->enabled() || adjSeg->allElementsInvisible()
                                   || !adjSeg->hasElements(staff);
        bool isAboveStaff = adjSeg->isBreathType() || adjSeg->hasTimeSigAboveStaves();
        return inactiveOrInvisible || isAboveStaff;
    };

    const Segment* adjSeg = outgoing ? seg->next1() : seg->prev1();
    while (adjSeg && shouldSkipSegment(adjSeg, item->vStaffIdx())) {
        adjSeg = outgoing ? adjSeg->next1() : adjSeg->prev1();
    }

    double widthToSegment = 0.0;
    if (adjSeg) {
        EngravingItem* element = adjSeg->element(staff2track(item->vStaffIdx()));
        double elPos = 0.0;
        double elementWidth = 0.0;
        if (element) {
            const Shape& elemShape = element->shape();
            elPos = element->pos().x() + elemShape.bbox().x();
            elementWidth = elemShape.bbox().width();
        }

        const double elPosInSystemCoords = adjSeg->xPosInSystemCoords() + elPos;
        widthToSegment = outgoing ? elPosInSystemCoords - sPos.p1.x() : sPos.p2.x() - (elPosInSystemCoords + elementWidth);
        bool incomingFromBarline = !outgoing && element->isBarLine() && toBarLine(element)->barLineType() != BarLineType::START_REPEAT;
        widthToSegment -= item->style().styleMM(incomingFromBarline ? Sid::barlineToLineStartDistance : Sid::lineEndToBarlineDistance);
    }

    if (outgoing) {
        sPos.p2 = PointF(sPos.p1.x() + widthToSegment, sPos.p1.y());
    } else {
        sPos.p1 = PointF(sPos.p2.x() - widthToSegment, sPos.p2.y());
    }
}

void SlurTieLayout::layoutLaissezVibChord(Chord* chord, LayoutContext& ctx)
{
    // Laissez vib ties should all end at the same rightmost point while honouring each tie's minimum length
    // Ties drawn by MuseScore can start at differing points
    // SMuFL symbols will also start at the same point because they are of fixed length
    double chordLvEndPoint = -DBL_MAX;
    std::map<LaissezVibSegment*, SlurTiePos> lvSegmentsWithPositions;
    const bool smuflLayout = ctx.conf().styleB(Sid::laissezVibUseSmuflSym);

    for (const Note* note : chord->notes()) {
        LaissezVib* lv = note->laissezVib();
        if (!lv) {
            continue;
        }
        SlurTiePos sPos;
        LaissezVibSegment* lvSeg = createLaissezVibSegment(lv);

        calculateLaissezVibX(lvSeg, sPos, smuflLayout);

        chordLvEndPoint = std::max(chordLvEndPoint, sPos.p2.x());

        lvSegmentsWithPositions.insert({ lvSeg, sPos });
    }

    for (auto& segWithPos : lvSegmentsWithPositions) {
        LaissezVibSegment* lvSeg = segWithPos.first;
        const Note* note = lvSeg->laissezVib()->startNote();
        SlurTiePos sPos = segWithPos.second;
        const bool useSmuflSymbol = smuflLayout && (!lvSeg->isEdited() || lvSeg->score()->officialCompat());
        const double xDiff = chordLvEndPoint - sPos.p2.x();
        sPos.p2.setX(chordLvEndPoint);
        if (useSmuflSymbol) {
            sPos.p1.setX(sPos.p1.x() + xDiff);
        }

        calculateLaissezVibY(lvSeg, sPos);

        LaissezVibSegment::LayoutData* ldata = lvSeg->mutldata();
        if (useSmuflSymbol) {
            ldata->setBbox(lvSeg->symBbox(ldata->symbol));
            ldata->setShape(Shape(ldata->bbox(), lvSeg));
            ldata->setPos(sPos.p1);
        }

        const PointF chordPos = chord->pos() + chord->segment()->pos() + chord->measure()->pos();
        const PointF notePos = chordPos + note->pos();
        ldata->posRelativeToNote = sPos.p1 - notePos;
    }
}

void SlurTieLayout::correctForCrossStaff(Tie* tie, SlurTiePos& sPos, SpannerSegmentType type)
{
    Chord* startChord = tie->startNote() ? tie->startNote()->chord() : nullptr;
    Chord* endChord = tie->endNote() ? tie->endNote()->chord() : nullptr;

    if (!startChord) {
        return;
    }

    bool startStaffDiff = startChord->vStaffIdx() != tie->staffIdx();
    bool endStaffDiff = endChord ? endChord->vStaffIdx() != tie->staffIdx() : false;
    double curY1 = sPos.p1.y();
    double curY2 = sPos.p2.y();

    if (type == SpannerSegmentType::BEGIN) {
        // Cross-system start tie
        if (startStaffDiff && sPos.system1) {
            double yOrigin = sPos.system1->staff(tie->staffIdx())->y();
            double yMoved = sPos.system1->staff(startChord->vStaffIdx())->y();
            double yDiff = yMoved - yOrigin;
            sPos.p1.setY(curY1 + yDiff);
            sPos.p2.setY(curY2 + yDiff);
        }
    } else if (type == SpannerSegmentType::SINGLE) {
        // Same system single tie
        if (startStaffDiff && sPos.system1) {
            double yOrigin = sPos.system1->staff(tie->staffIdx())->y();
            double yMoved = sPos.system1->staff(startChord->vStaffIdx())->y();
            double yDiff = yMoved - yOrigin;
            sPos.p1.setY(curY1 + yDiff);
            if (tie->isLaissezVib()) {
                sPos.p2.setY(curY2 + yDiff);
                return;
            }
        }
        if (!endChord) {
            return;
        }
        if (endStaffDiff && sPos.system2) {
            double yOrigin = sPos.system2->staff(tie->staffIdx())->y();
            double yMoved = sPos.system2->staff(endChord->vStaffIdx())->y();
            double yDiff = yMoved - yOrigin;
            sPos.p2.setY(curY2 + yDiff);
        }
    }
}

void SlurTieLayout::forceHorizontal(Tie* tie, SlurTiePos& sPos)
{
    Note* startNote = tie->startNote();
    Note* endNote = tie->endNote();

    if (startNote && endNote
        && startNote->line() == endNote->line()
        && startNote->chord()->vStaffIdx() == endNote->chord()->vStaffIdx()) {
        double y1 = sPos.p1.y();
        double y2 = sPos.p2.y();
        double outerY = tie->up() ? std::min(y1, y2) : std::max(y1, y2);
        sPos.p1.setY(outerY);
        sPos.p2.setY(outerY);
    }
}

void SlurTieLayout::adjustX(TieSegment* tieSegment, SlurTiePos& sPos, Grip startOrEnd)
{
    bool start = startOrEnd == Grip::START;

    PointF& tiePoint = start ? sPos.p1 : sPos.p2;
    double resultingX = tiePoint.x();

    Tie* tie = tieSegment->tie();
    Note* note = start ? tie->startNote() : tie->endNote();
    const Note* otherNote = start ? tie->endNote() : tie->startNote();
    if (!note || note->shouldHideFret()) {
        return;
    }

    Chord* chord = note->chord();
    const Chord* otherChord = otherNote ? otherNote->chord() : nullptr;
    const Segment* chordSeg = chord->segment();
    const double spatium = tieSegment->spatium();
    const double padding = tie->style().styleS(Sid::tieItemPadding).val() * spatium * (start ? 1 : -1); // TODO: style
    const bool isGrace = (chord && chord->isGrace())
                         || ((otherChord && otherChord->isGrace()) && chord->segment() == otherChord->segment());

    PointF systemPos = chordSeg->pos() + chord->measure()->pos() + (isGrace ? chord->pos() : PointF());
    if (chord->vStaffIdx() != tieSegment->vStaffIdx()) {
        System* system = tieSegment->system();
        double yDiff = system->staff(chord->vStaffIdx())->y() - system->staff(tie->staffIdx())->y();
        systemPos += PointF(0.0, yDiff);
    }

    const bool isOuterTieOfChord = tie->isOuterTieOfChord(startOrEnd);

    TieDotsPlacement dotsPlacement = tie->style().styleV(Sid::tieDotsPlacement).value<TieDotsPlacement>();
    bool clearAllDots = start && dotsPlacement == TieDotsPlacement::AFTER_DOTS && !isOuterTieOfChord
                        && chord->dots() > 0 && !ChordLayout::chordHasDotsAllInvisible(chord);
    if (clearAllDots) {
        double dotsOuterEdge = -DBL_MAX;
        for (const Note* n : chord->notes()) {
            for (const NoteDot* dot : n->dots()) {
                dotsOuterEdge = std::max(dotsOuterEdge, dot->x() + dot->width() + n->x());
            }
        }
        dotsOuterEdge += systemPos.x();
        resultingX = dotsOuterEdge + padding;
        tieSegment->addAdjustmentOffset(PointF(resultingX - tiePoint.x(), 0.0), startOrEnd);
        tiePoint.setX(resultingX);
        return;
    }

    if (isOuterTieOfChord) {
        Tie* otherTie = start ? note->tieBack() : note->tieFor();
        if (otherTie) {
            // It may not have been laid out yet
            calculateDirection(otherTie);
            calculateIsInside(otherTie);
        }
        bool avoidOtherTie = otherTie && otherTie->up() == tie->up() && !otherTie->isInside();
        if (avoidOtherTie) {
            resultingX += tie->style().styleS(Sid::tieAdjacentTieInset).val() * spatium * (start ? 1 : -1);
        }
    }

    const bool avoidStem = chord->stem() && chord->stem()->visible() && chord->up() == tie->up();

    if (isOuterTieOfChord && !avoidStem) {
        tieSegment->addAdjustmentOffset(PointF(resultingX - tiePoint.x(), 0.0), startOrEnd);
        tiePoint.setX(resultingX);
        return;
    }

    Shape shape = isGrace ? chord->shape().translate(systemPos) : chordSeg->staffShape(chord->vStaffIdx()).translated(systemPos);
    bool ignoreDot = start && (isOuterTieOfChord || dotsPlacement == TieDotsPlacement::BEFORE_DOTS);
    bool ignoreLvSeg = tieSegment->isLaissezVibSegment();
    bool ignoreArpeggio = note == chord->downNote() && !tie->up();
    bool ignoreParen = tieSegment->isLaissezVibSegment() && start;
    auto ignoreAccidental = [&](const Accidental* acc) {
        bool accIsInwardOfTie = tie->up() ? acc->line() >= note->line() : acc->line() <= note->line();
        return !start && isOuterTieOfChord && accIsInwardOfTie;
    };

    static const std::set<ElementType> IGNORED_TYPES = {
        ElementType::HOOK,
        ElementType::STEM_SLASH,
        ElementType::LEDGER_LINE,
        ElementType::LYRICS,
        ElementType::HARMONY,
        ElementType::FRET_DIAGRAM
    };
    shape.remove_if([&](ShapeElement& s) {
        bool remove =  !s.item() || s.item() == note || muse::contains(IGNORED_TYPES, s.item()->type())
                      || (s.item()->isNoteDot() && ignoreDot)
                      || (s.item()->isAccidental() && ignoreAccidental(toAccidental(s.item())))
                      || (s.item()->isLaissezVibSegment() && ignoreLvSeg)
                      || (s.item()->isArpeggio() && ignoreArpeggio)
                      || (s.item()->isParenthesis() && ignoreParen)
                      || !s.item()->addToSkyline();
        return remove;
    });

    const double arcSideMargin = tie->style().styleS(Sid::tieItemDetectionMarginArcSide).val() * spatium;
    const double pointsSideMargin = tie->style().styleS(Sid::tieItemDetectionMarginOppositeSide).val() * spatium;
    const double yBelow = tiePoint.y() - (tie->up() ? arcSideMargin : pointsSideMargin);
    const double yAbove = tiePoint.y() + (tie->up() ? pointsSideMargin : arcSideMargin);
    double pointToClear = start ? shape.rightMostEdgeAtHeight(yBelow, yAbove)
                          : shape.leftMostEdgeAtHeight(yBelow, yAbove);

    pointToClear += padding;

    resultingX = start ? std::max(resultingX, pointToClear) : std::min(resultingX, pointToClear);

    adjustXforLedgerLines(tieSegment, start, chord, note, systemPos, padding, resultingX);

    tieSegment->addAdjustmentOffset(PointF(resultingX - tiePoint.x(), 0.0), startOrEnd);
    tiePoint.setX(resultingX);
}

void SlurTieLayout::adjustXforLedgerLines(TieSegment* tieSegment, bool start, Chord* chord, Note* note,
                                          const PointF& chordSystemPos, double padding, double& resultingX)
{
    if (tieSegment->tie()->isInside() || chord->ledgerLines().empty()) {
        return;
    }

    bool isOuterNote = note == chord->upNote() || note == chord->downNote();
    if (isOuterNote) {
        return;
    }

    bool ledgersAbove = false;
    bool ledgersBelow = false;
    for (LedgerLine* ledger : chord->ledgerLines()) {
        if (ledger->y() < 0.0) {
            ledgersAbove = true;
        } else {
            ledgersBelow = true;
        }
        if (ledgersAbove && ledgersBelow) {
            break;
        }
    }

    int noteLine = note->line();
    bool isOddLine = noteLine % 2 != 0;
    bool isAboveStaff = noteLine <= 0;
    bool isBelowStaff = noteLine >= 2 * (note->staff()->lines(note->tick()) - 1);
    bool isInsideStaff = !isAboveStaff && !isBelowStaff;
    if (isOddLine || isInsideStaff || (isAboveStaff && !ledgersAbove) || (isBelowStaff && !ledgersBelow)) {
        return;
    }

    Shape noteShape = note->shape();
    noteShape.remove_if([&](ShapeElement& s) {
        return !s.item()->addToSkyline() || s.item()->isNoteDot() || (tieSegment->isLaissezVibSegment() && s.item()->isLaissezVibSegment());
    });
    noteShape.translate(note->pos() + chordSystemPos);
    double xNoteEdge = (start ? noteShape.right() : -noteShape.left()) + padding;

    resultingX = start ? std::max(resultingX, xNoteEdge) : std::min(resultingX, xNoteEdge);
}

void SlurTieLayout::adjustYforLedgerLines(TieSegment* tieSegment, SlurTiePos& sPos)
{
    Tie* tie = tieSegment->tie();
    Note* note = tieSegment->isSingleBeginType() ? tie->startNote() : tie->endNote();
    if (!note) {
        return;
    }

    Chord* chord = note->chord();
    if (chord->ledgerLines().empty()) {
        return;
    }
    PointF chordSystemPos = chord->pos() + chord->segment()->pos() + chord->segment()->measure()->pos();
    PointF& tiePoint = tieSegment->isSingleBeginType() ? sPos.p1 : sPos.p2;
    double spatium = tie->spatium();
    int upSign = tie->up() ? -1 : 1;
    double margin = tie->style().styleS(Sid::tieLedgerLineMargin).val() * spatium;

    for (LedgerLine* ledger : chord->ledgerLines()) {
        PointF ledgerPos = ledger->pos() + chordSystemPos;
        double yDiff = upSign * (ledgerPos.y() - tiePoint.y());
        bool collision = yDiff > 0 && yDiff < margin;
        if (collision) {
            sPos.p1 += PointF(0.0, -upSign * (margin - yDiff));
            sPos.p2 += PointF(0.0, -upSign * (margin - yDiff));
            computeBezier(tieSegment);
            break;
        }
    }
}

void SlurTieLayout::adjustY(TieSegment* tieSegment)
{
    Staff* staff = tieSegment->score() ? tieSegment->score()->staff(tieSegment->vStaffIdx()) : nullptr;
    if (!staff) {
        return;
    }

    const double spatium = tieSegment->spatium();
    TieSegment::LayoutData* ldata = tieSegment->mutldata();

    ldata->setPos(PointF());
    ldata->moveY(tieSegment->staffOffsetY());

    Fraction tick = tieSegment->tick();

    computeBezier(tieSegment);

    bool up = tieSegment->tie()->up();
    int upSign = up ? -1 : 1;

    const double staffLineDist = staff->lineDistance(tick) * spatium;
    const double staffLineThickness = tieSegment->style().styleMM(Sid::staffLineWidth) * staff->staffMag(tick);

    // 1. Check for bad end point protrusion

    const double endPointY = tieSegment->ups(Grip::START).p.y();
    const int closestLineToEndpoints = up ? floor(endPointY / staffLineDist) : ceil(endPointY / staffLineDist);
    const bool isEndInsideStaff = closestLineToEndpoints >= 0 && closestLineToEndpoints < staff->lines(tick);
    const bool isEndInsideLedgerLines = !isEndInsideStaff && !tieSegment->tie()->isOuterTieOfChord(Grip::START);

    const double halfLineThicknessCorrection = 0.5 * staffLineThickness * upSign;
    const double protrusion = std::abs(endPointY - (closestLineToEndpoints * spatium - halfLineThicknessCorrection));
    const double badIntersectionLimit = tieSegment->style().styleS(Sid::tieEndpointStaffLineMargin).val()
                                        * spatium; // TODO: style

    bool badIntersection = protrusion < badIntersectionLimit && (isEndInsideStaff || isEndInsideLedgerLines);
    if (badIntersection) {
        double correctedY = closestLineToEndpoints * spatium + halfLineThicknessCorrection + badIntersectionLimit * upSign;
        tieSegment->addAdjustmentOffset(PointF(0.0, correctedY - endPointY), Grip::START);
        tieSegment->addAdjustmentOffset(PointF(0.0, correctedY - endPointY), Grip::END);
        tieSegment->ups(Grip::START).p.setY(correctedY);
        tieSegment->ups(Grip::END).p.setY(correctedY);
        computeBezier(tieSegment);
    }

    // 2. Check for bad arc protrusion

    RectF tieSegmentBBox = tieSegment->ldata()->bbox();
    double tieLength = tieSegmentBBox.width();
    double tieHeight = tieSegmentBBox.height();
    double midThickness = tieSegment->ldata()->midThickness() * 2;
    double yOuterApogee = up ? tieSegmentBBox.top() : tieSegmentBBox.bottom();
    double yInnerApogee = yOuterApogee - midThickness * upSign;
    double yMidApogee = 0.5 * (yOuterApogee + yInnerApogee);

    int closestLineToArc = round(yMidApogee / staffLineDist);
    bool isArcInsideStaff =  closestLineToArc >= 0 && closestLineToArc < staff->lines(tick);
    if (!isArcInsideStaff) {
        return;
    }

    double outwardMargin = -upSign * (yOuterApogee - (closestLineToArc * staffLineDist - halfLineThicknessCorrection));
    double inwardMargin = upSign * (yInnerApogee - (closestLineToArc * staffLineDist + halfLineThicknessCorrection));
    const double shortArcLimit = tieSegment->style().styleS(Sid::tieArcStaffLineShortLength).val();
    const double shortArcMargin = tieSegment->style().styleS(Sid::tieArcStaffLineMarginShort).val();
    const double arcMargin = tieSegment->style().styleS(Sid::tieArcStaffLineMargin).val();
    const double badArcIntersectionLimit = tieLength < shortArcLimit * spatium
                                           ? shortArcMargin * spatium : arcMargin * spatium;

    bool increaseArc = outwardMargin - 0.5 * badArcIntersectionLimit < inwardMargin;
    bool correctOutwards = inwardMargin < badArcIntersectionLimit && increaseArc;
    bool correctInwards = outwardMargin < badArcIntersectionLimit && !increaseArc;

    if (!correctInwards && !correctOutwards) {
        return;
    }

    bool isSmallTie = tieLength < tieSegment->style().styleS(Sid::tieSmallMaxLength).val() * spatium
                      && tieHeight < tieSegment->style().styleS(Sid::tieSmallMaxHeight).val() * spatium;
    // For ties this small, try to fit them within a staff space before changing their arc
    if (isSmallTie) {
        Tie* tie2 = tieSegment->tie();
        bool isInside = tie2->isInside();
        bool isOuterOfChord = tie2->isOuterTieOfChord(Grip::START) || tie2->isOuterTieOfChord(Grip::END);
        bool hasTiedSecondInside = tie2->hasTiedSecondInside();
        if (!isInside && !isOuterOfChord && !hasTiedSecondInside && !hasEndPointAboveNote(tieSegment)) {
            double currentY = tieSegment->ups(Grip::START).p.y();
            double yCorrection = -upSign * (badArcIntersectionLimit - outwardMargin);
            tieSegment->addAdjustmentOffset(PointF(0.0, yCorrection), Grip::START);
            tieSegment->addAdjustmentOffset(PointF(0.0, yCorrection), Grip::END);
            tieSegment->ups(Grip::START).p.setY(currentY + yCorrection);
            tieSegment->ups(Grip::END).p.setY(currentY + yCorrection);
            computeBezier(tieSegment);
            return;
        } else {
            correctOutwards = true;
        }
    }

    double arcCorrection = correctOutwards ? (badArcIntersectionLimit - inwardMargin) : (badArcIntersectionLimit - outwardMargin);
    double maxArcCorrection = tieSegment->style().styleD(Sid::tieMaxArcCorrectionRatio) * tieHeight;
    double rest = arcCorrection > maxArcCorrection ? arcCorrection - maxArcCorrection : 0.0;
    arcCorrection = std::min(arcCorrection, maxArcCorrection);
    if (correctOutwards) {
        if (rest > 0) {
            rest *= upSign;
            double currentY = tieSegment->ups(Grip::START).p.y();
            tieSegment->addAdjustmentOffset(PointF(0.0, rest), Grip::START);
            tieSegment->addAdjustmentOffset(PointF(0.0, rest), Grip::END);
            tieSegment->ups(Grip::START).p.setY(currentY + rest);
            tieSegment->ups(Grip::END).p.setY(currentY + rest);
        }
        computeBezier(tieSegment, PointF(0.0, -arcCorrection));
    } else if (correctInwards) {
        computeBezier(tieSegment, PointF(0.0, arcCorrection));
    }
}

bool SlurTieLayout::hasEndPointAboveNote(TieSegment* tieSegment)
{
    Note* startNote = tieSegment->tie()->startNote();
    Note* endNote = tieSegment->tie()->endNote();

    if ((tieSegment->isSingleBeginType() && !startNote) || (tieSegment->isSingleEndType() && !endNote)) {
        return false;
    }

    Chord* startChord = startNote->chord();
    PointF startNotePos = startNote->pos() + startChord->pos() + startChord->segment()->pos() + startChord->measure()->pos();

    Chord* endChord = endNote->chord();
    PointF endNotePos = endNote->pos() + endChord->pos() + endChord->segment()->pos() + endChord->measure()->pos();

    PointF tieStartPos = tieSegment->ups(Grip::START).pos();
    PointF tieEndPos = tieSegment->ups(Grip::END).pos();

    return (tieStartPos.x() < startNotePos.x() + startNote->width() && !startNote->shouldHideFret())
           || (tieEndPos.x() > endNotePos.x() && !endNote->shouldHideFret());
}

void SlurTieLayout::resolveVerticalTieCollisions(const std::vector<TieSegment*>& stackedTies)
{
    if (stackedTies.size() < 2) {
        return;
    }

    std::list<TieSegment*> downwardTies;
    std::list<TieSegment*> upwardTies;
    for (TieSegment* tieSegment : stackedTies) {
        if (!tieSegment->tie()->up()) {
            downwardTies.push_front(tieSegment);
        } else {
            upwardTies.push_back(tieSegment);
        }
    }

    auto fixTieCollision = [](TieSegment* thisTie, TieSegment* nextTie) {
        double spatium = thisTie->spatium();
        bool up = thisTie->tie()->up();
        int upSign = up ? -1 : 1;

        double thisTieOuterY = up ? thisTie->ldata()->bbox().top() : thisTie->ldata()->bbox().bottom();
        double nextTieInnerY = (up ? nextTie->ldata()->bbox().top() : nextTie->ldata()->bbox().bottom())
                               - upSign * 2 * nextTie->ldata()->midThickness();
        double clearanceMargin = thisTie->style().styleS(Sid::tieStackedClearance).val() * spatium;
        bool collision = upSign * (nextTieInnerY - thisTieOuterY) < clearanceMargin;
        if (!collision) {
            return;
        }

        if (!thisTie->score()) {
            return;
        }
        Staff* staff = thisTie->score() ? thisTie->score()->staff(thisTie->vStaffIdx()) : nullptr;
        if (!staff) {
            return;
        }

        Fraction tick = thisTie->tick();
        double yMidPoint = 0.5 * (thisTieOuterY + nextTieInnerY);
        double halfLineDist = 0.5 * staff->lineDistance(tick) * spatium;
        int midLine = round(yMidPoint / halfLineDist);
        bool insideStaff = midLine >= -1 && midLine <= 2 * (staff->lines(tick) - 1) + 1;
        if (insideStaff) {
            yMidPoint = midLine * halfLineDist;
        }

        double thisTieYCorrection = yMidPoint - upSign * 0.5 * clearanceMargin - thisTieOuterY;
        double nextTieYCorrection = yMidPoint + upSign * 0.5 * clearanceMargin - nextTieInnerY;

        double thisShoulderOff = thisTie->adjustmentOffset(Grip::BEZIER1).y();
        double nextShoulderOff = nextTie->adjustmentOffset(Grip::BEZIER1).y();
        // Subtract it otherwise it gets summed twice
        thisTie->addAdjustmentOffset(PointF(0.0, -thisShoulderOff), Grip::BEZIER1);
        thisTie->addAdjustmentOffset(PointF(0.0, -thisShoulderOff), Grip::BEZIER2);
        nextTie->addAdjustmentOffset(PointF(0.0, -nextShoulderOff), Grip::BEZIER1);
        nextTie->addAdjustmentOffset(PointF(0.0, -nextShoulderOff), Grip::BEZIER2);

        computeBezier(thisTie, PointF(0.0, -upSign * (thisShoulderOff + thisTieYCorrection)));
        computeBezier(nextTie, PointF(0.0, -upSign * (nextShoulderOff + nextTieYCorrection)));
    };

    if (upwardTies.size() >= 2) {
        for (auto it = upwardTies.begin(); std::next(it, 1) != upwardTies.end(); ++it) {
            TieSegment* thisTie = *it;
            TieSegment* nextTie = *(std::next(it, 1));
            fixTieCollision(thisTie, nextTie);
        }
    }

    if (downwardTies.size() >= 2) {
        for (auto it = downwardTies.begin(); std::next(it, 1) != downwardTies.end(); ++it) {
            TieSegment* thisTie = *it;
            TieSegment* nextTie = *(std::next(it, 1));
            fixTieCollision(thisTie, nextTie);
        }
    }
}

void SlurTieLayout::computeUp(Slur* slur, LayoutContext& ctx)
{
    switch (slur->slurDirection()) {
    case DirectionV::UP:
        slur->setUp(true);
        break;
    case DirectionV::DOWN:
        slur->setUp(false);
        break;
    case DirectionV::AUTO:
    {
        //
        // assumption:
        // slurs have only chords or rests as start/end elements
        //
        ChordRest* chordRest1 = slur->startCR();
        ChordRest* chordRest2 = slur->endCR();
        if (chordRest1 == 0 || chordRest2 == 0) {
            slur->setUp(true);
            break;
        }
        Chord* chord1 = slur->startCR()->isChord() ? toChord(slur->startCR()) : 0;
        Chord* chord2 = slur->endCR()->isChord() ? toChord(slur->endCR()) : 0;
        if (chord2 && !chord2->staff()->isDrumStaff(chord2->tick())
            && slur->startCR()->measure()->system() != slur->endCR()->measure()->system()) {
            // HACK: if the end chord is in a different system, it may have never been laid out yet.
            // But we need to know its direction to decide slur direction, so need to compute it here.
            for (Note* note : chord2->notes()) {
                note->updateLine(); // because chord direction is based on note lines
            }

            ChordLayout::computeUp(chord2, ctx);
        }

        if (chord1 && chord1->beam() && chord1->beam()->cross()) {
            // TODO: stem direction is not finalized, so we cannot use it here
            slur->setUp(true);
            break;
        }

        slur->setUp(!(chordRest1->up()));

        // Check if multiple voices
        bool multipleVoices = false;
        Measure* m1 = chordRest1->measure();
        while (m1 && m1->tick() <= chordRest2->tick()) {
            if ((m1->hasVoices(chordRest1->staffIdx(), slur->tick(), slur->ticks() + chordRest2->ticks()))
                && chord1) {
                multipleVoices = true;
                break;
            }
            m1 = m1->nextMeasure();
        }
        if (multipleVoices) {
            // slurs go on the stem side
            if (chordRest1->voice() > 0 || chordRest2->voice() > 0) {
                slur->setUp(false);
            } else {
                slur->setUp(true);
            }
        } else if (chord1 && chord2 && !chord1->isGrace() && isDirectionMixture(chord1, chord2, ctx)) {
            // slurs go above if there are mixed direction stems between c1 and c2
            // but grace notes are exceptions
            slur->setUp(true);
        } else if (chord1 && chord2 && chord1->isGrace() && chord2 != chord1->parent() && isDirectionMixture(chord1, chord2, ctx)) {
            slur->setUp(true);
        }
    }
    break;
    }
}

void SlurTieLayout::computeBezier(TieSegment* tieSeg, PointF shoulderOffset)
{
    const PointF tieStart = tieSeg->ups(Grip::START).p + tieSeg->ups(Grip::START).off;
    const PointF tieEnd = tieSeg->ups(Grip::END).p + tieSeg->ups(Grip::END).off;

    PointF tieEndNormalized = tieEnd - tieStart;  // normalize to zero
    if (muse::RealIsNull(tieEndNormalized.x())) {
        return;
    }

    const double tieAngle = atan(tieEndNormalized.y() / tieEndNormalized.x()); // angle required from tie start to tie end--zero if horizontal
    Transform t;
    t.rotateRadians(-tieAngle);  // rotate so that we are working with horizontal ties regardless of endpoint height difference
    tieEndNormalized = t.map(tieEndNormalized);  // apply that rotation
    shoulderOffset = t.map(shoulderOffset);  // also apply to shoulderOffset

    const double _spatium = tieSeg->spatium();
    const double tieWidth = tieEndNormalized.x();
    const double tieLengthInSp = tieWidth / _spatium;

    const TieCurveShape curveShape = computeTieCurveShape(tieSeg, tieWidth, tieLengthInSp);
    double shoulderH = curveShape.shoulderHeight - shoulderOffset.y();

    PointF shoulderAdjustOffset = tieSeg->tie()->up() ? PointF(0.0, shoulderOffset.y()) : PointF(0.0, -shoulderOffset.y());
    tieSeg->addAdjustmentOffset(shoulderAdjustOffset, Grip::BEZIER1);
    tieSeg->addAdjustmentOffset(shoulderAdjustOffset, Grip::BEZIER2);

    if (!tieSeg->tie()->up()) {
        shoulderH = -shoulderH;
    }

    // Keep the two shoulder points equidistant from the tie's mid-point so the
    // shape stays symmetric (both endpoints get the same slope). Any horizontal
    // shoulder offset shifts both points by the same amount.
    const double bezier1X = (tieWidth - curveShape.controlDistance) * .5 + shoulderOffset.x();
    const double bezier2X = bezier1X + curveShape.controlDistance;

    const PointF tieDrag = PointF(tieWidth * .5, 0.0);

    const PointF bezier1(bezier1X, -shoulderH);
    const PointF bezier2(bezier2X, -shoulderH);

    computeMidThickness(tieSeg, tieLengthInSp);

    const double midThickness = tieSeg->ldata()->midThickness();
    PointF tieThickness(0.0, midThickness);

    const PointF bezier1Offset = t.map(tieSeg->ups(Grip::BEZIER1).off);
    const PointF bezier2Offset = t.map(tieSeg->ups(Grip::BEZIER2).off);

    //-----------------------------------calculate p6
    const PointF bezier1Final = bezier1 + bezier1Offset;
    const PointF bezier2Final = bezier2 + bezier2Offset;

    const PointF tieShoulder = 0.5 * (bezier1Final + bezier2Final);
    //-----------------------------------

    PainterPath path;
    // Classic two-cubic "lens": the top and bottom edges are analytic cubic
    // Beziers, so the silhouette stays smooth at any zoom (no polyline faceting).
    // Solid ties are a closed lens that includes the end width, to be filled
    // without a pen; dotted/dashed ties keep only the thin top edge to be stroked.
    if (tieSeg->tie()->styleType() == SlurStyleType::Solid) {
        const SlurTieEndStyle endStyle = SlurTieEndStyle(tieSeg->style().styleI(Sid::tieEndStyle));
        path = buildSolidLensPath(PointF(), bezier1Final, bezier2Final, tieEndNormalized, tieThickness,
                                  solidEndHalfWidth(tieSeg), endStyle);
    } else {
        path.moveTo(PointF());
        path.cubicTo(bezier1Final - tieThickness, bezier2Final - tieThickness, tieEndNormalized);
    }

    // translate back
    t.reset();
    t.translate(tieStart.x(), tieStart.y());
    t.rotateRadians(tieAngle);
    path = t.map(path);
    tieSeg->mutldata()->path.set_value(path);

    tieSeg->ups(Grip::BEZIER1).p = t.map(bezier1);
    tieSeg->ups(Grip::BEZIER2).p = t.map(bezier2);
    tieSeg->ups(Grip::END).p = t.map(tieEndNormalized) - tieSeg->ups(Grip::END).off;
    tieSeg->ups(Grip::DRAG).p = t.map(tieDrag);
    tieSeg->ups(Grip::SHOULDER).p = t.map(tieShoulder);

    fillShape(tieSeg, tieLengthInSp);
}

void SlurTieLayout::computeBezier(SlurSegment* slurSeg, PointF shoulderOffset)
{
    /* ************************************************
     * LEGEND: pp1 = start point
     *         pp2 = end point
     *         p2 = end point (in slur coordinates)
     *         p3 = first bezier point (in slur coord.)
     *         p4 = second bezier point (in slur coord.)
     *         p5 = whole slur drag point (in slur coord.)
     *         p6 = shoulder drag point (in slur coord.)
     * REMEMBER! ups().pos() = ups().p + ups().off
     * ***********************************************/
    if (slurSeg->isShapeFrozen()) {
        computeFrozenBezier(slurSeg, shoulderOffset);
        return;
    }

    // Avoid bad staff line intersections
    if (slurSeg->autoplace()) {
        adjustEndPoints(slurSeg);
    }
    // If end point adjustment is locked, restore the endpoints to
    // where they were before
    if (slurSeg->isEndPointsEdited()) {
        slurSeg->ups(Grip::START).off += slurSeg->endPointOff1();
        slurSeg->ups(Grip::END).off += slurSeg->endPointOff2();
    }
    // Get start and end points (have been calculated before)
    PointF pp1 = slurSeg->ups(Grip::START).p + slurSeg->ups(Grip::START).off;
    PointF pp2 = slurSeg->ups(Grip::END).p + slurSeg->ups(Grip::END).off;
    // Keep track of the original value before it gets changed
    PointF oldp1 = pp1;
    PointF oldp2 = pp2;

    // Set up coordinate transforms
    // CAUTION: transform operations are applies in reverse order to how
    // they are added to the transformation.
    double slurAngle = slurAngleFromEndpoints(pp1, pp2);
    Transform rotate;
    rotate.rotateRadians(-slurAngle);
    Transform toSlurCoordinates;
    toSlurCoordinates.rotateRadians(-slurAngle);
    toSlurCoordinates.translate(-pp1.x(), -pp1.y());
    Transform toSystemCoordinates = toSlurCoordinates.inverted();
    // Transform p2 and shoulder offset
    PointF p2 = toSlurCoordinates.map(pp2);
    shoulderOffset = rotate.map(shoulderOffset);

    // COMPUTE DEFAULT SLUR SHAPE
    // Compute default shoulder height and width
    double _spatium  = slurSeg->spatium();
    double shoulderW; // expressed as fraction of slur-length
    double d = p2.x() / _spatium;

    if (d < 0) {
        //! NOTE A negative d means that end point is before the start point.
        //! This only exists as a temporary state when horizontal spacing hasn't yet been computed,
        //! and it makes no sense for any of the following calculations
        if (slurSeg->isEndPointsEdited()) {
            // The adjustment was folded into the offsets above; do not fold it in again next time
            slurSeg->setEndPointOff1(PointF());
            slurSeg->setEndPointOff2(PointF());
        }
        return;
    }

    const MStyle& style = slurSeg->style();
    if (d < style.styleS(Sid::slurShoulderLengthShort).val()) {
        shoulderW = style.styleD(Sid::slurShoulderWidthShort);
    } else if (d < style.styleS(Sid::slurShoulderLengthMedium).val()) {
        shoulderW = style.styleD(Sid::slurShoulderWidthMedium);
    } else if (d < style.styleS(Sid::slurShoulderLengthLong).val()) {
        shoulderW = style.styleD(Sid::slurShoulderWidthLong);
    } else {
        shoulderW = style.styleD(Sid::slurShoulderWidthVeryLong);
    }

    double shoulderH = computeShoulderHeight(slurSeg, d, shoulderOffset);

    double c    = p2.x();
    double c1   = (c - c * shoulderW) * .5 + shoulderOffset.x();
    double c2   = c1 + c * shoulderW + shoulderOffset.x();
    PointF p3(c1, -shoulderH);
    PointF p4(c2, -shoulderH);
    // Set Bezier points default position
    slurSeg->ups(Grip::BEZIER1).p  = toSystemCoordinates.map(p3);
    slurSeg->ups(Grip::BEZIER2).p  = toSystemCoordinates.map(p4);
    // Add offsets. In multi-Bezier mode the endpoint handles are slope-only
    // controls, so they must not move the baseline used for the inner knots.
    const bool useBezierKnotControls = slurSeg->useBezierKnotControls();
    p3 += shoulderOffset;
    p4 += shoulderOffset;
    if (!useBezierKnotControls) {
        p3 += rotate.map(slurSeg->ups(Grip::BEZIER1).off);
        p4 += rotate.map(slurSeg->ups(Grip::BEZIER2).off);
    }
    slurSeg->ups(Grip::BEZIER1).off += rotate.inverted().map(shoulderOffset);
    slurSeg->ups(Grip::BEZIER2).off += rotate.inverted().map(shoulderOffset);

    // ADAPT SLUR SHAPE AND ENDPOINT POSITION
    // to clear collisions with underlying items
    if (slurSeg->autoplace() && !slurSeg->isTappingHalfSlurSegment()) {
        avoidCollisions(slurSeg, pp1, p2, p3, p4, toSystemCoordinates, slurAngle);
    }

    // Re-check end points for bad staff line collisions
    slurSeg->ups(Grip::START).p = pp1 - slurSeg->ups(Grip::START).off;
    slurSeg->ups(Grip::END).p = toSystemCoordinates.map(p2) - slurSeg->ups(Grip::END).off;
    adjustEndPoints(slurSeg);
    PointF newpp1 = slurSeg->ups(Grip::START).p + slurSeg->ups(Grip::START).off;
    PointF difference = rotate.map(newpp1 - pp1);
    pp1 = newpp1;
    pp2 = slurSeg->ups(Grip::END).p + slurSeg->ups(Grip::END).off;
    p3 -= difference;
    p4 -= difference;
    // Keep track of how much the end points position has changed
    if (!slurSeg->isEndPointsEdited()) {
        slurSeg->setEndPointOff1(pp1 - oldp1);
        slurSeg->setEndPointOff2(pp2 - oldp2);
    } else {
        slurSeg->setEndPointOff1(PointF());
        slurSeg->setEndPointOff2(PointF());
    }
    // Recompute the transformation because pp1 and pp1 may have changed
    toSlurCoordinates.reset();
    toSlurCoordinates.rotateRadians(-slurAngle);
    toSlurCoordinates.translate(-pp1.x(), -pp1.y());
    toSystemCoordinates = toSlurCoordinates.inverted();
    p2 = toSlurCoordinates.map(pp2);

    if (shoulderOffset.isNull()) {
        recordAutoShape(slurSeg, pp1, pp2, p2, p3, p4, rotate, slurAngle);
    }

    finishBezier(slurSeg, p2, p3, p4, rotate, toSystemCoordinates);
}

//---------------------------------------------------------
//   recordAutoShape
//    Keep what layout added to the default shape, so the next edit can freeze it.
//    p2, p3 and p4 are in the final slur frame (origin pp1, angle slurAngle).
//---------------------------------------------------------

void SlurTieLayout::recordAutoShape(SlurSegment* slurSeg, const PointF& pp1, const PointF& pp2, const PointF& p2, const PointF& p3,
                                    const PointF& p4, const Transform& rotate, double slurAngle)
{
    if (!slurSeg->autoplace() || slurSeg->isTappingHalfSlurSegment() || p2.x() <= 0.0) {
        slurSeg->setLastAutoShape(std::nullopt);
        return;
    }

    const double sp = slurSeg->style().spatium();
    PointF bezier1 = p3;
    PointF bezier2 = p4;
    if (!slurSeg->useBezierKnotControls()) {
        bezier1 -= rotate.map(slurSeg->ups(Grip::BEZIER1).off);
        bezier2 -= rotate.map(slurSeg->ups(Grip::BEZIER2).off);
    }

    SlurSegment::FrozenShape shape;
    shape.startShift = (pp1 - slurSeg->autoStartPoint() - slurSeg->ups(Grip::START).off) / sp;
    shape.endShift = (pp2 - slurSeg->autoEndPoint() - slurSeg->ups(Grip::END).off) / sp;
    shape.bezier1 = PointF(bezier1.x() / p2.x(), bezier1.y() / sp);
    shape.bezier2 = PointF(bezier2.x() / p2.x(), bezier2.y() / sp);
    shape.angleDelta = slurAngle - slurAngleFromEndpoints(pp1, pp2);
    slurSeg->setLastAutoShape(shape);
}

//---------------------------------------------------------
//   computeFrozenBezier
//    An edited slur replays the automatic shape frozen at its first edit instead of running
//    collision avoidance again, so changes under it no longer reshape it. Its end points still
//    follow the notes, and the shape stretches with the slur's length.
//---------------------------------------------------------

void SlurTieLayout::computeFrozenBezier(SlurSegment* slurSeg, PointF shoulderOffset)
{
    const SlurSegment::FrozenShape& frozen = *slurSeg->frozenShape();
    const double sp = slurSeg->style().spatium();

    const PointF pp1 = slurSeg->autoStartPoint() + slurSeg->ups(Grip::START).off + frozen.startShift * sp;
    const PointF pp2 = slurSeg->autoEndPoint() + slurSeg->ups(Grip::END).off + frozen.endShift * sp;
    slurSeg->setEndPointOff1(PointF());
    slurSeg->setEndPointOff2(PointF());

    const double slurAngle = slurAngleFromEndpoints(pp1, pp2) + frozen.angleDelta;
    Transform rotate;
    rotate.rotateRadians(-slurAngle);
    Transform toSlurCoordinates;
    toSlurCoordinates.rotateRadians(-slurAngle);
    toSlurCoordinates.translate(-pp1.x(), -pp1.y());
    const Transform toSystemCoordinates = toSlurCoordinates.inverted();
    const PointF p2 = toSlurCoordinates.map(pp2);
    if (p2.x() <= 0.0) {
        //! NOTE Temporary state before horizontal spacing is computed, see computeBezier
        return;
    }

    shoulderOffset = rotate.map(shoulderOffset);
    PointF p3 = PointF(frozen.bezier1.x() * p2.x(), frozen.bezier1.y() * sp) + shoulderOffset;
    PointF p4 = PointF(frozen.bezier2.x() * p2.x(), frozen.bezier2.y() * sp) + shoulderOffset;
    if (!slurSeg->useBezierKnotControls()) {
        p3 += rotate.map(slurSeg->ups(Grip::BEZIER1).off);
        p4 += rotate.map(slurSeg->ups(Grip::BEZIER2).off);
    }
    slurSeg->ups(Grip::BEZIER1).off += rotate.inverted().map(shoulderOffset);
    slurSeg->ups(Grip::BEZIER2).off += rotate.inverted().map(shoulderOffset);
    enforceSlurShapeRules(slurSeg->slur()->up(), pp1, p2, p3, p4, toSystemCoordinates,
                          slurSeg->style().styleD(Sid::slurMaxHeightToLengthRatio));

    slurSeg->ups(Grip::START).p = pp1 - slurSeg->ups(Grip::START).off;
    slurSeg->ups(Grip::END).p = pp2 - slurSeg->ups(Grip::END).off;

    finishBezier(slurSeg, p2, p3, p4, rotate, toSystemCoordinates);
}

//---------------------------------------------------------
//   finishBezier
//    Thickness, grips, path and shape from the final points in the slur frame.
//---------------------------------------------------------

void SlurTieLayout::finishBezier(SlurSegment* slurSeg, const PointF& p2, const PointF& p3, const PointF& p4, const Transform& rotate,
                                 const Transform& toSystemCoordinates)
{
    // Set slur thickness
    computeMidThickness(slurSeg, p2.x() / slurSeg->spatium());
    PointF thick(0.0, slurSeg->ldata()->midThickness());

    if (slurSeg->useBezierKnotControls() && computeMultiBezierPath(slurSeg, p2, p3, p4, rotate, toSystemCoordinates)) {
        return;
    }

    // Calculate p5 and p6
    PointF p5 = 0.5 * p2; // mid-point between pp1 and p2
    PointF p6 = 0.5 * (p3 + p4); // mid-point between p3 and p4

    // Update all slur points after collision avoidance
    slurSeg->ups(Grip::BEZIER1).p  = toSystemCoordinates.map(p3) - slurSeg->ups(Grip::BEZIER1).off;
    slurSeg->ups(Grip::BEZIER2).p  = toSystemCoordinates.map(p4) - slurSeg->ups(Grip::BEZIER2).off;
    slurSeg->ups(Grip::DRAG).p     = toSystemCoordinates.map(p5);
    slurSeg->ups(Grip::SHOULDER).p = toSystemCoordinates.map(p6);

    // Set path: solid slurs are a closed lens that includes the end width, to be filled without a pen;
    // dotted/dashed slurs keep only the top edge to be stroked
    PainterPath path;
    if (slurSeg->slur()->styleType() == SlurStyleType::Solid) {
        const SlurTieEndStyle endStyle = SlurTieEndStyle(slurSeg->style().styleI(Sid::slurEndStyle));
        path = buildSolidLensPath(PointF(), p3, p4, p2, thick, solidEndHalfWidth(slurSeg), endStyle);
    } else {
        path.moveTo(PointF());
        path.cubicTo(p3 - thick, p4 - thick, p2);
    }

    path = toSystemCoordinates.map(path);
    slurSeg->mutldata()->path.set_value(path);

    fillShape(slurSeg, p2.x() / slurSeg->spatium());
}

double SlurTieLayout::computeShoulderHeight(SlurSegment* slurSeg, double slurLengthInSp, PointF shoulderOffset)
{
    double spatium = slurSeg->spatium();
    const MStyle& style = slurSeg->style();

    if (slurSeg->isTappingHalfSlurSegment()) {
        const bool isTab = slurSeg->staffType()->isTabStaff();
        const Sid heightSid = isTab ? Sid::tappingHalfSlurHeightTab : Sid::tappingHalfSlurHeight;
        double shoulderH = style.styleS(heightSid).val() * spatium;
        return slurSeg->slur()->up() ? shoulderH : -shoulderH;
    }

    double shoulderH = style.styleD(Sid::slurShoulderHeightFactor) * sqrt(slurLengthInSp) * spatium;

    const double shoulderReduction = style.styleD(Sid::slurOverBeamsHeightFactor);
    if (isOverBeams(slurSeg->slur())) {
        shoulderH *= shoulderReduction;
    }

    shoulderH -= shoulderOffset.y();
    if (!slurSeg->slur()->up()) {
        shoulderH = -shoulderH;
    }

    return shoulderH;
}

double SlurTieLayout::defaultStemLengthStart(TremoloTwoChord* tremolo)
{
    return TremoloLayout::extendedStemLenWithTwoNoteTremolo(tremolo,
                                                            tremolo->chord1()->defaultStemLength(),
                                                            tremolo->chord2()->defaultStemLength()).first;
}

double SlurTieLayout::defaultStemLengthEnd(TremoloTwoChord* tremolo)
{
    return TremoloLayout::extendedStemLenWithTwoNoteTremolo(tremolo,
                                                            tremolo->chord1()->defaultStemLength(),
                                                            tremolo->chord2()->defaultStemLength()).second;
}

bool SlurTieLayout::isDirectionMixture(const Chord* c1, const Chord* c2, LayoutContext& ctx)
{
    if (c1->track() != c2->track()) {
        return false;
    }
    const bool up = c1->up();
    if (c2->isGrace() && c2->up() != up) {
        return true;
    }
    if (c1->isGraceBefore() && c2->isGraceAfter() && c1->parentItem() == c2->parentItem()) {
        if (toChord(c1->parentItem())->stem() && toChord(c1->parentItem())->up() != up) {
            return true;
        }
    }
    const track_idx_t track = c1->track();
    for (const Segment* seg = c1->segment(); seg && seg->tick() <= c2->tick(); seg = seg->next1(SegmentType::ChordRest)) {
        if ((c1->isGrace() || c2->isGraceBefore()) && seg->tick() == c2->tick()) {
            // if slur ends at a grace-note-before, we don't need to look at the main note
            return false;
        }
        EngravingItem* e = seg->element(track);
        if (!e || !e->isChord()) {
            continue;
        }
        Chord* c = toChord(e);
        const Measure* m = c->measure();
        const System* c1Sys = c1->measure()->system();
        const System* cSys = m->system();
        if (!c->staff()->isDrumStaff(c->tick()) && c1Sys && cSys && c1Sys != cSys) {
            // This chord is on a different system and may not have been laid out yet
            for (Note* note : c->notes()) {
                note->updateLine();     // because chord direction is based on note lines
            }
            ChordLayout::computeUp(c, ctx);
        }

        if (c->up() != up) {
            return true;
        }
    }
    return false;
}

bool SlurTieLayout::shouldHideSlurSegment(SlurSegment* item)
{
    if (item->configuration()->specificSlursLayoutWorkaround()) {
        Slur* slur = item->slur();
        if (slur->connectedElement() == Slur::ConnectedElement::GLISSANDO) {
            return false;
        }
    }

    const StaffType* stType = item->staffType();
    if (stType && stType->isHiddenElementOnTab(Sid::slurShowTabCommon, Sid::slurShowTabSimple)) {
        return true;
    }

    return false;
}

void SlurTieLayout::addLineAttachPoints(TieSegment* segment)
{
    // Add tie attach point to start and end note of segment
    Tie* tie = segment->tie();
    Note* startNote = tie->startNote();
    Note* endNote = tie->endNote();

    const bool singleOrBegin = segment->spannerSegmentType() == SpannerSegmentType::SINGLE
                               || segment->spannerSegmentType() == SpannerSegmentType::BEGIN;

    const bool singleOrEnd = segment->spannerSegmentType() == SpannerSegmentType::SINGLE
                             || segment->spannerSegmentType() == SpannerSegmentType::END;

    if (startNote && singleOrBegin) {
        startNote->addStartLineAttachPoint(segment->ups(Grip::START).pos(), tie);
    }
    if (endNote && singleOrEnd) {
        endNote->addEndLineAttachPoint(segment->ups(Grip::END).pos(), tie);
    }
}

void SlurTieLayout::addLineAttachPoints(PartialTieSegment* segment)
{
    // Add tie attach point to parent note
    PartialTie* tie = segment->partialTie();
    Note* note = tie ? tie->note() : nullptr;
    if (!note) {
        return;
    }

    const bool isOutgoing = tie->isOutgoing();

    if (isOutgoing) {
        note->addStartLineAttachPoint(segment->ups(Grip::START).pos(), tie);
    } else {
        note->addEndLineAttachPoint(segment->ups(Grip::END).pos(), tie);
    }
}

void SlurTieLayout::calculateDirection(Tie* item)
{
    if (!item->startNote() && !item->endNote()) {
        return;
    }
    item->setUp(computeTieDirection(item));
}

void SlurTieLayout::calculateIsInside(Tie* item)
{
    if (item->tiePlacement() != TiePlacement::AUTO) {
        item->setIsInside(item->tiePlacement() == TiePlacement::INSIDE);
        return;
    }

    const Note* startN = item->startNote();
    const Chord* startChord = startN ? startN->chord() : nullptr;
    const Note* endN = item->endNote();
    const Chord* endChord = endN ? endN->chord() : nullptr;

    if (!startChord && !endChord) {
        item->setIsInside(false);
        return;
    }

    const bool startIsSingleNote = startChord ? startChord->notes().size() <= 1 : false;
    const bool endIsSingleNote = endChord ? endChord->notes().size() <= 1 : false;

    const bool shouldPlaceInside = startChord && endChord ? startIsSingleNote && endIsSingleNote : startIsSingleNote || endIsSingleNote;

    if (shouldPlaceInside) {
        item->setIsInside(item->style().styleV(Sid::tiePlacementSingleNote).value<TiePlacement>() == TiePlacement::INSIDE);
    } else {
        item->setIsInside(item->style().styleV(Sid::tiePlacementChord).value<TiePlacement>() == TiePlacement::INSIDE);
    }
}

void SlurTieLayout::layoutSegment(SlurSegment* item, const PointF& p1, const PointF& p2)
{
    SlurSegment::LayoutData* ldata = item->mutldata();
    if (shouldHideSlurSegment(item)) {
        ldata->setIsSkipDraw(true);
        return;
    }

    ldata->setIsSkipDraw(false);

    ldata->setPos(PointF());
    item->ups(Grip::START).p = p1;
    item->ups(Grip::END).p   = p2;
    item->setAutoEndPoints(p1, p2);
    item->setExtraHeight(0.0);

    //Adjust Y pos to staff type yOffset before other calculations
    ldata->moveY(item->staffOffsetY());

    computeBezier(item);
}

void SlurTieLayout::computeMidThickness(SlurTieSegment* slurTieSeg, double slurTieLengthInSp)
{
    const double endWidth = slurTieSeg->endWidth();
    const double midWidth = slurTieSeg->midWidth();
    Staff* staff = slurTieSeg->score() ? slurTieSeg->score()->staff(slurTieSeg->vStaffIdx()) : nullptr;
    const double mag = staff ? staff->staffMag(slurTieSeg->slurTie()->tick()) : 1.0;
    const double minTieLength = mag * slurTieSeg->style().styleS(Sid::minTieLength).val();
    const double shortTieLimit = mag * slurTieSeg->style().styleS(Sid::slurTieShortLengthLimit).val();
    const double shortMidWidth = slurTieSeg->style().styleS(Sid::slurTieShortMidWidth).val();
    const double minTieThickness = mag * (shortMidWidth * slurTieSeg->spatium() - endWidth);
    const double normalThickness = mag * (midWidth - endWidth);

    bool invalid = muse::RealIsEqualOrMore(minTieLength, shortTieLimit);

    double finalThickness;
    if (slurTieLengthInSp > shortTieLimit || invalid) {
        finalThickness = normalThickness;
    } else {
        const double A = 1 / (shortTieLimit - minTieLength);
        const double B = normalThickness - minTieThickness;
        const double C = shortTieLimit * minTieThickness - minTieLength * normalThickness;
        finalThickness = A * (B * slurTieLengthInSp + C);
    }

    double scalingFactor = slurTieSeg->slurTie()->scalingFactor();

    finalThickness = std::min(finalThickness, normalThickness * scalingFactor);

    slurTieSeg->mutldata()->midThickness.set_value(finalThickness);
}

void SlurTieLayout::fillShape(SlurTieSegment* slurTieSeg, double slurTieLengthInSp)
{
    Shape shape(Shape::Type::Composite);
    PointF startPoint = slurTieSeg->ups(Grip::START).pos();

    double midThickness = 2 * slurTieSeg->ldata()->midThickness();
    // Lower sampling density to reduce layout cost; still dense enough for
    // collision and hit-testing accuracy.
    const bool upstreamRules = slurTieSeg->score()->officialCompat();
    int nbShapes = int(std::round((upstreamRules ? 5.0 : 3.0) * slurTieLengthInSp));
    nbShapes = std::max(nbShapes, upstreamRules ? 20 : 12);
    nbShapes = std::min(nbShapes, upstreamRules ? 50 : 30);
    const CubicBezier b(startPoint, slurTieSeg->ups(Grip::BEZIER1).pos(), slurTieSeg->ups(Grip::BEZIER2).pos(),
                        slurTieSeg->ups(Grip::END).pos());
    for (int i = 1; i <= nbShapes; i++) {
        double percent = pow(sin(0.5 * M_PI * (double(i) / double(nbShapes))), 2);
        const PointF point = b.pointAtPercent(percent);
        RectF re = RectF(startPoint, point).normalized();
        double approxThicknessAtPercent = (1 - 2 * std::abs(0.5 - percent)) * midThickness;
        if (re.height() < approxThicknessAtPercent) {
            double adjust = (approxThicknessAtPercent - re.height()) * .5;
            re.adjust(0.0, -adjust, 0.0, adjust);
        }
        shape.add(re, slurTieSeg);
        startPoint = point;
    }

    slurTieSeg->mutldata()->setShape(shape);
}
