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

    //! The first and the last of its staves that this system shows. The same one twice, nidx: none
    static std::pair<staff_idx_t, staff_idx_t> visibleStaves(const MusicShape* shape, const System* system);

private:
    static void layoutBox(MusicShapeSegment* segment);
    static void layoutContour(MusicShapeSegment* segment);
    static void addToSkyline(const MusicShapeSegment* segment);
};
}
