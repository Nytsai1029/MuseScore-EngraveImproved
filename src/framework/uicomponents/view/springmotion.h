/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore BVBA and others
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

namespace muse::uicomponents {
//! NOTE A damped spring with the parameters of SwiftUI's .spring(response:dampingFraction:).
//! The place is found by the exact solution of the motion and not step by step, so it is the same
//! on a display of 60 Hz and of 120 Hz
class SpringMotion
{
public:
    //! NOTE The longest time by which the motion goes on in one frame. When the interface has been blocked,
    //! the motion goes on from where it was seen last, instead of jumping to where it should have been
    static constexpr double MAX_FRAME_SEC = 0.02;

    double value = 0.0;
    double velocity = 0.0;
    double target = 0.0;

    double response = 0.34;
    double damping = 0.78;

    void advance(double sec);

    //! NOTE epsilon is the smallest difference which can be seen, in the units of the value
    bool isSettled(double epsilon) const;
    void settle();
};
}
