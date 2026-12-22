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
import QtQuick.Shapes

import Muse.GraphicalEffects 1.0

//! NOTE: the light on the edge of a capsule: a thin ring with a gradient from the top left to the bottom right.
//! It can change its size in each frame: on the GPU it is drawn by a shader, without a path to build again
Item {
    id: root

    property real radius: height / 2
    property real thickness: 1.1
    property bool isGpuBackend: true

    //! NOTE: five colors, and where the three between the first and the last one are (0…1)
    property var colors: []
    property vector3d stops: Qt.vector3d(0.24, 0.50, 0.76)

    CapsuleRimEffect {
        anchors.fill: parent

        visible: root.isGpuBackend && root.width > 4 && root.height > 4

        radius: root.radius
        thickness: root.thickness
        colors: root.colors
        stops: root.stops
    }

    Loader {
        anchors.fill: parent

        active: !root.isGpuBackend && root.visible

        sourceComponent: Shape {
            id: shape

            preferredRendererType: Shape.GeometryRenderer
            smooth: true
            antialiasing: true

            readonly property real diagSpan: (width + height) * 0.5

            function roundedRectSubpath(x, y, rw, rh, rr) {
                var cr = Math.max(0, Math.min(rr, rw * 0.5, rh * 0.5))
                var x1 = x + rw
                var y1 = y + rh
                if (cr <= 0.05) {
                    return "M " + x + " " + y + " H " + x1 + " V " + y1 + " H " + x + " Z"
                }
                var arc = " A " + cr + " " + cr + " 0 0 1 "
                return "M " + (x + cr) + " " + y
                       + " H " + (x1 - cr) + arc + x1 + " " + (y + cr)
                       + " V " + (y1 - cr) + arc + (x1 - cr) + " " + y1
                       + " H " + (x + cr) + arc + x + " " + (y1 - cr)
                       + " V " + (y + cr) + arc + (x + cr) + " " + y + " Z"
            }

            function ringPath() {
                var t = root.thickness
                if (width <= t * 2 + 0.5 || height <= t * 2 + 0.5) {
                    return ""
                }
                return roundedRectSubpath(0, 0, width, height, root.radius) + " "
                       + roundedRectSubpath(t, t, width - 2 * t, height - 2 * t, Math.max(0, root.radius - t))
            }

            ShapePath {
                fillRule: ShapePath.OddEvenFill
                strokeColor: "transparent"
                strokeWidth: -1

                fillGradient: LinearGradient {
                    x1: (shape.width - shape.diagSpan) * 0.5
                    y1: (shape.height - shape.diagSpan) * 0.5
                    x2: (shape.width + shape.diagSpan) * 0.5
                    y2: (shape.height + shape.diagSpan) * 0.5

                    GradientStop { position: 0.0; color: root.colors[0] }
                    GradientStop { position: root.stops.x; color: root.colors[1] }
                    GradientStop { position: root.stops.y; color: root.colors[2] }
                    GradientStop { position: root.stops.z; color: root.colors[3] }
                    GradientStop { position: 1.0; color: root.colors[4] }
                }

                PathSvg {
                    path: shape.ringPath()
                }
            }
        }
    }
}
