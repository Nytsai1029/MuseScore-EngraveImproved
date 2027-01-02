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

import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0

//! NOTE: the line between its ends
SettingsSection {
    id: root

    required property var settings
    readonly property int look: root.settings.values["line.look"] ?? 1
    readonly property bool isPlain: root.look >= 1 && root.look <= 3
    readonly property bool isParallel: root.look === 4
    readonly property bool isWave: root.look >= 5 && root.look <= 7
    readonly property bool isGlyphs: root.look === 9
    readonly property bool hasDashes: (root.isPlain || root.isParallel) && root.settings.values["line.dash"] !== 0

    title: qsTrc("symbols", "Line")

    ChoiceSetting {
        settings: root.settings
        visible: root.settings.isBox
        title: qsTrc("symbols", "Preset")
        name: "boxLine"
        order: 29
        choices: root.settings.editor.boxLines
    }

    LookSetting {
        settings: root.settings
        name: "line.look"
        order: 30
        looks: root.settings.editor.lineLooks
    }

    NumberSetting {
        settings: root.settings
        visible: root.isPlain || root.isParallel || root.isWave
        title: qsTrc("symbols", "Line width")
        name: "line.width"
        order: 33
        step: 0.02
        minimum: 0.01
        maximum: 10
    }

    NumberSetting {
        settings: root.settings
        visible: root.isWave || root.look === 8
        title: root.isWave ? qsTrc("symbols", "Height") : qsTrc("symbols", "Greatest thickness")
        name: "line.height"
        order: 34
        minimum: 0.05
        maximum: 30
    }

    NumberSetting {
        settings: root.settings
        visible: root.isWave
        title: qsTrc("symbols", "Length of a wave")
        name: "line.waveLength"
        order: 35
        minimum: 0.1
        maximum: 50
    }

    NumberSetting {
        settings: root.settings
        visible: root.isParallel
        title: qsTrc("symbols", "Number of lines")
        name: "line.count"
        order: 36
        step: 1
        decimals: 0
        minimum: 2
        maximum: 5
        unit: ""
    }

    NumberSetting {
        settings: root.settings
        visible: root.isParallel
        title: qsTrc("symbols", "Gap")
        name: "line.gap"
        order: 37
        maximum: 10
    }

    ChoiceSetting {
        settings: root.settings
        visible: root.isParallel
        title: qsTrc("symbols", "Style")
        name: "line.dash"
        order: 38
        choices: root.settings.dashes
    }

    SettingRow {
        id: glyphRow

        settings: root.settings
        visible: root.isGlyphs
        title: qsTrc("symbols", "Glyph")

        FlatButton {
            anchors.fill: parent
            text: qsTrc("symbols", "Choose…")
            textFont: AtStyle.font(12.5)
            buttonType: FlatButton.TextOnly

            navigation.name: "line.glyph"
            navigation.panel: root.settings.navigationPanel
            navigation.row: 39
            navigation.accessible.name: glyphRow.title
            navigation.onHighlightChanged: glyphRow.showIf(navigation.highlight)
            onClicked: root.settings.glyphRequested()
        }
    }

    NumberSetting {
        settings: root.settings
        visible: root.isGlyphs
        title: qsTrc("symbols", "Scale")
        name: "line.glyphScale"
        order: 40
        step: 5
        decimals: 0
        minimum: 5
        maximum: 1000
        unit: "%"
    }

    NumberSetting {
        settings: root.settings
        visible: root.isGlyphs
        title: qsTrc("symbols", "Gap")
        name: "line.glyphGap"
        order: 41
        step: 0.05
        minimum: -10
        maximum: 10
    }

    ColorSetting {
        settings: root.settings
        title: qsTrc("symbols", "Color")
        name: "color"
        order: 42
    }

    MoreSettings {
        settings: root.settings
        visible: root.isPlain || root.isParallel || root.isWave
        order: 43
        names: ["line.dashLength", "line.dashGap", "line.roundEnds"]
        subject: root.settings.editor.part

        NumberSetting {
            settings: root.settings
            visible: root.hasDashes && root.settings.values["line.dash"] === 1
            title: qsTrc("symbols", "Dash length")
            name: "line.dashLength"
            order: 44
            minimum: 0.05
        }

        NumberSetting {
            settings: root.settings
            visible: root.hasDashes
            title: qsTrc("symbols", "Gap length")
            name: "line.dashGap"
            order: 45
            minimum: 0.05
        }

        FlagSetting {
            settings: root.settings
            visible: root.settings.values["line.dash"] !== 2 || root.isWave
            text: qsTrc("symbols", "Round ends")
            name: "line.roundEnds"
            order: 46
        }
    }
}
