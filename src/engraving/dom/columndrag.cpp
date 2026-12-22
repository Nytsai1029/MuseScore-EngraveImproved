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
#include "columndrag.h"

#include <algorithm>
#include <cfloat>

using namespace mu::engraving;

ColumnDrag::ColumnDrag(Segment* segment)
    : m_segment(segment), m_startDistance(distanceToPrevious())
{
}

double ColumnDrag::distanceToPrevious() const
{
    const Segment* previous = m_segment->neighbourColumn(false);
    return m_segment->x() - (previous ? previous->x() : 0.0);
}

double ColumnDrag::distanceTo(double pageX) const
{
    return pageX - m_segment->pageX() + distanceToPrevious() - m_startDistance;
}

bool ColumnDrag::moveTo(double distance, ColumnMove move, bool keepAutomaticSpace)
{
    if (!m_segment) {
        return false;
    }

    const bool isColumnOnly = move == ColumnMove::ThisColumn;
    const Spatium current = isColumnOnly ? m_segment->columnOffset() : m_segment->extraLeadingSpace();
    Spatium wanted = current + Spatium((m_startDistance + distance - distanceToPrevious()) / m_segment->spatium());
    if (isColumnOnly) {
        wanted = m_segment->clampedColumnOffset(wanted);
    } else {
        const Spatium least = m_segment->clampedLeadingSpace(Spatium(-DBL_MAX), keepAutomaticSpace);
        wanted = std::max(wanted, std::min(least, current));
    }

    if (muse::RealIsEqual(wanted.val(), current.val())) {
        return false;
    }

    m_segment->undoChangeProperty(isColumnOnly ? Pid::COLUMN_OFFSET : Pid::LEADING_SPACE, wanted);
    return true;
}
