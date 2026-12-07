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

//! NOTE: a secondary button of a pane: vibrancy tint and crisp hairline border
FlatButton {
    id: root

    property bool checked: false
    property bool pill: false
    property real radius: AtStyle.controlRadius
    property string shape: ""

    readonly property real effectiveRadius: root.pill ? height / 2 : root.radius
    readonly property real naturalContentWidth: (iconItem.visible ? iconItem.width + contentRow.spacing : 0)
                                                + label.implicitWidth

    height: 28
    implicitWidth: naturalContentWidth + (root.pill ? 26 : 22)

    transparent: true
    isClickOnKeyNavTriggered: true

    textFont: AtStyle.font(13, Font.Medium)

    backgroundItem: Rectangle {
        radius: root.effectiveRadius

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
                return AtStyle.accent
            }

            if (AtStyle.highContrastEffective) {
                return AtStyle.text
            }

            return root.mouseArea.containsMouse ? AtStyle.segmentedThumbBorder : AtStyle.dividerHairline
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
            anchors.leftMargin: Math.max(4, parent.radius * 0.45)
            anchors.rightMargin: Math.max(4, parent.radius * 0.45)

            height: 1
            visible: !AtStyle.highContrastEffective
            color: AtStyle.specularTop
            opacity: root.mouseArea.containsMouse && root.enabled && !root.mouseArea.pressed
                     ? (AtStyle.dark ? 0.50 : 0.72)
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
        implicitWidth: root.naturalContentWidth
        implicitHeight: contentRow.implicitHeight
    }

    Row {
        id: contentRow

        anchors.centerIn: parent
        spacing: 5

        scale: root.mouseArea.pressed && root.enabled && !AtStyle.reduceMotion ? 0.965 : 1.0

        Behavior on scale {
            enabled: !AtStyle.reduceMotion
            NumberAnimation {
                duration: AtStyle.motionFast
                easing.type: Easing.OutCubic
            }
        }

        AtIcon {
            id: iconItem

            anchors.verticalCenter: parent.verticalCenter
            width: 14
            height: 14
            name: root.shape
            color: root.checked ? AtStyle.ink : AtStyle.text
            visible: !isEmpty

            Behavior on color {
                enabled: !AtStyle.reduceMotion
                ColorAnimation { duration: AtStyle.motionFast }
            }
        }

        StyledTextLabel {
            id: label

            anchors.verticalCenter: parent.verticalCenter
            width: Math.min(implicitWidth,
                            Math.max(0, root.width - 12 - (iconItem.visible ? iconItem.width + contentRow.spacing : 0)))

            text: root.text
            font: root.textFont
            color: root.checked ? AtStyle.ink : AtStyle.text

            Behavior on color {
                enabled: !AtStyle.reduceMotion
                ColorAnimation { duration: AtStyle.motionFast }
            }
        }
    }
}
