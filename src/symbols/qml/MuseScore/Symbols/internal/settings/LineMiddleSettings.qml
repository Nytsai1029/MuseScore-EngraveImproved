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

//! NOTE: what stands on a line. Mostly a text, but it can be drawn too
SettingsSection {
    id: root

    required property var settings
    readonly property int count: root.settings.editor.layers.length
    readonly property bool isText: root.count === 0 || (root.count === 1 && root.settings.values["line.text"] !== "")
    readonly property bool isEmpty: root.count === 0

    function editText() {
        if (root.isText) {
            textRow.edit()
        } else if (layerLoader.item) {
            layerLoader.item.editText()
        }
    }

    title: qsTrc("symbols", "Middle")

    TextSetting {
        id: textRow
        settings: root.settings
        visible: root.isText
        name: "line.text"
        hint: qsTrc("symbols", "Text on the line")
        order: 80
    }

    Loader {
        width: parent.width
        active: root.isText && root.settings.hasSelection
        visible: active

        sourceComponent: TextBasics {
            settings: root.settings
            order: 81
        }
    }

    Loader {
        id: layerLoader

        width: parent.width
        active: !root.isText && root.settings.hasSelection
        visible: active

        sourceComponent: LayerSettings {
            settings: root.settings
            order: 100
        }
    }

    SegmentSetting {
        settings: root.settings
        visible: !root.isEmpty
        title: qsTrc("symbols", "Position")
        name: "middle.place"
        order: 185
        segments: [
            { title: qsTrc("symbols", "In line"), value: 0 },
            { title: qsTrc("symbols", "Above"), value: 1 },
            { title: qsTrc("symbols", "Below"), value: 2 }
        ]
    }

    MoreSettings {
        settings: root.settings
        visible: !root.isEmpty
        order: 186
        names: ["middle.at", "middle.gap"].concat(root.isText ? extras.names : [])
        subject: root.count

        NumberSetting {
            settings: root.settings
            title: qsTrc("symbols", "Place along the line")
            name: "middle.at"
            order: 187
            step: 5
            decimals: 0
            unit: "%"
        }

        NumberSetting {
            settings: root.settings
            title: qsTrc("symbols", "Distance to the line")
            name: "middle.gap"
            order: 188
            step: 0.05
            maximum: 10
        }

        TextExtras {
            id: extras
            settings: root.settings
            visible: root.isText && root.settings.hasSelection
            order: 189
        }
    }
}
