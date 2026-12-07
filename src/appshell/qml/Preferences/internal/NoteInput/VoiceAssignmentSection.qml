/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2025 MuseScore Limited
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
import MuseScore.Atelier 1.0

import "../../internal"

BaseSection {
    id: root

    sectionKey: "voiceAssignment"
    property bool dynamicsApplyToAllVoices: false

    signal dynamicsApplyToAllVoicesChangeRequested(bool value)

    title: qsTrc("appshell/preferences", "Voice assignment")

    StyledTextLabel {
        width: parent.width
        text: qsTrc("appshell/preferences", "When entered, dynamics and hairpins should affect:")
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.WordWrap
        font: root.atelierStyle ? AtStyle.font(13, Font.Normal) : ui.theme.bodyFont
        color: root.atelierStyle ? AtStyle.text : ui.theme.fontPrimaryColor
    }

    // Legacy radio buttons (default / dorico skins)
    Loader {
        width: parent.width
        active: !root.atelierStyle
        visible: active

        sourceComponent: Column {
            width: parent.width
            spacing: root.rowSpacing

            RoundedRadioButton {
                width: parent.width

                text: qsTrc("appshell/preferences", "All voices on the instrument")

                navigation.name: "AllVoicesOnInstrumentBox"
                navigation.panel: root.navigation
                navigation.row: 0

                checked: root.dynamicsApplyToAllVoices

                onToggled: {
                    root.dynamicsApplyToAllVoicesChangeRequested(checked)
                }
            }

            RoundedRadioButton {
                width: parent.width

                text: qsTrc("appshell/preferences", "Only the voice they are applied to")

                navigation.name: "OnlyVoiceTheyAreAppliedToBox"
                navigation.panel: root.navigation
                navigation.row: 1

                checked: !root.dynamicsApplyToAllVoices

                onToggled: {
                    root.dynamicsApplyToAllVoicesChangeRequested(!checked)
                }
            }
        }
    }

    // Atelier segmented control
    Loader {
        active: root.atelierStyle
        visible: active

        sourceComponent: AtSegmented {
            pill: true
            segmentWidth: 0
            minSegmentWidth: 120
            segmentHeight: 28
            fontSize: 12
            currentValue: root.dynamicsApplyToAllVoices

            navigationPanel: root.navigation
            navigationRow: 0
            navigationOrderStart: 0
            navigationNamePrefix: "VoiceAssignment"

            model: [
                { value: true, title: qsTrc("appshell/preferences", "All voices on the instrument") },
                { value: false, title: qsTrc("appshell/preferences", "Only the voice they are applied to") }
            ]

            onActivated: function(value) {
                root.dynamicsApplyToAllVoicesChangeRequested(value)
            }
        }
    }
}
