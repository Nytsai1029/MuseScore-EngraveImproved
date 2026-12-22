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

#include "segment.h"

namespace mu::engraving {
//! NOTE Changes the distance of the notes of a segment to the ones before them by as much as the pointer moves. In a
//! justified system, the notes before make room too, so near its end the notes themselves move less than their distance
//! grows. The score has to be laid out between two moves
class ColumnDrag
{
public:
    ColumnDrag() = default;
    explicit ColumnDrag(Segment* segment);

    Segment* segment() const { return m_segment; }

    //! How far the pointer has to move until the segment stands at this place on the page
    double distanceTo(double pageX) const;

    //! The distance is counted from the start, and ends at the notes beside the segment. If the segment keeps its
    //! automatic space, it does not get closer to the notes before it than without leading space.
    //! Returns whether something changed
    bool moveTo(double distance, ColumnMove move, bool keepAutomaticSpace = false);

private:
    double distanceToPrevious() const;

    Segment* m_segment = nullptr;
    double m_startDistance = 0.0;
};
}
