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

//! NOTE: an on/off switch. It does not change `checked` itself: the owner does it in `onToggled`
FocusScope {
    id: root

    property alias navigation: navCtrl

    property bool checked: false

    signal toggled()

    implicitWidth: 30
    implicitHeight: 18

    width: implicitWidth
    height: implicitHeight

    opacity: root.enabled ? 1.0 : ui.theme.itemOpacityDisabled

    NavigationControl {
        id: navCtrl
        name: root.objectName != "" ? root.objectName : "Switch"
        enabled: root.enabled && root.visible

        accessible.role: MUAccessible.CheckBox
        accessible.checked: root.checked

        onTriggered: root.toggled()
    }

    Rectangle {
        id: track

        anchors.fill: parent

        radius: height / 2
        color: {
            if (root.checked) {
                return AtStyle.accent
            }

            if (switchMouseArea.containsMouse && root.enabled) {
                return AtStyle.dark ? Qt.rgba(1, 1, 1, 0.28) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.28)
            }

            return AtStyle.dark ? Qt.rgba(1, 1, 1, 0.22) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.22)
        }

        border.width: AtStyle.highContrastEffective ? 1 : (root.checked ? 0 : 1)
        border.color: AtStyle.highContrastEffective ? AtStyle.text : AtStyle.dividerHairline

        Behavior on color {
            enabled: !AtStyle.reduceMotion
            ColorAnimation {
                duration: AtStyle.motionFast
                easing.type: Easing.OutCubic
            }
        }

        NavigationFocusBorder {
            navigationCtrl: navCtrl
            border.color: AtStyle.focusRing
            border.width: AtStyle.highContrastEffective ? 2.5 : 2
        }

        Loader {
            anchors.fill: knob

            active: ui.isEffectsAllowed && !AtStyle.highContrastEffective
            visible: active

            sourceComponent: StyledRectangularShadow {
                offset.x: 0
                offset.y: 0.5
                blur: 3
                radius: knob.radius
                color: Qt.rgba(0, 0, 0, 0.24)
            }
        }

        Rectangle {
            id: knob

            readonly property real baseDiameter: parent.height - 4

            x: root.checked ? parent.width - width - 2 : 2
            y: 2
            width: baseDiameter + (switchMouseArea.pressed && root.enabled && !AtStyle.reduceMotion ? 3 : 0)
            height: baseDiameter
            radius: baseDiameter / 2

            color: "#FFFFFF"

            Behavior on x {
                enabled: !AtStyle.reduceMotion
                NumberAnimation {
                    duration: AtStyle.motionMorph
                    easing.type: Easing.OutCubic
                }
            }

            Behavior on width {
                enabled: !AtStyle.reduceMotion
                NumberAnimation {
                    duration: AtStyle.motionFast
                    easing.type: Easing.OutCubic
                }
            }
        }
    }

    MouseArea {
        id: switchMouseArea

        anchors.fill: parent
        anchors.margins: -4

        hoverEnabled: true
        enabled: root.enabled

        onClicked: {
            navCtrl.requestActiveByInteraction()
            root.toggled()
        }
    }
}
