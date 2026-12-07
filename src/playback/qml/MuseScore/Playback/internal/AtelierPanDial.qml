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
import QtQuick.Shapes
import QtQuick.Window

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0

//! NOTE: Tactile center-detented stereo Pan control (QtQuick.Shapes bi-directional arc + sculpted cap +
//! compact inline tabular C/L/R readout). Zero Canvas; CurveRenderer on GPU, GeometryRenderer on Software.
FocusScope {
    id: root

    property int balance: 0 // -100..100
    property color accentColor: AtStyle.accent
    property bool muted: false

    property alias navigation: navCtrl

    signal balanceRequested(int newBalance)

    implicitWidth: 74
    implicitHeight: 28

    property bool editing: false

    function formatBalance(val) {
        if (val === 0) {
            return "C"
        }
        return (val < 0 ? "L" : "R") + Math.abs(val)
    }

    function beginEdit() {
        editInput.text = String(root.balance)
        root.editing = true
        editInput.forceActiveFocus()
        editInput.selectAll()
    }

    function commitEdit() {
        if (!root.editing) {
            return
        }
        root.editing = false
        var raw = String(editInput.text).trim().toUpperCase()
        var parsed = NaN

        if (raw === "C" || raw === "0") {
            parsed = 0
        } else if (raw.indexOf("L") === 0) {
            var leftVal = Number(raw.substring(1))
            if (!isNaN(leftVal)) {
                parsed = -Math.abs(leftVal)
            }
        } else if (raw.indexOf("R") === 0) {
            var rightVal = Number(raw.substring(1))
            if (!isNaN(rightVal)) {
                parsed = Math.abs(rightVal)
            }
        } else {
            parsed = Number(raw)
        }

        if (!isNaN(parsed)) {
            var clamped = Math.max(-100, Math.min(100, Math.round(parsed)))
            root.balanceRequested(clamped)
        }

        editInput.focus = false
    }

    function cancelEdit() {
        root.editing = false
        editInput.focus = false
    }

    NavigationControl {
        id: navCtrl

        name: root.objectName !== "" ? root.objectName : "AtelierPanDial"
        enabled: root.enabled && root.visible

        accessible.role: MUAccessible.Range
        accessible.visualItem: root
        accessible.value: root.balance
        accessible.minimumValue: -100
        accessible.maximumValue: 100
        accessible.stepSize: 1

        onNavigationEvent: function(event) {
            switch (event.type) {
            case NavigationEvent.Left:
            case NavigationEvent.Down:
                root.balanceRequested(Math.max(-100, root.balance - 1))
                event.accepted = true
                break
            case NavigationEvent.Right:
            case NavigationEvent.Up:
                root.balanceRequested(Math.min(100, root.balance + 1))
                event.accepted = true
                break
            }
        }
    }

    Row {
        anchors.centerIn: parent
        spacing: 6

        // 26x26 rotary dial with bi-directional vector arc
        Item {
            id: dialItem

            width: 26
            height: 26
            anchors.verticalCenter: parent.verticalCenter

            //! NOTE: fixed 26x26 Shape coordinates prevent QQuickShape implicitSize feedback loops
            Shape {
                width: 26
                height: 26
                smooth: true
                antialiasing: true
                preferredRendererType: (ui.isEffectsAllowed && GraphicsInfo.api !== GraphicsInfo.Software)
                                       ? Shape.CurveRenderer
                                       : Shape.GeometryRenderer

                ShapePath {
                    fillColor: "transparent"
                    strokeColor: AtStyle.highContrastEffective
                                 ? AtStyle.outerHairline
                                 : (AtStyle.dark ? Qt.rgba(1, 1, 1, 0.14) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.14))
                    strokeWidth: 2.5
                    capStyle: ShapePath.RoundCap

                    PathAngleArc {
                        centerX: 13
                        centerY: 13
                        radiusX: 11
                        radiusY: 11
                        startAngle: 135
                        sweepAngle: 270
                    }
                }

                ShapePath {
                    fillColor: "transparent"
                    strokeColor: root.balance === 0
                                 ? "transparent"
                                 : (root.muted ? AtStyle.text3 : root.accentColor)
                    strokeWidth: 2.5
                    capStyle: ShapePath.RoundCap

                    PathAngleArc {
                        centerX: 13
                        centerY: 13
                        radiusX: 11
                        radiusY: 11
                        startAngle: -90
                        sweepAngle: (root.balance / 100.0) * 135.0
                    }
                }
            }

            // 12-o'clock center detent pip
            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 0
                width: 2
                height: 3
                radius: 1
                color: root.balance === 0
                       ? (AtStyle.dark ? Qt.rgba(1, 1, 1, 0.45) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.35))
                       : (AtStyle.dark ? Qt.rgba(1, 1, 1, 0.18) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.16))
            }

            // Sculpted rotary cap
            Rectangle {
                anchors.centerIn: parent
                width: 16
                height: 16
                radius: 8

                gradient: Gradient {
                    GradientStop {
                        position: 0.0
                        color: AtStyle.dark
                               ? (dialMouseArea.isDragging || dialMouseArea.containsMouse ? "#525766" : "#444856")
                               : "#FFFFFF"
                    }
                    GradientStop {
                        position: 1.0
                        color: AtStyle.dark
                               ? (dialMouseArea.isDragging || dialMouseArea.containsMouse ? "#323640" : "#292C35")
                               : "#E5EAF2"
                    }
                }

                border.width: dialMouseArea.isDragging || AtStyle.highContrastEffective ? 1.5 : 1
                border.color: {
                    if (dialMouseArea.isDragging) {
                        return root.accentColor
                    }
                    if (AtStyle.highContrastEffective) {
                        return AtStyle.outerHairline
                    }
                    return AtStyle.dark ? Qt.rgba(0, 0, 0, 0.55) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.22)
                }

                // Rotated pointer needle
                Item {
                    anchors.fill: parent
                    rotation: (root.balance / 100.0) * 135.0

                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: 2
                        width: 2
                        height: 5
                        radius: 1
                        antialiasing: true
                        color: dialMouseArea.isDragging
                               ? root.accentColor
                               : (root.muted ? AtStyle.text3 : (AtStyle.dark ? "#F4F6FA" : "#1C2028"))
                    }
                }
            }

            NavigationFocusBorder {
                navigationCtrl: navCtrl
                radius: 13
            }

            MouseArea {
                id: dialMouseArea

                anchors.fill: parent
                hoverEnabled: true
                preventStealing: true
                cursorShape: isDragging ? Qt.SizeVerCursor : Qt.PointingHandCursor

                property bool isDragging: false
                property real lastMouseY: 0.0
                property real accumulator: 0.0
                property bool altResetConsumed: false

                onPressed: function(mouse) {
                    navCtrl.requestActiveByInteraction()

                    if (mouse.modifiers & Qt.AltModifier) {
                        altResetConsumed = true
                        isDragging = false
                        root.balanceRequested(0)
                        return
                    }

                    altResetConsumed = false
                    isDragging = true
                    lastMouseY = mouse.y
                    accumulator = root.balance
                }

                onPositionChanged: function(mouse) {
                    if (!isDragging || altResetConsumed) {
                        return
                    }

                    var dy = mouse.y - lastMouseY
                    lastMouseY = mouse.y

                    var fine = Boolean(mouse.modifiers & Qt.ShiftModifier)
                    var sensitivity = fine ? 0.25 : 1.25
                    accumulator = Math.max(-100.0, Math.min(100.0, accumulator - dy * sensitivity))

                    // Soft magnetic center detent when crossing 0 without Shift
                    var nextVal = (!fine && Math.abs(accumulator) <= 2.5) ? 0 : Math.round(accumulator)
                    if (nextVal !== root.balance) {
                        root.balanceRequested(nextVal)
                    }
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
                    root.balanceRequested(0)
                }
            }
        }

        // Inline compact tabular Pan readout pill (C / L24 / R18)
        Item {
            id: valuePill

            width: 40
            height: 20
            anchors.verticalCenter: parent.verticalCenter

            Rectangle {
                anchors.fill: parent
                radius: 5

                color: {
                    if (root.editing) {
                        return AtStyle.field
                    }
                    if (dialMouseArea.isDragging) {
                        return Utils.colorWithAlpha(root.accentColor, AtStyle.dark ? 0.22 : 0.14)
                    }
                    if (pillMouseArea.containsMouse) {
                        return AtStyle.controlHover
                    }
                    return AtStyle.controlNormal
                }

                border.width: 1
                border.color: {
                    if (root.editing || dialMouseArea.isDragging) {
                        return Utils.colorWithAlpha(root.accentColor, AtStyle.highContrastEffective ? 1.0 : 0.60)
                    }
                    return AtStyle.highContrastEffective ? AtStyle.outerHairline : AtStyle.dividerHairline
                }

                Behavior on color {
                    enabled: !AtStyle.reduceMotion
                    ColorAnimation { duration: AtStyle.motionFast }
                }
            }

            StyledTextLabel {
                anchors.fill: parent
                anchors.leftMargin: 2
                anchors.rightMargin: 2

                visible: !root.editing
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter

                font: AtStyle.tabularFont(10, dialMouseArea.isDragging ? Font.DemiBold : Font.Medium)
                color: root.muted ? AtStyle.text3
                                  : (root.balance === 0 ? AtStyle.text2 : AtStyle.text)
                text: root.formatBalance(root.balance)
            }

            TextInput {
                id: editInput

                anchors.fill: parent
                anchors.leftMargin: 3
                anchors.rightMargin: 3

                visible: root.editing
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                selectByMouse: true
                clip: true

                font: AtStyle.tabularFont(10, Font.Medium)
                color: AtStyle.text
                selectionColor: Utils.colorWithAlpha(root.accentColor, 0.35)
                selectedTextColor: AtStyle.text

                onAccepted: root.commitEdit()

                Keys.onEscapePressed: function(event) {
                    root.cancelEdit()
                    event.accepted = true
                }

                onActiveFocusChanged: {
                    if (!activeFocus && root.editing) {
                        root.commitEdit()
                    }
                }
            }

            Timer {
                id: singleClickEditTimer
                interval: 180
                repeat: false
                onTriggered: {
                    root.beginEdit()
                }
            }

            MouseArea {
                id: pillMouseArea

                anchors.fill: parent
                visible: !root.editing
                hoverEnabled: true
                cursorShape: Qt.IBeamCursor

                onClicked: function(mouse) {
                    navCtrl.requestActiveByInteraction()
                    if (mouse.modifiers & Qt.AltModifier) {
                        singleClickEditTimer.stop()
                        root.balanceRequested(0)
                        return
                    }
                    singleClickEditTimer.restart()
                }

                onDoubleClicked: {
                    singleClickEditTimer.stop()
                    root.cancelEdit()
                    root.balanceRequested(0)
                }
            }
        }
    }
}
