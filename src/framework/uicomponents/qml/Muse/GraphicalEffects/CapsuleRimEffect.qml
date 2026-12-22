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

//! NOTE A ring along the edge of a rounded rectangle, with a gradient of five colors from the top left
//! to the bottom right
ShaderEffect {
    id: root

    property real radius: 0
    property real thickness: 1
    property var colors: []
    property vector3d stops: Qt.vector3d(0.25, 0.5, 0.75)

    readonly property vector2d itemSize: Qt.vector2d(width, height)
    readonly property color color0: colors.length > 4 ? colors[0] : "transparent"
    readonly property color color1: colors.length > 4 ? colors[1] : "transparent"
    readonly property color color2: colors.length > 4 ? colors[2] : "transparent"
    readonly property color color3: colors.length > 4 ? colors[3] : "transparent"
    readonly property color color4: colors.length > 4 ? colors[4] : "transparent"

    fragmentShader: "qrc:/qml/Muse/GraphicalEffects/shaders/capsulerim.frag.qsb"
}
