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

//! NOTE: a small pill button which is on or off (a state of the selection, something which is shown)
FlatButton {
    id: root

    property bool checked: false
    property string shape: ""

    width: implicitWidth
    height: 24

    implicitWidth: contentRow.implicitWidth + 20

    transparent: true
    isClickOnKeyNavTriggered: true

    accessible.role: MUAccessible.CheckBox
    accessible.checked: root.checked

    backgroundItem: Rectangle {
        radius: AtStyle.chipRadius

        scale: root.mouseArea.pressed && root.enabled && !AtStyle.reduceMotion ? 0.965 : 1.0

        Behavior on scale {
            enabled: !AtStyle.reduceMotion
            NumberAnimation {
                duration: AtStyle.motionFast
                easing.type: Easing.OutCubic
            }
        }

        color: {
            if (root.checked) {
                return AtStyle.soft
            }

            if (root.mouseArea.pressed) {
                return AtStyle.controlPressed
            }

            return root.mouseArea.containsMouse ? AtStyle.controlHover : AtStyle.controlNormal
        }

        Behavior on color {
            enabled: !AtStyle.reduceMotion
            ColorAnimation {
                duration: AtStyle.motionFast
                easing.type: Easing.OutCubic
            }
        }

        border.width: 1
        border.color: {
            if (root.checked) {
                return AtStyle.highContrastEffective
                       ? AtStyle.accent
                       : Utils.colorWithAlpha(AtStyle.accent, AtStyle.dark ? 0.44 : 0.30)
            }

            return AtStyle.highContrastEffective ? AtStyle.text : AtStyle.dividerHairline
        }

        Behavior on border.color {
            enabled: !AtStyle.reduceMotion
            ColorAnimation { duration: AtStyle.motionFast }
        }

        Rectangle {
            anchors.top: parent.top
            anchors.topMargin: 1
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: Math.max(5, parent.radius * 0.5)
            anchors.rightMargin: Math.max(5, parent.radius * 0.5)

            height: 1
            visible: !AtStyle.highContrastEffective
            color: AtStyle.specularTop
            opacity: root.mouseArea.containsMouse && root.enabled && !root.mouseArea.pressed
                     ? (AtStyle.dark ? 0.48 : 0.70)
                     : 0.0

            Behavior on opacity {
                enabled: !AtStyle.reduceMotion
                NumberAnimation { duration: AtStyle.motionFast }
            }
        }

        NavigationFocusBorder {
            navigationCtrl: root.navigation
            border.color: AtStyle.focusRing
            border.width: AtStyle.highContrastEffective ? 2.5 : 2
        }
    }

    contentItem: Item {
        implicitWidth: contentRow.implicitWidth
        implicitHeight: contentRow.implicitHeight
    }

    Row {
        id: contentRow

        anchors.centerIn: parent
        spacing: 4

        scale: root.mouseArea.pressed && root.enabled && !AtStyle.reduceMotion ? 0.965 : 1.0

        Behavior on scale {
            enabled: !AtStyle.reduceMotion
            NumberAnimation {
                duration: AtStyle.motionFast
                easing.type: Easing.OutCubic
            }
        }

        AtIcon {
            anchors.verticalCenter: parent.verticalCenter
            width: 12
            height: 12
            name: root.shape
            color: root.checked ? AtStyle.ink : AtStyle.text2
            visible: !isEmpty

            Behavior on color {
                enabled: !AtStyle.reduceMotion
                ColorAnimation { duration: AtStyle.motionFast }
            }
        }

        StyledTextLabel {
            id: label

            anchors.verticalCenter: parent.verticalCenter

            text: root.text
            font: AtStyle.font(12, root.checked ? Font.DemiBold : Font.Medium)
            color: root.checked ? AtStyle.ink : AtStyle.text2

            Behavior on color {
                enabled: !AtStyle.reduceMotion
                ColorAnimation { duration: AtStyle.motionFast }
            }
        }
    }
}
