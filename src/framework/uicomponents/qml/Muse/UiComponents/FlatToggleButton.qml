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

import Muse.Ui 1.0
import Muse.UiComponents 1.0

FocusScope {
    id: root

    property alias navigation: navCtrl

    property alias icon: buttonIcon.iconCode
    property bool checked: false

    property string toolTipTitle: ""
    property string toolTipDescription: ""
    property string toolTipShortcut: ""

    property bool transparent: false
    property color normalColor: transparent ? "transparent" : ui.theme.buttonColor
    property color hoverHitColor: ui.theme.buttonColor
    property color checkedColor: ui.theme.accentColor

    signal toggled()

    implicitHeight: 30
    implicitWidth: 30

    opacity: root.enabled ? 1.0 : ui.theme.itemOpacityDisabled

    QtObject {
        id: atelierPrv

        readonly property bool isAtelier: ui.theme.skin === "atelier"
        readonly property bool isAtelierDark: isAtelier && ui.theme.isDark
        readonly property bool isAtelierHighContrast: isAtelier && (ui.theme.isHighContrast || ui.theme.increaseContrast)
        readonly property int motionFast: isAtelier && !ui.theme.reduceMotion ? 110 : 0
    }

    NavigationControl {
        id: navCtrl
        name: root.objectName != "" ? root.objectName : "FlatToggleButton"
        enabled: root.enabled && root.visible

        accessible.role: MUAccessible.RadioButton
        accessible.checked: root.checked

        onTriggered: root.toggled()
    }

    Rectangle {
        id: backgroundRect
        anchors.fill: parent

        readonly property bool isAtelierSolidChecked: atelierPrv.isAtelier && root.checked
        readonly property color atelierNormalFill: {
            if (root.transparent) {
                return "transparent"
            }
            if (atelierPrv.isAtelierHighContrast) {
                return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.14) : Qt.rgba(0, 0, 0, 0.09)
            }
            return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.075) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.055)
        }
        readonly property color atelierHoverFill: {
            if (atelierPrv.isAtelierHighContrast) {
                return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.24) : Qt.rgba(0, 0, 0, 0.16)
            }
            return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.13) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.10)
        }
        readonly property color atelierPressedFill: {
            if (atelierPrv.isAtelierHighContrast) {
                return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.34) : Qt.rgba(0, 0, 0, 0.24)
            }
            return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.19) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.15)
        }

        NavigationFocusBorder { navigationCtrl: navCtrl }

        scale: atelierPrv.isAtelier && mouseArea.pressed && root.enabled && !ui.theme.reduceMotion ? 0.965 : 1.0

        Behavior on scale {
            enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
            NumberAnimation {
                duration: atelierPrv.motionFast
                easing.type: Easing.OutCubic
            }
        }

        color: {
            if (atelierPrv.isAtelier) {
                if (root.checked) {
                    return mouseArea.pressed ? Qt.darker(root.checkedColor, 1.12)
                                             : (mouseArea.containsMouse ? Qt.lighter(root.checkedColor, 1.06) : root.checkedColor)
                }
                if (mouseArea.pressed) {
                    return atelierPressedFill
                }
                if (mouseArea.containsMouse) {
                    return atelierHoverFill
                }
                return atelierNormalFill
            }
            return root.checked ? root.checkedColor : root.normalColor
        }

        Behavior on color {
            enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
            ColorAnimation {
                duration: atelierPrv.motionFast
                easing.type: Easing.OutCubic
            }
        }

        opacity: atelierPrv.isAtelier ? 1.0 : ui.theme.buttonOpacityNormal

        border.width: {
            if (!atelierPrv.isAtelier) {
                return ui.theme.borderWidth
            }
            if (isAtelierSolidChecked) {
                return 1
            }
            if (root.transparent) {
                return atelierPrv.isAtelierHighContrast && (mouseArea.containsMouse || mouseArea.pressed) ? 1 : 0
            }
            return 1
        }
        border.color: {
            if (!atelierPrv.isAtelier) {
                return ui.theme.strokeColor
            }
            if (isAtelierSolidChecked) {
                return atelierPrv.isAtelierHighContrast ? root.checkedColor : Qt.rgba(1, 1, 1, atelierPrv.isAtelierDark ? 0.22 : 0.28)
            }
            if (atelierPrv.isAtelierHighContrast) {
                return atelierPrv.isAtelierDark ? "#FFFFFF" : "#000000"
            }
            return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, mouseArea.containsMouse ? 0.20 : 0.11)
                                            : Qt.rgba(15 / 255, 23 / 255, 42 / 255, mouseArea.containsMouse ? 0.16 : 0.09)
        }
        radius: atelierPrv.isAtelier ? ui.theme.controlRadius : 2

        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            visible: backgroundRect.isAtelierSolidChecked && !atelierPrv.isAtelierHighContrast
            gradient: Gradient {
                GradientStop {
                    position: 0.0
                    color: ui.colorWithAlphaF(Qt.lighter(root.checkedColor, mouseArea.containsMouse ? 1.14 : (atelierPrv.isAtelierDark ? 1.05 : 1.12)),
                                              atelierPrv.isAtelierDark ? 0.93 : 0.94)
                }
                GradientStop {
                    position: 1.0
                    color: ui.colorWithAlphaF(Qt.darker(root.checkedColor, mouseArea.pressed ? 1.28 : (atelierPrv.isAtelierDark ? 1.24 : 1.12)),
                                              atelierPrv.isAtelierDark ? 0.88 : 0.90)
                }
            }
        }

        Rectangle {
            anchors.top: parent.top
            anchors.topMargin: 1
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: Math.max(4, parent.radius * 0.45)
            anchors.rightMargin: Math.max(4, parent.radius * 0.45)
            height: 1
            visible: atelierPrv.isAtelier && !atelierPrv.isAtelierHighContrast
            color: atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.24) : Qt.rgba(1, 1, 1, 0.92)
            opacity: {
                if (backgroundRect.isAtelierSolidChecked) {
                    return mouseArea.pressed ? 0.18 : (mouseArea.containsMouse ? 0.72 : 0.48)
                }
                if (!root.transparent) {
                    return mouseArea.pressed ? 0.0 : (mouseArea.containsMouse ? (atelierPrv.isAtelierDark ? 0.50 : 0.72) : (atelierPrv.isAtelierDark ? 0.25 : 0.45))
                }
                return mouseArea.containsMouse && !mouseArea.pressed ? (atelierPrv.isAtelierDark ? 0.42 : 0.65) : 0.0
            }

            Behavior on opacity {
                enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
                NumberAnimation { duration: atelierPrv.motionFast }
            }
        }
    }

    StyledIconLabel {
        id: buttonIcon
        anchors.fill: parent
        color: atelierPrv.isAtelier && root.checked ? "#FFFFFF" : ui.theme.fontPrimaryColor
        scale: backgroundRect.scale
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent

        enabled: root.enabled
        hoverEnabled: true

        onClicked: {
            navigation.requestActiveByInteraction()
            root.toggled()
        }

        onPressed: {
            ui.tooltip.hide(root, true)
        }

        onContainsMouseChanged: {
            if (!Boolean(root.toolTipTitle)) {
                return
            }

            if (mouseArea.containsMouse) {
                ui.tooltip.show(root, root.toolTipTitle, root.toolTipDescription, root.toolTipShortcut)
            } else {
                ui.tooltip.hide(root)
            }
        }
    }

    states: [
        State {
            name: "HOVERED"
            when: !atelierPrv.isAtelier && mouseArea.containsMouse && !mouseArea.pressed

            PropertyChanges {
                target: backgroundRect
                color: root.checked ? root.checkedColor : root.hoverHitColor
                opacity: ui.theme.buttonOpacityHover
            }
        },

        State {
            name: "PRESSED"
            when: !atelierPrv.isAtelier && mouseArea.pressed

            PropertyChanges {
                target: backgroundRect
                color: root.checked ? root.checkedColor : root.hoverHitColor
                opacity: ui.theme.buttonOpacityHit
            }
        }
    ]
}
