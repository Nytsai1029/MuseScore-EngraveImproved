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

#include "../types/types.h"

#include "textlinebase.h"

namespace mu::engraving {
//! What happens to a text between the ends of a line while the mouse, or a key, moves it along the line. It stays under
//! the mouse, between its neighbours, and belongs to the music where it is.
//! The line is changed directly, and only at the end in a way that can be undone
class LineMiddleTextDrag
{
public:
    LineMiddleTextDrag(TextLineBaseSegment* segment, size_t index);

    void moveBy(const PointF& delta);
    size_t index() const { return m_index; }
    //! The segment where the text is now
    TextLineBaseSegment* segment() const { return m_segment; }
    //! What was changed becomes one change, which reaches the linked lines
    void finish();

    //! From the staff to the text: at the beat it stands on, or the one before it
    static std::vector<LineF> anchorLines(const TextLineBaseSegment* segment, size_t index);
    //! The beat of the line that is nearest to a place on the canvas
    static Fraction beatAt(const TextLineBaseSegment* segment, const PointF& canvasPos);

private:
    TextLineBaseSegment* segmentAt(const PointF& pos) const;

    TextLineBase* m_line = nullptr;
    TextLineBaseSegment* m_segment = nullptr;
    size_t m_index = 0;
    LineMiddleTexts m_before;
    LineMiddleTexts m_placed;
    PointF m_start; // on the canvas
    PointF m_delta;
    bool m_hasLeft = false;
};
}
