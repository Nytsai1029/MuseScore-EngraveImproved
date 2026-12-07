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

Slider {
    id: root

    property bool fillBackground: true

    implicitWidth: vertical ? prv.handleSize : prv.defaultLength
    implicitHeight: vertical ? prv.defaultLength : prv.handleSize

    hoverEnabled: root.enabled
    wheelEnabled: true

    QtObject {
        id: prv

        readonly property bool isAtelier: ui.theme.skin === "atelier"
        readonly property bool isAtelierDark: isAtelier && ui.theme.isDark
        readonly property bool isAtelierHighContrast: isAtelier && (ui.theme.isHighContrast || ui.theme.increaseContrast)
        readonly property int atelierMotionFast: isAtelier && !ui.theme.reduceMotion ? 110 : 0

        readonly property int lineSize: 4
        readonly property int radius: isAtelier ? 2 : 4
        readonly property int handleSize: isAtelier ? 16 : 14
        readonly property int defaultLength: 220
    }

    background: Item {
        id: mainBackground

        anchors.fill: parent

        Rectangle {
            id: blankBackground

            anchors.verticalCenter: parent.verticalCenter

            width: prv.isAtelier ? mainBackground.width : mainBackground.width - filledBackground.width
            height: prv.lineSize

            x: prv.isAtelier ? 0 : filledBackground.width

            opacity: prv.isAtelier ? 1.0 : 0.5
            color: {
                if (!prv.isAtelier) {
                    return ui.theme.fontPrimaryColor
                }
                if (prv.isAtelierHighContrast) {
                    return prv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.35) : Qt.rgba(0, 0, 0, 0.28)
                }
                return prv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.16) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.12)
            }
            radius: prv.radius
        }

        Rectangle {
            id: filledBackground

            anchors.verticalCenter: parent.verticalCenter

            width: root.fillBackground ? handleBackground.x + handleBackground.width / 2 : 0
            height: root.fillBackground ? prv.lineSize : 0
            visible: root.fillBackground

            opacity: 1
            color: ui.theme.accentColor
            radius: prv.radius
        }
    }

    handle: Item {
        id: handleBackground

        x: root.leftPadding + root.visualPosition * (root.availableWidth - width)
        y: root.topPadding + root.availableHeight / 2 - height / 2

        width: prv.handleSize
        height: width

        scale: prv.isAtelier && root.pressed && root.enabled && !ui.theme.reduceMotion ? 1.08 : 1.0

        Behavior on scale {
            enabled: prv.isAtelier && !ui.theme.reduceMotion
            NumberAnimation {
                duration: prv.atelierMotionFast
                easing.type: Easing.OutCubic
            }
        }

        StyledRectangularShadow {
            anchors.fill: handleKnob
            visible: prv.isAtelier && !prv.isAtelierHighContrast
                     && ui.isEffectsAllowed && GraphicsInfo.api !== GraphicsInfo.Software
            offset.y: 1
            blur: prv.isAtelierDark ? 6 : 7
            color: prv.isAtelierDark ? Qt.rgba(0, 0, 0, 0.42) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.18)
            radius: handleKnob.radius
        }

        Rectangle {
            id: handleKnob

            anchors.fill: parent
            radius: width / 2

            color: {
                if (!prv.isAtelier) {
                    return ui.theme.textFieldColor
                }
                return root.pressed ? "#EFF2F7" : "#FFFFFF"
            }

            Behavior on color {
                enabled: prv.isAtelier && !ui.theme.reduceMotion
                ColorAnimation { duration: prv.atelierMotionFast }
            }

            Rectangle {
                id: handleBorder

                anchors.fill: parent

                radius: width / 2
                opacity: prv.isAtelier ? 1.0 : 0.7
                color: "transparent"
                border.width: prv.isAtelierHighContrast ? 1.5 : 1
                border.color: {
                    if (!prv.isAtelier) {
                        return ui.theme.fontPrimaryColor
                    }
                    if (prv.isAtelierHighContrast) {
                        return prv.isAtelierDark ? "#FFFFFF" : "#000000"
                    }
                    if (root.pressed) {
                        return ui.colorWithAlphaF(ui.theme.accentColor, 0.7)
                    }
                    if (root.hovered) {
                        return prv.isAtelierDark ? Qt.rgba(0, 0, 0, 0.28) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.22)
                    }
                    return prv.isAtelierDark ? Qt.rgba(0, 0, 0, 0.36) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.14)
                }

                states: [
                    State {
                        name: "HOVERED"
                        when: !prv.isAtelier && root.hovered && !root.pressed

                        PropertyChanges {
                            target: handleBorder
                            opacity: 0.5
                        }
                    },

                    State {
                        name: "PRESSED"
                        when: !prv.isAtelier && root.pressed

                        PropertyChanges {
                            target: handleBorder
                            opacity: 1
                        }
                    }
                ]
            }
        }
    }

    states: [
        State {
            name: "VERTICAL"
            when: root.vertical

            PropertyChanges {
                target: blankBackground

                anchors.top: parent.top
                anchors.verticalCenter: undefined
                anchors.horizontalCenter: parent.horizontalCenter

                width: prv.lineSize
                height: prv.isAtelier ? mainBackground.height : handleBackground.y + handleBackground.height / 2
            }

            PropertyChanges {
                target: filledBackground

                anchors.verticalCenter: undefined
                anchors.horizontalCenter: parent.horizontalCenter

                y: prv.isAtelier ? handleBackground.y + handleBackground.height / 2 : blankBackground.height

                width: root.fillBackground ? prv.lineSize : 0
                height: root.fillBackground
                        ? (prv.isAtelier ? mainBackground.height - (handleBackground.y + handleBackground.height / 2)
                                         : root.height - blankBackground.height)
                        : 0
            }

            PropertyChanges {
                target: handleBackground

                x: root.topPadding + root.availableWidth / 2 - width / 2
                y: root.bottomPadding + root.visualPosition * (root.availableHeight - height)
            }
        }
    ]
}
