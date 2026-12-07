/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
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

import QtQuick
import QtQuick.Window

ShaderEffect {
    id: root

    property var blurredBackdrop: null

    property color tintTop: "transparent"
    property color tintBottom: "transparent"
    property color outerBorderColor: "transparent"
    property color specularTopColor: "transparent"
    property color specularBotColor: "transparent"
    property color accentTint: "transparent"

    property vector2d uvOrigin: Qt.vector2d(0, 0)
    property vector2d uvScale: Qt.vector2d(1, 1)
    property vector4d uvRect: Qt.vector4d(uvOrigin.x, uvOrigin.y, uvScale.x, uvScale.y)

    property vector4d shadowPad: Qt.vector4d(0, 0, 0, 0)
    property vector4d shadowParams: Qt.vector4d(0, 0, 0, 0)
    property color ambientColor: "transparent"
    property color contactColor: "transparent"

    property vector2d itemSize: Qt.vector2d(Math.max(1, root.width - root.shadowPad.z),
                                            Math.max(1, root.height - root.shadowPad.w))
    property vector2d hoverPos: Qt.vector2d(-1, -1)

    property real radius: 16
    property real bevelWidth: 8.0
    property real refraction: 0.010
    property real dispersion: 0.0010
    property real hoverLift: 0.0
    property real dpr: Screen.devicePixelRatio > 0 ? Screen.devicePixelRatio : 1.0

    blending: true
    cullMode: ShaderEffect.NoCulling

    fragmentShader: "qrc:/qml/Muse/GraphicalEffects/shaders/liquidglass.frag.qsb"
}
