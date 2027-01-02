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
        "flipHorizontally": { d: "M 8 2.4 V 13.6 M 6 4.4 V 11.6 H 2 Z M 10 4.4 V 11.6 H 14 Z" },
        "flipVertically": { d: "M 2.4 8 H 13.6 M 4.4 6 H 11.6 V 2 Z M 4.4 10 H 11.6 V 14 Z" },
        "alignLeft": { d: "M 2.6 2.4 V 13.6 M 5 4 H 13 V 6.6 H 5 Z M 5 9.4 H 9.6 V 12 H 5 Z" },
        "alignCenter": { d: "M 8 2.4 V 4 M 8 6.6 V 9.4 M 8 12 V 13.6 M 3.6 4 H 12.4 V 6.6 H 3.6 Z M 5.6 9.4 H 10.4 V 12 H 5.6 Z" },
        "alignRight": { d: "M 13.4 2.4 V 13.6 M 3 4 H 11 V 6.6 H 3 Z M 6.4 9.4 H 11 V 12 H 6.4 Z" },
        "alignTop": { d: "M 2.4 2.6 H 13.6 M 4 5 V 13 H 6.6 V 5 Z M 9.4 5 V 9.6 H 12 V 5 Z" },
        "alignMiddle": { d: "M 2.4 8 H 4 M 6.6 8 H 9.4 M 12 8 H 13.6 M 4 3.6 V 12.4 H 6.6 V 3.6 Z M 9.4 5.6 V 10.4 H 12 V 5.6 Z" },
        "alignBottom": { d: "M 2.4 13.4 H 13.6 M 4 3 V 11 H 6.6 V 3 Z M 9.4 6.4 V 11 H 12 V 6.4 Z" },
        "sideLeft": { d: "M 3.4 2.8 V 13.2", width: 2.2 },
        "sideTop": { d: "M 2.8 3.4 H 13.2", width: 2.2 },
        "sideRight": { d: "M 12.6 2.8 V 13.2", width: 2.2 },
        "sideBottom": { d: "M 2.8 12.6 H 13.2", width: 2.2 },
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
            strokeWidth: Boolean(root.path) && root.path.isFilled ? 1 : root.path?.width ?? 1.4
            fillColor: Boolean(root.path) && root.path.isFilled ? root.color : "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin

            PathSvg { path: Boolean(root.path) ? root.path.d : "" }
        }
    }
}
