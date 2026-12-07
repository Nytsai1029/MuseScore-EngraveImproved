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
import QtQuick.Layouts 1.15

import Muse.Ui 1.0

FocusScope {
    id: root

    property bool checked: false
    property alias pressed: clickableArea.containsPress
    property alias hovered: clickableArea.containsMouse
    property bool isIndeterminate: false

    //! NOTE: shows a switch instead of the box
    property bool showAsSwitch: false

    //! NOTE: the switch is at the right end of the control, and the text fills the space before it
    property bool switchOnRight: false

    property alias text: label.text
    property alias font: label.font
    property alias backgroundColor: box.color
    property alias backgroundOpacity: box.opacity

    property alias navigation: navCtrl

    signal clicked

    implicitHeight: contentRow.implicitHeight
    implicitWidth: contentRow.implicitWidth

    opacity: root.enabled ? 1.0 : ui.theme.itemOpacityDisabled

    function ensureActiveFocus() {
        if (!root.activeFocus) {
            root.forceActiveFocus()
        }
    }

    QtObject {
        id: prv

        readonly property bool isAtelier: ui.theme.skin === "atelier"
        readonly property bool isAtelierDark: isAtelier && ui.theme.isDark
        readonly property bool isAtelierHighContrast: isAtelier && (ui.theme.isHighContrast || ui.theme.increaseContrast)
        readonly property bool isAtelierReduceTransparency: isAtelier && ui.theme.reduceTransparency
        readonly property int atelierMotionFast: isAtelier && !ui.theme.reduceMotion ? 110 : 0
        readonly property int atelierMotionMorph: isAtelier && !ui.theme.reduceMotion ? 220 : 0

        readonly property bool isOn: root.checked || root.isIndeterminate
        readonly property bool isSwitchOnRight: root.showAsSwitch && root.switchOnRight

        //! NOTE: the switch and the filled box (if the theme asks for it) show their state by the accent color
        readonly property bool isFilled: root.showAsSwitch || ui.theme.filledCheckBoxes
        readonly property color borderColor: ui.theme.controlBorderColor.valid ? ui.theme.controlBorderColor
                                                                               : ui.theme.strokeColor
    }

    NavigationControl {
        id: navCtrl

        name: root.objectName != "" ? root.objectName : "CheckBox"
        enabled: root.enabled && root.visible
        accessible.role: MUAccessible.CheckBox
        accessible.name: root.text
        accessible.checked: root.checked

        onActiveChanged: {
            if (!root.activeFocus) {
                root.forceActiveFocus()
            }
        }

        onTriggered: root.clicked()
    }

    RowLayout {
        id: contentRow

        Binding on width {
            when: prv.isSwitchOnRight
            value: root.width
        }

        spacing: prv.isSwitchOnRight ? 12 : (prv.isAtelier ? 8 : 6)
        layoutDirection: prv.isSwitchOnRight ? Qt.RightToLeft : Qt.LeftToRight

        Rectangle {
            id: box

            height: root.showAsSwitch ? (prv.isSwitchOnRight || prv.isAtelier ? 18 : 14) : (prv.isFilled ? 16 : 20)
            width: root.showAsSwitch ? (prv.isSwitchOnRight || prv.isAtelier ? 30 : 26) : height

            scale: prv.isAtelier && !root.showAsSwitch && clickableArea.pressed && root.enabled && !ui.theme.reduceMotion
                   ? 0.93
                   : 1.0

            Behavior on scale {
                enabled: prv.isAtelier && !ui.theme.reduceMotion
                NumberAnimation {
                    duration: prv.atelierMotionFast
                    easing.type: Easing.OutCubic
                }
            }

            opacity: prv.isAtelier || prv.isFilled ? 1.0 : ui.theme.buttonOpacityNormal

            border.width: {
                if (prv.isAtelier) {
                    if (prv.isAtelierHighContrast) {
                        return 1
                    }
                    if (root.showAsSwitch) {
                        return prv.isOn ? 0 : 1
                    }
                    return 1
                }
                return prv.isFilled ? (prv.isOn || prv.isSwitchOnRight ? 0 : 1) : ui.theme.borderWidth
            }
            border.color: {
                if (prv.isAtelier) {
                    if (prv.isAtelierHighContrast) {
                        return prv.isAtelierDark ? "#FFFFFF" : "#000000"
                    }
                    if (root.showAsSwitch) {
                        return prv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.09) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.08)
                    }
                    if (prv.isOn) {
                        return Qt.rgba(1, 1, 1, prv.isAtelierDark ? 0.22 : 0.28)
                    }
                    if (clickableArea.containsMouse && root.enabled) {
                        return prv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.34) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.32)
                    }
                    return prv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.20) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.20)
                }
                return prv.isFilled ? prv.borderColor : ui.theme.strokeColor
            }

            Behavior on border.color {
                enabled: prv.isAtelier && !ui.theme.reduceMotion
                ColorAnimation { duration: prv.atelierMotionFast }
            }

            color: {
                if (prv.isAtelier) {
                    if (prv.isOn) {
                        if (!root.showAsSwitch && clickableArea.pressed) {
                            return Qt.darker(ui.theme.accentColor, 1.12)
                        }
                        if (!root.showAsSwitch && clickableArea.containsMouse) {
                            return Qt.lighter(ui.theme.accentColor, 1.06)
                        }
                        return ui.theme.accentColor
                    }

                    if (root.showAsSwitch) {
                        if (clickableArea.containsMouse && root.enabled) {
                            return prv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.28) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.28)
                        }
                        return prv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.22) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.22)
                    }

                    if (prv.isAtelierHighContrast || prv.isAtelierReduceTransparency) {
                        return ui.theme.textFieldColor
                    }
                    if (clickableArea.pressed && root.enabled) {
                        return prv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.16) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.10)
                    }
                    if (clickableArea.containsMouse && root.enabled) {
                        return prv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.11) : Qt.rgba(1, 1, 1, 0.92)
                    }
                    return prv.isAtelierDark ? Qt.rgba(12 / 255, 13 / 255, 17 / 255, 0.46) : Qt.rgba(1, 1, 1, 0.78)
                }

                if (!prv.isFilled) {
                    return ui.theme.buttonColor
                }

                if (prv.isOn) {
                    return ui.theme.accentColor
                }

                if (prv.isSwitchOnRight) {
                    return prv.borderColor
                }

                return root.showAsSwitch ? ui.theme.backgroundSecondaryColor : ui.theme.textFieldColor
            }

            Behavior on color {
                enabled: prv.isAtelier && !ui.theme.reduceMotion
                ColorAnimation {
                    duration: prv.atelierMotionFast
                    easing.type: Easing.OutCubic
                }
            }

            radius: root.showAsSwitch ? height / 2 : (prv.isAtelier ? 5 : (ui.theme.controlRadius > 3 ? 4 : 2))

            Rectangle {
                anchors.fill: parent
                radius: parent.radius
                visible: prv.isAtelier && !root.showAsSwitch && prv.isOn && !prv.isAtelierHighContrast

                gradient: Gradient {
                    GradientStop {
                        position: 0.0
                        color: ui.colorWithAlphaF(Qt.lighter(ui.theme.accentColor, prv.isAtelierDark ? 1.05 : 1.12),
                                                  prv.isAtelierDark ? 0.94 : 0.95)
                    }
                    GradientStop {
                        position: 1.0
                        color: ui.colorWithAlphaF(Qt.darker(ui.theme.accentColor, prv.isAtelierDark ? 1.20 : 1.10),
                                                  prv.isAtelierDark ? 0.90 : 0.92)
                    }
                }
            }

            Rectangle {
                anchors.top: parent.top
                anchors.topMargin: 1
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: 3
                anchors.rightMargin: 3
                height: 1
                visible: prv.isAtelier && !root.showAsSwitch && prv.isOn && !prv.isAtelierHighContrast
                color: prv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.26) : Qt.rgba(1, 1, 1, 0.65)
            }

            NavigationFocusBorder { navigationCtrl: navCtrl }

            StyledIconLabel {
                anchors.fill: parent
                iconCode: root.isIndeterminate ? IconCode.MINUS : IconCode.TICK_RIGHT_ANGLE
                font.pixelSize: prv.isFilled ? 12 : ui.theme.iconsFont.pixelSize
                color: prv.isFilled ? "#FFFFFF" : ui.theme.fontPrimaryColor
                visible: prv.isOn && !root.showAsSwitch
            }

            StyledRectangularShadow {
                anchors.fill: switchHandle
                visible: prv.isAtelier && root.showAsSwitch && !prv.isAtelierHighContrast
                         && ui.isEffectsAllowed && GraphicsInfo.api !== GraphicsInfo.Software
                offset.y: 0.5
                blur: 3
                radius: switchHandle.radius
                color: Qt.rgba(0, 0, 0, 0.24)
            }

            Rectangle {
                id: switchHandle

                readonly property real margin: 2
                readonly property real baseDiameter: parent.height - 2 * margin

                anchors.verticalCenter: parent.verticalCenter
                x: root.isIndeterminate ? (parent.width - width) / 2
                                        : root.checked ? parent.width - width - margin : margin

                width: baseDiameter + (prv.isAtelier && clickableArea.pressed && root.enabled && !ui.theme.reduceMotion ? 3 : 0)
                height: baseDiameter
                radius: baseDiameter / 2

                color: (prv.isAtelier || prv.isOn || prv.isSwitchOnRight) ? "#FFFFFF" : ui.theme.fontPrimaryColor
                opacity: (prv.isAtelier || prv.isOn || prv.isSwitchOnRight) ? 1.0 : 0.35
                visible: root.showAsSwitch

                Behavior on x {
                    enabled: prv.isAtelier && !ui.theme.reduceMotion
                    NumberAnimation {
                        duration: prv.atelierMotionMorph
                        easing.type: Easing.OutCubic
                    }
                }

                Behavior on width {
                    enabled: prv.isAtelier && !ui.theme.reduceMotion
                    NumberAnimation {
                        duration: prv.atelierMotionFast
                        easing.type: Easing.OutCubic
                    }
                }
            }
        }

        StyledTextLabel {
            id: label
            visible: !isEmpty

            readonly property real availableWidth: root.width - contentRow.spacing - box.width

            Layout.preferredWidth: availableWidth > 0 ? Math.min(availableWidth, label.implicitWidth) : label.implicitWidth
            Layout.fillWidth: prv.isSwitchOnRight
            Layout.alignment: Qt.AlignLeft | Qt.AlignVCenter

            horizontalAlignment: Text.AlignLeft
            wrapMode: Text.WordWrap
            maximumLineCount: 2
        }
    }

    MouseArea {
        id: clickableArea

        anchors.fill: contentRow
        anchors.margins: -4

        hoverEnabled: !label.hoveredLink
        z: label.z - 1 // enable clicking on links in label text

        onClicked: {
            navigation.requestActiveByInteraction()

            root.clicked()
        }
    }

    states: [
        State {
            name: "HOVERED"
            when: !prv.isAtelier && clickableArea.containsMouse && !clickableArea.pressed

            PropertyChanges {
                target: box
                opacity: prv.isFilled ? 0.8 : ui.theme.buttonOpacityHover
            }
        },

        State {
            name: "PRESSED"
            when: !prv.isAtelier && clickableArea.containsMouse && clickableArea.pressed

            PropertyChanges {
                target: box
                opacity: prv.isFilled ? 0.6 : ui.theme.buttonOpacityHit
            }
        }
    ]
}
