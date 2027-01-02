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

//! NOTE: what a text seldom needs
Column {
    id: root

    required property var settings
    property int order: 0
    readonly property var names: ["layer.letterSpacing", "layer.frame"]

    width: parent ? parent.width : 0
    spacing: 6

    NumberSetting {
        settings: root.settings
        title: qsTrc("symbols", "Letter spacing")
        name: "layer.letterSpacing"
        order: root.order
        step: 5
        decimals: 0
        minimum: -50
        maximum: 500
        unit: "%"
    }

    ChoiceSetting {
        settings: root.settings
        title: qsTrc("symbols", "Frame")
        name: "layer.frame"
        order: root.order + 1
        choices: [
            { text: qsTrc("symbols", "None"), value: 0 },
            { text: qsTrc("symbols", "Box"), value: 1 },
            { text: qsTrc("symbols", "Rounded box"), value: 2 },
            { text: qsTrc("symbols", "Circle"), value: 3 }
        ]
    }

    NumberSetting {
        settings: root.settings
        visible: root.settings.values["layer.frame"] > 0
        title: qsTrc("symbols", "Distance to the frame")
        name: "layer.framePadding"
        order: root.order + 2
        step: 0.05
        maximum: 10
    }

    NumberSetting {
        settings: root.settings
        visible: root.settings.values["layer.frame"] > 0
        title: qsTrc("symbols", "Frame line width")
        name: "layer.frameWidth"
        order: root.order + 3
        step: 0.02
        minimum: 0.01
        maximum: 10
    }
}
