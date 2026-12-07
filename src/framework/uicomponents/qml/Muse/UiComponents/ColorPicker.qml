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

import "Utils.js" as Utils

Rectangle {
    id: root

    property bool allowAlpha: false
    property bool isIndeterminate: false

    property alias navigation: navCtrl

    signal newColorSelected(var newColor)

    implicitHeight: prv.isAtelier ? ui.theme.controlHeight : 30
    width: parent.width

    opacity: enabled ? 1 : ui.theme.itemOpacityDisabled
    scale: prv.isAtelier && clickableArea.pressed && enabled && !ui.theme.reduceMotion ? 0.97 : 1.0

    Behavior on scale {
        enabled: prv.isAtelier && !ui.theme.reduceMotion
        NumberAnimation {
            duration: prv.atelierMotionFast
            easing.type: Easing.OutCubic
        }
    }

    radius: ui.theme.controlRadius
    color: "#000000"

    NavigationFocusBorder { navigationCtrl: navCtrl }

    border.width: prv.isAtelier ? 1 : ui.theme.borderWidth
    border.color: {
        if (!prv.isAtelier) {
            return ui.theme.strokeColor
        }
        if (clickableArea.pressed || clickableArea.containsMouse) {
            return ui.theme.accentColor
        }
        if (prv.isAtelierHighContrast) {
            return prv.isAtelierDark ? "#FFFFFF" : "#000000"
        }
        return prv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.18) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.16)
    }

    Behavior on border.color {
        enabled: prv.isAtelier && !ui.theme.reduceMotion
        ColorAnimation { duration: prv.atelierMotionFast }
    }

    Rectangle {
        anchors.top: parent.top
        anchors.topMargin: 1
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: Math.max(4, parent.radius * 0.45)
        anchors.rightMargin: Math.max(4, parent.radius * 0.45)
        height: 1
        visible: prv.isAtelier && !prv.isAtelierHighContrast
        color: Qt.rgba(1, 1, 1, 0.40)
    }

    Rectangle {
        anchors.fill: parent
        radius: parent.radius
        color: "transparent"
        border.width: 2
        border.color: ui.theme.accentColor
        opacity: prv.isAtelier && (clickableArea.containsMouse || clickableArea.pressed) ? 1.0 : 0.0
        visible: opacity > 0.001

        Behavior on opacity {
            enabled: prv.isAtelier && !ui.theme.reduceMotion
            NumberAnimation { duration: prv.atelierMotionFast }
        }
    }

    ColorPickerModel {
        id: colorPickerModel

        onColorSelected: function(color) {
            root.newColorSelected(color)
        }
    }

    QtObject {
        id: prv

        readonly property bool isAtelier: ui.theme.skin === "atelier"
        readonly property bool isAtelierDark: isAtelier && ui.theme.isDark
        readonly property bool isAtelierHighContrast: isAtelier && (ui.theme.isHighContrast || ui.theme.increaseContrast)
        readonly property int atelierMotionFast: isAtelier && !ui.theme.reduceMotion ? 110 : 0

        function selectColor() {
            colorPickerModel.selectColor(root.color, root.allowAlpha)
        }
    }

    NavigationControl {
        id: navCtrl
        name: root.objectName != "" ? root.objectName : "ColorPicker"
        enabled: root.enabled && root.visible
        accessible.role: MUAccessible.Button
        accessible.name: Utils.accessibleColorDescription(root.color)

        onTriggered: {
            prv.selectColor()
        }
    }

    StyledIconLabel {
        anchors.fill: parent
        iconCode: IconCode.QUESTION_MARK
        visible: isIndeterminate
    }

    MouseArea {
        id: clickableArea
        anchors.fill: parent

        enabled: root.enabled
        hoverEnabled: true

        onClicked: {
            navigation.requestActiveByInteraction()

            prv.selectColor()
        }
    }

    states: [
        State {
            name: "HOVERED"
            when: !prv.isAtelier && clickableArea.containsMouse && !clickableArea.pressed

            PropertyChanges { target: root; border.color: ui.theme.accentColor }
        },

        State {
            name: "PRESSED"
            when: !prv.isAtelier && clickableArea.pressed

            PropertyChanges { target: root; border.color: ui.theme.fontPrimaryColor }
        }
    ]
}

