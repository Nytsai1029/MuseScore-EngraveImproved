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

//! NOTE: a quiet button: no fill until it is hovered, pressed or checked
FlatButton {
    id: root

    property bool checked: false

    //! NOTE: "accent": solid accent fill, "accentGlass": glossy vertical accent gradient,
    //! "soft": vibrancy accent tint, "raised": floating thumb key
    property string checkedStyle: "accent"

    property bool pill: false
    property color contentColor: AtStyle.text2
    property real radius: AtStyle.controlRadius

    //! NOTE: a small arrow which tells that the button opens a menu
    property bool hasMenuArrow: false

    //! NOTE: the name of a line icon (see AtIcon), which is shown instead of the icon of the icon font
    property string shape: ""
    property color shapeColor: effectiveContentColor

    readonly property real effectiveRadius: root.pill ? height / 2 : root.radius
    readonly property int textSidePadding: Boolean(root.text) ? (root.pill ? 11 : 8) : 6
    property real contentLoaderWidth: 0

    width: implicitWidth
    height: AtStyle.toolbarButtonSize

    implicitWidth: Boolean(root.text) || root.hasMenuArrow ? contentLoaderWidth + 2 * textSidePadding
                                                           : AtStyle.toolbarButtonSize

    transparent: true
    isClickOnKeyNavTriggered: true

    readonly property color effectiveContentColor: {
        if (!root.checked) {
            return root.contentColor
        }

        switch (root.checkedStyle) {
        case "accent":
        case "accentGlass":
            return "#FFFFFF"
        case "soft":
            return AtStyle.ink
        }

        return AtStyle.text
    }

    backgroundItem: Rectangle {
        id: bg

        readonly property bool isAccentGlass: root.checked && root.checkedStyle === "accentGlass"
        readonly property bool isRaised: root.checked && root.checkedStyle === "raised"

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
                switch (root.checkedStyle) {
                case "accent":
                case "accentGlass":
                    return AtStyle.accent
                case "soft":
                    return AtStyle.soft
                }

                return AtStyle.segmentedThumb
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

        border.width: {
            if (bg.isRaised || bg.isAccentGlass) {
                return 1
            }

            if (AtStyle.highContrastEffective && (root.checked || root.mouseArea.containsMouse)) {
                return 1
            }

            return 0
        }

        border.color: {
            if (bg.isAccentGlass) {
                return AtStyle.highContrastEffective ? AtStyle.accent : Qt.rgba(1, 1, 1, AtStyle.dark ? 0.22 : 0.28)
            }

            if (bg.isRaised) {
                return AtStyle.segmentedThumbBorder
            }

            return AtStyle.text
        }

        Rectangle {
            anchors.fill: parent
            radius: parent.radius

            opacity: bg.isAccentGlass ? 1.0 : 0.0
            visible: opacity > 0.001

            Behavior on opacity {
                enabled: !AtStyle.reduceMotion
                NumberAnimation {
                    duration: AtStyle.motionFast
                    easing.type: Easing.OutCubic
                }
            }

            gradient: Gradient {
                GradientStop { position: 0.0; color: AtStyle.accentGlassTop }
                GradientStop { position: 1.0; color: AtStyle.accentGlassBottom }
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
            visible: !AtStyle.highContrastEffective
            color: AtStyle.specularTop

            opacity: {
                if (bg.isAccentGlass) {
                    return root.mouseArea.containsMouse ? 0.72 : 0.48
                }

                if (bg.isRaised || (root.mouseArea.containsMouse && root.enabled && !root.mouseArea.pressed)) {
                    return AtStyle.dark ? 0.50 : 0.72
                }

                return 0.0
            }

            Behavior on opacity {
                enabled: !AtStyle.reduceMotion
                NumberAnimation {
                    duration: AtStyle.motionFast
                    easing.type: Easing.OutCubic
                }
            }
        }

        NavigationFocusBorder {
            navigationCtrl: root.navigation
            border.color: AtStyle.focusRing
            border.width: AtStyle.highContrastEffective ? 2.5 : 2
        }
    }

    contentItem: Row {
        id: contentRow

        spacing: 5

        scale: root.mouseArea.pressed && root.enabled && !AtStyle.reduceMotion ? 0.965 : 1.0

        Behavior on scale {
            enabled: !AtStyle.reduceMotion
            NumberAnimation {
                duration: AtStyle.motionFast
                easing.type: Easing.OutCubic
            }
        }

        onImplicitWidthChanged: root.contentLoaderWidth = implicitWidth
        Component.onCompleted: root.contentLoaderWidth = implicitWidth

        AtIcon {
            anchors.verticalCenter: parent.verticalCenter
            name: root.shape
            color: root.shapeColor
            visible: !isEmpty

            Behavior on color {
                enabled: !AtStyle.reduceMotion
                ColorAnimation { duration: AtStyle.motionFast }
            }
        }

        StyledIconLabel {
            anchors.verticalCenter: parent.verticalCenter
            iconCode: root.icon
            font: root.iconFont
            color: root.effectiveContentColor
            visible: !isEmpty && !Boolean(root.shape)

            Behavior on color {
                enabled: !AtStyle.reduceMotion
                ColorAnimation { duration: AtStyle.motionFast }
            }
        }

        StyledTextLabel {
            anchors.verticalCenter: parent.verticalCenter
            text: root.text
            font: root.textFont
            color: root.effectiveContentColor
            visible: !isEmpty

            Behavior on color {
                enabled: !AtStyle.reduceMotion
                ColorAnimation { duration: AtStyle.motionFast }
            }
        }

        AtIcon {
            anchors.verticalCenter: parent.verticalCenter
            width: 12
            height: 12
            name: "chevron-down"
            color: root.effectiveContentColor
            visible: root.hasMenuArrow

            Behavior on color {
                enabled: !AtStyle.reduceMotion
                ColorAnimation { duration: AtStyle.motionFast }
            }
        }
    }
}
