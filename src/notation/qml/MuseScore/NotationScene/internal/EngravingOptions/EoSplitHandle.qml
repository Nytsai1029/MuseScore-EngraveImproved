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
import QtQuick 2.15

import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0

//! NOTE: the hairline between two columns of the dialog which is dragged to give one of them a new
//! width: a thin divider in a hit area of 9 px, with the split cursor; the accent color while it is
//! touched, and its default width on a double click
Item {
    id: root

    //! NOTE: the width of the column which the handle moves, where the drag starts
    required property real value
    required property real minimum
    required property real maximum
    required property real defaultValue

    //! NOTE: the column is on the right of the handle (the preview pane): dragging left makes it wider
    property bool inverted: false

    //! NOTE: false in floating Liquid Glass gutters so no resting line cuts through the window margin
    property bool showRestingHairline: true

    readonly property bool isDragging: dragArea.pressed
    readonly property bool isActive: dragArea.containsMouse || dragArea.pressed

    //! NOTE: the width the column takes where the pointer is
    signal moved(real width)

    //! NOTE: the drag is done: the pointer is let go, or the default width is restored —
    //! the one moment to keep the width, not at every pointer move
    signal dropped()

    width: 9

    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        width: root.isActive ? 2 : 1
        height: parent.height
        radius: root.isActive ? 1 : 0

        color: root.isActive ? AtStyle.accent : (root.showRestingHairline ? AtStyle.dividerHairline : "transparent")

        Behavior on color {
            enabled: !AtStyle.reduceMotion
            ColorAnimation { duration: AtStyle.motionFast }
        }
    }

    MouseArea {
        id: dragArea

        anchors.fill: parent

        //! NOTE: for the highlight under the pointer only: the width follows the pointer while it is pressed
        hoverEnabled: true
        cursorShape: Qt.SplitHCursor
        preventStealing: true

        //! NOTE: where the pointer took the handle, so that the width follows the pointer's position
        //! in the parent and does not drift
        property real grabOffset: 0

        function widthAt(pos) {
            return root.inverted ? root.parent.width - pos.x : pos.x
        }

        onPressed: function(mouse) {
            grabOffset = widthAt(mapToItem(root.parent, mouse.x, 0)) - root.value
        }

        onPositionChanged: function(mouse) {
            if (!pressed) {
                return
            }

            var width = widthAt(mapToItem(root.parent, mouse.x, 0)) - grabOffset
            root.moved(Math.max(root.minimum, Math.min(root.maximum, width)))
        }

        onReleased: {
            root.dropped()
        }

        //! NOTE: the pointer was taken away mid-drag: the width it gave is the one shown, so it is kept
        onCanceled: {
            root.dropped()
        }

        onDoubleClicked: function(mouse) {
            root.moved(Math.max(root.minimum, Math.min(root.maximum, root.defaultValue)))
            root.dropped()
        }
    }
}
