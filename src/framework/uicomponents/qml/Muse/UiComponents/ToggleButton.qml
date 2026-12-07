/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2023 MuseScore BVBA and others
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

    property bool checked: false

    property string toolTipTitle: ""
    property string toolTipDescription: ""
    property string toolTipShortcut: ""

    signal toggled()

    implicitHeight: 20
    implicitWidth: 36

    opacity: root.enabled ? 1.0 : ui.theme.itemOpacityDisabled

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
        readonly property int motionMorph: isAtelier && !ui.theme.reduceMotion ? 220 : 0
    }

    NavigationControl {
        id: navCtrl
        name: root.objectName != "" ? root.objectName : "ToggleButton"
        enabled: root.enabled && root.visible

        accessible.role: MUAccessible.CheckBox
        accessible.checked: root.checked

        onTriggered: root.toggled()
    }

    Rectangle {
        id: backgroundRect

        anchors.fill: parent

        color: {
            if (!atelierPrv.isAtelier) {
                return root.checked ? ui.theme.accentColor : ui.theme.buttonColor
            }
            if (root.checked) {
                return ui.theme.accentColor
            }
            if (mouseArea.containsMouse && root.enabled) {
                return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.28) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.28)
            }
            return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.22) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.22)
        }

        Behavior on color {
            enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
            ColorAnimation {
                duration: atelierPrv.motionFast
                easing.type: Easing.OutCubic
            }
        }

        border.width: atelierPrv.isAtelier ? (atelierPrv.isAtelierHighContrast ? 1 : (root.checked ? 0 : 1)) : ui.theme.borderWidth
        border.color: {
            if (!atelierPrv.isAtelier) {
                return ui.theme.strokeColor
            }
            if (atelierPrv.isAtelierHighContrast) {
                return atelierPrv.isAtelierDark ? "#FFFFFF" : "#000000"
            }
            return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.09) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.08)
        }
        radius: root.height / 2

        NavigationFocusBorder {
            navigationCtrl: navCtrl
        }

        StyledRectangularShadow {
            anchors.fill: handleRect
            visible: (!atelierPrv.isAtelier || !atelierPrv.isAtelierHighContrast)
                     && ui.isEffectsAllowed
                     && GraphicsInfo.api !== GraphicsInfo.Software
            offset.y: atelierPrv.isAtelier ? 0.5 : 1
            blur: atelierPrv.isAtelier ? 3 : 4
            color: atelierPrv.isAtelier ? Qt.rgba(0, 0, 0, 0.24) : Qt.rgba(0.0, 0.0, 0.0, 0.25)
            radius: handleRect.radius
        }

        Rectangle {
            id: handleRect

            readonly property int margins: 2
            readonly property real baseDiameter: root.height - margins * 2

            anchors.verticalCenter: parent.verticalCenter
            x: root.checked ? parent.width - width - margins : margins
            width: baseDiameter + (atelierPrv.isAtelier && mouseArea.pressed && root.enabled && !ui.theme.reduceMotion ? 3 : 0)
            height: baseDiameter

            radius: baseDiameter / 2
            color: "#FFFFFF"

            Behavior on x {
                enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
                NumberAnimation {
                    duration: atelierPrv.motionMorph
                    easing.type: Easing.OutCubic
                }
            }

            Behavior on width {
                enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
                NumberAnimation {
                    duration: atelierPrv.motionFast
                    easing.type: Easing.OutCubic
                }
            }
        }
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent

        enabled: root.enabled
        hoverEnabled: true
        onClicked: {
            navigation.requestActiveByInteraction()

            root.ensureActiveFocus()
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
}
