/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited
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
import QtQuick

import Muse.UiComponents 1.0

//! NOTE: Interruptible, velocity-preserving damped harmonic spring parameterized identically to
//! SwiftUI .spring(response:dampingFraction:). Follows the refresh of the display (120 Hz ProMotion
//! friendly, zero CPU when settled) and snaps immediately under Reduce Motion.
//! Set epsilon to AtStyle.springPixelEpsilon where the value is a number of pixels
SpringValue {
    id: root

    property var preset: null
    property bool enabled: true

    response: root.preset ? root.preset.response : 0.34
    dampingFraction: root.preset ? root.preset.damping : 0.78

    animated: root.enabled && !AtStyle.reduceMotion
}
