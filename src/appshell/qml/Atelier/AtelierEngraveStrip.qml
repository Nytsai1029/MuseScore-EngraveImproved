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
import Muse.UiComponents 1.0
import MuseScore.AppShell 1.0
import MuseScore.NotationScene 1.0
import MuseScore.Atelier 1.0

//! NOTE: floating contextual Liquid Glass island for the Engrave mode:
//! nudge & leading-space controls, compact tabular step segmented selector (0.01 / 0.1 / 1 sp),
//! flip / reset / tighten / widen actions, auto-place / snap-to-grid chips, and a compact
//! Overlays toggle popover — all aligned to a single vertical rhythm with zero narrow-window overflow.
Item {
    id: root

    property var glassBackdrop: null
    property real maxWidth: 960

    property NavigationSection navigationSection: null
    property bool keyHintsVisible: true

    implicitWidth: Math.min(root.maxWidth, contentRow.implicitWidth + 16)
    implicitHeight: contentRow.implicitHeight + 10

    width: implicitWidth
    height: implicitHeight

    property NavigationPanel navigationPanel: NavigationPanel {
        name: "EngraveBar"
        section: root.navigationSection
        order: 1
        enabled: root.enabled && root.visible
        accessible.name: qsTrc("appshell", "Engrave tools")
    }

    EngraveModeModel {
        id: engraveModel

        Component.onCompleted: {
            load()
        }
    }

    AtelierActionsModel {
        id: actions

        actionCodes: [
            "notation-move-left", "pitch-up", "pitch-down", "notation-move-right",
            "engrave-space-left", "engrave-space-right",
            "flip", "reset", "stretch-", "stretch+", "toggle-autoplace",
            "show-invisible", "show-unprintable", "show-frames", "show-pageborders", "show-alignment-guides"
        ]

        Component.onCompleted: {
            load()
        }
    }

    //! NOTE: the actions indexed by their codes
    readonly property var items: {
        var result = {}
        var list = actions.items

        for (var i = 0; i < list.length; ++i) {
            result[list[i].code] = list[i]
        }

        return result
    }

    readonly property int activeOverlayCount: {
        var count = 0
        var codes = ["show-invisible", "show-unprintable", "show-frames", "show-pageborders", "show-alignment-guides"]
        for (var i = 0; i < codes.length; ++i) {
            var it = root.items[codes[i]]
            if (Boolean(it) && it.checked) {
                count++
            }
        }
        if (engraveModel.isLedgerGuidesVisible) {
            count++
        }
        return count
    }

    component ActionButton: AtStripButton {
        property string code: ""
        readonly property var item: root.items[code]

        radius: 12
        checkedStyle: "soft"
        enabled: Boolean(item) && item.enabled

        toolTipTitle: Boolean(item) ? AtStyle.plainTitle(item.title) : ""
        keyHint: Boolean(item) ? AtStyle.keyHint(item.shortcuts) : ""
        keyHintsVisible: root.keyHintsVisible

        navigation.panel: root.navigationPanel
        navigation.name: code

        onClicked: {
            actions.trigger(code)
        }
    }

    component OverlayActionSwitch: AtSwitchRow {
        property string code: ""
        readonly property var item: root.items[code]

        width: parent.width
        font: AtStyle.font(12.5)
        checked: Boolean(item) && item.checked
        enabled: Boolean(item) && item.enabled

        navigation.panel: overlaysNavPanel
        navigation.name: "Overlay_" + code

        onToggled: {
            actions.trigger(code)
        }
    }

    AtGlassSurface {
        id: glassShell

        anchors.fill: parent

        tier: "strip"
        radius: AtStyle.stripRadius
        backdrop: root.glassBackdrop
        interactive: true

        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons

            onWheel: function(wheel) {
                if (flickable.contentWidth > flickable.width) {
                    var delta = Math.abs(wheel.angleDelta.x) > Math.abs(wheel.angleDelta.y)
                                ? wheel.angleDelta.x
                                : wheel.angleDelta.y
                    var maxScroll = Math.max(0, flickable.contentWidth - flickable.width)
                    flickable.contentX = Math.max(0, Math.min(maxScroll, flickable.contentX - delta * 0.5))
                }
                wheel.accepted = true
            }
        }

        readonly property bool isOverflowing: contentRow.implicitWidth + 16 > width + 1

        Flickable {
            id: flickable

            anchors.fill: parent
            anchors.leftMargin: glassShell.isOverflowing ? 28 : 8
            anchors.rightMargin: glassShell.isOverflowing ? 28 : 8
            anchors.topMargin: 5
            anchors.bottomMargin: 5

            contentWidth: contentRow.implicitWidth
            contentHeight: contentRow.implicitHeight
            flickableDirection: Flickable.HorizontalFlick
            interactive: glassShell.isOverflowing
            boundsBehavior: Flickable.StopAtBounds
            clip: true

            Row {
                id: contentRow

                spacing: 2

                // ----- Group 0: the elements one by one, or the space between the notes -----

                AtSegmented {
                    pill: true
                    segmentWidth: 0
                    minSegmentWidth: 48
                    segmentHeight: 26
                    trackPadding: 3
                    segmentSpacing: 1
                    fontSize: 12

                    currentValue: engraveModel.isNoteSpacing

                    model: [
                        { title: qsTrc("appshell", "General"), value: false },
                        { title: qsTrc("appshell", "Note spacing"), value: true }
                    ]

                    navigationPanel: root.navigationPanel
                    navigationOrderStart: 0
                    navigationNamePrefix: "EngraveTool"

                    onActivated: function(value) {
                        engraveModel.isNoteSpacing = value
                    }
                }

                AtDivider {
                    y: 5
                    lineHeight: 22
                    sideMargin: 6
                }

                // ----- Group 1: nudge & leading space -----

                AtStripButton {
                    buttonWidth: 28
                    radius: 12
                    shape: "arrow-left"
                    enabled: engraveModel.hasSelection

                    toolTipTitle: qsTrc("appshell", "Nudge left")
                    keyHint: "←"
                    keyHintsVisible: root.keyHintsVisible

                    navigation.panel: root.navigationPanel
                    navigation.name: "NudgeLeft"
                    navigation.order: 1

                    onClicked: {
                        actions.trigger("notation-move-left")
                    }
                }

                AtStripButton {
                    buttonWidth: 28
                    radius: 12
                    shape: "arrow-up"
                    visible: !engraveModel.isNoteSpacing
                    enabled: engraveModel.hasSelection

                    toolTipTitle: qsTrc("appshell", "Nudge up")
                    keyHint: "↑"
                    keyHintsVisible: root.keyHintsVisible

                    navigation.panel: root.navigationPanel
                    navigation.name: "NudgeUp"
                    navigation.order: 2

                    onClicked: {
                        actions.trigger("pitch-up")
                    }
                }

                AtStripButton {
                    buttonWidth: 28
                    radius: 12
                    shape: "arrow-down"
                    visible: !engraveModel.isNoteSpacing
                    enabled: engraveModel.hasSelection

                    toolTipTitle: qsTrc("appshell", "Nudge down")
                    keyHint: "↓"
                    keyHintsVisible: root.keyHintsVisible

                    navigation.panel: root.navigationPanel
                    navigation.name: "NudgeDown"
                    navigation.order: 3

                    onClicked: {
                        actions.trigger("pitch-down")
                    }
                }

                AtStripButton {
                    buttonWidth: 28
                    radius: 12
                    shape: "arrow-right"
                    enabled: engraveModel.hasSelection

                    toolTipTitle: qsTrc("appshell", "Nudge right")
                    keyHint: "→"
                    keyHintsVisible: root.keyHintsVisible

                    navigation.panel: root.navigationPanel
                    navigation.name: "NudgeRight"
                    navigation.order: 4

                    onClicked: {
                        actions.trigger("notation-move-right")
                    }
                }

                Item {
                    width: 4
                    height: 1
                }

                AtStripButton {
                    buttonWidth: 32
                    radius: 12
                    shape: "space-less"
                    visible: !engraveModel.isNoteSpacing
                    enabled: engraveModel.hasLeadingSpaceSelection

                    toolTipTitle: qsTrc("appshell", "Space before note −")
                    keyHint: Qt.platform.os === "osx" ? "⌥←" : "Alt+←"
                    keyHintsVisible: root.keyHintsVisible

                    navigation.panel: root.navigationPanel
                    navigation.name: "SpaceBeforeNoteLess"
                    navigation.order: 5

                    onClicked: {
                        actions.trigger("engrave-space-left")
                    }
                }

                AtStripButton {
                    buttonWidth: 32
                    radius: 12
                    shape: "space-more"
                    visible: !engraveModel.isNoteSpacing
                    enabled: engraveModel.hasLeadingSpaceSelection

                    toolTipTitle: qsTrc("appshell", "Space before note +")
                    keyHint: Qt.platform.os === "osx" ? "⌥→" : "Alt+→"
                    keyHintsVisible: root.keyHintsVisible

                    navigation.panel: root.navigationPanel
                    navigation.name: "SpaceBeforeNoteMore"
                    navigation.order: 6

                    onClicked: {
                        actions.trigger("engrave-space-right")
                    }
                }

                AtDivider {
                    y: 5
                    lineHeight: 22
                    sideMargin: 6
                }

                // ----- Group 2: compact tabular step segmented selector (0.01 / 0.1 / 1 sp) -----

                Item {
                    id: stepContainer

                    width: stepRow.implicitWidth
                    height: 32 + (root.keyHintsVisible ? 13 : 0)

                    Row {
                        id: stepRow

                        height: 32
                        spacing: 4

                        AtSegmented {
                            id: stepSegmented

                            anchors.verticalCenter: parent.verticalCenter

                            pill: true
                            segmentWidth: 0
                            minSegmentWidth: 30
                            segmentHeight: 22
                            trackPadding: 2
                            segmentSpacing: 1
                            fontSize: 11.5
                            tabularNumbers: true

                            currentValue: Math.abs(engraveModel.nudgeStep - 0.01) < 0.0001
                                          ? 0.01
                                          : (Math.abs(engraveModel.nudgeStep - 0.1) < 0.0001 ? 0.1 : 1.0)

                            model: [
                                { title: "0.01", value: 0.01 },
                                { title: "0.1", value: 0.1 },
                                { title: "1", value: 1.0 }
                            ]

                            navigationPanel: root.navigationPanel
                            navigationOrderStart: 7
                            navigationNamePrefix: "NudgeStep"

                            onActivated: function(value) {
                                engraveModel.nudgeStep = value
                            }
                        }

                        StyledTextLabel {
                            id: unitLabel

                            anchors.verticalCenter: parent.verticalCenter

                            text: qsTrc("global", "sp")
                            font: AtStyle.font(11, Font.Medium)
                            color: AtStyle.text3

                            MouseArea {
                                anchors.fill: parent
                                hoverEnabled: true
                                acceptedButtons: Qt.NoButton

                                onContainsMouseChanged: {
                                    if (containsMouse) {
                                        ui.tooltip.show(stepContainer,
                                                        qsTrc("appshell", "Step %1 sp").arg(Number(engraveModel.nudgeStep)),
                                                        qsTrc("appshell", "Press [ or ] to switch step"),
                                                        "")
                                    } else {
                                        ui.tooltip.hide(stepContainer)
                                    }
                                }
                            }
                        }
                    }

                    StyledTextLabel {
                        y: 33
                        width: stepSegmented.width
                        height: 12

                        visible: root.keyHintsVisible
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        text: "[  ]"
                        font: AtStyle.font(9.5, Font.Medium)
                        color: AtStyle.text3
                    }
                }

                AtDivider {
                    y: 5
                    lineHeight: 22
                    sideMargin: 6
                }

                // ----- Group 3 of the note spacing: what moves, even / reset -----

                AtSegmented {
                    y: 3
                    visible: engraveModel.isNoteSpacing

                    pill: true
                    segmentWidth: 0
                    minSegmentWidth: 48
                    segmentHeight: 22
                    trackPadding: 2
                    segmentSpacing: 1
                    fontSize: 11.5

                    currentValue: engraveModel.isNoteSpacingOfOneColumn

                    model: [
                        { title: qsTrc("appshell", "This column"), value: true },
                        { title: qsTrc("appshell", "And what follows"), value: false }
                    ]

                    navigationPanel: root.navigationPanel
                    navigationOrderStart: 10
                    navigationNamePrefix: "SpacingMove"

                    onActivated: function(value) {
                        engraveModel.isNoteSpacingOfOneColumn = value
                    }
                }

                Item {
                    visible: engraveModel.isNoteSpacing
                    width: 4
                    height: 1
                }

                AtStripButton {
                    buttonWidth: 32
                    radius: 12
                    shape: "space-evenly"
                    visible: engraveModel.isNoteSpacing
                    enabled: engraveModel.canSpaceEvenly

                    toolTipTitle: qsTrc("appshell", "Space evenly")
                    keyHintsVisible: root.keyHintsVisible

                    navigation.panel: root.navigationPanel
                    navigation.name: "SpaceEvenly"
                    navigation.order: 12

                    onClicked: {
                        engraveModel.spaceEvenly()
                    }
                }

                AtStripButton {
                    buttonWidth: 32
                    radius: 12
                    shape: "reset"
                    visible: engraveModel.isNoteSpacing
                    enabled: engraveModel.canResetSpacing

                    toolTipTitle: qsTrc("appshell", "Reset note spacing")
                    keyHint: "⌫"
                    keyHintsVisible: root.keyHintsVisible

                    navigation.panel: root.navigationPanel
                    navigation.name: "ResetSpacing"
                    navigation.order: 13

                    onClicked: {
                        engraveModel.resetSpacing()
                    }
                }

                // ----- Group 3: flip / reset / tighten / widen -----

                ActionButton {
                    code: "flip"
                    shape: "flip-vertical"
                    visible: !engraveModel.isNoteSpacing
                    navigation.order: 10
                }

                ActionButton {
                    code: "reset"
                    shape: "reset"
                    visible: !engraveModel.isNoteSpacing
                    navigation.order: 11
                }

                Item {
                    width: 4
                    height: 1
                }

                ActionButton {
                    code: "stretch-"
                    shape: "tighten"
                    navigation.order: 12
                }

                ActionButton {
                    code: "stretch+"
                    shape: "widen"
                    navigation.order: 13
                }

                AtDivider {
                    y: 5
                    lineHeight: 22
                    sideMargin: 6
                }

                // ----- Group 4: placement & compact Overlays toggle popover (unified vertical midline) -----

                Row {
                    height: 32
                    spacing: 5

                    AtChip {
                        anchors.verticalCenter: parent.verticalCenter
                        height: 26

                        visible: engraveModel.isNoteSpacing
                        text: qsTrc("appshell", "Even stems")
                        checked: engraveModel.isEvenStems

                        toolTipTitle: qsTrc("EditStyleBase", "Space the stems of cross-staff beams evenly")

                        navigation.panel: root.navigationPanel
                        navigation.name: "EvenStems"
                        navigation.order: 14

                        onClicked: {
                            engraveModel.toggleEvenStems()
                        }
                    }

                    AtChip {
                        anchors.verticalCenter: parent.verticalCenter
                        height: 26

                        visible: !engraveModel.isNoteSpacing
                        text: qsTrc("inspector", "Auto-place")
                        checked: engraveModel.isAutoplaceOn
                        enabled: engraveModel.hasSelection

                        toolTipTitle: Boolean(root.items["toggle-autoplace"])
                                      ? AtStyle.plainTitle(root.items["toggle-autoplace"].title)
                                      : ""

                        navigation.panel: root.navigationPanel
                        navigation.name: "AutoPlace"
                        navigation.order: 14

                        onClicked: {
                            engraveModel.toggleAutoplace()
                        }
                    }

                    AtChip {
                        anchors.verticalCenter: parent.verticalCenter
                        height: 26

                        visible: !engraveModel.isNoteSpacing
                        text: qsTrc("inspector", "Snap to grid")
                        checked: engraveModel.isSnappedToGrid

                        toolTipTitle: qsTrc("appshell", "Snap dragged elements to the canvas grid")

                        navigation.panel: root.navigationPanel
                        navigation.name: "SnapToGrid"
                        navigation.order: 15

                        onClicked: {
                            engraveModel.isSnappedToGrid = !engraveModel.isSnappedToGrid
                        }
                    }

                    AtToolButton {
                        id: overlaysButton

                        anchors.verticalCenter: parent.verticalCenter

                        radius: height / 2
                        height: 26

                        shape: "eye"
                        text: root.activeOverlayCount > 0
                              ? qsTrc("appshell", "Overlays") + " · " + root.activeOverlayCount
                              : qsTrc("appshell", "Overlays")
                        textFont: AtStyle.tabularFont(12, Font.Medium)
                        hasMenuArrow: true

                        checked: overlaysPopup.isOpened || root.activeOverlayCount > 0
                        checkedStyle: "soft"

                        toolTipTitle: qsTrc("appshell", "Overlays")

                        navigation.panel: root.navigationPanel
                        navigation.name: "Overlays"
                        navigation.order: 16

                        onClicked: {
                            overlaysPopup.toggleOpened()
                        }

                        StyledPopupView {
                            id: overlaysPopup

                            objectName: "EngraveOverlaysPopup"
                            placementPolicies: PopupView.PreferBelow
                            margins: 12
                            contentWidth: 236
                            contentHeight: overlaysColumn.implicitHeight
                            navigationSection.name: "EngraveOverlaysPopup"

                            Column {
                                id: overlaysColumn

                                width: 236
                                spacing: 4

                                NavigationPanel {
                                    id: overlaysNavPanel

                                    name: "EngraveOverlaysList"
                                    section: overlaysPopup.navigationSection
                                    order: 1
                                    direction: NavigationPanel.Vertical
                                    enabled: overlaysPopup.isOpened
                                }

                                AtSectionTitle {
                                    width: parent.width
                                    text: qsTrc("inspector", "Show")
                                }

                                Rectangle {
                                    width: parent.width
                                    height: 1
                                    color: AtStyle.dividerHairline
                                }

                                OverlayActionSwitch {
                                    code: "show-invisible"
                                    text: qsTrc("inspector", "Invisible")
                                    navigation.row: 0
                                }

                                OverlayActionSwitch {
                                    code: "show-unprintable"
                                    text: qsTrc("inspector", "Formatting")
                                    navigation.row: 1
                                }

                                OverlayActionSwitch {
                                    code: "show-frames"
                                    text: qsTrc("inspector", "Frames")
                                    navigation.row: 2
                                }

                                OverlayActionSwitch {
                                    code: "show-pageborders"
                                    text: qsTrc("appshell", "Margins")
                                    navigation.row: 3
                                }

                                OverlayActionSwitch {
                                    code: "show-alignment-guides"
                                    text: qsTrc("inspector", "Guides")
                                    navigation.row: 4
                                }

                                Rectangle {
                                    width: parent.width
                                    height: 1
                                    color: AtStyle.dividerHairline
                                }

                                //! NOTE: working aid shown in Engrave mode only
                                AtSwitchRow {
                                    width: parent.width
                                    font: AtStyle.font(12.5)
                                    text: qsTrc("appshell", "Ledger guides")
                                    checked: engraveModel.isLedgerGuidesVisible

                                    navigation.panel: overlaysNavPanel
                                    navigation.name: "LedgerGuides"
                                    navigation.row: 5
                                    navigation.accessible.description: qsTrc("appshell",
                                                                             "Show guide lines at the ledger line positions above and below each staff")

                                    onToggled: {
                                        engraveModel.isLedgerGuidesVisible = !engraveModel.isLedgerGuidesVisible
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        // Dedicated overflow scroll cues in reserved gutters when constrained on narrow windows
        AtToolButton {
            anchors.left: parent.left
            anchors.leftMargin: 4
            y: 10

            pill: true
            width: 22
            height: 22
            shape: "chevron-left"
            visible: glassShell.isOverflowing
            enabled: flickable.contentX > 1

            onClicked: {
                flickable.contentX = Math.max(0, flickable.contentX - 160)
            }
        }

        AtToolButton {
            anchors.right: parent.right
            anchors.rightMargin: 4
            y: 10

            pill: true
            width: 22
            height: 22
            shape: "chevron-right"
            visible: glassShell.isOverflowing
            enabled: flickable.contentX < flickable.contentWidth - flickable.width - 1

            onClicked: {
                var maxScroll = Math.max(0, flickable.contentWidth - flickable.width)
                flickable.contentX = Math.min(maxScroll, flickable.contentX + 160)
            }
        }
    }
}
