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

import "settings"

//! NOTE: what can be set for what is selected: a part of a line, layers, or the symbol as a whole
StyledFlickable {
    id: root

    required property SymbolEditorModel editor

    readonly property var values: root.editor.values
    readonly property int kind: root.values["kind"] ?? 0
    readonly property bool isBox: root.kind === 3 && root.values["shape.type"] === 0
    readonly property bool hasSelection: root.editor.selectedCount > 0

    //! NOTE: SymbolEditorDocument::Part
    readonly property int part: root.editor.part
    readonly property bool isBodyShown: root.kind === 1 ? root.part === 0 : root.isBox && root.part === 4
    readonly property bool isEndShown: root.part >= 1 && root.part <= 3
    readonly property bool isLinePart: root.isBodyShown || root.isEndShown
    //! NOTE: a layer alone has the color of its symbol
    readonly property bool hasLayerColors: root.isLinePart || root.editor.layers.length > 1 || Boolean(root.values["layer.color"])
    //! NOTE: changes when something else is selected
    readonly property string selectionKey: root.editor.selectedCount === 1
                                           ? root.part + "." + root.editor.layers.findIndex(layer => layer.isSelected) : ""

    readonly property var dashes: [
        { text: qsTrc("symbols", "Solid"), value: 0 },
        { text: qsTrc("symbols", "Dashed"), value: 1 },
        { text: qsTrc("symbols", "Dotted"), value: 2 }
    ]

    property NavigationPanel navigationPanel: NavigationPanel {
        name: "SymbolSettings"
        direction: NavigationPanel.Vertical
        accessible.name: qsTrc("symbols", "Settings")
    }

    signal fontRequested(string name)
    signal glyphRequested()

    function editText() {
        for (var loader of [layerLoader, endLoader, middleLoader]) {
            if (loader.item) {
                loader.item.editText()
            }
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

    onPartChanged: root.contentY = 0

    contentWidth: width
    contentHeight: column.height + 24
    clip: true

    ScrollBar.vertical: StyledScrollBar { policy: ScrollBar.AsNeeded }

    component PartLoader: Loader {
        width: column.width
        visible: active
    }

    Column {
        id: column

        x: 16
        y: 12
        width: root.width - 32
        spacing: 18

        PartLoader {
            id: layerLoader
            active: !root.isLinePart && root.kind !== 3 && root.hasSelection
            sourceComponent: LayerSettings { settings: root }
        }

        PartLoader {
            active: root.kind === 3 && root.part === 0
            sourceComponent: ShapeSettings { settings: root }
        }

        PartLoader {
            active: root.isBodyShown
            sourceComponent: LineBodySettings { settings: root }
        }

        PartLoader {
            id: endLoader
            active: root.part === 1 || root.part === 2
            sourceComponent: LineEndSettings {
                settings: root
                cap: root.part === 1 ? "startCap" : "endCap"
            }
        }

        PartLoader {
            id: middleLoader
            active: root.part === 3
            sourceComponent: LineMiddleSettings { settings: root }
        }

        SettingsSection {
            title: root.kind === 2 ? qsTrc("symbols", "Notehead") : qsTrc("symbols", "Symbol")
            visible: root.kind === 0 || root.kind === 2

            FlagSetting {
                settings: root
                visible: root.kind === 2
                text: qsTrc("symbols", "One head for the whole chord")
                name: "isCluster"
                order: 90
            }

            ColorSetting {
                settings: root
                title: qsTrc("symbols", "Color")
                name: "color"
                order: 91
            }
        }

        // ---------- in the score ----------

        SettingsSection {
            title: qsTrc("symbols", "In the score")
            visible: root.kind === 0 || (root.kind === 1 && !root.isEndShown)

            SegmentSetting {
                settings: root
                visible: root.kind === 0
                title: qsTrc("symbols", "Attached to")
                name: "anchor"
                order: 100
                segments: [
                    { title: qsTrc("symbols", "Beat"), value: 0 },
                    { title: qsTrc("symbols", "Note"), value: 1 }
                ]
            }

            SegmentSetting {
                settings: root
                visible: root.kind === 1 || root.values["anchor"] === 0
                title: qsTrc("symbols", "Side of the staff")
                name: "placement"
                order: 101
                segments: [
                    { title: qsTrc("symbols", "Above"), value: 0 },
                    { title: qsTrc("symbols", "Below"), value: 1 }
                ]
            }

            SegmentSetting {
                settings: root
                visible: root.kind === 0 && root.values["anchor"] === 0
                title: qsTrc("symbols", "Alignment")
                name: "align"
                order: 102
                segments: [
                    { title: qsTrc("symbols", "Left"), value: 0 },
                    { title: qsTrc("symbols", "Center"), value: 2 },
                    { title: qsTrc("symbols", "Right"), value: 1 }
                ]
            }

            NumberSetting {
                settings: root
                visible: root.kind === 1 || root.values["anchor"] === 0
                title: qsTrc("symbols", "Distance")
                name: "distance"
                order: 103
                minimum: -20
                maximum: 20
            }

            FlagSetting {
                settings: root
                text: qsTrc("symbols", "Avoid collisions")
                name: "avoidsCollisions"
                order: 104
            }

            ChoiceSetting {
                settings: root
                visible: root.kind === 0
                title: qsTrc("symbols", "Duration line")
                name: "durationLine"
                isLine: true
                order: 105
                choices: root.editor.lines
            }

            ChoiceSetting {
                settings: root
                visible: root.kind === 0
                title: qsTrc("symbols", "Transition line")
                name: "transitionLine"
                isLine: true
                order: 106
                choices: root.editor.lines
            }
        }

        // ---------- for the library ----------

        SettingsSection {
            title: qsTrc("symbols", "Library")
            visible: !root.isEndShown

            AtSwitchRow {
                id: defaultRow

                visible: root.editor.canBeDefault
                width: parent.width
                font: AtStyle.font(12.5)
                text: qsTrc("symbols", "Use as default")
                checked: root.editor.isDefault

                navigation.name: "isDefault"
                navigation.panel: root.navigationPanel
                navigation.row: 109
                navigation.onHighlightChanged: root.showRow(defaultRow, navigation.highlight)

                onToggled: root.editor.isDefault = !root.editor.isDefault
            }

            TextSetting {
                settings: root
                title: qsTrc("symbols", "Entry words")
                name: "words"
                order: 110
            }

            TextSetting {
                settings: root
                title: qsTrc("symbols", "Description")
                name: "description"
                order: 111
            }
        }
    }
}
