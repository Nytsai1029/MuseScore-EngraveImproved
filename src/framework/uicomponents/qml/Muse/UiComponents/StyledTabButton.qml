/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore BVBA and others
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
import QtQuick.Controls 2.15

import Muse.Ui 1.0
import Muse.UiComponents 1.0

TabButton {
    id: root

    property bool fillWidth: false

    readonly property TabBar tabBar: TabBar.tabBar
    property bool isCurrent: tabBar && (tabBar.currentItem === this)

    property alias navigation: navCtrl

    signal navigationTriggered()

    onNavigationTriggered: {
        if (tabBar) {
            tabBar.currentIndex = TabBar.index
        }
    }

    width: fillWidth && tabBar
           ? (tabBar.availableWidth - (tabBar.count - 1) * tabBar.spacing) / tabBar.count
           : implicitWidth

    leftPadding: atelierPrv.isAtelier ? (fillWidth ? 6 : 12) : 0
    rightPadding: atelierPrv.isAtelier ? (fillWidth ? 6 : 12) : 0

    font: atelierPrv.isAtelier
          ? (isCurrent ? ui.theme.bodyBoldFont : ui.theme.bodyFont)
          : (isCurrent ? ui.theme.largeBodyBoldFont : ui.theme.largeBodyFont)

    onPressed: {
        navigation.requestActiveByInteraction()

        root.ensureActiveFocus()
    }

    function ensureActiveFocus() {
        if (!root.activeFocus) {
            root.forceActiveFocus()
        }
    }

    QtObject {
        id: atelierPrv

        readonly property bool isAtelier: ui.theme.skin === "atelier"
        readonly property bool isAtelierDark: isAtelier && ui.theme.isDark
        readonly property bool isAtelierHighContrast: isAtelier && (ui.theme.isHighContrast || ui.theme.increaseContrast)
        readonly property int motionFast: isAtelier && !ui.theme.reduceMotion ? 110 : 0
    }

    NavigationControl {
        id: navCtrl
        name: root.objectName != "" ? root.objectName : "TabButton"
        enabled: root.enabled && root.visible

        accessible.role: MUAccessible.RadioButton
        accessible.name: root.text
        accessible.checked: root.isCurrent

        onActiveChanged: function(active) {
            if (active) {
                root.ensureActiveFocus()
            }
        }
        onTriggered: root.navigationTriggered()
    }

    contentItem: StyledTextLabel {
        id: textLabel
        text: root.text
        font: root.font
        opacity: atelierPrv.isAtelier
                 ? (root.isCurrent ? 1.0 : (root.hovered ? 0.92 : 0.68))
                 : 0.75
        scale: atelierPrv.isAtelier && root.pressed && !root.isCurrent && root.enabled && !ui.theme.reduceMotion ? 0.965 : 1.0

        Behavior on opacity {
            enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
            NumberAnimation { duration: atelierPrv.motionFast }
        }

        Behavior on scale {
            enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
            NumberAnimation {
                duration: atelierPrv.motionFast
                easing.type: Easing.OutCubic
            }
        }
    }

    background: Rectangle {
        id: tabBackground

        implicitHeight: atelierPrv.isAtelier ? 26 : 32
        radius: atelierPrv.isAtelier ? height / 2 : 0

        color: {
            if (!atelierPrv.isAtelier) {
                return "transparent"
            }
            if (root.isCurrent) {
                if (atelierPrv.isAtelierHighContrast) {
                    return atelierPrv.isAtelierDark ? "#2E323D" : "#FFFFFF"
                }
                return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.18) : Qt.rgba(1, 1, 1, 0.94)
            }
            if (root.pressed) {
                if (atelierPrv.isAtelierHighContrast) {
                    return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.34) : Qt.rgba(0, 0, 0, 0.24)
                }
                return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.18) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.13)
            }
            if (root.hovered) {
                if (atelierPrv.isAtelierHighContrast) {
                    return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.24) : Qt.rgba(0, 0, 0, 0.16)
                }
                return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.12) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.085)
            }
            return "transparent"
        }

        Behavior on color {
            enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
            ColorAnimation {
                duration: atelierPrv.motionFast
                easing.type: Easing.OutCubic
            }
        }

        border.width: atelierPrv.isAtelier && root.isCurrent ? 1 : 0
        border.color: {
            if (!atelierPrv.isAtelier) {
                return "transparent"
            }
            if (atelierPrv.isAtelierHighContrast) {
                return atelierPrv.isAtelierDark ? "#FFFFFF" : "#000000"
            }
            return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.22) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.08)
        }

        StyledRectangularShadow {
            anchors.fill: parent
            z: -1
            visible: atelierPrv.isAtelier && root.isCurrent && !atelierPrv.isAtelierHighContrast
                     && ui.isEffectsAllowed && GraphicsInfo.api !== GraphicsInfo.Software
            radius: tabBackground.radius
            offset.y: 1
            blur: atelierPrv.isAtelierDark ? 4 : 5
            color: atelierPrv.isAtelierDark ? Qt.rgba(0, 0, 0, 0.26) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.11)
        }

        Rectangle {
            anchors.top: parent.top
            anchors.topMargin: 1
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: Math.max(4, parent.radius * 0.5)
            anchors.rightMargin: Math.max(4, parent.radius * 0.5)
            height: 1
            visible: atelierPrv.isAtelier && root.isCurrent && !atelierPrv.isAtelierHighContrast
            color: atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.24) : Qt.rgba(1, 1, 1, 0.92)
            opacity: atelierPrv.isAtelierDark ? 0.55 : 0.72
        }

        NavigationFocusBorder { navigationCtrl: navCtrl }

        Rectangle {
            id: selectedUnderline

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom

            height: 2

            visible: !atelierPrv.isAtelier && isCurrent
            color: ui.theme.accentColor
        }
    }

    states: [
        State {
            name: "HOVERED"
            when: !atelierPrv.isAtelier && root.hovered && !root.isCurrent

            PropertyChanges {
                target: contentItem
                opacity: 1
            }
        },

        State {
            name: "SELECTED"
            when: !atelierPrv.isAtelier && root.isCurrent

            PropertyChanges {
                target: textLabel
                opacity: 1
            }
        }
    ]
}

