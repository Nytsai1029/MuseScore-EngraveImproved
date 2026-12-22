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

//! NOTE The picture of a row of labels, seen through a clear lens which lies on a part of it
ShaderEffect {
    id: root

    property var source: null

    property rect thumb: Qt.rect(0, 0, 0, 0)
    property real radius: 0
    property real strength: 0
    property real magnification: 0.12
    property real bevel: 9
    property real dispersion: 1.2

    readonly property vector2d itemSize: Qt.vector2d(Math.max(1, width), Math.max(1, height))
    readonly property vector4d thumbRect: Qt.vector4d(thumb.x + thumb.width / 2, thumb.y + thumb.height / 2,
                                                      thumb.width / 2, thumb.height / 2)

    fragmentShader: "qrc:/qml/Muse/GraphicalEffects/shaders/thumblens.frag.qsb"
}
