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

//! NOTE: Sleek 30px Atelier Console Header Strip with Compact/Rack mode switch,
//! granular Sound/FX/Aux visibility pills, Master quick level readout (pure GPU),
//! and overflow options menu exposing Playback setup & View controls.
Item {
    id: root

    property var contextMenuModel: null
    property QtObject masterChannelItem: null
    property NavigationSection navigationSection: null
    property int navigationOrder: 1

    implicitHeight: 30
    height: 30

    readonly property bool showRackChips: root.width >= 350
    readonly property bool showMasterQuickReadout: root.width >= 500 && Boolean(root.masterChannelItem)

    readonly property color masterAccent: AtStyle.dark ? "#FF5CA8" : "#D63384"
    readonly property color muteBlue: AtStyle.dark ? "#0A84FF" : "#007AFF"

    readonly property real masterLeftNorm: {
        if (!root.masterChannelItem || root.masterChannelItem.muted) {
            return 0.0
        }
        return Math.max(0.0, Math.min(1.0, (root.masterChannelItem.leftChannelPressure + 60.0) / 60.0))
    }

    readonly property real masterRightNorm: {
        if (!root.masterChannelItem || root.masterChannelItem.muted) {
            return 0.0
        }
        return Math.max(0.0, Math.min(1.0, (root.masterChannelItem.rightChannelPressure + 60.0) / 60.0))
    }

    readonly property bool masterClipping: Boolean(root.masterChannelItem)
                                           && !root.masterChannelItem.muted
                                           && (root.masterChannelItem.leftChannelPressure >= -0.1
                                               || root.masterChannelItem.rightChannelPressure >= -0.1)

    function formatMasterDb(db) {
        if (db <= -59.95) {
            return "-\u221E"
        }
        var rounded = Math.round(db * 10) / 10
        var prefix = rounded > 0.0 ? "+" : ""
        return prefix + rounded.toFixed(1) + " dB"
    }

    NavigationPanel {
        id: headerNavPanel
        name: "AtelierMixerHeaderPanel"
        section: root.navigationSection
        order: root.navigationOrder
        enabled: root.enabled && root.visible
        accessible.name: qsTrc("playback", "Mixer options")
    }

    component RackToggleChip: Item {
        id: chip

        property string text: ""
        property string toolTipText: ""
        property bool checked: false
        property int navOrder: 0
        property string navName: ""

        signal toggled()

        implicitWidth: chipLabel.implicitWidth + 16
        implicitHeight: 22
        width: implicitWidth
        height: 22

        NavigationControl {
            id: chipNav

            name: chip.navName
            panel: headerNavPanel
            row: 0
            order: chip.navOrder
            enabled: chip.enabled && chip.visible

            accessible.role: MUAccessible.CheckBox
            accessible.name: Boolean(chip.toolTipText) ? chip.toolTipText : chip.text
            accessible.checked: chip.checked
            accessible.visualItem: chip

            onTriggered: chip.toggled()
        }

        Rectangle {
            anchors.fill: parent
            radius: height / 2
            scale: chipMouse.pressed && !AtStyle.reduceMotion ? 0.96 : 1.0

            color: {
                if (chip.checked) {
                    return AtStyle.soft
                }
                if (chipMouse.pressed) {
                    return AtStyle.controlPressed
                }
                return chipMouse.containsMouse ? AtStyle.controlHover : AtStyle.controlNormal
            }

            border.width: 1
            border.color: {
                if (chip.checked) {
                    return AtStyle.highContrastEffective
                           ? AtStyle.accent
                           : Utils.colorWithAlpha(AtStyle.accent, AtStyle.dark ? 0.44 : 0.30)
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

            Behavior on scale {
                enabled: !AtStyle.reduceMotion
                NumberAnimation { duration: AtStyle.motionFast; easing.type: Easing.OutCubic }
            }

            NavigationFocusBorder {
                navigationCtrl: chipNav
                border.color: AtStyle.focusRing
                border.width: AtStyle.highContrastEffective ? 2.5 : 2
            }
        }

        StyledTextLabel {
            id: chipLabel

            anchors.centerIn: parent
            font: AtStyle.font(11, chip.checked ? Font.DemiBold : Font.Medium)
            color: chip.checked ? AtStyle.ink : AtStyle.text2
            text: chip.text
        }

        MouseArea {
            id: chipMouse

            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor

            onClicked: {
                chipNav.requestActiveByInteraction()
                chip.toggled()
            }

            onContainsMouseChanged: {
                if (containsMouse && Boolean(chip.toolTipText)) {
                    ui.tooltip.show(chip, chip.toolTipText)
                } else {
                    ui.tooltip.hide(chip)
                }
            }
        }
    }

    // Left controls: Compact/Rack mode switch + Sound / FX / Aux visibility chips
    Row {
        id: leftControls

        anchors.left: parent.left
        anchors.leftMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        spacing: 6

        AtSegmented {
            id: modeSwitch

            anchors.verticalCenter: parent.verticalCenter
            pill: true
            trackPadding: 2
            segmentHeight: 20
            segmentWidth: 0
            minSegmentWidth: 42
            segmentSpacing: 2
            fontSize: 11

            navigationPanel: headerNavPanel
            navigationRow: 0
            navigationOrderStart: 1
            navigationNamePrefix: "MixerMode"

            currentValue: root.contextMenuModel ? root.contextMenuModel.compactMode : false

            model: [
                { title: qsTrc("playback", "Compact"), value: true },
                { title: qsTrc("playback", "Rack"), value: false }
            ]

            onActivated: function(value) {
                if (root.contextMenuModel) {
                    root.contextMenuModel.setCompactMode(Boolean(value))
                }
            }
        }

        AtDivider {
            anchors.verticalCenter: parent.verticalCenter
            visible: root.showRackChips
            lineHeight: 14
            sideMargin: 2
        }

        Row {
            anchors.verticalCenter: parent.verticalCenter
            visible: root.showRackChips
            spacing: 4

            RackToggleChip {
                text: qsTrc("playback", "Sound")
                checked: root.contextMenuModel ? root.contextMenuModel.soundSectionVisible : false
                navOrder: 10
                navName: "ToggleSoundSection"

                onToggled: {
                    if (root.contextMenuModel) {
                        root.contextMenuModel.toggleSoundSection()
                    }
                }
            }

            RackToggleChip {
                text: qsTrc("playback", "Audio FX")
                checked: root.contextMenuModel ? root.contextMenuModel.audioFxSectionVisible : false
                navOrder: 11
                navName: "ToggleAudioFxSection"

                onToggled: {
                    if (root.contextMenuModel) {
                        root.contextMenuModel.toggleAudioFxSection()
                    }
                }
            }

            RackToggleChip {
                text: qsTrc("playback", "Aux")
                toolTipText: qsTrc("playback", "Aux sends")
                checked: root.contextMenuModel ? root.contextMenuModel.auxSendsSectionVisible : false
                navOrder: 12
                navName: "ToggleAuxSendsSection"

                onToggled: {
                    if (root.contextMenuModel) {
                        root.contextMenuModel.toggleAuxSendsSection()
                    }
                }
            }
        }
    }

    // Right controls: Master output quick readout pill + options menu (...)
    Row {
        id: rightControls

        anchors.right: parent.right
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        spacing: 6

        // Compact Master quick level pill (pure GPU mini stereo bar + tabular dB)
        Rectangle {
            id: masterPill

            anchors.verticalCenter: parent.verticalCenter
            visible: root.showMasterQuickReadout
            height: 22
            width: masterPillRow.implicitWidth + 16
            radius: 11

            color: AtStyle.controlNormal
            border.width: 1
            border.color: root.masterClipping
                          ? "#FF3B30"
                          : (AtStyle.highContrastEffective ? AtStyle.outerHairline : AtStyle.dividerHairline)

            Row {
                id: masterPillRow

                anchors.centerIn: parent
                spacing: 6

                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 6
                    height: 6
                    radius: 3
                    color: root.masterClipping ? "#FF3B30" : root.masterAccent
                }

                StyledTextLabel {
                    anchors.verticalCenter: parent.verticalCenter
                    font: AtStyle.font(11, Font.DemiBold)
                    color: AtStyle.text2
                    text: root.masterChannelItem ? root.masterChannelItem.title : ""
                }

                // Miniature GPU horizontal stereo meter (2 stacked 3px bars, zero Canvas)
                Column {
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 2

                    Repeater {
                        model: 2

                        delegate: Item {
                            required property int index
                            readonly property real channelNorm: index === 0 ? root.masterLeftNorm : root.masterRightNorm

                            width: 28
                            height: 3

                            Rectangle {
                                anchors.fill: parent
                                radius: 1.5
                                gradient: Gradient {
                                    orientation: Gradient.Horizontal
                                    GradientStop { position: 0.00; color: "#24A847" }
                                    GradientStop { position: 0.60; color: "#34C759" }
                                    GradientStop { position: 0.85; color: "#FFCC00" }
                                    GradientStop { position: 1.00; color: "#FF3B30" }
                                }
                            }

                            // Right reveal shutter
                            Rectangle {
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.bottom: parent.bottom
                                width: Math.max(0, Math.min(parent.width, Math.round((1.0 - channelNorm) * parent.width)))
                                radius: channelNorm < 0.02 ? 1.5 : 0
                                color: AtStyle.dark ? "#171920" : "#D3D8E3"
                            }
                        }
                    }
                }

                StyledTextLabel {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 44
                    horizontalAlignment: Text.AlignRight
                    font: AtStyle.tabularFont(10, Font.Medium)
                    color: {
                        if (!root.masterChannelItem) {
                            return AtStyle.text3
                        }
                        if (root.masterChannelItem.muted) {
                            return root.muteBlue
                        }
                        if (root.masterChannelItem.volumeLevel > 0.05) {
                            return AtStyle.warning
                        }
                        return AtStyle.text
                    }
                    text: {
                        if (!root.masterChannelItem) {
                            return ""
                        }
                        if (root.masterChannelItem.muted) {
                            return qsTrc("playback", "Mute")
                        }
                        return root.formatMasterDb(root.masterChannelItem.volumeLevel)
                    }
                }
            }

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                hoverEnabled: true

                onClicked: function(mouse) {
                    if (root.masterChannelItem && (mouse.modifiers & Qt.AltModifier)) {
                        root.masterChannelItem.volumeLevel = 0.0
                    }
                }

                onDoubleClicked: {
                    if (root.masterChannelItem) {
                        root.masterChannelItem.volumeLevel = 0.0
                    }
                }

                onContainsMouseChanged: {
                    if (containsMouse) {
                        ui.tooltip.show(masterPill, qsTrc("playback", "Reset to 0.0 dB"))
                    } else {
                        ui.tooltip.hide(masterPill)
                    }
                }
            }
        }

        // Context menu button (Playback setup + View options)
        AtToolButton {
            id: optionsButton

            anchors.verticalCenter: parent.verticalCenter
            pill: true
            width: 24
            height: 24

            shape: "dots"
            checked: optionsMenuLoader.isMenuOpened
            checkedStyle: "soft"
            toolTipTitle: qsTrc("playback", "Mixer options")

            navigation.name: "MixerOptionsMenu"
            navigation.panel: headerNavPanel
            navigation.row: 0
            navigation.order: 20

            onClicked: {
                if (root.contextMenuModel) {
                    optionsMenuLoader.toggleOpened(root.contextMenuModel.items)
                }
            }

            StyledMenuLoader {
                id: optionsMenuLoader

                onHandleMenuItem: function(itemId) {
                    if (root.contextMenuModel) {
                        root.contextMenuModel.handleMenuItem(itemId)
                    }
                }
            }
        }
    }

    // Bottom hairline divider
    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: AtStyle.dividerHairline
    }
}
