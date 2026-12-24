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

#include <utility>
#include <vector>

#include "../types/types.h"

#include "musicshape.h"
#include "property.h"

namespace mu::engraving {
class System;

//! What happens to a box or a contour while the mouse, or a key, moves it or one of its handles. What is dragged stays
//! under the mouse; the beats it belongs to are the ones that are there.
//! The shape is changed directly, and only at the end in a way that can be undone
class MusicShapeDrag
{
public:
    //! One of the handles of the segment, or all of the shape if there is none
    MusicShapeDrag(MusicShapeSegment* segment, Grip grip);
    //! What is grabbed there (on the canvas): the line behind a box, or all of the shape
    MusicShapeDrag(MusicShapeSegment* segment, const PointF& grabbedAt);

    //! How far it is from where it began
    void moveBy(const PointF& delta);
    const PointF& delta() const { return m_delta; }
    bool isWhole() const { return m_what == What::Whole; }
    //! The segment where the dragged handle is now
    MusicShapeSegment* segment() const;

    //! What was changed becomes one change, which reaches the linked shapes. On another staff it is another shape
    //! after that: that one is returned
    MusicShape* finish();

    //! Where a note or a rest begins after and before that time. The end and the beginning of the score if there is none
    static Fraction nextBeat(const Score* score, const Fraction& tick);
    static Fraction previousBeat(const Score* score, const Fraction& tick);

private:
    enum class What : unsigned char {
        Edge,   // of a box, or the line behind it
        Height, // the top or the bottom of a box
        Point,  // of a contour
        Whole
    };

    struct Place {
        const System* system = nullptr;
        staff_idx_t staff = muse::nidx;
        double y = 0.0; // from the middle of the staff
    };

    void init(MusicShapeSegment* segment);
    void takeWhole();
    const PropertyValue& before(Pid pid) const;

    void placeEdge(const PointF& target);
    void placeWhole();
    void placeBox(const System* system);
    void placeContour(const System* system, double dy);

    const System* systemOf(const Fraction& tick, bool isEnd) const;
    const System* systemAt(const PointF& pos, const System* preferred) const;
    //! The place of the shape, if its first staff is there. In its own system if it is in several
    Place placeAt(const PointF& middle) const;
    double middleOf(const System* system, staff_idx_t staff) const;

    void setBeats(const Fraction& start, const Fraction& boxEnd, const Fraction& end);
    void setDistance(Pid pid, double x, double fittedX);

    MusicShape* m_shape = nullptr;
    MusicShapeSegment* m_segment = nullptr;
    What m_what = What::Whole;
    MusicShapeSegment::BoxGrip m_grip = MusicShapeSegment::BoxGrip::Start;
    size_t m_point = 0;
    PointF m_delta;

    // As it was at the beginning. All positions are on the canvas
    std::vector<std::pair<Pid, PropertyValue> > m_before;
    std::vector<std::pair<MusicShapeSegment*, PointF> > m_offsets;
    track_idx_t m_track = 0;
    track_idx_t m_track2 = 0;
    const System* m_system = nullptr; // the first one it is in
    staff_idx_t m_firstStaff = 0;     // that is shown there
    bool m_hasContinuation = false;
    bool m_isInOneSystem = true;
    double m_boxHeight = 0.0;
    PointF m_handle;
    PointF m_middle; // of the shape from left to right, and of its first staff
    double m_left = 0.0; // of a box its edges, of a contour its first and its last beat
    double m_right = 0.0;
    double m_lineEnd = 0.0;
    std::vector<PointF> m_points; // y in spatium from the top line
    std::vector<double> m_beats; // of the points
};
}
