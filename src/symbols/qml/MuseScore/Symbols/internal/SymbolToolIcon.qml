/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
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
import QtQuick.Shapes

import Muse.Ui 1.0
import MuseScore.Atelier 1.0

//! NOTE: the icons of the tools of the symbol editor, on the same grid as AtIcon (16 × 16, lines of 1.5)
Item {
    id: root

    property string name: ""
    property color color: AtStyle.text

    readonly property var paths: ({
        "select": { d: "M 4.2 2.4 V 12.2 L 6.8 9.9 L 8.6 13.8 L 10.4 13 L 8.6 9.2 L 12 8.9 Z", isFilled: true },
        "nodes": { d: "M 2.6 11.4 C 4.4 4.6 11.6 4.6 13.4 11.4 M 1.4 10.2 h 2.4 v 2.4 h -2.4 z M 12.2 10.2 h 2.4 v 2.4 h -2.4 z M 6.8 5.1 h 2.4 v 2.4 h -2.4 z" },
        "glyph": { d: "M 6 12.2 V 3.4 L 12.4 2.2 V 10.6 M 2.6 12.3 a 1.75 1.4 0 1 0 3.5 0 a 1.75 1.4 0 1 0 -3.5 0 z M 9 10.8 a 1.75 1.4 0 1 0 3.5 0 a 1.75 1.4 0 1 0 -3.5 0 z" },
        "text": { d: "M 3.2 4.6 V 3 H 12.8 V 4.6 M 8 3 V 13 M 6.2 13 H 9.8" },
        "line": { d: "M 3 13 L 13 3" },
        "rectangle": { d: "M 2.6 4 H 13.4 V 12 H 2.6 Z" },
        "ellipse": { d: "M 2.4 8 a 5.6 4.4 0 1 0 11.2 0 a 5.6 4.4 0 1 0 -11.2 0 z" },
        "pen": { d: "M 8 2 L 11.4 8.6 L 9.8 12 H 6.2 L 4.6 8.6 Z M 8 2.4 V 8 M 6.2 14 H 9.8" },
        "freehand": { d: "M 2.4 10.6 C 4 3.4 6.4 3.4 6.8 7.6 C 7.2 11.8 9 12.6 10 8.8 C 10.8 5.8 12.4 5.4 13.6 7.4" },
        "import": { d: "M 8 2.6 V 9.6 M 5 6.8 L 8 9.8 L 11 6.8 M 3 10.4 V 13.2 H 13 V 10.4" },
        "duplicate": { d: "M 5.6 5.6 H 13.4 V 13.4 H 5.6 Z M 10.4 5.4 V 2.6 H 2.6 V 10.4 H 5.4" }
    })
    readonly property var path: root.paths[root.name]

    implicitWidth: 16
    implicitHeight: 16

    Shape {
        width: 16
        height: 16

        visible: Boolean(root.path)
        preferredRendererType: ui.isEffectsAllowed && GraphicsInfo.api !== GraphicsInfo.Software
                               ? Shape.CurveRenderer
                               : Shape.GeometryRenderer

        ShapePath {
            strokeColor: root.color
            strokeWidth: Boolean(root.path) && root.path.isFilled ? 1 : 1.4
            fillColor: Boolean(root.path) && root.path.isFilled ? root.color : "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin

            PathSvg { path: Boolean(root.path) ? root.path.d : "" }
        }
    }
}
