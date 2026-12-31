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

#include <vector>

#include "types/types.h"

namespace mu::engraving {
class System;
class Text;
class TextLineBaseSegment;
}

namespace mu::engraving::rendering::score {
//! The texts between the ends of a line: where they stand, and what is left of the line beside them
class LineMiddleTextLayout
{
public:
    //! The texts that stand in the segment are there after that, but have no place yet
    static void updateTexts(TextLineBaseSegment* item);
    //! The line ends earlier if the text at its end would otherwise stand out of the system, or in what follows the line there
    static void makeRoomForEndText(TextLineBaseSegment* item);
    //! At their beats, but clear of each other and of what is between left and right (in the coordinates of the segment)
    static void placeTexts(TextLineBaseSegment* item, double left, double right);
    //! Once the points of the line are known. The dashes have the same gaps between them on all sides of the texts
    static void breakLine(TextLineBaseSegment* item);

    //! From the baseline of a text up to the middle of a hyphen in its font, see TextLineBase::lineAtTextMiddle
    static double hyphenHeight(const Text* text);

    //! Where the music of a system is: each beat, and the end of the system
    struct Beat {
        Fraction tick;
        double x = 0.0; // in the system
    };
    static std::vector<Beat> beatsOf(const System* system);
    static double xOfTick(const std::vector<Beat>& beats, const Fraction& tick);
    //! The beat itself if there is one that near
    static Fraction tickAtX(const std::vector<Beat>& beats, double x, double snapDistance);
    //! How far the segment as a whole was moved sideways from its beats. Moving one of its ends does not move the texts
    static double shiftOf(const TextLineBaseSegment* item);
};
}
