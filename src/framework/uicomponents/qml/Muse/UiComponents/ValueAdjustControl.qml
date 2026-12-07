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

Column {
    id: root

    readonly property bool containsMouse: increaseMouseArea.containsMouse || decreaseMouseArea.containsMouse

    property alias canIncrease: increaseButton.enabled
    property alias canDecrease: decreaseButton.enabled

    signal increaseButtonClicked
    signal decreaseButtonClicked

    width: 22
    height: parent.height

    property real radius: 2

    QtObject {
        id: atelierPrv

        readonly property bool isAtelier: ui.theme.skin === "atelier"
        readonly property bool isAtelierDark: isAtelier && ui.theme.isDark
        readonly property bool isAtelierHighContrast: isAtelier && (ui.theme.isHighContrast || ui.theme.increaseContrast)
        readonly property int motionFast: isAtelier && !ui.theme.reduceMotion ? 110 : 0
        readonly property color dividerColor: isAtelierHighContrast
                                              ? (isAtelierDark ? Qt.rgba(1, 1, 1, 0.45) : Qt.rgba(0, 0, 0, 0.35))
                                              : (isAtelierDark ? Qt.rgba(1, 1, 1, 0.09)
                                                               : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.08))
        readonly property color hoverColor: isAtelierHighContrast
                                            ? (isAtelierDark ? Qt.rgba(1, 1, 1, 0.24) : Qt.rgba(0, 0, 0, 0.16))
                                            : (isAtelierDark ? Qt.rgba(1, 1, 1, 0.13)
                                                             : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.10))
        readonly property color pressedColor: isAtelierHighContrast
                                              ? (isAtelierDark ? Qt.rgba(1, 1, 1, 0.34) : Qt.rgba(0, 0, 0, 0.24))
                                              : (isAtelierDark ? Qt.rgba(1, 1, 1, 0.19)
                                                               : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.15))
    }

    RoundedRectangle {
        id: increaseButton
        width: parent.width
        height: parent.height / 2

        color: {
            if (!atelierPrv.isAtelier) {
                return "transparent"
            }
            if (increaseMouseArea.pressed && increaseButton.enabled) {
                return atelierPrv.pressedColor
            }
            if (increaseMouseArea.containsMouse && increaseButton.enabled) {
                return atelierPrv.hoverColor
            }
            return "transparent"
        }

        Behavior on color {
            enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
            ColorAnimation { duration: atelierPrv.motionFast }
        }

        topRightRadius: root.radius

        Rectangle {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: 1
            visible: atelierPrv.isAtelier
            color: atelierPrv.dividerColor
        }

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 1
            visible: atelierPrv.isAtelier
            color: atelierPrv.dividerColor
        }

        StyledIconLabel {
            anchors.centerIn: parent
            iconCode: IconCode.SMALL_ARROW_UP
            font.pixelSize: atelierPrv.isAtelier ? 12 : ui.theme.iconsFont.pixelSize
            opacity: atelierPrv.isAtelier
                     ? (!increaseButton.enabled ? ui.theme.itemOpacityDisabled : (increaseMouseArea.containsMouse ? 1.0 : 0.72))
                     : 1.0
        }

        onEnabledChanged: {
            // If the button becomes disabled, the mouse area does not emit the
            // `released` signal anymore, so we'll stop the repeat timer here.
            if (!enabled) {
                continuousIncreaseTimer.running = false
            }
        }

        MouseArea {
            id: increaseMouseArea
            anchors.fill: parent

            enabled: increaseButton.enabled
            hoverEnabled: true
            preventStealing: true

            onClicked: { root.increaseButtonClicked() }
            onPressAndHold: { continuousIncreaseTimer.running = true }
            onReleased: { continuousIncreaseTimer.running = false }

            Timer {
                id: continuousIncreaseTimer

                interval: 100
                repeat: true

                onTriggered: { root.increaseButtonClicked() }
            }
        }

        states: [
            State {
                name: "hovered"
                when: !atelierPrv.isAtelier && increaseMouseArea.containsMouse && !increaseMouseArea.pressed

                PropertyChanges {
                    target: increaseButton
                    color: Utils.colorWithAlpha(ui.theme.buttonColor, ui.theme.buttonOpacityHover)
                }
            },

            State {
                name: "pressed"
                when: !atelierPrv.isAtelier && increaseMouseArea.pressed

                PropertyChanges {
                    target: increaseButton
                    color: Utils.colorWithAlpha(ui.theme.buttonColor, ui.theme.buttonOpacityHit)
                }
            }
        ]
    }

    RoundedRectangle {
        id: decreaseButton
        width: parent.width
        height: parent.height / 2

        color: {
            if (!atelierPrv.isAtelier) {
                return "transparent"
            }
            if (decreaseMouseArea.pressed && decreaseButton.enabled) {
                return atelierPrv.pressedColor
            }
            if (decreaseMouseArea.containsMouse && decreaseButton.enabled) {
                return atelierPrv.hoverColor
            }
            return "transparent"
        }

        Behavior on color {
            enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
            ColorAnimation { duration: atelierPrv.motionFast }
        }

        bottomRightRadius: root.radius

        Rectangle {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: 1
            visible: atelierPrv.isAtelier
            color: atelierPrv.dividerColor
        }

        StyledIconLabel {
            anchors.centerIn: parent
            iconCode: IconCode.SMALL_ARROW_DOWN
            font.pixelSize: atelierPrv.isAtelier ? 12 : ui.theme.iconsFont.pixelSize
            opacity: atelierPrv.isAtelier
                     ? (!decreaseButton.enabled ? ui.theme.itemOpacityDisabled : (decreaseMouseArea.containsMouse ? 1.0 : 0.72))
                     : 1.0
        }

        onEnabledChanged: {
            // If the button becomes disabled, the mouse area does not emit the
            // `released` signal anymore, so we'll stop the repeat timer here.
            if (!enabled) {
                continuousDecreaseTimer.running = false
            }
        }

        MouseArea {
            id: decreaseMouseArea
            anchors.fill: parent

            enabled: decreaseButton.enabled
            hoverEnabled: true
            preventStealing: true

            onClicked: { root.decreaseButtonClicked() }
            onPressAndHold: { continuousDecreaseTimer.running = true }
            onReleased: { continuousDecreaseTimer.running = false }

            Timer {
                id: continuousDecreaseTimer

                interval: 100
                repeat: true

                onTriggered: { root.decreaseButtonClicked() }
            }
        }

        states: [
            State {
                name: "hovered"
                when: !atelierPrv.isAtelier && decreaseMouseArea.containsMouse && !decreaseMouseArea.pressed

                PropertyChanges {
                    target: decreaseButton
                    color: Utils.colorWithAlpha(ui.theme.buttonColor, ui.theme.buttonOpacityHover)
                }
            },

            State {
                name: "pressed"
                when: !atelierPrv.isAtelier && decreaseMouseArea.pressed

                PropertyChanges {
                    target: decreaseButton
                    color: Utils.colorWithAlpha(ui.theme.buttonColor, ui.theme.buttonOpacityHit)
                }
            }
        ]
    }
}
