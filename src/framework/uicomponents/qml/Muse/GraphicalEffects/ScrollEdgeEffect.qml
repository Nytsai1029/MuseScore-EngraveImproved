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

//! NOTE A band along the edge of the window in which the content goes softly out of focus.
//! The source is the blurred picture of the window
ShaderEffect {
    id: root

    property var source: null
    property vector4d uvRect: Qt.vector4d(0, 0, 1, 1)
    property color tint: "transparent"

    fragmentShader: "qrc:/qml/Muse/GraphicalEffects/shaders/scrolledge.frag.qsb"
}
