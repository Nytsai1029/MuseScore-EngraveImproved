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

        AtSpring {
            id: knobStretchSpring
            target: (switchMouseArea.pressed && root.enabled && !AtStyle.reduceMotion) ? 1.0 : 0.0
            preset: switchMouseArea.pressed ? AtStyle.springPress : AtStyle.springBouncy
        }

        AtSpring {
            id: knobXSpring
            target: root.checked ? (track.width - knob.targetWidth - 2) : 2
            preset: AtStyle.springSnappy
            epsilon: AtStyle.springPixelEpsilon
        }

        Loader {
            anchors.fill: knob

            active: ui.isEffectsAllowed && !AtStyle.highContrastEffective
            visible: active

            transform: Scale {
                origin.x: knob.width * 0.5
                origin.y: knob.height * 0.5
                yScale: 1.0 + 0.14 * knobStretchSpring.value
            }

            sourceComponent: StyledRectangularShadow {
                offset.x: 0
                offset.y: 0.75
                blur: 3.5
                radius: knob.radius
                color: Qt.rgba(0, 0, 0, 0.20)
            }
        }

        Rectangle {
            id: knob

            readonly property real baseDiameter: parent.height - 4
            readonly property real targetWidth: baseDiameter + (switchMouseArea.pressed && root.enabled && !AtStyle.reduceMotion ? 5 : 0)

            x: Math.max(1, Math.min(parent.width - width - 1, knobXSpring.value))
            y: 2
            width: baseDiameter + 5 * Math.max(0, knobStretchSpring.value)
            height: baseDiameter
            radius: baseDiameter / 2

            // Iconic iOS 26 switch: pressing inflates knob into a slight translucent liquid lens droplet
            readonly property real clearness: Math.max(0, Math.min(1, knobStretchSpring.value))
            readonly property bool isLens: AtStyle.useGpuGlass && AtStyle.glassBoldness > 0

            color: Qt.rgba(1, 1, 1, 1.0 - (knob.isLens ? 0.52 : 0.16) * knob.clearness)
            border.width: !knob.isLens && knob.clearness > 0.05 && !AtStyle.highContrastEffective ? 0.75 : 0
            border.color: Qt.rgba(1, 1, 1, 0.85 * Math.max(0, Math.min(1, knobStretchSpring.value)))

            transform: Scale {
                origin.x: knob.width * 0.5
                origin.y: knob.height * 0.5
                yScale: 1.0 + 0.14 * knobStretchSpring.value
            }

            AtCapsuleRim {
                anchors.fill: parent

                visible: knob.isLens && knob.clearness > 0.02
                opacity: knob.clearness

                thickness: 1.4
                colors: [ Qt.rgba(1, 1, 1, 1), Qt.rgba(1, 1, 1, 0.75), Qt.rgba(1, 1, 1, 0.25),
                          Qt.rgba(1, 1, 1, 0.60), Qt.rgba(1, 1, 1, 0.95) ]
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
