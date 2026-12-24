/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited and others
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
import QtQuick.Controls

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0
import MuseScore.Symbols 1.0

//! NOTE: what can be set for the selected layers and for the symbol. Only what its kind has is shown
StyledFlickable {
    id: root

    required property SymbolEditorModel editor

    readonly property var values: root.editor.values
    readonly property int kind: root.values["kind"] ?? 0
    readonly property bool isBox: root.kind === 3 && root.values["shape.type"] === 0
    readonly property bool hasSelection: root.editor.selectedCount > 0
    readonly property int layerType: root.values["layer.type"] ?? -1

    property NavigationPanel navigationPanel: NavigationPanel {
        name: "SymbolSettings"
        direction: NavigationPanel.Vertical
        accessible.name: qsTrc("symbols", "Settings")
    }

    function editText() {
        if (textRow.visible) {
            textRow.field.navigation.requestActive()
            textRow.field.selectAll()
        }
    }

    //! NOTE: for the keyboard: a control that gets the focus is shown
    function showRow(row, isFocused) {
        if (!isFocused) {
            return
        }
        var top = row.mapToItem(root.contentItem, 0, 0).y - 8
        var bottom = top + row.height + 16
        root.contentY = Math.max(0, Math.min(top, Math.max(root.contentY, bottom - (root.height - root.bottomMargin))))
    }

    contentWidth: width
    contentHeight: column.height + 24
    clip: true

    ScrollBar.vertical: StyledScrollBar { policy: ScrollBar.AsNeeded }

    readonly property var dashes: [
        { text: qsTrc("symbols", "Solid"), value: 0 },
        { text: qsTrc("symbols", "Dashed"), value: 1 },
        { text: qsTrc("symbols", "Dotted"), value: 2 }
    ]
    readonly property var caps: [
        { text: qsTrc("symbols", "None"), value: 0 },
        { text: qsTrc("symbols", "Arrow"), value: 1 },
        { text: qsTrc("symbols", "Open arrow"), value: 2 },
        { text: qsTrc("symbols", "Hook"), value: 3 },
        { text: qsTrc("symbols", "Drawing"), value: 4 }
    ]

    component Section: Column {
        property alias title: titleLabel.text

        width: column.width
        spacing: 6

        AtSectionTitle {
            id: titleLabel
            width: parent.width
            visible: Boolean(text)
            bottomPadding: 2
        }
    }

    component SettingRow: Item {
        id: row

        property string title: ""
        default property alias control: slot.data
        property int controlWidth: 126

        width: column.width
        height: 30

        StyledTextLabel {
            anchors.left: parent.left
            anchors.right: slot.left
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            horizontalAlignment: Text.AlignLeft
            text: row.title
            font: AtStyle.font(12.5)
            color: AtStyle.text
        }

        Item {
            id: slot
            anchors.right: parent.right
            width: row.controlWidth
            height: parent.height
        }
    }

    component NumberRow: SettingRow {
        id: numberRow

        property string name: ""
        property real step: 0.1
        property int decimals: 2
        property real minimum: 0
        property real maximum: 100
        property string unit: qsTrc("global", "sp")
        property int order: 0

        IncrementalPropertyControl {
            anchors.fill: parent

            currentValue: root.values[numberRow.name] ?? 0
            step: numberRow.step
            decimals: numberRow.decimals
            minValue: numberRow.minimum
            maxValue: numberRow.maximum
            measureUnitsSymbol: numberRow.unit

            navigation.name: numberRow.name
            navigation.panel: root.navigationPanel
            navigation.row: numberRow.order
            navigation.accessible.name: numberRow.title
            navigation.onHighlightChanged: root.showRow(numberRow, navigation.highlight)

            onValueEdited: function(newValue) {
                root.editor.setValue(numberRow.name, newValue)
            }
        }
    }

    component ChoiceRow: SettingRow {
        id: choiceRow

        property string name: ""
        property var choices: []
        property int order: 0
        //! NOTE: what is chosen is a line, which can be opened
        property bool isLine: false

        AtToolButton {
            anchors.right: dropdown.left
            anchors.rightMargin: 4
            anchors.verticalCenter: parent.verticalCenter
            visible: choiceRow.isLine

            icon: IconCode.EDIT
            toolTipTitle: qsTrc("symbols", "Edit line…")
            contentColor: AtStyle.text

            navigation.name: choiceRow.name + ".edit"
            navigation.panel: root.navigationPanel
            navigation.row: choiceRow.order
            navigation.column: 1
            navigation.onHighlightChanged: root.showRow(choiceRow, navigation.highlight)

            onClicked: root.editor.editLine(choiceRow.name)
        }

        StyledDropdown {
            id: dropdown

            anchors.fill: parent

            model: choiceRow.choices
            currentIndex: indexOfValue(root.values[choiceRow.name])

            navigation.name: choiceRow.name
            navigation.panel: root.navigationPanel
            navigation.row: choiceRow.order
            navigation.accessible.name: choiceRow.title + " " + currentText
            navigation.onHighlightChanged: root.showRow(choiceRow, navigation.highlight)

            onActivated: function(index, value) {
                root.editor.setValue(choiceRow.name, value)
            }
        }
    }

    component SegmentRow: SettingRow {
        id: segmentRow

        property string name: ""
        property alias segments: segmented.model
        property int order: 0

        controlWidth: segmented.width

        AtSegmented {
            id: segmented

            anchors.verticalCenter: parent.verticalCenter
            segmentWidth: 0
            minSegmentWidth: 44
            segmentHeight: 24
            fontSize: 12
            currentValue: root.values[segmentRow.name]

            navigationPanel: root.navigationPanel
            navigationRow: segmentRow.order
            navigationNamePrefix: segmentRow.name

            onActivated: function(value) {
                root.editor.setValue(segmentRow.name, value)
            }
        }
    }

    component FlagRow: AtSwitchRow {
        id: flagRow

        property string name: ""
        property int order: 0

        width: column.width
        font: AtStyle.font(12.5)
        checked: Boolean(root.values[flagRow.name])

        navigation.panel: root.navigationPanel
        navigation.row: flagRow.order
        navigation.onHighlightChanged: root.showRow(flagRow, navigation.highlight)

        onToggled: root.editor.setValue(flagRow.name, !flagRow.checked)
    }

    component TextRow: Column {
        id: textRowItem

        property string title: ""
        property string name: ""
        property int order: 0
        property alias field: input

        width: column.width
        spacing: 4

        StyledTextLabel {
            visible: Boolean(textRowItem.title)
            width: parent.width
            horizontalAlignment: Text.AlignLeft
            text: textRowItem.title
            font: AtStyle.font(12.5)
            color: AtStyle.text
        }

        TextInputField {
            id: input

            width: parent.width
            currentText: root.values[textRowItem.name] ?? ""

            navigation.name: textRowItem.name
            navigation.panel: root.navigationPanel
            navigation.row: textRowItem.order
            navigation.accessible.name: Boolean(textRowItem.title) ? textRowItem.title : qsTrc("symbols", "Text")
            navigation.onHighlightChanged: root.showRow(textRowItem, navigation.highlight)

            onTextEditingFinished: function(newTextValue) {
                root.editor.setValue(textRowItem.name, newTextValue)
            }
        }
    }

    Column {
        id: column

        x: 16
        y: 12
        width: root.width - 32
        spacing: 18

        // ---------- the selected layers ----------

        Section {
            title: qsTrc("symbols", "Selection")
            visible: root.hasSelection

            TextRow {
                id: textRow
                visible: root.layerType === 1
                name: "layer.text"
                order: 1

                Connections {
                    target: textRow.field
                    //! NOTE: the drawing follows while it is typed
                    function onTextEdited(newTextValue) {
                        root.editor.setValue("layer.text", newTextValue)
                    }
                }
            }

            NumberRow {
                visible: root.layerType === 1
                title: qsTrc("symbols", "Size")
                name: "layer.fontSize"
                order: 2
                step: 1
                decimals: 1
                minimum: 1
                maximum: 200
                unit: qsTrc("global", "pt")
            }

            SettingRow {
                visible: root.layerType === 1
                title: qsTrc("symbols", "Style")

                Row {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 2

                    Repeater {
                        model: [
                            { name: "layer.bold", icon: IconCode.TEXT_BOLD, title: qsTrc("symbols", "Bold") },
                            { name: "layer.italic", icon: IconCode.TEXT_ITALIC, title: qsTrc("symbols", "Italic") }
                        ]

                        delegate: AtToolButton {
                            icon: modelData.icon
                            toolTipTitle: modelData.title
                            contentColor: AtStyle.text
                            checked: Boolean(root.values[modelData.name])
                            checkedStyle: "soft"
                            navigation.panel: root.navigationPanel
                            navigation.name: modelData.name
                            navigation.row: 3
                            navigation.column: model.index
                            onClicked: root.editor.setValue(modelData.name, !checked)
                        }
                    }
                }
            }

            NumberRow {
                visible: root.layerType === 2
                title: qsTrc("symbols", "Line width")
                name: "layer.width"
                order: 4
                step: 0.02
                decimals: 2
                maximum: 10
            }

            FlagRow {
                visible: root.layerType === 2
                text: qsTrc("symbols", "Filled")
                name: "layer.filled"
                order: 5
            }

            NumberRow {
                title: qsTrc("symbols", "Horizontal position")
                name: "layer.x"
                order: 6
                minimum: -100
            }

            NumberRow {
                title: qsTrc("symbols", "Vertical position")
                name: "layer.y"
                order: 7
                minimum: -100
            }

            NumberRow {
                visible: root.layerType !== 2
                title: qsTrc("symbols", "Scale")
                name: "layer.scale"
                order: 8
                step: 5
                decimals: 1
                minimum: 1
                maximum: 10000
                unit: "%"
            }

            NumberRow {
                title: qsTrc("symbols", "Rotation")
                name: "layer.angle"
                order: 9
                step: 5
                decimals: 1
                minimum: -360
                maximum: 360
                unit: "°"
            }
        }

        // ---------- a notehead ----------

        Section {
            title: qsTrc("symbols", "Notehead")
            visible: root.kind === 2

            FlagRow {
                text: qsTrc("symbols", "One head for the whole chord")
                name: "isCluster"
                order: 40
            }
        }

        // ---------- a shape ----------

        Section {
            title: qsTrc("symbols", "Shape")
            visible: root.kind === 3

            SegmentRow {
                title: qsTrc("symbols", "Type")
                name: "shape.type"
                order: 20
                segments: [
                    { title: qsTrc("symbols", "Box"), value: 0 },
                    { title: qsTrc("symbols", "Contour"), value: 1 }
                ]
            }

            ChoiceRow {
                title: qsTrc("symbols", "Style")
                name: "shape.dash"
                order: 21
                choices: root.dashes
            }

            NumberRow {
                title: qsTrc("symbols", "Line width")
                name: "shape.width"
                order: 22
                step: 0.02
                maximum: 10
            }

            NumberRow {
                visible: root.values["shape.type"] === 0
                title: qsTrc("symbols", "Corner radius")
                name: "shape.radius"
                order: 23
                maximum: 10
            }

            NumberRow {
                visible: root.values["shape.type"] === 0
                title: qsTrc("symbols", "Distance to the notes")
                name: "shape.padding"
                order: 24
                maximum: 10
            }

            FlagRow {
                visible: root.values["shape.type"] === 1
                text: qsTrc("symbols", "Closed")
                name: "shape.closed"
                order: 25
            }

            FlagRow {
                visible: root.values["shape.type"] === 1
                text: qsTrc("symbols", "Curved")
                name: "shape.curved"
                order: 26
            }

            NumberRow {
                visible: root.values["shape.type"] === 0 || Boolean(root.values["shape.closed"])
                title: qsTrc("symbols", "Fill")
                name: "shape.fill"
                order: 27
                step: 0.05
                decimals: 2
                maximum: 1
                unit: ""
            }

        }

        // ---------- a line, or the one behind a box ----------

        Section {
            title: root.isBox ? qsTrc("symbols", "Continuation") : qsTrc("symbols", "Line")
            visible: root.kind === 1 || root.isBox

            ChoiceRow {
                visible: root.isBox
                title: qsTrc("symbols", "Preset")
                name: "boxLine"
                order: 29
                choices: root.editor.boxLines
            }

            ChoiceRow {
                title: qsTrc("symbols", "Drawn as")
                name: "line.type"
                order: 30
                choices: [
                    { text: qsTrc("symbols", "Single line"), value: 1 },
                    { text: qsTrc("symbols", "Double line"), value: 2 },
                    { text: qsTrc("symbols", "Repeated glyph"), value: 3 },
                    { text: qsTrc("symbols", "Changing thickness"), value: 4 },
                    { text: qsTrc("symbols", "Nothing"), value: 0 }
                ]
            }

            ChoiceRow {
                visible: root.values["line.type"] === 1 || root.values["line.type"] === 2
                title: qsTrc("symbols", "Style")
                name: "line.dash"
                order: 31
                choices: root.dashes
            }

            NumberRow {
                visible: root.values["line.type"] === 1 || root.values["line.type"] === 2
                title: qsTrc("symbols", "Line width")
                name: "line.width"
                order: 32
                step: 0.02
                minimum: 0.01
                maximum: 10
            }

            NumberRow {
                visible: root.values["line.type"] === 2
                title: qsTrc("symbols", "Gap")
                name: "line.gap"
                order: 33
                maximum: 10
            }

            ChoiceRow {
                visible: root.values["line.type"] === 3
                title: qsTrc("symbols", "Glyph")
                name: "line.glyph"
                order: 34
                choices: [
                    { text: qsTrc("symbols", "Wavy"), value: "wiggleTrill" },
                    { text: qsTrc("symbols", "Zigzag"), value: "wiggleSawtooth" },
                    { text: qsTrc("symbols", "Wide vibrato"), value: "wiggleVibratoWide" },
                    { text: qsTrc("symbols", "Square wave"), value: "wiggleSquareWave" },
                    { text: qsTrc("symbols", "Circles"), value: "wiggleCircular" },
                    { text: qsTrc("symbols", "Irregular"), value: "wiggleRandom1" }
                ]
            }

            ChoiceRow {
                title: qsTrc("symbols", "Start")
                name: "startCap.type"
                order: 35
                choices: root.caps
            }

            NumberRow {
                visible: root.values["startCap.type"] >= 1 && root.values["startCap.type"] <= 3
                title: qsTrc("symbols", "Size")
                name: "startCap.size"
                order: 36
                minimum: -10
                maximum: 10
            }

            ChoiceRow {
                title: qsTrc("symbols", "End")
                name: "endCap.type"
                order: 37
                choices: root.caps
            }

            NumberRow {
                visible: root.values["endCap.type"] >= 1 && root.values["endCap.type"] <= 3
                title: qsTrc("symbols", "Size")
                name: "endCap.size"
                order: 38
                minimum: -10
                maximum: 10
            }

            SettingRow {
                id: middleRow

                title: qsTrc("symbols", "Text")

                TextInputField {
                    anchors.fill: parent
                    currentText: root.values["line.text"] ?? ""

                    navigation.name: "line.text"
                    navigation.panel: root.navigationPanel
                    navigation.row: 39
                    navigation.accessible.name: middleRow.title
                    navigation.onHighlightChanged: root.showRow(middleRow, navigation.highlight)

                    onTextEditingFinished: function(newTextValue) {
                        root.editor.setValue("line.text", newTextValue)
                    }
                }
            }
        }

        // ---------- in the score ----------

        Section {
            title: qsTrc("symbols", "In the score")
            visible: root.kind === 0 || root.kind === 1

            SegmentRow {
                visible: root.kind === 0
                title: qsTrc("symbols", "Attached to")
                name: "anchor"
                order: 60
                segments: [
                    { title: qsTrc("symbols", "Beat"), value: 0 },
                    { title: qsTrc("symbols", "Note"), value: 1 }
                ]
            }

            SegmentRow {
                visible: root.kind === 1 || root.values["anchor"] === 0
                title: qsTrc("symbols", "Side of the staff")
                name: "placement"
                order: 61
                segments: [
                    { title: qsTrc("symbols", "Above"), value: 0 },
                    { title: qsTrc("symbols", "Below"), value: 1 }
                ]
            }

            SegmentRow {
                visible: root.kind === 0 && root.values["anchor"] === 0
                title: qsTrc("symbols", "Alignment")
                name: "align"
                order: 62
                segments: [
                    { title: qsTrc("symbols", "Left"), value: 0 },
                    { title: qsTrc("symbols", "Center"), value: 2 },
                    { title: qsTrc("symbols", "Right"), value: 1 }
                ]
            }

            NumberRow {
                visible: root.kind === 1 || root.values["anchor"] === 0
                title: qsTrc("symbols", "Distance")
                name: "distance"
                order: 63
                minimum: -20
                maximum: 20
            }

            FlagRow {
                text: qsTrc("symbols", "Avoid collisions")
                name: "avoidsCollisions"
                order: 64
            }

            ChoiceRow {
                visible: root.kind === 0
                title: qsTrc("symbols", "Duration line")
                name: "durationLine"
                isLine: true
                order: 65
                choices: root.editor.lines
            }

            ChoiceRow {
                visible: root.kind === 0
                title: qsTrc("symbols", "Transition line")
                name: "transitionLine"
                isLine: true
                order: 66
                choices: root.editor.lines
            }
        }

        // ---------- for the library ----------

        Section {
            title: qsTrc("symbols", "Library")

            AtSwitchRow {
                id: defaultRow

                visible: root.editor.canBeDefault
                width: parent.width
                font: AtStyle.font(12.5)
                text: qsTrc("symbols", "Use as default")
                checked: root.editor.isDefault

                navigation.name: "isDefault"
                navigation.panel: root.navigationPanel
                navigation.row: 69
                navigation.onHighlightChanged: root.showRow(defaultRow, navigation.highlight)

                onToggled: root.editor.isDefault = !root.editor.isDefault
            }

            TextRow {
                title: qsTrc("symbols", "Entry words")
                name: "words"
                order: 70
            }

            TextRow {
                title: qsTrc("symbols", "Description")
                name: "description"
                order: 71
            }
        }
    }
}
