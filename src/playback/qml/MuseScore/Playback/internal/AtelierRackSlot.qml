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

//! NOTE: Sleek rounded rack slot pill for Atelier Sound & Audio FX channels.
//! Uses static lightweight children (zero hover Loader churn), always-visible FX bypass LED dot,
//! quiet empty-slot bay, and direct menu picking + VST native editor launch.
Item {
    id: root

    property QtObject resourceItemModel: null
    property string slotKind: "fx" // "sound" | "fx"

    property NavigationPanel navigationPanel: null
    property int navigationRowStart: 0
    property string navigationName: ""
    property string accessibleName: ""

    signal turnedOn()
    signal turnedOff()
    signal titleClicked()
    signal navigateControlIndexChanged(var index)

    readonly property string title: root.resourceItemModel ? root.resourceItemModel.title : ""
    readonly property bool isActive: root.resourceItemModel ? root.resourceItemModel.isActive : false
    readonly property bool isBlank: root.resourceItemModel ? root.resourceItemModel.isBlank : true
    readonly property bool hasEditor: root.resourceItemModel ? root.resourceItemModel.hasNativeEditorSupport : false

    readonly property bool isFx: root.slotKind === "fx"
    readonly property bool supportsBypass: root.isFx && !root.isBlank
    readonly property bool isHovered: mainMouseArea.containsMouse || bypassMouseArea.containsMouse || chevronMouseArea.containsMouse

    implicitWidth: 84
    implicitHeight: 22
    height: 22

    function openResourceMenu() {
        if (root.resourceItemModel) {
            root.resourceItemModel.requestAvailableResources()
        }
    }

    function toggleBypass() {
        if (root.isActive) {
            root.turnedOff()
        } else {
            root.turnedOn()
        }
    }

    NavigationControl {
        id: bypassNav

        name: root.navigationName + "Bypass"
        panel: root.navigationPanel
        row: root.navigationRowStart
        enabled: root.enabled && root.visible && root.supportsBypass

        accessible.role: MUAccessible.CheckBox
        accessible.checked: root.isActive
        accessible.name: root.accessibleName + " " + root.title + " " + qsTrc("playback", "Bypass")
        accessible.visualItem: bypassZone

        onActiveChanged: {
            if (active) {
                root.navigateControlIndexChanged({ row: row, column: column })
            }
        }

        onTriggered: root.toggleBypass()
    }

    NavigationControl {
        id: mainNav

        name: root.navigationName + "Main"
        panel: root.navigationPanel
        row: root.navigationRowStart + 1
        enabled: root.enabled && root.visible

        accessible.role: MUAccessible.Button
        accessible.name: root.isBlank
                         ? (root.accessibleName + " " + qsTrc("playback", "Menu"))
                         : (root.accessibleName + " " + root.title)
        accessible.visualItem: root

        onActiveChanged: {
            if (active) {
                root.navigateControlIndexChanged({ row: row, column: column })
            }
        }

        onTriggered: {
            if (!root.isBlank && root.hasEditor) {
                root.titleClicked()
            } else {
                root.openResourceMenu()
            }
        }
    }

    NavigationControl {
        id: menuNav

        name: root.navigationName + "Menu"
        panel: root.navigationPanel
        row: root.navigationRowStart + 2
        enabled: root.enabled && root.visible && !root.isBlank && root.hasEditor

        accessible.role: MUAccessible.Button
        accessible.name: root.accessibleName + " " + qsTrc("playback", "Menu")
        accessible.visualItem: chevronZone

        onActiveChanged: {
            if (active) {
                root.navigateControlIndexChanged({ row: row, column: column })
            }
        }

        onTriggered: root.openResourceMenu()
    }

    // Slot pill container
    Rectangle {
        id: pillBg

        anchors.fill: parent
        radius: 6

        color: {
            if (root.isFx && root.isBlank) {
                if (menuLoader.isMenuOpened) {
                    return AtStyle.controlPressed
                }
                return root.isHovered ? AtStyle.controlHover : "transparent"
            }

            if (root.isFx && root.isActive) {
                if (mainMouseArea.pressed || menuLoader.isMenuOpened) {
                    return Utils.colorWithAlpha(AtStyle.accent, AtStyle.dark ? 0.36 : 0.24)
                }
                if (root.isHovered) {
                    return Utils.colorWithAlpha(AtStyle.accent, AtStyle.dark ? 0.28 : 0.18)
                }
                return Utils.colorWithAlpha(AtStyle.accent, AtStyle.dark ? 0.19 : 0.12)
            }

            if (menuLoader.isMenuOpened) {
                return AtStyle.soft
            }
            if (mainMouseArea.pressed) {
                return AtStyle.controlPressed
            }
            return root.isHovered ? AtStyle.controlHover : AtStyle.controlNormal
        }

        border.width: 1
        border.color: {
            if (AtStyle.highContrastEffective) {
                return (root.isFx && root.isActive) || menuLoader.isMenuOpened
                       ? AtStyle.accent
                       : AtStyle.outerHairline
            }
            if (menuLoader.isMenuOpened) {
                return Utils.colorWithAlpha(AtStyle.accent, 0.55)
            }
            if (root.isFx && !root.isBlank && root.isActive) {
                return Utils.colorWithAlpha(AtStyle.accent, AtStyle.dark ? 0.44 : 0.30)
            }
            if (root.isFx && root.isBlank) {
                return root.isHovered
                       ? AtStyle.segmentedThumbBorder
                       : Utils.colorWithAlpha(AtStyle.dividerHairline, 0.85)
            }
            return root.isHovered ? AtStyle.segmentedThumbBorder : AtStyle.dividerHairline
        }

        Behavior on color {
            enabled: !AtStyle.reduceMotion
            ColorAnimation { duration: AtStyle.motionFast }
        }

        Behavior on border.color {
            enabled: !AtStyle.reduceMotion
            ColorAnimation { duration: AtStyle.motionFast }
        }

        NavigationFocusBorder {
            navigationCtrl: mainNav
            border.color: AtStyle.focusRing
            border.width: AtStyle.highContrastEffective ? 2.5 : 2
        }
    }

    // Empty FX slot subtle "+" hint
    Row {
        anchors.centerIn: parent
        visible: root.isFx && root.isBlank
        spacing: 3
        opacity: root.isHovered || menuLoader.isMenuOpened ? 0.88 : 0.44

        Behavior on opacity {
            enabled: !AtStyle.reduceMotion
            NumberAnimation { duration: AtStyle.motionFast }
        }

        AtIcon {
            anchors.verticalCenter: parent.verticalCenter
            size: 10
            name: "plus"
            color: AtStyle.text3
        }

        StyledTextLabel {
            anchors.verticalCenter: parent.verticalCenter
            visible: root.isHovered || menuLoader.isMenuOpened
            font: AtStyle.font(10, Font.Medium)
            color: AtStyle.text3
            text: qsTrc("playback", "FX")
        }
    }

    // Loaded slot: Left status / FX bypass LED zone
    Item {
        id: bypassZone

        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: root.supportsBypass ? 18 : 13
        visible: !(root.isFx && root.isBlank)

        Rectangle {
            anchors.centerIn: parent
            width: root.supportsBypass ? 6 : 5
            height: width
            radius: width / 2

            color: {
                if (root.supportsBypass) {
                    return root.isActive ? AtStyle.success : "transparent"
                }
                return root.isBlank ? AtStyle.text3 : AtStyle.accent
            }

            border.width: root.supportsBypass && !root.isActive ? 1.5 : 0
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
            enabled: root.supportsBypass
            hoverEnabled: true
            cursorShape: root.supportsBypass ? Qt.PointingHandCursor : Qt.ArrowCursor

            onClicked: {
                bypassNav.requestActiveByInteraction()
                root.toggleBypass()
            }

            onContainsMouseChanged: {
                if (root.supportsBypass && containsMouse) {
                    ui.tooltip.show(bypassZone, qsTrc("playback", "Bypass"))
                } else {
                    ui.tooltip.hide(bypassZone)
                }
            }
        }
    }

    // Loaded slot: Main clickable label area
    Item {
        id: labelZone

        anchors.left: bypassZone.visible ? bypassZone.right : parent.left
        anchors.right: chevronZone.visible ? chevronZone.left : parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        visible: !(root.isFx && root.isBlank)

        StyledTextLabel {
            id: titleLabel

            anchors.fill: parent
            anchors.rightMargin: 1

            horizontalAlignment: Text.AlignLeft
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight

            font: AtStyle.font(10, Font.Medium)
            color: (root.isFx && !root.isActive) ? AtStyle.text3 : AtStyle.text
            text: root.title
        }
    }

    // Main click overlay (covers full pill for blank slots, or labelZone for loaded slots)
    MouseArea {
        id: mainMouseArea

        anchors.left: (root.isFx && root.isBlank) || !root.supportsBypass ? parent.left : bypassZone.right
        anchors.right: (root.isFx && root.isBlank) || !root.hasEditor ? parent.right : chevronZone.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom

        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor

        onClicked: {
            mainNav.requestActiveByInteraction()
            if (!root.isBlank && root.hasEditor) {
                root.titleClicked()
            } else {
                root.openResourceMenu()
            }
        }

        onContainsMouseChanged: {
            if (containsMouse && titleLabel.visible && titleLabel.truncated) {
                ui.tooltip.show(root, root.title)
            } else {
                ui.tooltip.hide(root)
            }
        }
    }

    // Loaded slot: Right dropdown chevron
    Item {
        id: chevronZone

        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 16
        visible: !(root.isFx && root.isBlank)

        AtIcon {
            anchors.centerIn: parent
            size: 10
            name: "chevron-down"
            color: (root.isFx && !root.isActive) ? AtStyle.text3 : AtStyle.text2
            opacity: root.isHovered || menuLoader.isMenuOpened ? 0.90 : 0.42

            Behavior on opacity {
                enabled: !AtStyle.reduceMotion
                NumberAnimation { duration: AtStyle.motionFast }
            }
        }

        NavigationFocusBorder {
            navigationCtrl: menuNav
            drawOutsideParent: false
            radius: 5
        }

        MouseArea {
            id: chevronMouseArea

            anchors.fill: parent
            enabled: chevronZone.visible && root.hasEditor
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor

            onClicked: {
                menuNav.requestActiveByInteraction()
                root.openResourceMenu()
            }
        }
    }

    StyledMenuLoader {
        id: menuLoader

        onHandleMenuItem: function(itemId) {
            if (root.resourceItemModel) {
                Qt.callLater(root.resourceItemModel.handleMenuItem, itemId)
            }
        }
    }

    Connections {
        target: root.resourceItemModel

        function onAvailableResourceListResolved(resources) {
            menuLoader.toggleOpened(resources)
        }
    }
}
