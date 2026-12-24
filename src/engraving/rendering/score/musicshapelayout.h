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

#include "types/types.h"

namespace mu::engraving {
class MusicShape;
class MusicShapeSegment;
class Segment;
class System;
}

namespace mu::engraving::rendering::score {
class LayoutContext;

class MusicShapeLayout
{
public:
    //! In the system. A box reaches around what the skyline of its staves has so far
    static void layoutSegment(MusicShapeSegment* segment, LayoutContext& ctx);

    //! Once the distances of the staves are known: a box over several of them reaches down to the last one
    static void updateHeights(const System* system);

    //! What the edges of boxes need between two segments that follow each other
    static double edgeSpace(const Segment* segment, const Segment* nextSegment);

    //! In the system. Where the shape is not in it, or goes on in another one, the edge is the one of its music
    struct BoxEdges {
        double left = 0.0;
        double right = 0.0;
        double lineEnd = 0.0; // of the line behind the box
    };
    //! Where the edges are if none of them was moved by the user
    static BoxEdges fittedEdges(const MusicShape* shape, const System* system);
    //! The first beat whose notes are more to the right of x than to the left. The end of the system if there is none
    static Fraction beatAfter(const System* system, double x);

    //! Where the beats of a system are: quarter notes of the score, and the middle of the noteheads there
    static std::vector<PointF> beatsOf(const System* system, staff_idx_t staff);
    static double xOfBeat(const std::vector<PointF>& beats, double quarter);
    static double beatAtX(const std::vector<PointF>& beats, double x);

    //! The first and the last of its staves that this system shows. The same one twice, nidx: none
    static std::pair<staff_idx_t, staff_idx_t> visibleStaves(const MusicShape* shape, const System* system);

private:
    static void layoutBox(MusicShapeSegment* segment);
    static void layoutContour(MusicShapeSegment* segment);
    static void addToSkyline(const MusicShapeSegment* segment);
};
}
