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
#include "musicshapedrag.h"

#include <algorithm>
#include <cmath>

#include "global/containers.h"

#include "../rendering/score/musicshapelayout.h"
#include "../symbols/symbolpath.h"

#include "measure.h"
#include "score.h"
#include "segment.h"
#include "system.h"

using namespace mu::engraving;
using rendering::score::MusicShapeLayout;
using BoxGrip = MusicShapeSegment::BoxGrip;

static constexpr double QUARTERS_PER_WHOLE = 4.0;

//! A hand that moves something sideways, or to another staff, does not mean what it does up and down (sp)
static constexpr double LEVEL_DISTANCE = 1.0;
static constexpr double LEVEL_DISTANCE_ON_OTHER_STAFF = 2.0;

//! How exactly a distance is kept (sp)
static constexpr double PRECISION = 0.0001;

static const std::vector<Pid> DRAGGED_PROPERTIES {
    Pid::SPANNER_TICK, Pid::SPANNER_TICKS, Pid::BOX_TICKS, Pid::SHAPE_TOP, Pid::SHAPE_BOTTOM, Pid::SHAPE_LEFT, Pid::SHAPE_RIGHT,
    Pid::SHAPE_END, Pid::SHAPE_LINE_Y, Pid::SHAPE_POINTS
};

Fraction MusicShapeDrag::nextBeat(const Score* score, const Fraction& tick)
{
    const Measure* measure = score->tick2measure(tick);
    for (const Segment* segment = measure ? measure->first(SegmentType::ChordRest) : nullptr; segment;
         segment = segment->next1(SegmentType::ChordRest)) {
        if (segment->enabled() && segment->tick() > tick) {
            return segment->tick();
        }
    }
    return score->endTick();
}

Fraction MusicShapeDrag::previousBeat(const Score* score, const Fraction& tick)
{
    Fraction found = score->firstMeasure()->tick();
    const Measure* measure = score->tick2measure(tick);
    if (measure && measure->prevMeasure() && measure->tick() == tick) {
        measure = measure->prevMeasure();
    }
    for (const Segment* segment = measure ? measure->first(SegmentType::ChordRest) : nullptr; segment && segment->tick() < tick;
         segment = segment->next1(SegmentType::ChordRest)) {
        if (segment->enabled()) {
            found = segment->tick();
        }
    }
    return found;
}

MusicShapeDrag::MusicShapeDrag(MusicShapeSegment* segment, Grip grip)
{
    init(segment);
    if (grip == Grip::NO_GRIP) {
        takeWhole();
        return;
    }
    const std::vector<PointF> grips = segment->gripsPositions();
    const size_t index = static_cast<size_t>(grip);
    IF_ASSERT_FAILED(index < grips.size()) {
        return;
    }
    m_handle = grips[index] - segment->pagePos() + segment->canvasPos();
    if (m_shape->isBox()) {
        m_grip = BoxGrip(index);
        m_what = m_grip == BoxGrip::Top || m_grip == BoxGrip::Bottom ? What::Height : What::Edge;
    } else {
        m_what = What::Point;
        m_point = index;
    }
}

MusicShapeDrag::MusicShapeDrag(MusicShapeSegment* segment, const PointF& grabbedAt)
{
    init(segment);
    const SymbolShapeGeometry& geometry = segment->geometry();
    const PointF pos = grabbedAt - segment->canvasPos();
    const double near = 0.75 * segment->spatium();
    const bool isAtLine = geometry.hasContinuation && std::abs(pos.y() - geometry.continuation.start.y()) < near
                          && pos.x() > geometry.continuation.start.x() + (geometry.hasBox ? near : -near)
                          && pos.x() < geometry.continuation.end.x() + near;
    if (isAtLine) {
        m_what = What::Edge;
        m_grip = BoxGrip::End;
        m_handle = segment->canvasPos() + geometry.continuation.end;
    } else {
        takeWhole();
    }
}

void MusicShapeDrag::takeWhole()
{
    m_what = What::Whole;
    for (const auto& [other, offset] : m_offsets) {
        other->setOffset(PointF()); // its beats will tell where it is
    }
}

void MusicShapeDrag::init(MusicShapeSegment* segment)
{
    m_segment = segment;
    m_shape = segment->musicShape();
    for (const Pid pid : DRAGGED_PROPERTIES) {
        m_before.emplace_back(pid, m_shape->getProperty(pid));
    }
    m_track = m_shape->track();
    m_track2 = m_shape->track2();
    m_hasContinuation = m_shape->hasContinuation();
    m_isInOneSystem = systemOf(m_shape->tick(), false) == systemOf(m_shape->tick2(), true);
    m_boxHeight = segment->geometry().box.height();

    for (SpannerSegment* spannerSegment : m_shape->spannerSegments()) {
        MusicShapeSegment* shapeSegment = toMusicShapeSegment(spannerSegment);
        if (!shapeSegment->offset().isNull()) {
            m_offsets.emplace_back(shapeSegment, shapeSegment->offset());
        }
    }

    const MusicShapeSegment* front = toMusicShapeSegment(m_shape->frontSegment());
    const System* system = front->system();
    m_system = system;
    m_firstStaff = front->staffIdx();
    m_left = front->canvasPos().x() + front->geometry().box.left();
    for (const SpannerSegment* spannerSegment : m_shape->spannerSegments()) {
        const MusicShapeSegment* shapeSegment = toMusicShapeSegment(spannerSegment);
        const SymbolShapeGeometry& geometry = shapeSegment->geometry();
        if (geometry.hasBox && geometry.hasRight) {
            m_right = shapeSegment->canvasPos().x() + geometry.box.right();
        }
        if (geometry.hasContinuation && geometry.continuation.hasEndCap) {
            m_lineEnd = shapeSegment->canvasPos().x() + geometry.continuation.end.x();
        }
    }

    if (!m_shape->isBox()) {
        const std::vector<PointF> beats = MusicShapeLayout::beatsOf(system, front->staffIdx());
        auto xOf = [&](const Fraction& tick) {
            return front->canvasPos().x() + MusicShapeLayout::xOfBeat(beats, tick.toDouble() * QUARTERS_PER_WHOLE);
        };
        m_left = xOf(m_shape->tick());
        m_right = xOf(m_shape->tick2());
        const std::vector<PointF> points = m_shape->contourPoints();
        for (size_t i = 0; i < std::min(points.size(), front->geometry().points.size()); ++i) {
            m_points.emplace_back(front->canvasPos().x() + front->geometry().points[i].x(), points[i].y());
            m_beats.push_back(points[i].x());
        }
    }
    m_middle = PointF(0.5 * (m_left + (m_isInOneSystem ? m_right : m_left)), middleOf(system, front->staffIdx()) + front->offset().y());
}

const PropertyValue& MusicShapeDrag::before(Pid pid) const
{
    const auto it = std::find_if(m_before.cbegin(), m_before.cend(), [pid](const auto& pair) { return pair.first == pid; });
    IF_ASSERT_FAILED(it != m_before.cend()) {
        static const PropertyValue nothing;
        return nothing;
    }
    return it->second;
}

//---------------------------------------------------------
//   Where something is
//---------------------------------------------------------

double MusicShapeDrag::middleOf(const System* system, staff_idx_t staff) const
{
    return system->staffCanvasYpage(staff) + system->staff(staff)->bbox().height() * 0.5;
}

//! The end of a system is there, and not at the beginning of the next one
const System* MusicShapeDrag::systemOf(const Fraction& tick, bool isEnd) const
{
    const Measure* measure = m_shape->score()->tick2measure(isEnd && tick > Fraction(0, 1) ? tick - Fraction::eps() : tick);
    return measure ? measure->system() : nullptr;
}

const System* MusicShapeDrag::systemAt(const PointF& pos, const System* preferred) const
{
    const std::vector<System*> systems = m_shape->score()->searchSystem(pos, preferred, 0.5, 0.5);
    if (systems.empty() || muse::contains(systems, const_cast<System*>(preferred))) {
        return preferred;
    }
    for (const System* system : systems) {
        if (pos.x() < system->canvasPos().x() + system->endingXForOpenEndedLines()) {
            return system;
        }
    }
    return systems.back();
}

MusicShapeDrag::Place MusicShapeDrag::placeAt(const PointF& middle) const
{
    const System* own = toMusicShapeSegment(m_shape->frontSegment())->system();
    // Its first staves can be hidden: they need a place too
    const staff_idx_t above = m_firstStaff - track2staff(m_track);
    const staff_idx_t below = track2staff(m_track2) - m_firstStaff;

    Place place;
    place.system = m_isInOneSystem ? systemAt(middle, own) : own;
    double nearest = 0.0;
    for (staff_idx_t staff = above; staff + below < place.system->staves().size(); ++staff) {
        if (!place.system->staff(staff)->show()) {
            continue;
        }
        const double distance = middle.y() - middleOf(place.system, staff);
        if (place.staff == muse::nidx || std::abs(distance) < std::abs(nearest)) {
            place.staff = staff;
            nearest = distance;
        }
    }
    place.y = nearest;
    return place;
}

MusicShapeSegment* MusicShapeDrag::segment() const
{
    if (m_what != What::Edge) {
        return m_segment;
    }
    const Fraction tick = m_grip == BoxGrip::Start ? m_shape->tick() : m_grip == BoxGrip::End ? m_shape->tick2() : m_shape->boxEnd();
    const System* system = systemOf(tick, m_grip != BoxGrip::Start);
    for (SpannerSegment* segment : m_shape->spannerSegments()) {
        if (segment->system() == system) {
            return toMusicShapeSegment(segment);
        }
    }
    return m_segment;
}

//---------------------------------------------------------
//   Moving
//---------------------------------------------------------

void MusicShapeDrag::setBeats(const Fraction& start, const Fraction& boxEnd, const Fraction& end)
{
    if (start == m_shape->tick() && boxEnd == m_shape->boxEnd() && end == m_shape->tick2()) {
        return;
    }
    m_shape->triggerLayout();
    m_shape->setProperty(Pid::SPANNER_TICK, start);
    m_shape->setProperty(Pid::SPANNER_TICKS, end - start);
    m_shape->setBoxTicks(m_hasContinuation ? boxEnd - start : Fraction(0, 1));
    m_shape->renderer()->layoutItem(m_shape); // it can have other segments now
}

void MusicShapeDrag::setDistance(Pid pid, double x, double fittedX)
{
    const double distance = (x - fittedX) / m_shape->spatium();
    m_shape->setProperty(pid, Spatium(std::round(distance / PRECISION) * PRECISION));
}

void MusicShapeDrag::moveBy(const PointF& delta)
{
    m_delta = delta;
    const double spatium = m_shape->spatium();
    switch (m_what) {
    case What::Edge: {
        const bool isSideways = std::abs(delta.y()) < LEVEL_DISTANCE * spatium && std::abs(delta.x()) > std::abs(delta.y());
        placeEdge(m_handle + PointF(delta.x(), isSideways ? 0.0 : delta.y()));
    } break;
    case What::Height: {
        const double room = std::max(0.0, m_boxHeight / spatium - MusicShape::MIN_BOX_SIZE);
        const bool isTop = m_grip == BoxGrip::Top;
        const Pid pid = isTop ? Pid::SHAPE_TOP : Pid::SHAPE_BOTTOM;
        const double dy = isTop ? std::min(delta.y() / spatium, room) : std::max(delta.y() / spatium, -room);
        m_shape->setProperty(pid, Spatium(before(pid).value<Spatium>().val() + dy));
    } break;
    case What::Point: {
        std::vector<PointF> points = m_shape->contourPoints();
        const System* system = m_segment->system();
        if (m_point >= points.size() || !system) {
            break;
        }
        const PointF target = m_handle + delta - m_segment->offset();
        const std::vector<PointF> beats = MusicShapeLayout::beatsOf(system, m_shape->staffIdx());
        const double start = m_shape->tick().toDouble() * QUARTERS_PER_WHOLE;
        points[m_point] = PointF(MusicShapeLayout::beatAtX(beats, target.x() - system->canvasPos().x()) - start,
                                 (target.y() - system->staffCanvasYpage(m_segment->staffIdx())) / spatium);
        m_shape->setProperty(Pid::SHAPE_POINTS, SymbolPath::pointsToString(points));
    } break;
    case What::Whole:
        placeWhole();
        break;
    }
    m_shape->triggerLayout();
}

void MusicShapeDrag::placeEdge(const PointF& target)
{
    const Score* score = m_shape->score();
    const System* system = systemAt(target, segment()->system());
    double x = target.x() - system->canvasPos().x();
    Fraction beat = MusicShapeLayout::beatAfter(system, x);

    const Fraction start = m_shape->tick();
    const Fraction boxEnd = m_shape->boxEnd();
    const Fraction end = m_shape->tick2();
    switch (m_grip) {
    case BoxGrip::Start:
        beat = std::min(beat, previousBeat(score, std::min(boxEnd, system->endTick())));
        setBeats(beat, boxEnd, end);
        break;
    case BoxGrip::BoxEnd:
        beat = std::clamp(beat, nextBeat(score, start), std::max(nextBeat(score, start), previousBeat(score, end)));
        setBeats(start, beat, end);
        break;
    case BoxGrip::End:
        beat = std::max(beat, nextBeat(score, m_hasContinuation ? boxEnd : start));
        setBeats(start, m_hasContinuation ? boxEnd : beat, beat);
        break;
    case BoxGrip::Top:
    case BoxGrip::Bottom:
        return;
    }

    // The beat can be in another system than the mouse, if the edges would be in the wrong order. Then it is at its music
    const bool isStart = m_grip == BoxGrip::Start;
    const bool isHere = systemOf(beat, !isStart) == system;
    system = systemOf(beat, !isStart);
    const MusicShapeLayout::BoxEdges fitted = MusicShapeLayout::fittedEdges(m_shape, system);
    const double spatium = m_shape->spatium();
    const double least = MusicShape::MIN_BOX_SIZE * spatium;
    const bool isStartHere = systemOf(start, false) == system;
    const bool isBoxEndHere = systemOf(boxEnd, true) == system;
    const double left = fitted.left + (isStartHere ? m_shape->left().val() * spatium : 0.0);
    const double right = fitted.right + (isBoxEndHere ? m_shape->right().val() * spatium : 0.0);
    const MusicShapeSegment* segment = this->segment();
    x -= segment->offset().x();
    if (m_grip == BoxGrip::Start) {
        setDistance(Pid::SHAPE_LEFT, isHere ? std::min(x, right - least) : fitted.left, fitted.left);
    } else if (m_grip == BoxGrip::BoxEnd || !m_hasContinuation) {
        setDistance(Pid::SHAPE_RIGHT, isHere ? std::max(x, left + least) : fitted.right, fitted.right);
    } else {
        setDistance(Pid::SHAPE_END, isHere ? std::max(x, isBoxEndHere ? right : left) : fitted.lineEnd, fitted.lineEnd);
        setDistance(Pid::SHAPE_LINE_Y, target.y() - segment->offset().y(), middleOf(system, segment->staffIdx()));
    }
}

void MusicShapeDrag::placeWhole()
{
    const Place place = placeAt(m_middle + m_delta);
    if (place.staff == muse::nidx) {
        return;
    }
    const track_idx_t track = m_track + staff2track(place.staff) - staff2track(m_firstStaff);
    if (m_shape->track() != track) {
        m_shape->triggerLayout();
        m_shape->setTrack2(track + m_track2 - m_track);
        m_shape->setTrack(track);
    }

    const bool isOther = track != m_track || place.system != m_system;
    const double level = isOther ? LEVEL_DISTANCE_ON_OTHER_STAFF : std::abs(m_delta.x()) > std::abs(m_delta.y()) ? LEVEL_DISTANCE : 0.0;
    const double dy = std::abs(place.y) < level * m_shape->spatium() ? 0.0 : place.y / m_shape->spatium();
    if (m_shape->isBox()) {
        placeBox(place.system);
        for (const Pid pid : { Pid::SHAPE_TOP, Pid::SHAPE_BOTTOM, Pid::SHAPE_LINE_Y }) {
            m_shape->setProperty(pid, Spatium(before(pid).value<Spatium>().val() + dy));
        }
    } else {
        placeContour(place.system, dy);
    }
}

void MusicShapeDrag::placeBox(const System* system)
{
    // An edge in another system stays in that one
    const Fraction oldStart = before(Pid::SPANNER_TICK).value<Fraction>();
    const Fraction oldEnd = oldStart + before(Pid::SPANNER_TICKS).value<Fraction>();
    const Fraction oldBoxEnd = m_hasContinuation ? oldStart + before(Pid::BOX_TICKS).value<Fraction>() : oldEnd;
    const System* boxEndSystem = m_isInOneSystem ? system : systemOf(oldBoxEnd, true);
    const System* endSystem = m_isInOneSystem ? system : systemOf(oldEnd, true);

    auto xIn = [this](const System* there, double canvasX) { return canvasX + m_delta.x() - there->canvasPos().x(); };
    const double left = xIn(system, m_left);
    const double right = xIn(boxEndSystem, m_right);
    const double lineEnd = xIn(endSystem, m_lineEnd);

    const Score* score = m_shape->score();
    const Fraction start = std::min(MusicShapeLayout::beatAfter(system, left), previousBeat(score, system->endTick()));
    const Fraction boxEnd = std::max(MusicShapeLayout::beatAfter(boxEndSystem, right), nextBeat(score, start));
    const Fraction end = m_hasContinuation ? std::max(MusicShapeLayout::beatAfter(endSystem, lineEnd), nextBeat(score, boxEnd)) : boxEnd;
    setBeats(start, boxEnd, end);

    setDistance(Pid::SHAPE_LEFT, left, MusicShapeLayout::fittedEdges(m_shape, system).left);
    setDistance(Pid::SHAPE_RIGHT, right, MusicShapeLayout::fittedEdges(m_shape, boxEndSystem).right);
    if (m_hasContinuation) {
        setDistance(Pid::SHAPE_END, lineEnd, MusicShapeLayout::fittedEdges(m_shape, endSystem).lineEnd);
    }
}

void MusicShapeDrag::placeContour(const System* system, double dy)
{
    std::vector<PointF> points = m_points;
    if (m_isInOneSystem) {
        auto xHere = [this, system](double canvasX) { return canvasX + m_delta.x() - system->canvasPos().x(); };
        const Score* score = m_shape->score();
        const double almost = 0.01 * m_shape->spatium(); // a beat that is exactly there is meant
        const Fraction start = std::min(MusicShapeLayout::beatAfter(system, xHere(m_left) - almost), previousBeat(score, system->endTick()));
        const Fraction end = std::max(MusicShapeLayout::beatAfter(system, xHere(m_right) - almost), nextBeat(score, start));
        setBeats(start, end, end);

        const std::vector<PointF> beats = MusicShapeLayout::beatsOf(system, m_shape->staffIdx());
        for (PointF& point : points) {
            point.setX(MusicShapeLayout::beatAtX(beats, xHere(point.x())) - start.toDouble() * QUARTERS_PER_WHOLE);
        }
    } else {
        // Its points are in several systems: all of them move by as many beats
        const std::vector<PointF> beats = MusicShapeLayout::beatsOf(system, m_shape->staffIdx());
        const double width = beats.back().y() - beats.front().y();
        const double moved = width > 0.0 ? m_delta.x() * (beats.back().x() - beats.front().x()) / width : 0.0;
        for (size_t i = 0; i < points.size(); ++i) {
            points[i].setX(m_beats[i] + moved);
        }
    }
    for (PointF& point : points) {
        point.ry() += dy;
    }
    m_shape->setProperty(Pid::SHAPE_POINTS, SymbolPath::pointsToString(points));
}

//---------------------------------------------------------
//   The end
//---------------------------------------------------------

MusicShape* MusicShapeDrag::finish()
{
    if (!m_delta.isNull()) {
        moveBy(m_delta); // the music can have made room in the meantime
    }

    std::vector<std::pair<Pid, PropertyValue> > changed;
    for (const auto& [pid, value] : m_before) {
        const PropertyValue now = m_shape->getProperty(pid);
        if (now != value && !m_delta.isNull()) {
            changed.emplace_back(pid, now);
        }
    }
    const track_idx_t track = m_shape->track();
    const track_idx_t track2 = m_shape->track2();

    m_shape->triggerLayout();
    for (const auto& [pid, value] : m_before) {
        m_shape->setProperty(pid, value);
    }
    m_shape->setTrack(m_track);
    m_shape->setTrack2(m_track2);
    m_shape->renderer()->layoutItem(m_shape); // its segments are in its own systems again
    m_shape->triggerLayout();
    for (const auto& [segment, offset] : m_offsets) {
        segment->setOffset(offset);
    }

    if (track != m_track) {
        // The parts of the new staff get it, and those of the old one do not have it any more
        Score* score = m_shape->score();
        MusicShape* moved = m_shape->clone();
        moved->eraseSpannerSegments();
        moved->setTrack(track);
        moved->setTrack2(track2);
        for (const auto& [pid, value] : changed) {
            moved->setProperty(pid, value);
        }
        score->undoRemoveElement(m_shape);
        score->undoAddElement(moved);
        moved->renderer()->layoutItem(moved);
        return moved;
    }

    if (m_what == What::Whole && !m_delta.isNull()) {
        for (const auto& [segment, offset] : m_offsets) {
            segment->undoChangeProperty(Pid::OFFSET, PointF());
        }
    }
    for (const auto& [pid, value] : changed) {
        m_shape->undoChangeProperty(pid, value);
    }
    return m_shape;
}
