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

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import Muse.GraphicalEffects 1.0
import MuseScore.NotationScene 1.0
import MuseScore.Atelier 1.0

//! NOTE: a picture of music on a piece of paper (see EngravingPreview).
//! The paper is crisp opaque white whatever the theme is. When `elevated` and `showHud` are enabled
//! (in EoPreviewPane), soft guarded GPU elevation shadows and sleek floating frosted HUD pills
//! (Compare / Default / Guides / Reset + Zoom) float cleanly over the paper canvas.
Rectangle {
    id: root

    property alias music: preview.music
    property alias overrides: preview.overrides
    property alias sessionOverrides: preview.sessionOverrides
    property alias systemWidth: preview.systemWidth
    property alias showsPage: preview.showsPage
    property alias zoom: preview.zoom

    property alias activeSid: preview.activeSid
    property alias activeAxis: preview.activeAxis
    property alias probeValue: preview.probeValue
    property alias isDraggable: preview.isDraggable
    property alias showsHandles: preview.showsHandles
    property alias showsControlPoints: preview.showsControlPoints
    property alias showsDimension: preview.showsDimension
    property alias dimensionText: preview.dimensionText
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
    readonly property alias isDimensionHorizontal: preview.isDimensionHorizontal
    readonly property alias hasDimension: preview.hasDimension
    readonly property alias shownValue: preview.shownValue
    readonly property alias changeDetail: preview.changeDetail
    readonly property bool isShowingChange: preview.demo > 0
    readonly property alias isDragging: preview.isDragging
    readonly property alias dragValue: preview.dragValue

    //! NOTE: optional live readout shown in the top-right corner while dragging or holding comparison
    property string dragReadoutText: ""
    property string comparePillText: ""
    property bool comparePillAccent: true

    //! NOTE: enabled in EoPreviewPane (disabled in compact EoTilesEditor choice tiles)
    property bool elevated: false
    property bool showHud: false

    //! NOTE: HUD state wired from EoPreviewPane when showHud is true
    property real userScale: 1.0
    property bool canShowGuides: false
    property bool canCompareDefault: false
    property string guidesToolTip: ""
    property string compareToolTip: ""
    property string defaultToolTip: ""
    property NavigationPanel navigationPanel: null

    readonly property bool compareHeld: showHud && hudCompareBtn.held
    readonly property bool defaultHeld: showHud && hudDefaultBtn.held

    //! NOTE: shows once what the option does: the value goes to the one it is shown with, stays there for a moment and
    //! comes back
    function demonstrate() {
        if (AtStyle.reduceMotion || !preview.hasEffect || preview.isDragging || compareHeld || defaultHeld) {
            return
        }
        changeAnim.stop()
        demonstration.restart()
    }

    function stopDemonstration() {
        demonstration.stop()
        changeAnim.stop()
        preview.demo = 0
    }

    function moveToChange(position) {
        demonstration.stop()
        changeAnim.stop()
        if (AtStyle.reduceMotion) {
            preview.demo = position
            return
        }
        changeAnim.to = position
        changeAnim.start()
    }

    onCompareHeldChanged: moveToChange(compareHeld ? 1 : 0)

    onDefaultHeldChanged: {
        if (defaultHeld) {
            stopDemonstration()
        }
    }

    NumberAnimation {
        id: changeAnim
        target: preview
        property: "demo"
        duration: 380
        easing.type: Easing.InOutCubic
    }

    SequentialAnimation {
        id: demonstration

        NumberAnimation { target: preview; property: "demo"; to: 1; duration: 620; easing.type: Easing.InOutCubic }
        PauseAnimation { duration: 420 }
        NumberAnimation { target: preview; property: "demo"; to: 0; duration: 480; easing.type: Easing.InOutCubic }
    }

    function clearCompareToggles() {
        hudCompareBtn.keyToggled = false
        hudDefaultBtn.keyToggled = false
    }

    function markHudBackdropDirty(burstMs, force) {
        if (hudBackdropLoader.item) {
            hudBackdropLoader.item.markDirty(burstMs !== undefined ? burstMs : 360, Boolean(force))
        }
    }

    onVisibleChanged: {
        if (visible) {
            markHudBackdropDirty(360, true)
        }
    }

    onShowHudChanged: {
        if (showHud) {
            Qt.callLater(markHudBackdropDirty, 360, true)
        }
    }

    onCanCompareDefaultChanged: markHudBackdropDirty(360, true)
    onCompareToolTipChanged: markHudBackdropDirty(360, true)
    onDefaultToolTipChanged: markHudBackdropDirty(360, true)

    //! NOTE: the handle was let go after dragging
    signal valueDropped(var value)

    //! NOTE: user pressed Ctrl/Cmd + mouse wheel over the preview card
    signal wheelZoomRequested(real stepDelta)

    //! NOTE: HUD button signals
    signal zoomInRequested()
    signal zoomOutRequested()
    signal zoomResetRequested()
    signal toggleGuidesRequested()
    signal resetOptionRequested()

    //! NOTE: the room around the picture
    property int padding: 14
    readonly property int bottomContentPadding: showHud ? 44 : padding
    readonly property bool compactHud: width < 330

    readonly property alias contentSize: preview.contentSize

    implicitWidth: preview.contentSize.width + 2 * padding
    implicitHeight: preview.error ? errorLabel.implicitHeight + 2 * padding
                                  : preview.contentSize.height + padding + bottomContentPadding

    radius: elevated ? 12 : 8
    color: "#FFFFFF"
    border.width: 1
    border.color: elevated ? AtStyle.cardBorder : AtStyle.stroke

    //! NOTE: guarded soft GPU drop shadow for the elevated preview sheet
    Loader {
        anchors.fill: parent
        z: -1
        active: root.elevated
                && ui.isEffectsAllowed
                && root.GraphicsInfo.api !== GraphicsInfo.Software
                && !AtStyle.highContrastEffective

        sourceComponent: Item {
            anchors.fill: parent

            StyledRectangularShadow {
                anchors.fill: parent
                offset.x: 0
                offset.y: AtStyle.dark ? 8 : 6
                blur: AtStyle.dark ? 24 : 18
                radius: root.radius
                color: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.44) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.09)
            }

            StyledRectangularShadow {
                anchors.fill: parent
                offset.x: 0
                offset.y: 1
                blur: 4
                radius: root.radius
                color: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.34) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.06)
            }
        }
    }

    // Z0 live engraving paper surface (strict sibling of hudBackdrop & floating Z1 HUD pills)
    Item {
        id: previewSurface

        anchors.fill: parent
        anchors.margins: 1
        z: 0

        Rectangle {
            anchors.fill: parent
            radius: Math.max(0, root.radius - 1)
            color: "#FFFFFF"
        }

        //! NOTE: a picture wider or taller than the paper is scrolled inside it with scrollbars
        StyledFlickable {
            id: flick

            anchors.fill: parent

            boundsBehavior: Flickable.StopAtBounds
            interactive: !preview.isDragging && (contentWidth > width || contentHeight > height)
            clip: true

            contentWidth: preview.width + 2 * root.padding
            contentHeight: preview.height + root.padding + root.bottomContentPadding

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

            onContentXChanged: root.markHudBackdropDirty(260, false)
            onContentYChanged: root.markHudBackdropDirty(260, false)
            onMovingChanged: {
                if (!moving) {
                    root.markHudBackdropDirty(260, true)
                }
            }
            onDraggingChanged: {
                if (!dragging) {
                    root.markHudBackdropDirty(260, true)
                }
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
                height: Math.max(flick.height - root.padding - root.bottomContentPadding, contentSize.height)

                accentColor: AtStyle.accent
                dimensionFont: AtStyle.tabularFont(11, Font.DemiBold)

                onDemoInterrupted: {
                    demonstration.stop()
                    changeAnim.stop()
                }

                onMusicChanged: {
                    flick.pendingScrollToChange = false
                    flick.contentX = 0
                    flick.contentY = 0
                    root.markHudBackdropDirty(360, true)
                }

                onOverridesChanged: root.markHudBackdropDirty(360, true)
                onSessionOverridesChanged: root.markHudBackdropDirty(360, true)
                onSystemWidthChanged: root.markHudBackdropDirty(360, true)
                onShowsPageChanged: root.markHudBackdropDirty(360, true)
                onZoomChanged: root.markHudBackdropDirty(360, true)
                onNaturalSizeChanged: root.markHudBackdropDirty(360, true)
                onIsValidChanged: root.markHudBackdropDirty(360, true)
                onErrorChanged: root.markHudBackdropDirty(360, true)
                onActiveSidChanged: root.markHudBackdropDirty(360, true)
                onActiveAxisChanged: root.markHudBackdropDirty(360, true)
                onProbeValueChanged: root.markHudBackdropDirty(360, true)
                onShowsHandlesChanged: root.markHudBackdropDirty(360, true)
                onShowsControlPointsChanged: root.markHudBackdropDirty(360, true)
                onDemoChanged: root.markHudBackdropDirty(260, false)
                onShowingDefaultChanged: root.markHudBackdropDirty(360, true)
                onAccentColorChanged: root.markHudBackdropDirty(360, true)
                onEffectChanged: root.markHudBackdropDirty(360, true)
                onDragValueChanged: root.markHudBackdropDirty(260, false)
                onIsDraggingChanged: {
                    if (!isDragging) {
                        root.markHudBackdropDirty(320, true)
                    }
                }

                onChangeBoxChanged: {
                    flick.pendingScrollToChange = true
                    Qt.callLater(flick.scrollToChange)
                }

                onContentSizeChanged: {
                    if (flick.pendingScrollToChange && !preview.isDragging) {
                        Qt.callLater(flick.scrollToChange)
                    }
                    root.markHudBackdropDirty(360, true)
                }

                onValueDropped: function(value) {
                    root.valueDropped(value)
                }
            }
        }
    }

    // Dirty-driven Liquid Glass backdrop mounted only when HUD pills are enabled (freezes to 0 ms at rest)
    Loader {
        id: hudBackdropLoader

        anchors.fill: previewSurface
        z: 1
        active: root.showHud

        sourceComponent: AtGlassBackdrop {
            anchors.fill: parent
            sourceItem: previewSurface
            continuousLive: preview.isDragging || flick.moving || flick.dragging
        }
    }

    // ----- top-right live readout / handle cue pill -----

    Rectangle {
        id: statusPill

        readonly property string pillText: {
            if (preview.isDragging && Boolean(root.dragReadoutText)) {
                return root.dragReadoutText
            }
            if (!preview.isDragging && Boolean(root.comparePillText)) {
                return root.comparePillText
            }
            return ""
        }
        readonly property bool isAccent: preview.isDragging || root.comparePillAccent

        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 8
        z: 3

        visible: Boolean(pillText)
        width: dragReadoutLabel.implicitWidth + 18
        height: 24
        radius: 12
        color: isAccent ? AtStyle.accent : "#2A2D36"

        StyledTextLabel {
            id: dragReadoutLabel

            anchors.centerIn: parent
            text: statusPill.pillText
            font: AtStyle.tabularFont(11, Font.DemiBold)
            color: "#FFFFFF"
        }
    }

    //! NOTE: subtle interactive cue pill when a draggable handle is ready on the preview
    AtGlassSurface {
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 8
        z: 2

        tier: "pill"
        backdrop: hudBackdropLoader.item
        shadowEnabled: false
        visible: root.showHud && !statusPill.visible && preview.hasHandle && preview.showsHandles && !preview.isDragging
        width: handleHintRow.implicitWidth + 16
        height: 22
        radius: 11

        Row {
            id: handleHintRow
            anchors.centerIn: parent
            spacing: 5

            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: 6
                height: 6
                radius: 3
                color: AtStyle.accent
            }

            StyledTextLabel {
                anchors.verticalCenter: parent.verticalCenter
                text: qsTrc("notation/engravingoptions", "Drag handle")
                font: AtStyle.font(11, Font.Medium)
                color: AtStyle.text2
            }
        }
    }

    // ----- bottom-left floating glass HUD pill (Guides · Compare · Default · Reset) -----

    AtGlassSurface {
        id: leftHudPill

        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.margins: 8
        z: 3

        tier: "pill"
        backdrop: hudBackdropLoader.item
        interactive: true
        visible: root.showHud && !preview.error
                 && (root.canShowGuides || preview.hasEffect || root.canCompareDefault)
        width: leftHudRow.implicitWidth + 8
        height: 28
        radius: 14

        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
            onWheel: function(wheel) { wheel.accepted = true }
        }

        Row {
            id: leftHudRow

            anchors.centerIn: parent
            spacing: 2

            AtToolButton {
                id: hudGuidesBtn

                anchors.verticalCenter: parent.verticalCenter
                width: 24
                height: 24
                pill: true
                visible: root.canShowGuides

                shape: "eye"
                checked: root.showsHandles
                checkedStyle: "soft"
                toolTipTitle: root.guidesToolTip

                navigation.panel: root.navigationPanel
                navigation.row: 90000000
                navigation.column: 1
                navigation.name: "ShowHandles"
                navigation.accessible.name: root.guidesToolTip

                onClicked: {
                    root.toggleGuidesRequested()
                }
            }

            AtToolButton {
                id: hudCompareBtn

                property bool keyToggled: false
                readonly property bool held: (mouseArea.pressed || keyToggled) && enabled

                anchors.verticalCenter: parent.verticalCenter
                height: 24
                pill: true
                visible: preview.hasEffect
                enabled: visible && !preview.isDragging
                checked: held
                checkedStyle: "accent"
                isClickOnKeyNavTriggered: false

                text: qsTrc("notation/engravingoptions", "Compare")
                textFont: AtStyle.font(11, Font.Medium)
                toolTipTitle: root.compareToolTip

                navigation.panel: root.navigationPanel
                navigation.row: 90000050
                navigation.column: 1
                navigation.name: "PreviewCompare"
                navigation.accessible.name: root.compareToolTip

                navigation.onTriggered: {
                    keyToggled = !keyToggled
                }
                navigation.onActiveChanged: {
                    if (!navigation.active) {
                        keyToggled = false
                    }
                }
                onVisibleChanged: {
                    if (!visible) {
                        keyToggled = false
                    }
                }
            }

            AtToolButton {
                id: hudDefaultBtn

                property bool keyToggled: false
                readonly property bool held: (mouseArea.pressed || keyToggled) && enabled

                anchors.verticalCenter: parent.verticalCenter
                height: 24
                pill: true
                visible: root.canCompareDefault
                enabled: visible && !preview.isDragging
                checked: held
                checkedStyle: "raised"
                isClickOnKeyNavTriggered: false

                text: qsTrc("notation/engravingoptions", "Default")
                textFont: AtStyle.font(11, Font.Medium)
                toolTipTitle: root.defaultToolTip

                navigation.panel: root.navigationPanel
                navigation.row: 90000050
                navigation.column: 2
                navigation.name: "PreviewCompareDefault"
                navigation.accessible.name: root.defaultToolTip

                navigation.onTriggered: {
                    keyToggled = !keyToggled
                }
                navigation.onActiveChanged: {
                    if (!navigation.active) {
                        keyToggled = false
                    }
                }
                onVisibleChanged: {
                    if (!visible) {
                        keyToggled = false
                    }
                }
            }

            AtToolButton {
                id: hudResetBtn

                anchors.verticalCenter: parent.verticalCenter
                width: 24
                height: 24
                pill: true
                visible: root.canCompareDefault && !root.compactHud

                shape: "reset"
                toolTipTitle: qsTrc("notation/engravingoptions", "Reset to default")

                navigation.panel: root.navigationPanel
                navigation.row: 90000050
                navigation.column: 3
                navigation.name: "PreviewResetActive"

                onClicked: {
                    root.resetOptionRequested()
                }
            }
        }
    }

    // ----- bottom-right floating glass Zoom HUD pill -----

    AtGlassSurface {
        id: zoomHudPill

        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 8
        z: 3

        tier: "pill"
        backdrop: hudBackdropLoader.item
        interactive: true
        visible: root.showHud && !preview.error
        width: zoomHudRow.implicitWidth + 6
        height: 28
        radius: 14

        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
            onWheel: function(wheel) { wheel.accepted = true }
        }

        Row {
            id: zoomHudRow

            anchors.centerIn: parent
            spacing: 1

            AtToolButton {
                anchors.verticalCenter: parent.verticalCenter
                width: 22
                height: 22
                pill: true

                shape: "minus"
                enabled: root.userScale > 0.5
                toolTipTitle: qsTrc("notation", "Zoom out")

                navigation.panel: root.navigationPanel
                navigation.row: 90000000
                navigation.column: 2
                navigation.name: "PreviewZoomOut"

                onClicked: root.zoomOutRequested()
            }

            AtToolButton {
                anchors.verticalCenter: parent.verticalCenter
                width: 44
                height: 22
                pill: true

                text: Math.round(root.userScale * 100) + "%"
                textFont: AtStyle.tabularFont(11, Font.Medium)
                contentColor: AtStyle.text2
                toolTipTitle: qsTrc("notation/engravingoptions", "Reset zoom")

                navigation.panel: root.navigationPanel
                navigation.row: 90000000
                navigation.column: 3
                navigation.name: "PreviewZoomReset"

                onClicked: root.zoomResetRequested()
            }

            AtToolButton {
                anchors.verticalCenter: parent.verticalCenter
                width: 22
                height: 22
                pill: true

                shape: "plus"
                enabled: root.userScale < 3.0
                toolTipTitle: qsTrc("notation", "Zoom in")

                navigation.panel: root.navigationPanel
                navigation.row: 90000000
                navigation.column: 4
                navigation.name: "PreviewZoomIn"

                onClicked: root.zoomInRequested()
            }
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
