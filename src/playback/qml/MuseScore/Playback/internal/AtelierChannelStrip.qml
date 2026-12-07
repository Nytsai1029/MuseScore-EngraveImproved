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
import QtQuick.Layouts

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Playback 1.0
import MuseScore.Atelier 1.0

//! NOTE: Cohesive vertical Logic Pro × macOS Tahoe 26 studio channel strip card.
//! Strictly non-blurred vibrancy fill (zero glass-on-glass) with collapsible Sound/FX/Aux rack,
//! vector Pan dial, GPU fader + stereo peak-hold meter, tabular dB pill, illuminated blue M / amber S,
//! and sleek 3px semantic bottom accent bar.
Item {
    id: root

    property QtObject channelItem: null
    property bool isMaster: false

    property bool soundVisible: true
    property bool fxVisible: true
    property bool auxVisible: true
    property int visibleAuxSlotCount: 0
    property bool balanceVisible: true
    property bool volumeVisible: true
    property bool faderVisible: true
    property bool muteAndSoloVisible: true
    property bool titleVisible: true
    property bool needReadChannelName: false

    signal navigateControlIndexChanged(var index)

    readonly property int channelType: root.channelItem ? root.channelItem.type : MixerChannelItem.Unknown
    readonly property bool isOutputOnly: root.channelItem ? root.channelItem.outputOnly : false
    readonly property bool isMuted: root.channelItem ? root.channelItem.muted : false
    readonly property bool isForceMuted: root.channelItem ? root.channelItem.forceMute : false
    readonly property bool isSolo: root.channelItem ? root.channelItem.solo : false
    readonly property string channelTitle: root.channelItem ? root.channelItem.title : ""

    readonly property bool showSoloButton: root.channelType !== MixerChannelItem.Master
                                           && root.channelType !== MixerChannelItem.Metronome
    readonly property bool muteButtonEnabled: !(root.isMuted && root.isForceMuted)
    readonly property bool soloButtonEnabled: root.channelType !== MixerChannelItem.Aux
                                              && (!root.isMuted || root.isForceMuted)

    readonly property bool showAuxArea: root.auxVisible && root.visibleAuxSlotCount > 0
    readonly property bool hasAnyRackSection: root.soundVisible || root.fxVisible || root.showAuxArea

    readonly property color masterAccent: AtStyle.dark ? "#FF5CA8" : "#D63384"
    readonly property color muteBlue: AtStyle.dark ? "#0A84FF" : "#007AFF"
    readonly property color soloAmber: AtStyle.dark ? "#F5A623" : "#E08E00"

    readonly property color stripAccent: {
        switch (root.channelType) {
        case MixerChannelItem.Master:
            return root.masterAccent
        case MixerChannelItem.Aux:
            return AtStyle.success
        case MixerChannelItem.Metronome:
            return AtStyle.dark ? "#8E95A6" : "#6B7280"
        case MixerChannelItem.SecondaryInstrument:
            return Utils.colorWithAlpha(AtStyle.accent, 0.55)
        case MixerChannelItem.PrimaryInstrument:
        default:
            return AtStyle.accent
        }
    }

    readonly property string channelPrefix: root.needReadChannelName ? (root.channelTitle + " ") : ""

    implicitWidth: root.isMaster ? 116 : 96
    width: implicitWidth

    // Non-blurred concentric vibrancy strip card
    Rectangle {
        id: cardBg

        anchors.fill: parent
        radius: 12

        gradient: Gradient {
            GradientStop {
                position: 0.0
                color: {
                    if (AtStyle.highContrastEffective) {
                        return AtStyle.dark ? "#14161C" : "#FFFFFF"
                    }
                    if (root.isMaster) {
                        return AtStyle.dark
                               ? Qt.rgba(255 / 255, 92 / 255, 168 / 255, 0.095)
                               : Qt.rgba(214 / 255, 51 / 255, 132 / 255, 0.065)
                    }
                    return AtStyle.dark
                           ? Qt.rgba(1, 1, 1, 0.058)
                           : Qt.rgba(1, 1, 1, 0.70)
                }
            }
            GradientStop {
                position: 1.0
                color: {
                    if (AtStyle.highContrastEffective) {
                        return AtStyle.dark ? "#0E1015" : "#F3F5F9"
                    }
                    if (root.isMaster) {
                        return AtStyle.dark
                               ? Qt.rgba(28 / 255, 30 / 255, 38 / 255, 0.44)
                               : Qt.rgba(248 / 255, 244 / 255, 248 / 255, 0.72)
                    }
                    return AtStyle.dark
                           ? Qt.rgba(1, 1, 1, 0.028)
                           : Qt.rgba(244 / 255, 246 / 255, 251 / 255, 0.52)
                }
            }
        }

        border.width: AtStyle.highContrastEffective ? 1.5 : 1
        border.color: {
            if (AtStyle.highContrastEffective) {
                return root.isSolo ? root.soloAmber : AtStyle.outerHairline
            }
            if (root.isSolo) {
                return Utils.colorWithAlpha(root.soloAmber, AtStyle.dark ? 0.52 : 0.48)
            }
            if (root.isMaster) {
                return Utils.colorWithAlpha(root.masterAccent, AtStyle.dark ? 0.30 : 0.26)
            }
            return AtStyle.dividerHairline
        }

        Behavior on border.color {
            enabled: !AtStyle.reduceMotion
            ColorAnimation { duration: AtStyle.motionFast }
        }

        // Top 1px inner specular highlight
        Rectangle {
            visible: !AtStyle.highContrastEffective
            anchors.top: parent.top
            anchors.topMargin: 1
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 8
            anchors.rightMargin: 8
            height: 1
            color: AtStyle.specularTop
            opacity: AtStyle.dark ? 0.30 : 0.78
        }
    }

    ColumnLayout {
        id: contentColumn

        anchors.fill: parent
        anchors.leftMargin: 6
        anchors.rightMargin: 6
        anchors.topMargin: 6
        anchors.bottomMargin: 5
        spacing: 5

        // ---------- 1. Collapsible Upper Rack (Sound / Audio FX / Aux Sends) ----------

        Column {
            id: rackSection

            Layout.fillWidth: true
            visible: root.hasAnyRackSection
            spacing: 4

            // Sound slot (or hardware bus badge for Master / Aux to preserve horizontal row alignment)
            Item {
                width: parent.width
                height: 22
                visible: root.soundVisible

                Loader {
                    anchors.fill: parent
                    active: root.soundVisible && !root.isOutputOnly

                    sourceComponent: AtelierRackSlot {
                        slotKind: "sound"
                        resourceItemModel: root.channelItem ? root.channelItem.inputResourceItem : null
                        navigationPanel: root.channelItem ? root.channelItem.panel : null
                        navigationRowStart: 1
                        navigationName: "Sound"
                        accessibleName: root.channelPrefix + qsTrc("playback", "Sound")

                        onTitleClicked: {
                            if (root.channelItem && root.channelItem.inputResourceItem) {
                                root.channelItem.inputResourceItem.requestToLaunchNativeEditorView()
                            }
                        }

                        onNavigateControlIndexChanged: function(index) {
                            root.navigateControlIndexChanged(index)
                        }
                    }
                }

                Rectangle {
                    anchors.fill: parent
                    visible: root.isOutputOnly
                    radius: 6
                    color: root.isMaster
                           ? Utils.colorWithAlpha(root.masterAccent, AtStyle.dark ? 0.14 : 0.10)
                           : AtStyle.controlNormal
                    border.width: 1
                    border.color: root.isMaster
                                  ? Utils.colorWithAlpha(root.masterAccent, AtStyle.dark ? 0.30 : 0.24)
                                  : AtStyle.dividerHairline

                    StyledTextLabel {
                        anchors.fill: parent
                        anchors.leftMargin: 4
                        anchors.rightMargin: 4
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideRight
                        font: AtStyle.font(10, Font.DemiBold)
                        color: root.isMaster ? root.masterAccent : AtStyle.text3
                        text: root.isMaster
                              ? qsTrc("playback", "Stereo Out")
                              : qsTrc("playback", "Aux Bus")
                    }
                }
            }

            // Audio FX slots (1..4)
            Column {
                width: parent.width
                visible: root.fxVisible
                spacing: 3

                Repeater {
                    model: root.fxVisible && root.channelItem ? root.channelItem.outputResourceItemList : []

                    delegate: AtelierRackSlot {
                        required property var modelData
                        required property int index

                        width: parent.width
                        slotKind: "fx"
                        resourceItemModel: modelData
                        navigationPanel: root.channelItem ? root.channelItem.panel : null
                        navigationRowStart: 100 + (index * 3)
                        navigationName: modelData ? modelData.id : ("Fx" + index)
                        accessibleName: root.channelPrefix + qsTrc("playback", "Audio FX")

                        onTurnedOn: {
                            if (modelData) {
                                modelData.isActive = true
                            }
                        }

                        onTurnedOff: {
                            if (modelData) {
                                modelData.isActive = false
                            }
                        }

                        onTitleClicked: {
                            if (modelData) {
                                modelData.requestToLaunchNativeEditorView()
                            }
                        }

                        onNavigateControlIndexChanged: function(idx) {
                            root.navigateControlIndexChanged(idx)
                        }
                    }
                }
            }

            // Aux sends (reserves uniform height on Master / Aux so Pan & Faders align across the desk)
            Item {
                width: parent.width
                visible: root.showAuxArea
                height: root.visibleAuxSlotCount > 0
                        ? (root.visibleAuxSlotCount * 22 + Math.max(0, root.visibleAuxSlotCount - 1) * 3)
                        : 0

                Column {
                    width: parent.width
                    spacing: 3
                    visible: !root.isOutputOnly

                    Repeater {
                        model: root.showAuxArea && !root.isOutputOnly && root.channelItem
                               ? root.channelItem.auxSendItemList
                               : []

                        delegate: AtelierAuxSendBar {
                            required property var modelData
                            required property int index

                            width: parent.width
                            auxSendItemModel: modelData
                            navigationPanel: root.channelItem ? root.channelItem.panel : null
                            navigationRowStart: 200 + (index * 2)
                            accessibleName: root.channelPrefix + qsTrc("playback", "Aux sends")

                            onNavigateControlIndexChanged: function(idx) {
                                root.navigateControlIndexChanged(idx)
                            }
                        }
                    }
                }
            }

            // Rack-to-mixing-stage hairline divider
            Rectangle {
                width: parent.width
                height: 1
                color: AtStyle.dividerHairline
            }
        }

        // ---------- 2. Tactile Vector Pan Section ----------

        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 28
            visible: root.balanceVisible

            AtelierPanDial {
                anchors.centerIn: parent

                balance: root.channelItem ? root.channelItem.balance : 0
                accentColor: root.stripAccent
                muted: root.isMuted

                navigation.panel: root.channelItem ? root.channelItem.panel : null
                navigation.row: 300
                navigation.accessible.name: root.channelPrefix + qsTrc("playback", "Pan")
                navigation.onActiveChanged: {
                    if (navigation.active) {
                        root.navigateControlIndexChanged({ row: navigation.row, column: navigation.column })
                    }
                }

                onBalanceRequested: function(newBalance) {
                    if (root.channelItem) {
                        root.channelItem.balance = newBalance
                    }
                }
            }
        }

        // ---------- 3. Precision Studio Fader + GPU Stereo Peak-Hold Meter ----------

        Item {
            id: faderStage

            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 96
            Layout.preferredHeight: 130
            visible: root.faderVisible

            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                spacing: root.isMaster ? 8 : 6

                AtelierStudioFader {
                    id: fader

                    height: parent.height
                    volumeLevel: root.channelItem ? root.channelItem.volumeLevel : 0.0
                    stepSize: 1.0
                    muted: root.isMuted
                    isMaster: root.isMaster
                    accentColor: root.stripAccent

                    navigation.panel: root.channelItem ? root.channelItem.panel : null
                    navigation.row: 500
                    navigation.accessible.name: root.channelPrefix + qsTrc("playback", "Fader") + " " + readableVolumeLevel
                    navigation.onActiveChanged: {
                        if (navigation.active) {
                            root.navigateControlIndexChanged({ row: navigation.row, column: navigation.column })
                        }
                    }

                    onVolumeLevelMoved: function(level) {
                        if (root.channelItem) {
                            root.channelItem.volumeLevel = Math.round(level * 10) / 10
                        }
                    }

                    onIncreaseRequested: {
                        if (root.channelItem) {
                            root.channelItem.volumeLevel = Math.min(12.0, Math.round((root.channelItem.volumeLevel + stepSize) * 10) / 10)
                        }
                    }

                    onDecreaseRequested: {
                        if (root.channelItem) {
                            root.channelItem.volumeLevel = Math.max(-60.0, Math.round((root.channelItem.volumeLevel - stepSize) * 10) / 10)
                        }
                    }
                }

                AtelierStereoMeter {
                    id: stereoMeter

                    anchors.verticalCenter: parent.verticalCenter
                    height: Math.max(64, parent.height - 14)

                    leftPressure: root.channelItem ? root.channelItem.leftChannelPressure : -60.0
                    rightPressure: root.channelItem ? root.channelItem.rightChannelPressure : -60.0
                    muted: root.isMuted
                    barWidth: root.isMaster ? 7 : 5
                    barGap: 2
                    showScale: root.isMaster
                }
            }
        }

        // ---------- 4. Integrated Live Tabular dB Pill ----------

        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 20
            visible: root.volumeVisible

            AtelierDbReadout {
                anchors.centerIn: parent
                width: Math.min(parent.width - 4, root.isMaster ? 76 : 68)
                height: 20

                volumeLevel: root.channelItem ? root.channelItem.volumeLevel : 0.0
                highlighted: fader.dragging
                muted: root.isMuted
                accentColor: root.stripAccent

                navigation.panel: root.channelItem ? root.channelItem.panel : null
                navigation.row: 400
                navigation.accessible.name: root.channelPrefix + qsTrc("playback", "Volume")
                navigation.onActiveChanged: {
                    if (navigation.active) {
                        root.navigateControlIndexChanged({ row: navigation.row, column: navigation.column })
                    }
                }

                onVolumeCommitted: function(newVolume) {
                    if (root.channelItem) {
                        root.channelItem.volumeLevel = newVolume
                    }
                }
            }
        }

        // ---------- 5. Illuminated Console Keys (Cool Blue M / Logic Amber S) ----------

        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 22
            visible: root.muteAndSoloVisible

            Row {
                anchors.centerIn: parent
                spacing: 4

                // Mute (M) key
                Item {
                    id: muteKey

                    width: root.showSoloButton ? 38 : 54
                    height: 22

                    readonly property bool activeDirect: root.isMuted && !root.isForceMuted
                    readonly property bool activeForced: root.isMuted && root.isForceMuted

                    NavigationControl {
                        id: muteNav

                        name: "MuteButton"
                        panel: root.channelItem ? root.channelItem.panel : null
                        row: 600
                        enabled: root.enabled && root.visible && root.muteButtonEnabled

                        accessible.role: MUAccessible.CheckBox
                        accessible.checked: root.isMuted
                        accessible.name: root.channelPrefix + qsTrc("playback", "Mute")
                        accessible.visualItem: muteKey

                        onActiveChanged: {
                            if (active) {
                                root.navigateControlIndexChanged({ row: row, column: column })
                            }
                        }

                        onTriggered: {
                            if (root.channelItem && root.muteButtonEnabled) {
                                root.channelItem.muted = !root.channelItem.muted
                            }
                        }
                    }

                    Rectangle {
                        anchors.fill: parent
                        radius: 6
                        scale: muteMouse.pressed && root.muteButtonEnabled && !AtStyle.reduceMotion ? 0.96 : 1.0

                        color: {
                            if (muteKey.activeDirect) {
                                return muteMouse.pressed ? Qt.darker(root.muteBlue, 1.12) : root.muteBlue
                            }
                            if (muteKey.activeForced) {
                                return Utils.colorWithAlpha(root.muteBlue, AtStyle.dark ? 0.18 : 0.12)
                            }
                            if (muteMouse.pressed) {
                                return AtStyle.controlPressed
                            }
                            return muteMouse.containsMouse ? AtStyle.controlHover : AtStyle.controlNormal
                        }

                        border.width: 1
                        border.color: {
                            if (muteKey.activeDirect) {
                                return AtStyle.highContrastEffective
                                       ? "#FFFFFF"
                                       : Qt.rgba(1, 1, 1, AtStyle.dark ? 0.24 : 0.28)
                            }
                            if (muteKey.activeForced) {
                                return Utils.colorWithAlpha(root.muteBlue, AtStyle.dark ? 0.50 : 0.44)
                            }
                            return AtStyle.highContrastEffective ? AtStyle.outerHairline : AtStyle.dividerHairline
                        }

                        Behavior on color {
                            enabled: !AtStyle.reduceMotion
                            ColorAnimation { duration: AtStyle.motionFast }
                        }

                        Behavior on scale {
                            enabled: !AtStyle.reduceMotion
                            NumberAnimation { duration: AtStyle.motionFast; easing.type: Easing.OutCubic }
                        }

                        Rectangle {
                            visible: muteKey.activeDirect && !AtStyle.highContrastEffective
                            anchors.top: parent.top
                            anchors.topMargin: 1
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.leftMargin: 4
                            anchors.rightMargin: 4
                            height: 1
                            color: Qt.rgba(1, 1, 1, 0.32)
                        }

                        NavigationFocusBorder {
                            navigationCtrl: muteNav
                            border.color: AtStyle.focusRing
                            border.width: AtStyle.highContrastEffective ? 2.5 : 2
                        }
                    }

                    StyledTextLabel {
                        anchors.centerIn: parent
                        font: AtStyle.font(11, Font.Bold)
                        color: muteKey.activeDirect
                               ? "#FFFFFF"
                               : (muteKey.activeForced
                                  ? (AtStyle.dark ? "#6CB4FF" : "#005EC4")
                                  : AtStyle.text2)
                        opacity: root.muteButtonEnabled || muteKey.activeForced ? 1.0 : ui.theme.itemOpacityDisabled
                        text: "M"
                    }

                    MouseArea {
                        id: muteMouse

                        anchors.fill: parent
                        enabled: root.muteButtonEnabled
                        hoverEnabled: true
                        cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor

                        onClicked: {
                            muteNav.requestActiveByInteraction()
                            if (root.channelItem) {
                                root.channelItem.muted = !root.channelItem.muted
                            }
                        }

                        onContainsMouseChanged: {
                            if (containsMouse) {
                                ui.tooltip.show(muteKey, qsTrc("playback", "Mute"))
                            } else {
                                ui.tooltip.hide(muteKey)
                            }
                        }
                    }
                }

                // Solo (S) key — warm Logic amber when active
                Item {
                    id: soloKey

                    visible: root.showSoloButton
                    width: 38
                    height: 22
                    opacity: root.soloButtonEnabled ? 1.0 : ui.theme.itemOpacityDisabled

                    NavigationControl {
                        id: soloNav

                        name: "SoloButton"
                        panel: root.channelItem ? root.channelItem.panel : null
                        row: 601
                        enabled: root.enabled && root.visible && root.showSoloButton && root.soloButtonEnabled

                        accessible.role: MUAccessible.CheckBox
                        accessible.checked: root.isSolo
                        accessible.name: root.channelPrefix + qsTrc("playback", "Solo")
                        accessible.visualItem: soloKey

                        onActiveChanged: {
                            if (active) {
                                root.navigateControlIndexChanged({ row: row, column: column })
                            }
                        }

                        onTriggered: {
                            if (root.channelItem && root.soloButtonEnabled) {
                                root.channelItem.solo = !root.channelItem.solo
                            }
                        }
                    }

                    Rectangle {
                        anchors.fill: parent
                        radius: 6
                        scale: soloMouse.pressed && root.soloButtonEnabled && !AtStyle.reduceMotion ? 0.96 : 1.0

                        color: {
                            if (root.isSolo) {
                                return soloMouse.pressed ? Qt.darker(root.soloAmber, 1.10) : root.soloAmber
                            }
                            if (soloMouse.pressed) {
                                return AtStyle.controlPressed
                            }
                            return soloMouse.containsMouse ? AtStyle.controlHover : AtStyle.controlNormal
                        }

                        border.width: 1
                        border.color: {
                            if (root.isSolo) {
                                return AtStyle.highContrastEffective
                                       ? "#000000"
                                       : Qt.rgba(1, 1, 1, AtStyle.dark ? 0.28 : 0.24)
                            }
                            return AtStyle.highContrastEffective ? AtStyle.outerHairline : AtStyle.dividerHairline
                        }

                        Behavior on color {
                            enabled: !AtStyle.reduceMotion
                            ColorAnimation { duration: AtStyle.motionFast }
                        }

                        Behavior on scale {
                            enabled: !AtStyle.reduceMotion
                            NumberAnimation { duration: AtStyle.motionFast; easing.type: Easing.OutCubic }
                        }

                        Rectangle {
                            visible: root.isSolo && !AtStyle.highContrastEffective
                            anchors.top: parent.top
                            anchors.topMargin: 1
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.leftMargin: 4
                            anchors.rightMargin: 4
                            height: 1
                            color: Qt.rgba(1, 1, 1, 0.42)
                        }

                        NavigationFocusBorder {
                            navigationCtrl: soloNav
                            border.color: AtStyle.focusRing
                            border.width: AtStyle.highContrastEffective ? 2.5 : 2
                        }
                    }

                    StyledTextLabel {
                        anchors.centerIn: parent
                        font: AtStyle.font(11, Font.Bold)
                        // High-contrast ink on warm Logic amber (> 8.5:1 WCAG AAA)
                        color: root.isSolo ? "#141519" : AtStyle.text2
                        text: "S"
                    }

                    MouseArea {
                        id: soloMouse

                        anchors.fill: parent
                        enabled: root.soloButtonEnabled
                        hoverEnabled: true
                        cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor

                        onClicked: {
                            soloNav.requestActiveByInteraction()
                            if (root.channelItem) {
                                root.channelItem.solo = !root.channelItem.solo
                            }
                        }

                        onContainsMouseChanged: {
                            if (containsMouse) {
                                ui.tooltip.show(soloKey, qsTrc("playback", "Solo"))
                            } else {
                                ui.tooltip.hide(soloKey)
                            }
                        }
                    }
                }
            }
        }

        // ---------- 6. Channel Name & Sleek 3px Semantic Accent Bar ----------

        Item {
            id: titleFooter

            Layout.fillWidth: true
            Layout.preferredHeight: 24
            visible: root.titleVisible

            StyledTextLabel {
                id: nameLabel

                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: 2
                anchors.rightMargin: 2
                height: 17

                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight

                font: AtStyle.font(11, Font.DemiBold)
                color: root.isMuted && !root.isMaster ? AtStyle.text2 : AtStyle.text
                text: root.channelTitle
            }

            // Sleek architectural 3px bottom accent bar
            Rectangle {
                anchors.bottom: parent.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: 8
                anchors.rightMargin: 8
                height: 3
                radius: 1.5
                color: root.stripAccent
                opacity: root.isMuted && !root.isMaster ? 0.42 : 0.92
            }

            MouseArea {
                anchors.fill: parent
                hoverEnabled: true
                acceptedButtons: Qt.NoButton

                onContainsMouseChanged: {
                    if (containsMouse && nameLabel.truncated) {
                        ui.tooltip.show(titleFooter, root.channelTitle)
                    } else {
                        ui.tooltip.hide(titleFooter)
                    }
                }
            }
        }
    }
}
