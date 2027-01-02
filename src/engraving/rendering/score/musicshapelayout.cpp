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
#include "musicshapelayout.h"

#include <algorithm>
#include <optional>

#include "dom/measure.h"
#include "dom/musicshape.h"
#include "dom/rest.h"
#include "dom/score.h"
#include "dom/segment.h"
#include "dom/staff.h"
#include "dom/system.h"

#include "symbols/symboldrawing.h"

#include "layoutcontext.h"
#include "techniquelayout.h"

using namespace mu::engraving;
using namespace mu::engraving::rendering::score;

static constexpr double TICKS_TO_QUARTERS = 4.0;

//! From the edge of a box to what it encloses, with half of its line
static double paddingOf(const MusicShape* shape)
{
    const SymbolShapeStyle& style = shape->shapeStyle();
    return (style.padding + style.strokeWidth * 0.5) * shape->spatium();
}

static double verticalPaddingOf(const MusicShape* shape)
{
    const SymbolShapeStyle& style = shape->shapeStyle();
    return (style.verticalPadding.value_or(style.padding) + style.strokeWidth * 0.5) * shape->spatium();
}

static bool isShownInSystem(const Segment& segment)
{
    return segment.isChordRestType() && segment.enabled();
}

template<typename Func>
static void forEachChordRestSegment(const System* system, Func func)
{
    for (const MeasureBase* measure : system->measures()) {
        if (!measure->isMeasure()) {
            continue;
        }
        for (const Segment& segment : toMeasure(measure)->segments()) {
            if (isShownInSystem(segment)) {
                func(segment, measure->x() + segment.x());
            }
        }
    }
}

//! From the left to the right of what a box is around on a beat of a staff, which begins at x. Nothing: there is nothing
//! to see. A measure rest stands for its whole measure: the box ends as far from the next barline as it begins from the last one
static std::optional<std::pair<double, double> > contentOf(const Segment& chordRests, staff_idx_t staff, double x, double padding)
{
    const Measure* measure = chordRests.measure();
    const EngravingItem* first = chordRests.element(staff2track(staff));
    if (first && first->isRest() && toRest(first)->isFullMeasureRest() && !measure->hasVoices(staff)) {
        const Segment* barLine = measure->findSegmentR(SegmentType::EndBarLine, measure->ticks());
        const double end = measure->x() + (barLine ? barLine->x() : measure->width());
        return std::make_pair(x, std::max(x, end - measure->style().styleMM(Sid::barNoteDistance).val() - padding));
    }
    const Shape& notes = chordRests.staffShape(staff);
    if (notes.empty()) {
        return std::nullopt;
    }
    const RectF box = notes.bbox();
    return std::make_pair(x + box.left(), x + box.right());
}

std::pair<staff_idx_t, staff_idx_t> MusicShapeLayout::visibleStaves(const MusicShape* shape, const System* system)
{
    std::pair<staff_idx_t, staff_idx_t> visible { muse::nidx, muse::nidx };
    for (staff_idx_t i = shape->staffIdx(); i <= shape->staffIdx2() && i < system->staves().size(); ++i) {
        if (system->staff(i)->show()) {
            visible = { std::min(visible.first, i), i };
        }
    }
    return visible;
}

void MusicShapeLayout::layoutSegment(MusicShapeSegment* segment, LayoutContext& ctx)
{
    const System* system = segment->system();
    IF_ASSERT_FAILED(system && system->firstMeasure()) {
        return;
    }
    const staff_idx_t firstStaff = visibleStaves(segment->musicShape(), system).first;
    if (firstStaff != muse::nidx) {
        segment->setTrack(staff2track(firstStaff));
    }
    const SymbolShapeGeometry before = segment->geometry();
    if (segment->staff()) {
        segment->mutldata()->setMag(segment->staff()->staffMag(segment->tick()));
    }
    // Everything is in the coordinates of the system and of the staff, so that it does not depend on where the line starts
    segment->mutldata()->setPos(PointF());
    segment->setPos2(PointF());
    segment->mutGeometry() = SymbolShapeGeometry();

    if (segment->musicShape()->isBox()) {
        layoutBox(segment);
        SymbolShapeGeometry& geometry = segment->mutGeometry();
        if (!TechniqueLayout::isInLayoutRange(segment->musicShape(), ctx) && geometry.hasBox && before.hasBox) {
            // The notes it holds are not laid out now, so the skyline knows nothing of them. Only its x can have changed
            geometry.box = RectF(PointF(geometry.box.left(), before.box.top()), PointF(geometry.box.right(), before.box.bottom()));
            geometry.heightToLastStaff = before.heightToLastStaff;
        }
    } else {
        layoutContour(segment);
    }
    segment->mutldata()->setShape(SymbolDrawing::shapeShape(*segment->musicShape()->definition(), segment->geometry(),
                                                            *segment->musicShape()->continuationLine(),
                                                            SymbolDrawing::params(segment), segment));
    addToSkyline(segment);
}

//! Another box or contour that goes on outside of this one: it is around it, or crosses it
static bool reachesOver(const ShapeElement& element, const MusicShape* shape)
{
    const EngravingItem* item = element.item();
    if (!item || !item->isMusicShapeSegment()) {
        return false;
    }
    const MusicShape* other = toMusicShapeSegment(item)->musicShape();
    return other->tick() < shape->tick() || other->tick2() > shape->tick2();
}

MusicShapeLayout::BoxEdges MusicShapeLayout::fittedEdges(const MusicShape* shape, const System* system)
{
    const Fraction systemStart = system->firstMeasure()->tick();
    const Fraction systemEnd = system->endTick();
    const Fraction boxEnd = shape->boxEnd();
    const double padding = paddingOf(shape);
    const auto [firstStaff, lastStaff] = visibleStaves(shape, system);

    BoxEdges edges;
    edges.left = system->firstNoteRestSegmentX(true);
    edges.right = system->endingXForOpenEndedLines();
    edges.lineEnd = edges.right;

    std::optional<std::pair<double, double> > content;
    std::optional<std::pair<double, double> > beats; // if there is nothing to see
    auto add = [](std::optional<std::pair<double, double> >& range, const std::pair<double, double>& added) {
        range = range ? std::make_pair(std::min(range->first, added.first), std::max(range->second, added.second)) : added;
    };
    forEachChordRestSegment(system, [&](const Segment& chordRests, double x) {
        if (chordRests.tick() < shape->tick() || chordRests.tick() >= boxEnd) {
            return;
        }
        add(beats, { x, x + shape->score()->noteHeadWidth() });
        for (staff_idx_t staff = firstStaff; staff <= lastStaff && firstStaff != muse::nidx; ++staff) {
            if (const auto here = contentOf(chordRests, staff, x, padding)) {
                add(content, *here);
            }
        }
    });
    if (!content) {
        content = beats;
    }
    if (shape->tick() >= systemStart && content) {
        edges.left = content->first - padding;
    }
    if (boxEnd <= systemEnd && content) {
        edges.right = content->second + padding;
    }

    if (shape->tick2() < systemEnd) {
        const double gap = 0.5 * shape->spatium();
        forEachChordRestSegment(system, [&](const Segment& chordRests, double x) {
            if (chordRests.tick() >= shape->tick2()) {
                edges.lineEnd = std::min(edges.lineEnd, x - gap);
            }
        });
        // Not through the barline before that note
        const Measure* measure = shape->score()->tick2measure(shape->tick2());
        if (measure && measure->tick() == shape->tick2()) {
            edges.lineEnd = std::min(edges.lineEnd, measure->x() - gap);
        }
    }
    return edges;
}

Fraction MusicShapeLayout::beatAfter(const System* system, double x)
{
    Fraction tick = system->endTick();
    forEachChordRestSegment(system, [&](const Segment& chordRests, double begin) {
        if (chordRests.tick() >= tick) {
            return;
        }
        double end = begin + system->score()->noteHeadWidth();
        for (staff_idx_t staff = 0; staff < system->staves().size(); ++staff) {
            const EngravingItem* first = system->staff(staff)->show() ? chordRests.element(staff2track(staff)) : nullptr;
            if (first && first->isRest() && toRest(first)->isFullMeasureRest()) {
                end = contentOf(chordRests, staff, begin, 0.0).value_or(std::make_pair(begin, end)).second;
            }
        }
        if (0.5 * (begin + end) > x) {
            tick = chordRests.tick();
        }
    });
    return tick;
}

void MusicShapeLayout::layoutBox(MusicShapeSegment* segment)
{
    const MusicShape* shape = segment->musicShape();
    const System* system = segment->system();
    SymbolShapeGeometry& geometry = segment->mutGeometry();

    const Fraction systemStart = system->firstMeasure()->tick();
    const Fraction systemEnd = system->endTick();
    const Fraction boxEnd = shape->boxEnd();
    const double spatium = segment->spatium();
    const double padding = verticalPaddingOf(shape);
    const auto [firstStaff, lastStaff] = visibleStaves(shape, system);
    if (firstStaff == muse::nidx) {
        return;
    }

    geometry.hasBox = shape->tick() < systemEnd && boxEnd > systemStart;
    geometry.hasLeft = shape->tick() >= systemStart;
    geometry.hasRight = boxEnd <= systemEnd;

    const BoxEdges fitted = fittedEdges(shape, system);
    const double left = fitted.left + (geometry.hasLeft ? shape->left().val() * spatium : 0.0);
    const double right = std::max(left + MusicShape::MIN_BOX_SIZE * spatium,
                                  fitted.right + (geometry.hasRight ? shape->right().val() * spatium : 0.0));
    if (geometry.hasBox) {
        const double staffHeight = system->staff(lastStaff)->bbox().height();
        double top = shape->top().val() * spatium;
        double bottom = shape->bottom().val() * spatium;
        if (shape->isAutoHeight()) {
            double highest = 0.0;
            double lowest = staffHeight;
            for (const ShapeElement& element : system->staff(firstStaff)->skyline().north().elements()) {
                if (element.right() > left && element.left() < right && !reachesOver(element, shape)) {
                    highest = std::min(highest, element.top());
                }
            }
            for (const ShapeElement& element : system->staff(lastStaff)->skyline().south().elements()) {
                if (element.right() > left && element.left() < right && !reachesOver(element, shape)) {
                    lowest = std::max(lowest, element.bottom());
                }
            }
            top += highest - padding;
            bottom += lowest + padding;
        }
        geometry.box = RectF(PointF(left, top), PointF(right, std::max(top, bottom)));
        geometry.heightToLastStaff = 0.0; // see updateHeights
    }

    if (shape->hasContinuation() && shape->tick2() > systemStart && boxEnd < systemEnd) {
        geometry.hasContinuation = true;
        geometry.continuation.hasStartCap = boxEnd >= systemStart;
        geometry.continuation.isContinued = !geometry.continuation.hasStartCap;
        geometry.continuation.hasEndCap = shape->tick2() <= systemEnd;
        const double end = fitted.lineEnd + (geometry.continuation.hasEndCap ? shape->lineEnd().val() * spatium : 0.0);
        const double y = system->staff(firstStaff)->bbox().height() * 0.5 + shape->lineY().val() * spatium;
        geometry.continuation.start = PointF(geometry.hasBox ? right : system->firstNoteRestSegmentX(true), y);
        geometry.continuation.end = PointF(std::max(end, geometry.continuation.start.x()), y);
    }
}

std::vector<PointF> MusicShapeLayout::beatsOf(const System* system, staff_idx_t staff)
{
    std::vector<PointF> beats;
    forEachChordRestSegment(system, [&](const Segment& chordRests, double x) {
        const Score* score = chordRests.score();
        const double halfHead = score->noteHeadWidth() * score->staff(staff)->staffMag(chordRests.tick()) * 0.5;
        beats.emplace_back(chordRests.tick().toDouble() * TICKS_TO_QUARTERS, x + halfHead);
    });
    beats.emplace_back(system->endTick().toDouble() * TICKS_TO_QUARTERS, system->endingXForOpenEndedLines());
    return beats;
}

double MusicShapeLayout::xOfBeat(const std::vector<PointF>& beats, double quarter)
{
    if (quarter <= beats.front().x()) {
        return beats.front().y();
    }
    for (size_t i = 1; i < beats.size(); ++i) {
        const PointF& a = beats[i - 1];
        const PointF& b = beats[i];
        if (quarter <= b.x()) {
            return b.x() > a.x() ? a.y() + (b.y() - a.y()) * (quarter - a.x()) / (b.x() - a.x()) : b.y();
        }
    }
    return beats.back().y();
}

double MusicShapeLayout::beatAtX(const std::vector<PointF>& beats, double x)
{
    if (x <= beats.front().y()) {
        return beats.front().x();
    }
    for (size_t i = 1; i < beats.size(); ++i) {
        const PointF& a = beats[i - 1];
        const PointF& b = beats[i];
        if (x <= b.y()) {
            return b.y() > a.y() ? a.x() + (b.x() - a.x()) * (x - a.y()) / (b.y() - a.y()) : b.x();
        }
    }
    return beats.back().x();
}

void MusicShapeLayout::layoutContour(MusicShapeSegment* segment)
{
    const MusicShape* shape = segment->musicShape();
    const System* system = segment->system();
    const SymbolShapeStyle& style = shape->shapeStyle();
    SymbolShapeGeometry& geometry = segment->mutGeometry();

    const std::vector<PointF> beats = beatsOf(system, shape->staffIdx());
    const double start = shape->tick().toDouble() * TICKS_TO_QUARTERS;
    const double spatium = segment->spatium();
    auto place = [&](const PointF& point) {
        return PointF(xOfBeat(beats, start + point.x()), point.y() * spatium);
    };

    const std::vector<PointF> points = shape->contourPoints();
    for (const PointF& point : points) {
        geometry.points.push_back(place(point));
    }

    // The curve is made in beats, cut to those of this system, and only then put in its place
    const double from = system->firstMeasure()->tick().toDouble() * TICKS_TO_QUARTERS - start;
    const double to = system->endTick().toDouble() * TICKS_TO_QUARTERS - start;
    const std::vector<PointF> curve = SymbolDrawing::contourCurve(points, style.closed, style.curved);
    for (std::vector<PointF>& piece : SymbolDrawing::cutToRange(curve, from, to)) {
        std::transform(piece.begin(), piece.end(), piece.begin(), place);
        geometry.strokes.push_back(std::move(piece));
    }
    if (style.fillOpacity > 0.0) {
        geometry.fill = SymbolDrawing::cutAreaToRange(curve, from, to);
        std::transform(geometry.fill.begin(), geometry.fill.end(), geometry.fill.begin(), place);
    }
}

void MusicShapeLayout::addToSkyline(const MusicShapeSegment* segment)
{
    const MusicShape* shape = segment->musicShape();
    if (!segment->addToSkyline() || !shape->definition()->avoidsCollisions || shape->isBeingMoved()) {
        return;
    }
    const System* system = segment->system();
    const SymbolShapeGeometry& geometry = segment->geometry();
    const PointF offset = segment->offset();
    if (geometry.hasBox) {
        const double half = shape->shapeStyle().strokeWidth * segment->spatium() * 0.5;
        const RectF box = geometry.box.adjusted(-half, -half, half, half).translated(offset);
        const auto [firstStaff, lastStaff] = visibleStaves(shape, system);
        system->staff(firstStaff)->skyline().north().add(ShapeElement(box, segment));
        // If it was not laid out again, its bottom is where updateHeights has put it
        system->staff(lastStaff)->skyline().south().add(ShapeElement(box.adjusted(0.0, 0.0, 0.0, -geometry.heightToLastStaff), segment));
    } else if (!shape->isBox()) {
        system->staff(segment->staffIdx())->skyline().add(segment->shape().translated(offset));
    }
}

void MusicShapeLayout::updateHeights(const System* system)
{
    for (SpannerSegment* spannerSegment : system->spannerSegments()) {
        if (!spannerSegment->isMusicShapeSegment()) {
            continue;
        }
        MusicShapeSegment* segment = toMusicShapeSegment(spannerSegment);
        const MusicShape* shape = segment->musicShape();
        SymbolShapeGeometry& geometry = segment->mutGeometry();
        const auto [firstStaff, lastStaff] = visibleStaves(shape, system);
        if (!geometry.hasBox || firstStaff == lastStaff) {
            continue;
        }
        const double height = system->staff(lastStaff)->y() - system->staff(firstStaff)->y();
        geometry.box.setBottom(geometry.box.bottom() + height - geometry.heightToLastStaff);
        geometry.heightToLastStaff = height;
        segment->mutldata()->setShape(SymbolDrawing::shapeShape(*shape->definition(), geometry, *shape->continuationLine(),
                                                                SymbolDrawing::params(segment), segment));
    }
}

double MusicShapeLayout::edgeSpace(const Segment* segment, const Segment* nextSegment)
{
    const Score* score = segment->score();
    if (!score->hasMusicShapes()) {
        return 0.0;
    }

    double space = 0.0;
    const Fraction tick = segment->tick();
    const Fraction nextTick = nextSegment->tick();
    for (const auto& interval : score->spannerMap().findOverlapping(tick.ticks(), nextTick.ticks())) {
        if (!interval.value->isMusicShape()) {
            continue;
        }
        const MusicShape* shape = toMusicShape(interval.value);
        if (!shape->isBox()) {
            continue;
        }
        if (nextSegment->isChordRestType() && shape->tick() == nextTick) {
            space += paddingOf(shape);
        }
        const Fraction boxEnd = shape->boxEnd();
        if (segment->isChordRestType() && tick >= shape->tick() && tick < boxEnd && nextTick >= boxEnd) {
            space += paddingOf(shape);
        }
    }
    return space;
}
