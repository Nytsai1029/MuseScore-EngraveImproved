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
import QtQuick 2.15

import Muse.Ui 1.0
import MuseScore.AppShell 1.0
import MuseScore.Atelier 1.0

//! NOTE: invisible 8px resize gutter beside a floating glass pane. On hover (120ms fade) or drag,
//! reveals a centered vertical 3x36px glass pill grip (accent-tinted while dragging).
//! Double-clicking restores the pane's default width.
Item {
    id: root

    required property AtelierShellView shell

    //! NOTE: the floating pane this resizer controls; sits in the outer 8px gutter beside it
    required property Item pane

    //! NOTE: Qt.RightEdge for a left pane, Qt.LeftEdge for a right pane
    property int edge: Qt.RightEdge

    //! NOTE: the page and the name under which the width is persisted
    property string pageUri: ""
    property string name: ""

    property int defaultWidth: 284
    property int minimumWidth: 200
    property int maximumWidth: 520

    //! NOTE: the clamped width the pane should take
    readonly property int paneWidth: {
        var width = prv.dragWidth > 0 ? prv.dragWidth : (prv.savedWidth > 0 ? prv.savedWidth : root.defaultWidth)
        return Math.max(root.minimumWidth, Math.min(width, root.maximumWidth))
    }

    readonly property bool isResizing: prv.dragging
    readonly property bool dragging: isResizing

    x: root.edge === Qt.RightEdge ? root.pane.x + root.pane.width : root.pane.x - width
    y: root.pane.y
    width: AtStyle.chromeGap
    height: root.pane.height

    visible: root.pane.visible && root.pane.opacity > 0.5

    QtObject {
        id: prv

        readonly property int savedWidth: root.shell.paneWidth(root.pageUri, root.name, root.shell.paneWidthsRevision)

        //! NOTE: the width currently being dragged (0 when idle)
        property bool dragging: false
        property int dragWidth: 0
        property int pressWidth: 0
        property real pressX: 0

        function sceneX(x) {
            return mouseArea.mapToItem(null, x, 0).x
        }
    }

    //! NOTE: centered vertical glass pill grip, visible on hover or while dragging
    Rectangle {
        id: pillGrip

        anchors.centerIn: parent

        width: 3
        height: prv.dragging ? 44 : 36
        radius: 1.5

        opacity: prv.dragging ? 1.0 : (mouseArea.containsMouse ? 0.88 : 0.0)
        visible: opacity > 0.001

        color: {
            if (prv.dragging) {
                return AtStyle.accent
            }

            if (AtStyle.highContrastEffective) {
                return AtStyle.text
            }

            return AtStyle.dark ? Qt.rgba(1, 1, 1, 0.42) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.28)
        }

        border.width: prv.dragging || AtStyle.highContrastEffective ? 0 : 1
        border.color: AtStyle.outerHairline

        Behavior on opacity {
            enabled: !AtStyle.reduceMotion
            NumberAnimation {
                duration: 120
                easing.type: Easing.OutCubic
            }
        }

        Behavior on height {
            enabled: !AtStyle.reduceMotion
            NumberAnimation {
                duration: 120
                easing.type: Easing.OutCubic
            }
        }

        Behavior on color {
            enabled: !AtStyle.reduceMotion
            ColorAnimation {
                duration: 120
                easing.type: Easing.OutCubic
            }
        }
    }

    MouseArea {
        id: mouseArea

        anchors.fill: parent

        hoverEnabled: true
        acceptedButtons: Qt.AllButtons
        cursorShape: Qt.SplitHCursor
        preventStealing: true

        onPressed: function(mouse) {
            mouse.accepted = true
            if (mouse.button !== Qt.LeftButton) {
                return
            }

            prv.dragging = true
            prv.pressX = prv.sceneX(mouse.x)
            prv.pressWidth = root.paneWidth
            prv.dragWidth = root.paneWidth
        }

        onPositionChanged: function(mouse) {
            if (!prv.dragging) {
                return
            }

            var delta = prv.sceneX(mouse.x) - prv.pressX
            prv.dragWidth = Math.max(1, prv.pressWidth + (root.edge === Qt.RightEdge ? delta : -delta))
        }

        onReleased: function(mouse) {
            if (!prv.dragging || mouse.button !== Qt.LeftButton) {
                return
            }

            var width = root.paneWidth
            if (width !== prv.pressWidth) {
                root.shell.setPaneWidth(root.pageUri, root.name, width)
            }

            prv.dragging = false
            prv.dragWidth = 0
        }

        onCanceled: {
            prv.dragging = false
            prv.dragWidth = 0
        }

        onDoubleClicked: function(mouse) {
            mouse.accepted = true
            if (mouse.button === Qt.LeftButton) {
                root.shell.setPaneWidth(root.pageUri, root.name, 0)
            }
        }

        onWheel: function(wheel) {
            wheel.accepted = true
        }
    }
}
