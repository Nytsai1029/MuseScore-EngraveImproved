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
import QtQuick

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0

//! NOTE: Pure GPU studio channel fader with piecewise dB taper (-60..-12 / -12..+12, unity 0 dB at 75%),
//! etched reference ticks, sculpted metallic/glass cap, Shift fine precision, and double-click/Alt reset.
Item {
    id: root

    property real volumeLevel: 0.0
    property real from: -60.0
    property real to: 12.0
    property real stepSize: 1.0

    property bool muted: false
    property bool isMaster: false
    property color accentColor: AtStyle.accent

    property alias navigation: navCtrl

    readonly property bool dragging: dragArea.isDragging
    readonly property real readableVolumeLevel: Math.round(root.volumeLevel * 10) / 10

    signal volumeLevelMoved(real level)
    signal increaseRequested()
    signal decreaseRequested()

    implicitWidth: 38
    implicitHeight: 132

    QtObject {
        id: prv

        readonly property int capWidth: 20
        readonly property int capHeight: 28
        readonly property int trackWidth: 4
        readonly property real travel: Math.max(1, root.height - capHeight)

        readonly property real normValue: dbToNorm(root.volumeLevel)
        readonly property real capCenterY: (capHeight / 2) + (1.0 - normValue) * travel

        readonly property var tickMarks: [
            { norm: 1.000, unity: false }, // +12 dB
            { norm: 0.875, unity: false }, //  +6 dB
            { norm: 0.750, unity: true  }, //   0 dB (unity)
            { norm: 0.625, unity: false }, //  -6 dB
            { norm: 0.500, unity: false }, // -12 dB
            { norm: 0.375, unity: false }, // -24 dB
            { norm: 0.250, unity: false }, // -36 dB
            { norm: 0.000, unity: false }  // -inf
        ]

        function dbToNorm(db) {
            var clamped = Math.max(root.from, Math.min(root.to, db))
            if (clamped >= -12.0) {
                return 0.5 + ((clamped + 12.0) / 24.0) * 0.5
            }
            return ((clamped + 60.0) / 48.0) * 0.5
        }

        function normToDb(norm) {
            var clamped = Math.max(0.0, Math.min(1.0, norm))
            var db = clamped >= 0.5
                     ? (-12.0 + ((clamped - 0.5) / 0.5) * 24.0)
                     : (-60.0 + (clamped / 0.5) * 48.0)
            return Math.round(db * 10) / 10
        }
    }

    NavigationControl {
        id: navCtrl

        name: root.objectName !== "" ? root.objectName : "AtelierStudioFader"
        enabled: root.enabled && root.visible

        accessible.role: MUAccessible.Range
        accessible.visualItem: root
        accessible.value: root.readableVolumeLevel
        accessible.minimumValue: root.from
        accessible.maximumValue: root.to
        accessible.stepSize: root.stepSize

        onNavigationEvent: function(event) {
            switch (event.type) {
            case NavigationEvent.Left:
            case NavigationEvent.Down:
                root.decreaseRequested()
                event.accepted = true
                break
            case NavigationEvent.Right:
            case NavigationEvent.Up:
                root.increaseRequested()
                event.accepted = true
                break
            }
        }
    }

    // Symmetrical etched studio tick ladder (pure GPU rectangles, zero Canvas)
    Repeater {
        model: prv.tickMarks

        delegate: Item {
            required property var modelData

            readonly property int tickWidth: modelData.unity ? 7 : 4
            readonly property int tickHeight: modelData.unity ? 2 : 1
            readonly property color tickColor: {
                if (modelData.unity) {
                    if (AtStyle.highContrastEffective) {
                        return AtStyle.text
                    }
                    return AtStyle.dark ? Qt.rgba(1, 1, 1, 0.44) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.36)
                }
                return AtStyle.dark ? Qt.rgba(1, 1, 1, 0.16) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.14)
            }

            x: 0
            y: Math.round((prv.capHeight / 2) + (1.0 - modelData.norm) * prv.travel - tickHeight / 2)
            width: root.width
            height: tickHeight

            Rectangle {
                x: Math.round(root.width / 2 - prv.trackWidth / 2 - 3 - parent.tickWidth)
                width: parent.tickWidth
                height: parent.tickHeight
                radius: height > 1 ? 1 : 0
                color: parent.tickColor
            }

            Rectangle {
                x: Math.round(root.width / 2 + prv.trackWidth / 2 + 3)
                width: parent.tickWidth
                height: parent.tickHeight
                radius: height > 1 ? 1 : 0
                color: parent.tickColor
            }
        }
    }

    // Recessed hardware fader trough
    Rectangle {
        id: trough

        x: Math.round((root.width - prv.trackWidth) / 2)
        y: Math.round(prv.capHeight / 2)
        width: prv.trackWidth
        height: Math.max(1, root.height - prv.capHeight)
        radius: prv.trackWidth / 2

        color: AtStyle.highContrastEffective
               ? (AtStyle.dark ? "#0A0B0E" : "#C4CAD6")
               : (AtStyle.dark ? Qt.rgba(0, 0, 0, 0.52) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.16))
        border.width: AtStyle.highContrastEffective ? 1 : 0
        border.color: AtStyle.outerHairline

        // Subtle lower-right recessed bevel catchlight
        Rectangle {
            visible: !AtStyle.highContrastEffective
            x: parent.width
            y: 1
            width: 1
            height: Math.max(0, parent.height - 2)
            color: AtStyle.dark ? Qt.rgba(1, 1, 1, 0.07) : Qt.rgba(1, 1, 1, 0.78)
        }

        // Active gain fill from bottom up to fader position
        Rectangle {
            x: 0
            anchors.bottom: parent.bottom
            width: parent.width
            height: Math.max(0, Math.min(parent.height, Math.round(prv.normValue * parent.height)))
            radius: parent.radius
            color: Utils.colorWithAlpha(root.accentColor,
                                        root.muted ? 0.18 : (AtStyle.dark ? 0.52 : 0.36))
        }
    }

    // Sculpted anodized / metallic studio fader cap
    Item {
        id: capContainer

        x: Math.round((root.width - prv.capWidth) / 2)
        y: Math.round(prv.capCenterY - prv.capHeight / 2)
        width: prv.capWidth
        height: prv.capHeight

        StyledRectangularShadow {
            anchors.fill: capBody
            visible: !AtStyle.highContrastEffective
            blur: 6
            offset: Qt.vector2d(0, 2)
            radius: capBody.radius
            color: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.52) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.22)
        }

        Rectangle {
            id: capBody

            anchors.fill: parent
            radius: 5

            gradient: Gradient {
                GradientStop {
                    position: 0.00
                    color: {
                        if (AtStyle.highContrastEffective) {
                            return AtStyle.dark ? "#F4F6FA" : "#FFFFFF"
                        }
                        if (AtStyle.dark) {
                            return dragArea.isDragging || dragArea.containsMouse ? "#686E7E" : "#5B606E"
                        }
                        return "#FFFFFF"
                    }
                }
                GradientStop {
                    position: 0.48
                    color: {
                        if (AtStyle.highContrastEffective) {
                            return AtStyle.dark ? "#D9DEE8" : "#EDF0F5"
                        }
                        if (AtStyle.dark) {
                            return dragArea.isDragging || dragArea.containsMouse ? "#424754" : "#383C47"
                        }
                        return dragArea.isDragging || dragArea.containsMouse ? "#F0F3F9" : "#E8EDF5"
                    }
                }
                GradientStop {
                    position: 0.52
                    color: {
                        if (AtStyle.highContrastEffective) {
                            return AtStyle.dark ? "#CFD5E0" : "#E5E9F0"
                        }
                        if (AtStyle.dark) {
                            return dragArea.isDragging || dragArea.containsMouse ? "#3C414D" : "#333741"
                        }
                        return dragArea.isDragging || dragArea.containsMouse ? "#E9EEF6" : "#E2E7F0"
                    }
                }
                GradientStop {
                    position: 1.00
                    color: {
                        if (AtStyle.highContrastEffective) {
                            return AtStyle.dark ? "#E4E8F0" : "#FFFFFF"
                        }
                        if (AtStyle.dark) {
                            return dragArea.isDragging || dragArea.containsMouse ? "#565C6B" : "#4C515E"
                        }
                        return "#F7F9FC"
                    }
                }
            }

            border.width: dragArea.isDragging || AtStyle.highContrastEffective ? 1.5 : 1
            border.color: {
                if (dragArea.isDragging) {
                    return root.accentColor
                }
                if (AtStyle.highContrastEffective) {
                    return AtStyle.dark ? "#FFFFFF" : "#000000"
                }
                return AtStyle.dark ? Qt.rgba(0, 0, 0, 0.65) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.24)
            }

            // Top inner specular highlight
            Rectangle {
                visible: !AtStyle.highContrastEffective
                anchors.top: parent.top
                anchors.topMargin: 1
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: 3
                anchors.rightMargin: 3
                height: 1
                color: AtStyle.dark ? Qt.rgba(1, 1, 1, 0.24) : Qt.rgba(1, 1, 1, 0.95)
            }

            // Subtle upper & lower grip grooves
            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 7
                width: parent.width - 8
                height: 1
                color: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.28) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.12)
            }

            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 7
                width: parent.width - 8
                height: 1
                color: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.28) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.12)
            }

            // Precision center indicator hairline
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: 3
                anchors.rightMargin: 3
                height: 2
                radius: 1
                color: {
                    if (root.muted) {
                        return AtStyle.text3
                    }
                    if (dragArea.isDragging || root.isMaster) {
                        return root.accentColor
                    }
                    return AtStyle.dark ? "#F2F4F8" : "#1D212A"
                }
            }
        }
    }

    NavigationFocusBorder {
        navigationCtrl: navCtrl
        drawOutsideParent: false
        radius: 6
    }

    MouseArea {
        id: dragArea

        anchors.fill: parent
        hoverEnabled: true
        preventStealing: true
        cursorShape: isDragging ? Qt.ClosedHandCursor : Qt.PointingHandCursor

        property bool isDragging: false
        property real lastMouseY: 0.0
        property real currentDragNorm: 0.0
        property bool altResetConsumed: false

        onPressed: function(mouse) {
            navCtrl.requestActiveByInteraction()

            if (mouse.modifiers & Qt.AltModifier) {
                altResetConsumed = true
                isDragging = false
                root.volumeLevelMoved(0.0)
                return
            }

            altResetConsumed = false
            isDragging = true
            lastMouseY = mouse.y

            var hitCap = Math.abs(mouse.y - prv.capCenterY) <= (prv.capHeight / 2 + 3)
            if (hitCap) {
                currentDragNorm = prv.normValue
            } else {
                var clickedNorm = 1.0 - ((mouse.y - prv.capHeight / 2) / prv.travel)
                currentDragNorm = Math.max(0.0, Math.min(1.0, clickedNorm))
                root.volumeLevelMoved(prv.normToDb(currentDragNorm))
            }
        }

        onPositionChanged: function(mouse) {
            if (!isDragging || altResetConsumed) {
                return
            }

            var dy = mouse.y - lastMouseY
            lastMouseY = mouse.y

            var factor = (mouse.modifiers & Qt.ShiftModifier) ? 0.25 : 1.0
            currentDragNorm = Math.max(0.0, Math.min(1.0, currentDragNorm - (dy / prv.travel) * factor))
            root.volumeLevelMoved(prv.normToDb(currentDragNorm))
        }

        onReleased: {
            isDragging = false
            altResetConsumed = false
        }

        onCanceled: {
            isDragging = false
            altResetConsumed = false
        }

        onDoubleClicked: {
            isDragging = false
            root.volumeLevelMoved(0.0)
        }
    }
}
