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

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0

//! NOTE: Pure GPU horizontal Aux Send capsule with integrated live emerald level bar,
//! always-visible tabular percentage, left bypass LED dot, and smooth drag-to-adjust.
Item {
    id: root

    property QtObject auxSendItemModel: null

    property NavigationPanel navigationPanel: null
    property int navigationRowStart: 0
    property string accessibleName: ""

    signal navigateControlIndexChanged(var index)

    readonly property string title: root.auxSendItemModel ? root.auxSendItemModel.title : ""
    readonly property bool isActive: root.auxSendItemModel ? root.auxSendItemModel.isActive : false
    readonly property int percentage: root.auxSendItemModel ? root.auxSendItemModel.audioSignalPercentage : 0
    readonly property bool isHovered: dragMouseArea.containsMouse || bypassMouseArea.containsMouse

    implicitWidth: 84
    implicitHeight: 22
    height: 22

    function setPercentage(val) {
        if (!root.auxSendItemModel) {
            return
        }
        var clamped = Math.max(0, Math.min(100, Math.round(val)))
        if (root.auxSendItemModel.audioSignalPercentage !== clamped) {
            root.auxSendItemModel.audioSignalPercentage = clamped
        }
    }

    function toggleActive() {
        if (root.auxSendItemModel) {
            root.auxSendItemModel.isActive = !root.auxSendItemModel.isActive
        }
    }

    NavigationControl {
        id: levelNav

        name: root.title + "AuxLevel"
        panel: root.navigationPanel
        row: root.navigationRowStart
        enabled: root.enabled && root.visible

        accessible.role: MUAccessible.Range
        accessible.name: root.accessibleName + " " + root.title
        accessible.value: root.percentage
        accessible.minimumValue: 0
        accessible.maximumValue: 100
        accessible.stepSize: 1
        accessible.visualItem: root

        onActiveChanged: {
            if (active) {
                root.navigateControlIndexChanged({ row: row, column: column })
            }
        }

        onNavigationEvent: function(event) {
            switch (event.type) {
            case NavigationEvent.Left:
            case NavigationEvent.Down:
                root.setPercentage(root.percentage - 1)
                event.accepted = true
                break
            case NavigationEvent.Right:
            case NavigationEvent.Up:
                root.setPercentage(root.percentage + 1)
                event.accepted = true
                break
            }
        }
    }

    NavigationControl {
        id: bypassNav

        name: root.title + "AuxBypass"
        panel: root.navigationPanel
        row: root.navigationRowStart + 1
        enabled: root.enabled && root.visible

        accessible.role: MUAccessible.CheckBox
        accessible.checked: root.isActive
        accessible.name: root.accessibleName + " " + root.title + " " + qsTrc("playback", "Bypass")
        accessible.visualItem: bypassZone

        onActiveChanged: {
            if (active) {
                root.navigateControlIndexChanged({ row: row, column: column })
            }
        }

        onTriggered: root.toggleActive()
    }

    // Capsule track
    Rectangle {
        id: trackBg

        anchors.fill: parent
        radius: 6
        color: root.isHovered ? AtStyle.controlHover : AtStyle.controlNormal
        border.width: 1
        border.color: {
            if (dragMouseArea.isDragging) {
                return Utils.colorWithAlpha(AtStyle.success, AtStyle.highContrastEffective ? 1.0 : 0.70)
            }
            if (AtStyle.highContrastEffective) {
                return AtStyle.outerHairline
            }
            if (root.isActive && root.percentage > 0) {
                return Utils.colorWithAlpha(AtStyle.success, AtStyle.dark ? 0.36 : 0.28)
            }
            return AtStyle.dividerHairline
        }

        // Live horizontal level fill bar (pure GPU rectangle)
        Rectangle {
            x: 1
            y: 1
            height: Math.max(0, parent.height - 2)
            width: Math.max(0, Math.round((parent.width - 2) * (root.percentage / 100.0)))
            radius: 5
            color: root.isActive
                   ? Utils.colorWithAlpha(AtStyle.success, AtStyle.dark ? 0.32 : 0.20)
                   : (AtStyle.dark ? Qt.rgba(1, 1, 1, 0.08) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.07))
        }

        NavigationFocusBorder {
            navigationCtrl: levelNav
            border.color: AtStyle.focusRing
            border.width: AtStyle.highContrastEffective ? 2.5 : 2
        }
    }

    // Left bypass LED dot
    Item {
        id: bypassZone

        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 18

        Rectangle {
            anchors.centerIn: parent
            width: 6
            height: 6
            radius: 3

            color: root.isActive ? AtStyle.success : "transparent"
            border.width: root.isActive ? 0 : 1.5
            border.color: AtStyle.text3
        }

        NavigationFocusBorder {
            navigationCtrl: bypassNav
            drawOutsideParent: false
            radius: 5
        }

        MouseArea {
            id: bypassMouseArea

            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor

            onClicked: {
                bypassNav.requestActiveByInteraction()
                root.toggleActive()
            }

            onContainsMouseChanged: {
                if (containsMouse) {
                    ui.tooltip.show(bypassZone, qsTrc("playback", "Bypass"))
                } else {
                    ui.tooltip.hide(bypassZone)
                }
            }
        }
    }

    // Title + always-visible tabular percentage
    StyledTextLabel {
        id: titleLabel

        anchors.left: bypassZone.right
        anchors.right: pctLabel.left
        anchors.rightMargin: 2
        anchors.top: parent.top
        anchors.bottom: parent.bottom

        horizontalAlignment: Text.AlignLeft
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight

        font: AtStyle.font(10, Font.Medium)
        color: root.isActive ? AtStyle.text : AtStyle.text3
        text: root.title
    }

    StyledTextLabel {
        id: pctLabel

        anchors.right: parent.right
        anchors.rightMargin: 5
        anchors.top: parent.top
        anchors.bottom: parent.bottom

        horizontalAlignment: Text.AlignRight
        verticalAlignment: Text.AlignVCenter

        font: AtStyle.tabularFont(10, dragMouseArea.isDragging ? Font.DemiBold : Font.Medium)
        color: root.isActive
               ? (dragMouseArea.isDragging ? AtStyle.text : AtStyle.text2)
               : AtStyle.text3
        text: root.percentage + "%"
    }

    MouseArea {
        id: dragMouseArea

        anchors.left: bypassZone.right
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom

        hoverEnabled: true
        preventStealing: true
        cursorShape: isDragging ? Qt.SizeHorCursor : Qt.PointingHandCursor

        property bool isDragging: false
        property real lastMouseX: 0.0
        property real accumulator: 0.0
        property bool altResetConsumed: false

        onPressed: function(mouse) {
            levelNav.requestActiveByInteraction()

            if (mouse.modifiers & Qt.AltModifier) {
                altResetConsumed = true
                isDragging = false
                root.setPercentage(0)
                return
            }

            altResetConsumed = false
            isDragging = true
            lastMouseX = mouse.x
            accumulator = root.percentage
        }

        onPositionChanged: function(mouse) {
            if (!isDragging || altResetConsumed) {
                return
            }

            var dx = mouse.x - lastMouseX
            lastMouseX = mouse.x

            var factor = (mouse.modifiers & Qt.ShiftModifier) ? 0.25 : 1.0
            accumulator = Math.max(0.0, Math.min(100.0, accumulator + dx * factor))
            root.setPercentage(accumulator)
        }

        onReleased: {
            isDragging = false
            altResetConsumed = false
        }

        onCanceled: {
            isDragging = false
            altResetConsumed = false
        }

        onDoubleClicked: {
            isDragging = false
            root.setPercentage(0)
        }

        onContainsMouseChanged: {
            if (containsMouse && titleLabel.truncated) {
                ui.tooltip.show(root, root.title + " (" + root.percentage + "%)")
            } else {
                ui.tooltip.hide(root)
            }
        }
    }
}
