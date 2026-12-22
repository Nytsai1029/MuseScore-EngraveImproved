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
//! NOTE Moves the notes of a segment so that they stay under the pointer. The score has to be laid out between two moves.
class ColumnDrag
{
public:
    ColumnDrag() = default;
    explicit ColumnDrag(Segment* segment);

    Segment* segment() const { return m_segment; }
    double startX() const { return m_startX; }

    //! Brings the segment to where it stood at the start (on the page), plus the distance.
    //! The leading space does not go below the least one
    void moveTo(double distance, ColumnMove move, Spatium leastLeadingSpace);

private:
    Segment* m_segment = nullptr;
    double m_startX = 0.0;
    double m_previousX = 0.0;
    Spatium m_previousLeadingSpace;
    double m_gain = 1.0;
};
}
