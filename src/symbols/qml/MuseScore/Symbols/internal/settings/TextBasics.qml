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

import Muse.Ui 1.0
import MuseScore.Atelier 1.0

//! NOTE: the font of the text that is selected
Column {
    id: root

    required property var settings
    property int order: 0

    width: parent ? parent.width : 0
    spacing: 6

    FontSetting {
        settings: root.settings
        title: qsTrc("symbols", "Font")
        name: "layer.font"
        order: root.order
    }

    NumberSetting {
        settings: root.settings
        title: qsTrc("symbols", "Size")
        name: "layer.fontSize"
        order: root.order + 1
        step: 1
        decimals: 1
        minimum: 1
        maximum: 200
        unit: qsTrc("global", "pt")
    }

    SettingRow {
        settings: root.settings
        title: qsTrc("symbols", "Style")

        Row {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            spacing: 2

            Repeater {
                model: [
                    { name: "layer.bold", icon: IconCode.TEXT_BOLD, title: qsTrc("symbols", "Bold") },
                    { name: "layer.italic", icon: IconCode.TEXT_ITALIC, title: qsTrc("symbols", "Italic") },
                    { name: "layer.underline", icon: IconCode.TEXT_UNDERLINE, title: qsTrc("symbols", "Underline") }
                ]

                delegate: AtToolButton {
                    icon: modelData.icon
                    toolTipTitle: modelData.title
                    contentColor: AtStyle.text
                    checked: Boolean(root.settings.values[modelData.name])
                    checkedStyle: "soft"
                    navigation.panel: root.settings.navigationPanel
                    navigation.name: modelData.name
                    navigation.row: root.order + 2
                    navigation.column: model.index
                    onClicked: root.settings.editor.setValue(modelData.name, !checked)
                }
            }
        }
    }

    ColorSetting {
        settings: root.settings
        visible: root.settings.hasLayerColors
        title: qsTrc("symbols", "Color")
        name: "layer.color"
        usual: root.settings.values["color"] || "#000000"
        order: root.order + 3
    }
}
