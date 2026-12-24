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
#pragma once

#include <memory>
#include <vector>

#include "../symbols/symboldrawing.h"

#include "line.h"

namespace mu::engraving {
class MusicShape;
class MusicShapeDrag;

//---------------------------------------------------------
//   @@ MusicShapeSegment
//---------------------------------------------------------

class MusicShapeSegment final : public LineSegment
{
    OBJECT_ALLOCATOR(engraving, MusicShapeSegment)
    DECLARE_CLASSOF(ElementType::MUSIC_SHAPE_SEGMENT)

public:
    //! Of a box. A contour has one grip for each of its points
    enum class BoxGrip {
        Start = 0,  // the left edge
        End,        // where the whole of it ends
        Top,
        Bottom,
        BoxEnd      // the right edge of the frame, if a continuation line follows
    };

    MusicShapeSegment(MusicShape* shape, System* parent);

    MusicShapeSegment* clone() const override { return new MusicShapeSegment(*this); }

    MusicShape* musicShape() const { return toMusicShape(spanner()); }

    EngravingItem* propertyDelegate(Pid) override;
    PropertyValue propertyDefault(Pid) const override;

    //! In the coordinates of the system, and vertically of the first staff
    const SymbolShapeGeometry& geometry() const { return m_geometry; }
    SymbolShapeGeometry& mutGeometry() { return m_geometry; }

    Shape hitShape() const override;

    int gripsCount() const override;
    Grip initialEditModeGrip() const override { return Grip::END; }
    Grip defaultGrip() const override { return Grip::NO_GRIP; } // without a handle, all of it moves
    std::vector<PointF> gripsPositions(const EditData& = EditData()) const override;
    std::vector<LineF> gripAnchorLines(Grip) const override { return {}; }

    void startDrag(EditData&) override;
    RectF drag(EditData&) override;
    void endDrag(EditData&) override;

protected:
    void startEditDrag(EditData&) override;
    void editDrag(EditData&) override;
    void endEditDrag(EditData&) override;
    bool edit(EditData&) override;

private:
    void finishDrag(EditData&);

    SymbolShapeGeometry m_geometry;
};

//---------------------------------------------------------
//   @@ MusicShape
///    A drawn shape that lasts: a box around notes, with a line that tells how long to go on repeating them,
///    or a contour. It is tied to beats, so it stretches with the music
//   @P definition   string   the id of the definition that says what it looks like
//---------------------------------------------------------

class MusicShape final : public SLine
{
    OBJECT_ALLOCATOR(engraving, MusicShape)
    DECLARE_CLASSOF(ElementType::MUSIC_SHAPE)

public:
    static constexpr size_t MAX_POINTS = 64;
    static constexpr double MIN_BOX_SIZE = 1.0; // sp

    MusicShape(EngravingItem* parent);
    MusicShape(const MusicShape&);

    MusicShape* clone() const override { return new MusicShape(*this); }

    LineSegment* createLineSegment(System* parent) override;

    const String& definitionId() const { return m_definitionId; }
    //! What it looks like. A plain box or contour if the definition is not there
    SymbolDefinitionPtr definition() const;
    const SymbolShapeStyle& shapeStyle() const { return definition()->shape; }
    bool isBox() const { return shapeStyle().type == SymbolShapeStyle::Type::Box; }

    //! The line behind a box: of its definition, or a plain arrow
    SymbolDefinitionPtr continuationLine() const;

    // Box
    //! Zero: the frame is as long as the whole
    Fraction boxTicks() const { return m_boxTicks; }
    void setBoxTicks(const Fraction& ticks) { m_boxTicks = ticks; }
    //! Where the frame ends
    Fraction boxEnd() const;
    bool hasContinuation() const { return boxEnd() < tick2(); }
    //! For how many measures it goes on after the frame. What is left of the one in which the frame ends is the first
    int continuationMeasures() const;
    //! The frame and the points of a contour stay with their music. False if nothing is left of the frame
    bool undoFollowInsertedTime(const Fraction& tick, const Fraction& len);
    //! Splitting and joining measures takes time away and adds it again. The shapes that began before are as they were
    //! then, see RangeSpanners
    struct Beats {
        MusicShape* shape = nullptr;
        Fraction boxTicks;
        std::vector<PointF> points;
    };
    static std::vector<Beats> beatsOver(const Score* score, const Fraction& tick);
    static void undoRestoreBeats(const std::vector<Beats>& beats);
    void undoSetContinuationMeasures(int measures);
    static Fraction endOfContinuation(const Score* score, const Fraction& boxEnd, int measures);

    Spatium top() const { return m_top; }
    Spatium bottom() const { return m_bottom; }
    Spatium left() const { return m_left; }
    Spatium right() const { return m_right; }
    Spatium lineEnd() const { return m_lineEnd; }
    Spatium lineY() const { return m_lineY; }
    bool isAutoHeight() const { return m_isAutoHeight; }
    staff_idx_t staffIdx2() const;
    bool isOverSeveralStaves() const { return staffIdx2() > staffIdx(); }
    //! Where it belongs in another score with some of these staves: from the first to the last of them. Nowhere: nidx
    std::pair<track_idx_t, track_idx_t> tracksInScore(const Score* other) const;

    // Contour
    //! x: quarter notes from the start, y: spatium from the top line of the staff
    std::vector<PointF> contourPoints() const;
    void setContourPoints(const std::vector<PointF>& points);

    //! All of it is under the mouse. Nothing makes room for it until it is dropped: a staff would flee from it
    bool isBeingMoved() const;

    PropertyValue getProperty(Pid) const override;
    bool setProperty(Pid, const PropertyValue&) override;
    PropertyValue propertyDefault(Pid) const override;
    void reset() override;

    muse::TranslatableString subtypeUserName() const override;
    String accessibleInfo() const override;

private:
    String m_definitionId;
    Fraction m_boxTicks { 0, 1 };
    Spatium m_top;
    Spatium m_bottom;
    Spatium m_left;
    Spatium m_right;
    Spatium m_lineEnd;
    Spatium m_lineY;
    bool m_isAutoHeight = true;
    std::vector<PointF> m_points;

    friend class MusicShapeSegment;
    std::shared_ptr<MusicShapeDrag> m_drag; // while it is dragged, by whichever of its segments
};
}
