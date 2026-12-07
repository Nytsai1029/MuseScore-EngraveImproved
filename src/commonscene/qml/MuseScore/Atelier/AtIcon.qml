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
import QtQuick.Window

import Muse.Ui 1.0
import "AtIconCatalog.js" as IconCatalog

//! NOTE: the vector line icons of the Atelier skin (16 × 16 grid, 1.5 px strokes),
//! rendered via QtQuick.Shapes for crisp Retina & software-renderer output.
//! Uses a shared singleton catalog, lazy Shape instantiation (zero nodes for hidden/empty icons),
//! and specialized 1-path / 2-path Shape templates with zero unused ShapePaths.
Item {
    id: root

    property string name: ""
    property color color: AtStyle.text2
    property real size: 16

    readonly property var parts: IconCatalog.partsFor(name)
    readonly property bool isEmpty: !Boolean(parts)

    implicitWidth: root.size
    implicitHeight: root.size
    width: root.size
    height: root.size

    component IconShapePath: ShapePath {
        id: shapePath

        property var part: null

        readonly property bool isFilled: Boolean(part) && Boolean(part.fill)
        readonly property bool isStroked: Boolean(part) && (!Boolean(part.fill) || Boolean(part.stroke))

        fillRule: ShapePath.WindingFill
        capStyle: ShapePath.RoundCap
        joinStyle: ShapePath.RoundJoin

        fillColor: isFilled ? root.color : "transparent"
        strokeColor: isStroked ? root.color : "transparent"
        strokeWidth: isStroked ? (part.w !== undefined ? part.w : 1.5) : -1

        PathSvg {
            path: shapePath.part ? shapePath.part.d : ""
        }
    }

    Loader {
        anchors.fill: parent
        active: !root.isEmpty && root.visible && root.width > 0 && root.height > 0
        sourceComponent: (root.parts && root.parts.length > 1) ? dualPathComp : singlePathComp
    }

    Component {
        id: singlePathComp

        Shape {
            //! NOTE: keep Shape in fixed 16 × 16 path coordinates and scale via transform so
            //! QQuickShape's internal implicitSize updates never feed back into root width/height
            width: 16
            height: 16

            smooth: true
            antialiasing: true
            preferredRendererType: (ui.isEffectsAllowed && GraphicsInfo.api !== GraphicsInfo.Software)
                                   ? Shape.CurveRenderer
                                   : Shape.GeometryRenderer

            transform: Scale {
                xScale: root.width / 16.0
                yScale: root.height / 16.0
            }

            IconShapePath { part: root.parts ? root.parts[0] : null }
        }
    }

    Component {
        id: dualPathComp

        Shape {
            width: 16
            height: 16

            smooth: true
            antialiasing: true
            preferredRendererType: (ui.isEffectsAllowed && GraphicsInfo.api !== GraphicsInfo.Software)
                                   ? Shape.CurveRenderer
                                   : Shape.GeometryRenderer

            transform: Scale {
                xScale: root.width / 16.0
                yScale: root.height / 16.0
            }

            IconShapePath { part: root.parts ? root.parts[0] : null }
            IconShapePath { part: (root.parts && root.parts.length > 1) ? root.parts[1] : null }
        }
    }
}
