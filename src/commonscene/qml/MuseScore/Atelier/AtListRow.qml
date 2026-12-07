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

//! NOTE: a command in a list of a pane: optional leading icon, name on the left, key hint on the right
FlatButton {
    id: root

    //! NOTE: e.g. "⌘R"
    property string keyHint: ""

    //! NOTE: optional AtIcon name shown before the label
    property string iconName: ""
    property color iconColor: root.checked ? AtStyle.ink : AtStyle.text2
    property bool checked: false

    height: Math.max(30, label.implicitHeight + 8)

    transparent: true
    isClickOnKeyNavTriggered: true

    backgroundItem: Rectangle {
        radius: AtStyle.controlRadius

        scale: root.mouseArea.pressed && root.enabled && !AtStyle.reduceMotion ? 0.98 : 1.0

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

            return root.mouseArea.containsMouse ? AtStyle.controlHover : "transparent"
        }

        Behavior on color {
            enabled: !AtStyle.reduceMotion
            ColorAnimation {
                duration: AtStyle.motionFast
                easing.type: Easing.OutCubic
            }
        }

        Rectangle {
            anchors.top: parent.top
            anchors.topMargin: 1
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 6
            anchors.rightMargin: 6

            height: 1
            visible: !AtStyle.highContrastEffective
            color: AtStyle.specularTop
            opacity: root.mouseArea.containsMouse && root.enabled && !root.mouseArea.pressed
                     ? (AtStyle.dark ? 0.42 : 0.65)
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
        implicitWidth: 0
        implicitHeight: 0
    }

    Item {
        anchors.fill: parent

        scale: root.mouseArea.pressed && root.enabled && !AtStyle.reduceMotion ? 0.98 : 1.0

        Behavior on scale {
            enabled: !AtStyle.reduceMotion
            NumberAnimation {
                duration: AtStyle.motionFast
                easing.type: Easing.OutCubic
            }
        }

        AtIcon {
            id: rowIcon

            anchors.left: parent.left
            anchors.leftMargin: 8
            anchors.verticalCenter: parent.verticalCenter

            width: 15
            height: 15

            name: root.iconName
            color: root.iconColor
            visible: !isEmpty

            Behavior on color {
                enabled: !AtStyle.reduceMotion
                ColorAnimation { duration: AtStyle.motionFast }
            }
        }

        StyledTextLabel {
            id: label

            anchors.left: rowIcon.visible ? rowIcon.right : parent.left
            anchors.leftMargin: 8
            anchors.right: hintLabel.visible ? hintLabel.left : parent.right
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter

            horizontalAlignment: Text.AlignLeft
            wrapMode: Text.WordWrap
            maximumLineCount: 2

            text: root.text
            font: AtStyle.font(12.5, root.checked ? Font.DemiBold : Font.Normal)
            color: root.checked ? AtStyle.ink : AtStyle.text

            Behavior on color {
                enabled: !AtStyle.reduceMotion
                ColorAnimation { duration: AtStyle.motionFast }
            }
        }

        StyledTextLabel {
            id: hintLabel

            anchors.right: parent.right
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter

            visible: Boolean(root.keyHint)

            text: root.keyHint
            font: AtStyle.font(11, Font.Medium)
            color: AtStyle.text3
        }
    }
}
