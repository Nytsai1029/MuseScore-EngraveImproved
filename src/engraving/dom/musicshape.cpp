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
#include "musicshape.h"

#include <algorithm>

#include "global/containers.h"

#include "../symbols/symboldrawing.h"
#include "../symbols/symbollibrary.h"
#include "../symbols/symbolpath.h"

#include "masterscore.h"
#include "measure.h"
#include "score.h"
#include "segment.h"
#include "staff.h"
#include "system.h"

#include "translation.h"

using namespace mu;
using namespace mu::engraving;

namespace mu::engraving {
//! Over the staff lines, but behind everything on them
static constexpr int SHAPE_Z = static_cast<int>(ElementType::STAFF_LINES) * 100 + 50;

static constexpr double QUARTERS_PER_WHOLE = 4.0;

static const std::vector<Pid> SHAPE_PROPERTIES {
    Pid::SYMBOL_DEFINITION,
    Pid::BOX_TICKS,
    Pid::SHAPE_TOP,
    Pid::SHAPE_BOTTOM,
    Pid::SHAPE_AUTO_HEIGHT,
    Pid::SHAPE_POINTS,
};

//---------------------------------------------------------
//   MusicShapeSegment
//---------------------------------------------------------

MusicShapeSegment::MusicShapeSegment(MusicShape* shape, System* parent)
    : LineSegment(ElementType::MUSIC_SHAPE_SEGMENT, shape, parent, ElementFlag::ON_STAFF)
{
    setZ(SHAPE_Z);
}

EngravingItem* MusicShapeSegment::propertyDelegate(Pid pid)
{
    if (muse::contains(SHAPE_PROPERTIES, pid)) {
        return musicShape();
    }
    return LineSegment::propertyDelegate(pid);
}

PropertyValue MusicShapeSegment::propertyDefault(Pid pid) const
{
    return pid == Pid::Z ? PropertyValue(SHAPE_Z) : LineSegment::propertyDefault(pid);
}

int MusicShapeSegment::gripsCount() const
{
    if (!musicShape()->isBox()) {
        return int(musicShape()->contourPoints().size());
    }
    return static_cast<int>(BoxGrip::BoxEnd) + (musicShape()->hasContinuation() ? 1 : 0);
}

std::vector<PointF> MusicShapeSegment::gripsPositions(const EditData&) const
{
    std::vector<PointF> grips;
    const PointF origin = pagePos();
    if (!musicShape()->isBox()) {
        for (const PointF& point : m_geometry.points) {
            grips.push_back(origin + point);
        }
        return grips;
    }

    const RectF& box = m_geometry.box;
    const PointF center = m_geometry.hasBox ? box.center() : m_geometry.continuation.start;
    const PointF end = m_geometry.hasContinuation ? m_geometry.continuation.end : PointF(box.right(), center.y());
    grips = {
        PointF(m_geometry.hasBox ? box.left() : m_geometry.continuation.start.x(), center.y()),
        end,
        PointF(center.x(), m_geometry.hasBox ? box.top() : center.y()),
        PointF(center.x(), m_geometry.hasBox ? box.bottom() : center.y())
    };
    if (musicShape()->hasContinuation()) {
        grips.push_back(PointF(m_geometry.hasBox ? box.right() : center.x(), box.isEmpty() ? center.y() : box.bottom()));
    }
    for (PointF& grip : grips) {
        grip += origin;
    }
    return grips;
}

//---------------------------------------------------------
//   Dragging
//---------------------------------------------------------

void MusicShapeSegment::startEditDrag(EditData& ed)
{
    ElementEditDataPtr eed = ed.getData(this);
    if (!eed) {
        return;
    }
    if (musicShape()->isBox()) {
        for (Pid pid : { Pid::SPANNER_TICK, Pid::SPANNER_TICKS, Pid::BOX_TICKS, Pid::SHAPE_TOP, Pid::SHAPE_BOTTOM }) {
            eed->pushProperty(pid);
        }
    } else {
        eed->pushProperty(Pid::SHAPE_POINTS);
    }
    const std::vector<PointF> grips = gripsPositions(ed);
    const size_t index = static_cast<size_t>(ed.curGrip);
    m_dragX = index < grips.size() ? grips[index].x() - pagePos().x() : 0.0;
}

void MusicShapeSegment::editDrag(EditData& ed)
{
    m_dragX += ed.evtDelta.x();
    if (musicShape()->isBox()) {
        dragBoxGrip(BoxGrip(ed.curGrip), ed);
    } else {
        dragPoint(static_cast<size_t>(ed.curGrip), ed.evtDelta);
    }
    triggerLayout();
}

//! The beat in the system that is the nearest to a place: where notes begin, and the end of the system
static Fraction nearestTick(const System* system, double x)
{
    Fraction tick = system->endTick();
    double distance = std::abs(system->endingXForOpenEndedLines() - x);
    for (const MeasureBase* measure : system->measures()) {
        if (!measure->isMeasure()) {
            continue;
        }
        for (const Segment& segment : toMeasure(measure)->segments()) {
            if (!segment.isChordRestType() || !segment.enabled()) {
                continue;
            }
            const double here = std::abs(measure->x() + segment.x() - x);
            if (here < distance) {
                distance = here;
                tick = segment.tick();
            }
        }
    }
    return tick;
}

void MusicShapeSegment::dragBoxGrip(BoxGrip grip, const EditData& ed)
{
    MusicShape* shape = musicShape();
    const double dy = ed.evtDelta.y() / spatium();
    switch (grip) {
    case BoxGrip::Top:
        shape->setProperty(Pid::SHAPE_TOP, Spatium(shape->top().val() + dy));
        return;
    case BoxGrip::Bottom:
        shape->setProperty(Pid::SHAPE_BOTTOM, Spatium(shape->bottom().val() + dy));
        return;
    case BoxGrip::Start:
    case BoxGrip::End:
    case BoxGrip::BoxEnd:
        break;
    }

    const System* parentSystem = system();
    if (!parentSystem) {
        return;
    }
    const Fraction tick = nearestTick(parentSystem, m_dragX);
    const Fraction boxEnd = shape->boxEnd();
    const Fraction end = shape->tick2();
    if (grip == BoxGrip::Start && tick < boxEnd) {
        const bool hasContinuation = shape->hasContinuation();
        shape->setProperty(Pid::SPANNER_TICK, tick);
        shape->setProperty(Pid::SPANNER_TICKS, end - tick);
        shape->setBoxTicks(hasContinuation ? boxEnd - tick : Fraction(0, 1));
    } else if (grip == BoxGrip::End && tick > shape->tick()) {
        // Without a continuation the frame grows; with one, it is the line, which is not shorter than the frame
        const bool hasContinuation = shape->hasContinuation();
        shape->setProperty(Pid::SPANNER_TICKS, (hasContinuation ? std::max(tick, boxEnd) : tick) - shape->tick());
        shape->setBoxTicks(shape->tick2() > boxEnd && hasContinuation ? boxEnd - shape->tick() : Fraction(0, 1));
    } else if (grip == BoxGrip::BoxEnd && tick > shape->tick() && tick <= end) {
        shape->setBoxTicks(tick < end ? tick - shape->tick() : Fraction(0, 1));
    }
}

void MusicShapeSegment::dragPoint(size_t index, const PointF& delta)
{
    std::vector<PointF> points = musicShape()->contourPoints();
    if (index >= points.size()) {
        return;
    }
    const double width = m_geometry.quarterWidth;
    points[index] += PointF(width > 0.0 ? delta.x() / width : 0.0, delta.y() / spatium());
    musicShape()->setContourPoints(points);
}

//! What was changed on the way becomes one change that can be undone, and that reaches the linked shapes
void MusicShapeSegment::endEditDrag(EditData& ed)
{
    const ElementEditDataPtr eed = ed.getData(this);
    if (!eed) {
        return;
    }
    MusicShape* shape = musicShape();
    std::vector<std::pair<Pid, PropertyValue> > changed;
    for (const PropertyData& before : eed->propertyData) {
        const PropertyValue now = shape->getProperty(before.id);
        if (now != before.data) {
            changed.emplace_back(before.id, now);
            shape->setProperty(before.id, before.data);
        }
    }
    eed->propertyData.clear();
    for (const auto& [pid, value] : changed) {
        shape->undoChangeProperty(pid, value);
    }
    score()->hideAnchors();
}

bool MusicShapeSegment::edit(EditData& ed)
{
    // The keys that move the ends of a line to other beats do so for the ends of a box
    if (!musicShape()->isBox() || ed.curGrip > Grip::END) {
        return false;
    }
    const Fraction boxEnd = musicShape()->boxEnd();
    const bool hasContinuation = musicShape()->hasContinuation();
    const bool isEdited = LineSegment::edit(ed);
    if (hasContinuation && musicShape()->boxEnd() != boxEnd && musicShape()->tick() < boxEnd) {
        musicShape()->undoChangeProperty(Pid::BOX_TICKS, boxEnd - musicShape()->tick()); // only the start has moved
    }
    return isEdited;
}

//---------------------------------------------------------
//   MusicShape
//---------------------------------------------------------

MusicShape::MusicShape(EngravingItem* parent)
    : SLine(ElementType::MUSIC_SHAPE, parent)
{
    setZ(SHAPE_Z);
}

MusicShape::MusicShape(const MusicShape& other)
    : SLine(other)
{
    m_definitionId = other.m_definitionId;
    m_boxTicks = other.m_boxTicks;
    m_top = other.m_top;
    m_bottom = other.m_bottom;
    m_isAutoHeight = other.m_isAutoHeight;
    m_points = other.m_points;
}

LineSegment* MusicShape::createLineSegment(System* parent)
{
    MusicShapeSegment* segment = new MusicShapeSegment(this, parent);
    segment->setTrack(track());
    segment->setColor(lineColor());
    return segment;
}

SymbolDefinitionPtr MusicShape::definition() const
{
    if (!m_definitionId.empty()) {
        const SymbolDefinitionPtr found = score()->masterScore()->symbolLibrary()->definition(m_definitionId);
        if (found && found->kind == SymbolKind::Shape) {
            return found;
        }
    }

    auto plain = [](SymbolShapeStyle::Type type) {
        auto definition = std::make_shared<SymbolDefinition>();
        definition->kind = SymbolKind::Shape;
        definition->shape.type = type;
        return definition;
    };
    static const SymbolDefinitionPtr plainBox = plain(SymbolShapeStyle::Type::Box);
    static const SymbolDefinitionPtr plainContour = plain(SymbolShapeStyle::Type::Contour);
    return m_points.empty() ? plainBox : plainContour;
}

SymbolDefinitionPtr MusicShape::continuationLine() const
{
    const String& id = shapeStyle().continuationLine;
    if (!id.empty()) {
        const SymbolDefinitionPtr found = score()->masterScore()->symbolLibrary()->definition(id);
        if (found && found->kind == SymbolKind::Line) {
            return found;
        }
    }

    return SymbolDrawing::plainContinuation();
}

Fraction MusicShape::boxEnd() const
{
    const Fraction end = tick() + m_boxTicks;
    return m_boxTicks > Fraction(0, 1) && end < tick2() ? end : tick2();
}

Fraction MusicShape::endOfContinuation(const Score* score, const Fraction& boxEnd, int measures)
{
    Fraction end = boxEnd;
    const Measure* measure = score->tick2measure(boxEnd);
    for (int i = 0; measure && i < measures; ++i, measure = measure->nextMeasure()) {
        end = measure->endTick();
    }
    return end;
}

int MusicShape::continuationMeasures() const
{
    int measures = 0;
    for (const Measure* measure = score()->tick2measure(boxEnd()); measure && measure->tick() < tick2() && hasContinuation();
         measure = measure->nextMeasure()) {
        ++measures;
    }
    return measures;
}

bool MusicShape::undoFollowInsertedTime(const Fraction& at, const Fraction& len)
{
    const bool isInserted = len > Fraction(0, 1);
    if ((isInserted ? at : at - len) <= tick() || at >= tick2()) {
        return true; // it moves as a whole, or not at all. A point can be before the start or after the end
    }

    auto moved = [&](double quarter) {
        const double from = at.toDouble() * QUARTERS_PER_WHOLE;
        const double length = len.toDouble() * QUARTERS_PER_WHOLE;
        return isInserted ? (quarter > from ? quarter + length : quarter)
               : quarter <= from ? quarter : std::max(quarter + length, from);
    };
    const double start = tick().toDouble() * QUARTERS_PER_WHOLE;
    const double newStart = moved(start);

    if (hasContinuation()) {
        const Fraction end = boxEnd();
        const Fraction newEnd = isInserted ? (end > at ? end + len : end) : end <= at ? end : std::max(end + len, at);
        const Fraction newTick = isInserted || tick() <= at ? tick() : at;
        if (newEnd <= newTick) {
            return false;
        }
        undoChangeProperty(Pid::BOX_TICKS, newEnd - newTick);
    }
    if (!m_points.empty()) {
        std::vector<PointF> points = m_points;
        for (PointF& point : points) {
            point.setX(moved(start + point.x()) - newStart);
        }
        undoChangeProperty(Pid::SHAPE_POINTS, SymbolPath::pointsToString(points));
    }
    return true;
}

std::vector<MusicShape::Beats> MusicShape::beatsOver(const Score* score, const Fraction& tick)
{
    std::vector<Beats> beats;
    for (const auto& pair : score->spanner()) {
        if (pair.second->isMusicShape() && pair.second->tick() < tick && pair.second->tick2() > tick) {
            MusicShape* shape = toMusicShape(pair.second);
            beats.push_back({ shape, shape->ticks(), shape->m_boxTicks, shape->m_points });
        }
    }
    return beats;
}

void MusicShape::undoRestoreBeats(const std::vector<Beats>& beats)
{
    for (const Beats& before : beats) {
        if (before.shape->ticks() != before.ticks) {
            before.shape->undoChangeProperty(Pid::SPANNER_TICKS, before.ticks);
        }
        if (before.shape->m_boxTicks != before.boxTicks) {
            before.shape->undoChangeProperty(Pid::BOX_TICKS, before.boxTicks);
        }
        if (before.shape->m_points != before.points) {
            before.shape->undoChangeProperty(Pid::SHAPE_POINTS, SymbolPath::pointsToString(before.points));
        }
    }
}

void MusicShape::undoRemoveFrom(Score* score, const Fraction& start, const Fraction& end)
{
    std::vector<Spanner*> shapes;
    for (const auto& pair : score->spanner()) {
        if (pair.second->isMusicShape() && pair.second->tick() >= start && pair.second->tick() < end) {
            shapes.push_back(pair.second);
        }
    }
    for (Spanner* shape : shapes) {
        score->undoRemoveElement(shape);
    }
}

void MusicShape::undoSetContinuationMeasures(int measures)
{
    const Fraction frameEnd = boxEnd();
    const Fraction end = endOfContinuation(score(), frameEnd, measures);
    undoChangeProperty(Pid::BOX_TICKS, end > frameEnd ? frameEnd - tick() : Fraction(0, 1));
    undoChangeProperty(Pid::SPANNER_TICKS, end - tick());
}

staff_idx_t MusicShape::staffIdx2() const
{
    const staff_idx_t last = track2() == muse::nidx ? staffIdx() : track2staff(track2());
    return std::clamp(last, staffIdx(), score()->nstaves() > 0 ? std::max(staffIdx(), score()->nstaves() - 1) : staffIdx());
}

std::pair<track_idx_t, track_idx_t> MusicShape::tracksInScore(const Score* other) const
{
    std::pair<track_idx_t, track_idx_t> tracks { muse::nidx, muse::nidx };
    for (staff_idx_t i = staffIdx(); i <= staffIdx2(); ++i) {
        const Staff* linked = score()->staff(i)->findLinkedInScore(other);
        if (!linked) {
            continue;
        }
        const track_idx_t track = staff2track(linked->idx());
        tracks.first = std::min(tracks.first, track);
        tracks.second = tracks.second == muse::nidx ? track : std::max(tracks.second, track);
    }
    return tracks;
}

std::vector<PointF> MusicShape::contourPoints() const
{
    if (!m_points.empty()) {
        return m_points;
    }
    // The ones of the definition, over the whole length
    const double quarters = ticks().toDouble() * QUARTERS_PER_WHOLE;
    std::vector<PointF> points = shapeStyle().points;
    if (points.empty()) {
        points = { PointF(0.0, 2.0), PointF(1.0, 2.0) };
    }
    if (points.size() > MAX_POINTS) {
        points.resize(MAX_POINTS);
    }
    for (PointF& point : points) {
        point.setX(point.x() * quarters);
    }
    return points;
}

void MusicShape::setContourPoints(const std::vector<PointF>& points)
{
    m_points = points;
    if (m_points.size() > MAX_POINTS) {
        m_points.resize(MAX_POINTS);
    }
}

PropertyValue MusicShape::getProperty(Pid pid) const
{
    switch (pid) {
    case Pid::SYMBOL_DEFINITION:
        return m_definitionId;
    case Pid::BOX_TICKS:
        return m_boxTicks;
    case Pid::SHAPE_TOP:
        return m_top;
    case Pid::SHAPE_BOTTOM:
        return m_bottom;
    case Pid::SHAPE_AUTO_HEIGHT:
        return m_isAutoHeight;
    case Pid::SHAPE_POINTS:
        return SymbolPath::pointsToString(m_points);
    case Pid::PLAY:
        return PropertyValue();
    default:
        return SLine::getProperty(pid);
    }
}

bool MusicShape::setProperty(Pid pid, const PropertyValue& value)
{
    switch (pid) {
    case Pid::SYMBOL_DEFINITION:
        m_definitionId = value.value<String>();
        break;
    case Pid::BOX_TICKS:
        m_boxTicks = std::max(value.value<Fraction>(), Fraction(0, 1));
        break;
    case Pid::SHAPE_TOP:
        m_top = value.value<Spatium>();
        break;
    case Pid::SHAPE_BOTTOM:
        m_bottom = value.value<Spatium>();
        break;
    case Pid::SHAPE_AUTO_HEIGHT:
        m_isAutoHeight = value.toBool();
        break;
    case Pid::SHAPE_POINTS:
        setContourPoints(SymbolPath::pointsFromString(value.value<String>()).value_or(std::vector<PointF>()));
        break;
    default:
        return SLine::setProperty(pid, value);
    }
    triggerLayout();
    return true;
}

PropertyValue MusicShape::propertyDefault(Pid pid) const
{
    switch (pid) {
    case Pid::SYMBOL_DEFINITION:
    case Pid::SHAPE_POINTS:
        return String();
    case Pid::BOX_TICKS:
        return Fraction(0, 1);
    case Pid::SHAPE_TOP:
    case Pid::SHAPE_BOTTOM:
        return Spatium();
    case Pid::SHAPE_AUTO_HEIGHT:
        return true;
    case Pid::Z:
        return SHAPE_Z;
    default:
        return SLine::propertyDefault(pid);
    }
}

String MusicShape::accessibleInfo() const
{
    const String type = isBox() ? muse::mtrc("engraving", "Box") : muse::mtrc("engraving", "Contour");
    const String name = definition()->displayName().translated();
    return name.empty() ? type : String(u"%1: %2").arg(type, name);
}

muse::TranslatableString MusicShape::subtypeUserName() const
{
    return definition()->displayName();
}
}
