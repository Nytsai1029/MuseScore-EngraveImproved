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

//! NOTE: Compact live tabular dB readout pill below the fader.
//! Click to enter an exact dB value; double-click or Alt+Click resets to 0.0 dB.
FocusScope {
    id: root

    property real volumeLevel: 0.0
    property real minDb: -60.0
    property real maxDb: 12.0
    property bool highlighted: false
    property bool muted: false
    property color accentColor: AtStyle.accent

    property alias navigation: navCtrl

    signal volumeCommitted(real newVolume)

    implicitWidth: 66
    implicitHeight: 20

    property bool editing: false

    function formatDb(db) {
        if (db <= root.minDb + 0.05) {
            return "-\u221E"
        }
        var rounded = Math.round(db * 10) / 10
        var prefix = rounded > 0.0 ? "+" : ""
        return prefix + rounded.toFixed(1) + " dB"
    }

    function beginEdit() {
        var rounded = Math.round(root.volumeLevel * 10) / 10
        editInput.text = rounded.toFixed(1)
        root.editing = true
        editInput.forceActiveFocus()
        editInput.selectAll()
    }

    function commitEdit() {
        if (!root.editing) {
            return
        }
        root.editing = false
        var raw = String(editInput.text).trim().replace(",", ".")
        if (raw === "" || raw === "-inf" || raw === "-\u221E") {
            root.volumeCommitted(root.minDb)
        } else {
            var parsed = Number(raw)
            if (!isNaN(parsed)) {
                var clamped = Math.max(root.minDb, Math.min(root.maxDb, parsed))
                root.volumeCommitted(Math.round(clamped * 10) / 10)
            }
        }
        editInput.focus = false
    }

    function cancelEdit() {
        root.editing = false
        editInput.focus = false
    }

    NavigationControl {
        id: navCtrl

        name: root.objectName !== "" ? root.objectName : "AtelierDbReadout"
        enabled: root.enabled && root.visible

        accessible.role: MUAccessible.EditableText
        accessible.visualItem: root
        accessible.text: root.formatDb(root.volumeLevel)

        onTriggered: {
            root.beginEdit()
        }
    }

    Rectangle {
        id: bg

        anchors.fill: parent
        radius: 5

        color: {
            if (root.editing) {
                return AtStyle.field
            }
            if (root.highlighted) {
                return Utils.colorWithAlpha(root.accentColor, AtStyle.dark ? 0.22 : 0.14)
            }
            if (clickArea.containsMouse) {
                return AtStyle.controlHover
            }
            return AtStyle.controlNormal
        }

        border.width: 1
        border.color: {
            if (root.editing || root.highlighted) {
                return Utils.colorWithAlpha(root.accentColor, AtStyle.highContrastEffective ? 1.0 : 0.65)
            }
            return AtStyle.highContrastEffective ? AtStyle.outerHairline : AtStyle.dividerHairline
        }

        Behavior on color {
            enabled: !AtStyle.reduceMotion
            ColorAnimation { duration: AtStyle.motionFast }
        }

        Behavior on border.color {
            enabled: !AtStyle.reduceMotion
            ColorAnimation { duration: AtStyle.motionFast }
        }

        NavigationFocusBorder {
            navigationCtrl: navCtrl
            border.color: AtStyle.focusRing
            border.width: AtStyle.highContrastEffective ? 2.5 : 2
        }
    }

    StyledTextLabel {
        anchors.fill: parent
        anchors.leftMargin: 3
        anchors.rightMargin: 3

        visible: !root.editing
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter

        font: AtStyle.tabularFont(10, root.highlighted ? Font.DemiBold : Font.Medium)
        color: {
            if (root.muted) {
                return AtStyle.text3
            }
            if (root.volumeLevel > 0.05) {
                return AtStyle.warning
            }
            return root.highlighted ? AtStyle.text : AtStyle.text2
        }
        text: root.formatDb(root.volumeLevel)
    }

    TextInput {
        id: editInput

        anchors.fill: parent
        anchors.leftMargin: 4
        anchors.rightMargin: 4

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
        id: clickArea

        anchors.fill: parent
        visible: !root.editing
        hoverEnabled: true
        cursorShape: Qt.IBeamCursor

        onClicked: function(mouse) {
            navCtrl.requestActiveByInteraction()
            if (mouse.modifiers & Qt.AltModifier) {
                singleClickEditTimer.stop()
                root.volumeCommitted(0.0)
                return
            }
            singleClickEditTimer.restart()
        }

        onDoubleClicked: {
            singleClickEditTimer.stop()
            root.cancelEdit()
            root.volumeCommitted(0.0)
        }
    }
}
