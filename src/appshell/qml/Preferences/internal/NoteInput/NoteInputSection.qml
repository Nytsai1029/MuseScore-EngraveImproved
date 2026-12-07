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
import QtQuick.Layouts 1.15

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0

import "../../internal"

BaseSection {
    id: root

    sectionKey: "noteInput"
    title: qsTrc("appshell/preferences", "Note input")

    property var noteInputMethods: []
    property int defaultNoteInputMethod: 0

    property bool addAccidentalDotsArticulationsToNextNoteEntered: true
    property bool useNoteInputCursorInInputByDuration: false

    signal defaultNoteInputMethodChangeRequested(int method)
    signal addAccidentalDotsArticulationsToNextNoteEnteredChangeRequested(bool add)
    signal useNoteInputCursorInInputByDurationChangeRequested(bool use)

    readonly property var segmentedInputMethods: {
        var list = root.noteInputMethods || []
        var result = []
        for (var i = 0; i < list.length; ++i) {
            result.push({
                value: list[i].value,
                title: list[i].text
            })
        }
        return result
    }

    // Legacy dropdowns (default / dorico skins)
    Loader {
        width: parent.width
        active: !root.atelierStyle
        visible: active

        sourceComponent: Column {
            width: parent.width
            spacing: root.rowSpacing

            ComboBoxWithTitle {
                id: defaultNoteInputMethodDropdown

                title: qsTrc("appshell/preferences", "Default input mode:")
                model: root.noteInputMethods
                currentIndex: indexOfValue(root.defaultNoteInputMethod)

                navigation.name: "DefaultNoteInputMethodDropdown"
                navigation.panel: root.navigation
                navigation.row: 0

                onValueEdited: function(newIndex, newValue) {
                    root.defaultNoteInputMethodChangeRequested(newValue)
                }
            }

            ComboBoxWithTitle {
                title: qsTrc("appshell/preferences", "Apply accidentals, augmentation dots, and articulations:")

                navigation.name: "AddAccidentalDotsArticulationsToNextNoteEnteredDropdown"
                navigation.panel: root.navigation
                navigation.row: 1

                model: [
                    { text: qsTrc("appshell/preferences", "To next note entered"), value: 0 },
                    { text: qsTrc("appshell/preferences", "To previous note entered"), value: 1 }
                ]

                currentIndex: root.addAccidentalDotsArticulationsToNextNoteEntered ? 0 : 1

                onValueEdited: function(newIndex, newValue) {
                    root.addAccidentalDotsArticulationsToNextNoteEnteredChangeRequested(newIndex === 0)
                }
            }

            ComboBoxWithTitle {
                title: qsTrc("appshell/preferences", "Input by duration mode cursor:")

                navigation.name: "InputByDurationModeCursorDropdown"
                navigation.panel: root.navigation
                navigation.row: 2

                model: [
                    { text: qsTrc("appshell/preferences", "Above staff"), value: 0 },
                    { text: qsTrc("appshell/preferences", "On staff"), value: 1 }
                ]

                currentIndex: root.useNoteInputCursorInInputByDuration ? 1 : 0

                onValueEdited: function(newIndex, newValue) {
                    root.useNoteInputCursorInInputByDurationChangeRequested(newIndex === 1)
                }
            }
        }
    }

    // Atelier segmented mode controls
    Loader {
        width: parent.width
        active: root.atelierStyle
        visible: active

        sourceComponent: Column {
            width: parent.width
            spacing: root.rowSpacing

            PrefRow {
                title: qsTrc("appshell/preferences", "Default input mode:")

                AtSegmented {
                    pill: true
                    segmentWidth: 0
                    minSegmentWidth: 92
                    segmentHeight: 26
                    fontSize: 12
                    currentValue: root.defaultNoteInputMethod
                    model: root.segmentedInputMethods

                    navigationPanel: root.navigation
                    navigationRow: 0
                    navigationOrderStart: 0
                    navigationNamePrefix: "DefaultNoteInputMethod"

                    onActivated: function(value) {
                        root.defaultNoteInputMethodChangeRequested(value)
                    }
                }
            }

            AtDivider {
                orientation: Qt.Horizontal
                sideMargin: 2
                width: parent.width
            }

            Column {
                width: parent.width
                spacing: 8

                StyledTextLabel {
                    width: parent.width
                    horizontalAlignment: Text.AlignLeft
                    wrapMode: Text.WordWrap
                    font: AtStyle.font(13, Font.Normal)
                    color: AtStyle.text
                    text: qsTrc("appshell/preferences", "Apply accidentals, augmentation dots, and articulations:")
                }

                AtSegmented {
                    pill: true
                    segmentWidth: 0
                    minSegmentWidth: 112
                    segmentHeight: 26
                    fontSize: 12
                    currentValue: root.addAccidentalDotsArticulationsToNextNoteEntered

                    navigationPanel: root.navigation
                    navigationRow: 1
                    navigationOrderStart: 0
                    navigationNamePrefix: "ApplyAccidentals"

                    model: [
                        { value: true, title: qsTrc("appshell/preferences", "To next note entered") },
                        { value: false, title: qsTrc("appshell/preferences", "To previous note entered") }
                    ]

                    onActivated: function(value) {
                        root.addAccidentalDotsArticulationsToNextNoteEnteredChangeRequested(value)
                    }
                }
            }

            AtDivider {
                orientation: Qt.Horizontal
                sideMargin: 2
                width: parent.width
            }

            PrefRow {
                title: qsTrc("appshell/preferences", "Input by duration mode cursor:")

                AtSegmented {
                    pill: true
                    segmentWidth: 0
                    minSegmentWidth: 88
                    segmentHeight: 26
                    fontSize: 12
                    currentValue: root.useNoteInputCursorInInputByDuration

                    navigationPanel: root.navigation
                    navigationRow: 2
                    navigationOrderStart: 0
                    navigationNamePrefix: "DurationCursor"

                    model: [
                        { value: false, title: qsTrc("appshell/preferences", "Above staff") },
                        { value: true, title: qsTrc("appshell/preferences", "On staff") }
                    ]

                    onActivated: function(value) {
                        root.useNoteInputCursorInInputByDurationChangeRequested(value)
                    }
                }
            }
        }
    }
}
