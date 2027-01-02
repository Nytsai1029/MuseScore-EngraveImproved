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
import QtQuick 2.15

import MuseScore.Atelier 1.0

import ".."

//! NOTE: what is selected on the canvas
SettingsSection {
    id: root

    required property var settings
    property int order: 0
    readonly property int layerType: root.settings.values["layer.type"] ?? -1
    readonly property bool isGlyph: root.layerType === 0
    readonly property bool isText: root.layerType === 1
    readonly property bool isPath: root.layerType === 2
    //! NOTE: at the end of a line it goes with the line from side to side
    readonly property bool isAloneOnLine: root.settings.isLinePart && root.settings.editor.layers.length === 1

    function editText() {
        if (root.isText) {
            textRow.edit()
        }
    }

    title: qsTrc("symbols", "Selection")

    TextSetting {
        id: textRow
        settings: root.settings
        visible: root.isText
        name: "layer.text"
        isLive: true
        order: root.order + 1
    }

    TextBasics {
        settings: root.settings
        visible: root.isText
        order: root.order + 2
    }

    NumberSetting {
        settings: root.settings
        visible: root.isPath
        title: qsTrc("symbols", "Line width")
        name: "layer.width"
        order: root.order + 6
        step: 0.02
        maximum: 10
    }

    FlagSetting {
        settings: root.settings
        visible: root.isPath
        text: qsTrc("symbols", "Filled")
        name: "layer.filled"
        order: root.order + 7
    }

    NumberSetting {
        settings: root.settings
        visible: root.isGlyph
        title: qsTrc("symbols", "Scale")
        name: "layer.scale"
        order: root.order + 8
        step: 5
        decimals: 1
        minimum: 1
        maximum: 10000
        unit: "%"
    }

    ColorSetting {
        settings: root.settings
        visible: !root.isText && root.settings.hasLayerColors
        title: qsTrc("symbols", "Color")
        name: "layer.color"
        usual: root.settings.values["color"] || "#000000"
        order: root.order + 9
    }

    NumberSetting {
        settings: root.settings
        visible: !root.isAloneOnLine
        title: qsTrc("symbols", "Horizontal position")
        name: "layer.x"
        order: root.order + 11
        minimum: -100
    }

    NumberSetting {
        settings: root.settings
        title: qsTrc("symbols", "Vertical position")
        name: "layer.y"
        order: root.order + 12
        minimum: -100
    }

    SettingRow {
        settings: root.settings
        visible: root.settings.editor.selectedCount > 1
        title: qsTrc("symbols", "Align")
        controlWidth: 172

        Row {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter

            Repeater {
                model: [
                    { icon: "alignLeft", title: qsTrc("symbols", "Align left"), edge: "left" },
                    { icon: "alignCenter", title: qsTrc("symbols", "Align centers"), edge: "center" },
                    { icon: "alignRight", title: qsTrc("symbols", "Align right"), edge: "right" },
                    { icon: "alignTop", title: qsTrc("symbols", "Align top"), edge: "top" },
                    { icon: "alignMiddle", title: qsTrc("symbols", "Align middles"), edge: "middle" },
                    { icon: "alignBottom", title: qsTrc("symbols", "Align bottom"), edge: "bottom" }
                ]

                delegate: AtToolButton {
                    width: 28
                    toolTipTitle: modelData.title
                    navigation.panel: root.settings.navigationPanel
                    navigation.name: modelData.icon
                    navigation.row: root.order + 14
                    navigation.column: model.index
                    onClicked: root.settings.editor.alignSelected(modelData.edge)

                    SymbolToolIcon {
                        anchors.centerIn: parent
                        name: modelData.icon
                    }
                }
            }
        }
    }

    MoreSettings {
        settings: root.settings
        order: root.order + 15
        names: ["layer.angle"].concat(root.isText ? extras.names.concat(["layer.scale"])
                                      : root.isGlyph ? ["layer.font"] : ["layer.dash", "layer.roundEnds", "layer.roundCorners"])
        subject: root.settings.selectionKey

        NumberSetting {
            settings: root.settings
            title: qsTrc("symbols", "Rotation")
            name: "layer.angle"
            order: root.order + 16
            step: 5
            decimals: 1
            minimum: -360
            maximum: 360
            unit: "°"
        }

        SettingRow {
            settings: root.settings
            title: qsTrc("symbols", "Flip")

            Row {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                spacing: 2

                Repeater {
                    model: [
                        { icon: "flipHorizontally", title: qsTrc("symbols", "Flip horizontally"), isHorizontal: true },
                        { icon: "flipVertically", title: qsTrc("symbols", "Flip vertically"), isHorizontal: false }
                    ]

                    delegate: AtToolButton {
                        toolTipTitle: modelData.title
                        navigation.panel: root.settings.navigationPanel
                        navigation.name: modelData.icon
                        navigation.row: root.order + 17
                        navigation.column: model.index
                        onClicked: root.settings.editor.flipSelected(modelData.isHorizontal)

                        SymbolToolIcon {
                            anchors.centerIn: parent
                            name: modelData.icon
                        }
                    }
                }
            }
        }

        NumberSetting {
            settings: root.settings
            visible: root.isText
            title: qsTrc("symbols", "Scale")
            name: "layer.scale"
            order: root.order + 18
            step: 5
            decimals: 1
            minimum: 1
            maximum: 10000
            unit: "%"
        }

        TextExtras {
            id: extras
            settings: root.settings
            visible: root.isText
            order: root.order + 19
        }

        ChoiceSetting {
            settings: root.settings
            visible: root.isGlyph
            title: qsTrc("symbols", "Music font")
            name: "layer.font"
            order: root.order + 24
            choices: root.settings.editor.musicFonts
        }

        ChoiceSetting {
            settings: root.settings
            visible: root.isPath
            title: qsTrc("symbols", "Style")
            name: "layer.dash"
            order: root.order + 25
            choices: root.settings.dashes
        }

        FlagSetting {
            settings: root.settings
            visible: root.isPath && root.settings.values["layer.dash"] === 0
            text: qsTrc("symbols", "Round ends")
            name: "layer.roundEnds"
            order: root.order + 26
        }

        FlagSetting {
            settings: root.settings
            visible: root.isPath
            text: qsTrc("symbols", "Round corners")
            name: "layer.roundCorners"
            order: root.order + 27
        }
    }
}
