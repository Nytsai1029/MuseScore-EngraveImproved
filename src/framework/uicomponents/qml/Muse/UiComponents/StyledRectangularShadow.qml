/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2025 MuseScore Limited and others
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
import QtQuick.Effects

import Muse.Ui 1.0

Item {
    id: root

    property real blur: 10
    property vector2d offset: Qt.vector2d(0, 2)
    property color color: Qt.rgba(0.0, 0.0, 0.0, 0.25)
    property real radius: 0
    property real spread: 0
    property bool cached: false

    Loader {
        anchors.fill: parent
        active: (typeof ui === "undefined" || ui.isEffectsAllowed)
                && root.visible
                && GraphicsInfo.api !== GraphicsInfo.Software

        sourceComponent: RectangularShadow {
            anchors.fill: parent
            blur: root.blur
            offset: root.offset
            color: root.color
            radius: root.radius
            spread: root.spread
            cached: root.cached
        }
    }
}
