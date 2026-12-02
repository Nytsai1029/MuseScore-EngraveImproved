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

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.NotationScene 1.0
import MuseScore.Atelier 1.0

//! NOTE: a picture of music on a piece of paper (see EngravingPreview).
//! The paper is white whatever the theme is: it is what the page of the score looks like.
//! Music which is not valid is not drawn: what is wrong with it is written instead, so that the author
//! of a page sees it at once
Rectangle {
    id: root

    property alias music: preview.music
    property alias overrides: preview.overrides
    property alias systemWidth: preview.systemWidth
    property alias showsPage: preview.showsPage
    property alias zoom: preview.zoom

    property alias activeSid: preview.activeSid
    property alias activeAxis: preview.activeAxis
    property alias probeValue: preview.probeValue
    property alias isDraggable: preview.isDraggable
    property alias showsHandles: preview.showsHandles
    property alias showsControlPoints: preview.showsControlPoints
    property alias showingProbed: preview.showingProbed
    property alias showingDefault: preview.showingDefault
    property alias dragMinimum: preview.dragMinimum
    property alias dragMaximum: preview.dragMaximum
    property alias dragStep: preview.dragStep

    readonly property alias naturalSize: preview.naturalSize
    readonly property alias naturalPageSize: preview.naturalPageSize
    readonly property alias isValid: preview.isValid
    readonly property alias hasEffect: preview.hasEffect
    readonly property alias hasHandle: preview.hasHandle
    readonly property alias activeProbeValue: preview.activeProbeValue
    readonly property alias isDragging: preview.isDragging
    readonly property alias dragValue: preview.dragValue

    //! NOTE: optional live readout shown in the corner while dragging or holding a comparison button
    property string dragReadoutText: ""
    property string comparePillText: ""
    property bool comparePillAccent: true

    //! NOTE: the handle was let go after dragging
    signal valueDropped(var value)

    //! NOTE: user pressed Ctrl/Cmd + mouse wheel over the preview card
    signal wheelZoomRequested(real stepDelta)

    //! NOTE: the room around the picture
    property int padding: 14

    readonly property alias contentSize: preview.contentSize

    implicitWidth: preview.contentSize.width + 2 * padding
    implicitHeight: preview.error ? errorLabel.implicitHeight + 2 * padding
                                  : preview.contentSize.height + 2 * padding

    radius: 8
    color: "#FFFFFF"
    border.width: 1
    border.color: AtStyle.stroke

    //! NOTE: a picture wider or taller than the paper is scrolled inside it with scrollbars
    StyledFlickable {
        id: flick

        anchors.fill: parent

        boundsBehavior: Flickable.StopAtBounds
        interactive: !preview.isDragging && (contentWidth > width || contentHeight > height)
        clip: true

        contentWidth: preview.width + 2 * root.padding
        contentHeight: preview.height + 2 * root.padding

        property bool pendingScrollToChange: false

        //! NOTE: where the change is is what is shown when the picture does not fit: in the middle, or from where
        //! it begins if it is larger than the room (a change over several pages begins on the first of them)
        function scrollToChange() {
            const box = preview.changeBox
            if (box.width <= 0 && box.height <= 0) {
                contentX = 0
                contentY = 0
                return
            }

            contentX = scrollTo(box.x, box.width, contentWidth - width, width)
            contentY = scrollTo(box.y, box.height, contentHeight - height, height)
        }

        function scrollTo(start, length, room, view) {
            if (room <= 0) {
                return 0
            }

            const target = length > view - 2 * root.padding ? start : start + root.padding + length / 2 - view / 2
            return Math.max(0, Math.min(room, target))
        }

        onMovementStarted: {
            pendingScrollToChange = false
        }

        WheelHandler {
            acceptedModifiers: Qt.ControlModifier | Qt.MetaModifier
            onWheel: function(event) {
                if (event.angleDelta.y !== 0) {
                    root.wheelZoomRequested(event.angleDelta.y > 0 ? 0.25 : -0.25)
                    event.accepted = true
                }
            }
        }

        EngravingPreview {
            id: preview

            x: root.padding
            y: root.padding
            width: Math.max(flick.width - 2 * root.padding, contentSize.width)
            height: Math.max(flick.height - 2 * root.padding, contentSize.height)

            accentColor: AtStyle.accent

            onMusicChanged: {
                flick.pendingScrollToChange = false
                flick.contentX = 0
                flick.contentY = 0
            }

            onChangeBoxChanged: {
                flick.pendingScrollToChange = true
                Qt.callLater(flick.scrollToChange)
            }

            onContentSizeChanged: {
                if (flick.pendingScrollToChange && !preview.isDragging) {
                    Qt.callLater(flick.scrollToChange)
                }
            }

            onValueDropped: function(value) {
                root.valueDropped(value)
            }
        }
    }

    Rectangle {
        readonly property string pillText: preview.isDragging && Boolean(root.dragReadoutText)
                                           ? root.dragReadoutText
                                           : (!preview.isDragging ? root.comparePillText : "")
        readonly property bool isAccent: preview.isDragging || root.comparePillAccent

        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 8
        z: 2

        visible: Boolean(pillText)
        width: dragReadoutLabel.implicitWidth + 16
        height: dragReadoutLabel.implicitHeight + 8
        radius: 6
        color: isAccent ? AtStyle.accent : "#32353E"

        StyledTextLabel {
            id: dragReadoutLabel

            anchors.centerIn: parent
            text: parent.pillText
            font: AtStyle.font(11.5, Font.DemiBold)
            color: "#FFFFFF"
        }
    }

    StyledTextLabel {
        id: errorLabel

        anchors.fill: parent
        anchors.margins: root.padding

        visible: Boolean(preview.error)
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.WordWrap

        text: preview.error
        font: AtStyle.font(11)
        color: "#D93A3A"
    }
}
