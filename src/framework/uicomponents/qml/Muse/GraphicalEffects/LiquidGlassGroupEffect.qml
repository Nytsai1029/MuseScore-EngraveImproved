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
import QtQuick.Window

ShaderEffect {
    id: root

    property var blurredBackdrop: null
    property var rawBackdrop: null
    property var source: blurredBackdrop
    property var rawSource: rawBackdrop ? rawBackdrop : source

    property color tintTop: "transparent"
    property color tintBottom: "transparent"
    property color outerBorderColor: "transparent"
    property color specularTopColor: "transparent"
    property color specularBotColor: "transparent"
    property color accentTint: "transparent"

    property vector4d uvRect: Qt.vector4d(0, 0, 1, 1)
    property vector4d shadowPad: Qt.vector4d(0, 0, 0, 0)
    property vector4d shadowParams: Qt.vector4d(0, 0, 0, 0)
    property color ambientColor: "transparent"
    property color contactColor: "transparent"

    property vector4d lensParams: Qt.vector4d(0.58, 5.2, 1.48, 0.0)
    property vector4d clarityParams: Qt.vector4d(0.38, 1.0, 1.48, 0.032)
    property vector4d toneRange: Qt.vector4d(0.05, 0.35, 0.0, 0.0)
    property vector4d adaptParams: Qt.vector4d(0.66, 0.035, 0.0, 1.0)

    property vector4d shape0: Qt.vector4d(0, 0, 0, 0)
    property vector4d shape1: Qt.vector4d(0, 0, 0, 0)
    property vector4d shape2: Qt.vector4d(0, 0, 0, 0)
    property vector4d shape3: Qt.vector4d(0, 0, 0, 0)
    property vector4d radii: Qt.vector4d(18, 18, 18, 18)
    property vector4d accentWeights: Qt.vector4d(0, 0, 0, 0)

    property vector2d itemSize: Qt.vector2d(Math.max(1, root.width - root.shadowPad.z),
                                            Math.max(1, root.height - root.shadowPad.w))
    property vector2d hoverPos: Qt.vector2d(-1, -1)

    property real bevelWidth: 10.0
    property real hoverLift: 0.0
    property real dpr: Screen.devicePixelRatio > 0 ? Screen.devicePixelRatio : 1.0
    property real mergeK: 16.0

    blending: true
    cullMode: ShaderEffect.NoCulling

    fragmentShader: "qrc:/qml/Muse/GraphicalEffects/shaders/liquidglass_group.frag.qsb"
}
