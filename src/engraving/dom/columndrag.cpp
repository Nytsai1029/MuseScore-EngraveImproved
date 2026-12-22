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
#include <cmath>

using namespace mu::engraving;

ColumnDrag::ColumnDrag(Segment* segment)
    : m_segment(segment), m_startX(segment->pageX()), m_previousX(m_startX), m_previousLeadingSpace(segment->extraLeadingSpace())
{
}

void ColumnDrag::moveTo(double distance, ColumnMove move, Spatium leastLeadingSpace)
{
    if (!m_segment) {
        return;
    }

    const double spatium = m_segment->spatium();
    const double x = m_segment->pageX();
    const double missing = (m_startX + distance - x) / spatium;

    if (move == ColumnMove::ThisColumn) {
        const Spatium current = m_segment->columnOffset();
        const Spatium wanted = m_segment->clampedColumnOffset(current + Spatium(missing));
        if (!muse::RealIsEqual(wanted.val(), current.val())) {
            m_segment->undoChangeProperty(Pid::COLUMN_OFFSET, wanted);
        }
        return;
    }

    // In a justified system, the space given to a note is taken from all the others, those before it included, so the
    // note moves less than its leading space grows. How much less shows after each move
    const Spatium current = m_segment->extraLeadingSpace();
    const double given = current.val() - m_previousLeadingSpace.val();
    if (std::abs(given) > 0.02) {
        m_gain = std::clamp((x - m_previousX) / (given * spatium), 0.1, 1.0);
    }
    m_previousX = x;
    m_previousLeadingSpace = current;

    const Spatium wanted = std::max(current + Spatium(missing / m_gain), std::min(leastLeadingSpace, current));
    if (!muse::RealIsEqual(wanted.val(), current.val())) {
        m_segment->undoChangeProperty(Pid::LEADING_SPACE, wanted);
    }
}
