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

//! NOTE: the start or the end of a line
SettingsSection {
    id: root

    required property var settings
    property string cap: "endCap"
    readonly property bool isStart: root.cap === "startCap"
    readonly property int look: root.settings.values[root.cap + ".look"] ?? 0

    readonly property bool isArrow: root.look === 1
    readonly property bool isOpenArrow: root.look === 2
    readonly property bool isHalfArrow: root.look === 3
    readonly property bool isBar: root.look === 7
    readonly property bool isHook: root.look === 8
    readonly property bool isText: root.look === 9
    readonly property bool isDrawing: root.look === 10
    readonly property bool canBeFilled: root.isArrow || (root.look >= 4 && root.look <= 6)
    readonly property bool hasWidth: root.canBeFilled || root.isOpenArrow || root.isHalfArrow
    readonly property bool hasLines: root.isOpenArrow || root.isBar || root.isHook
                                     || (root.canBeFilled && !root.settings.values[root.cap + ".filled"])

    function editText() {
        if (textLoader.item) {
            textLoader.item.editText()
        } else if (layerLoader.item) {
            layerLoader.item.editText()
        }
    }

    title: root.isStart ? qsTrc("symbols", "Start") : qsTrc("symbols", "End")

    LookSetting {
        settings: root.settings
        name: root.cap + ".look"
        order: 50
        looks: root.isStart ? root.settings.editor.startLooks : root.settings.editor.endLooks
    }

    // ---------- an arrow and the like ----------

    NumberSetting {
        settings: root.settings
        visible: root.look >= 1 && !root.isText && !root.isDrawing
        title: root.isHook || root.isBar ? qsTrc("symbols", "Height") : qsTrc("symbols", "Size")
        name: root.cap + ".size"
        order: 53
        minimum: 0.05
        maximum: 10
    }

    NumberSetting {
        settings: root.settings
        visible: root.hasWidth
        title: qsTrc("symbols", "Width")
        name: root.cap + ".width"
        order: 54
        minimum: 0.05
        maximum: 20
    }

    FlagSetting {
        settings: root.settings
        visible: root.canBeFilled
        text: qsTrc("symbols", "Filled")
        name: root.cap + ".filled"
        order: 55
    }

    FlagSetting {
        settings: root.settings
        visible: root.isHook
        text: qsTrc("symbols", "Away from the staff")
        name: root.cap + ".isUp"
        order: 56
    }

    SegmentSetting {
        settings: root.settings
        visible: root.isHalfArrow
        title: qsTrc("symbols", "Side")
        name: root.cap + ".isLower"
        order: 57
        segments: [
            { title: qsTrc("symbols", "Upper"), value: false },
            { title: qsTrc("symbols", "Lower"), value: true }
        ]
    }

    // ---------- a text ----------

    Loader {
        id: textLoader

        width: parent.width
        active: root.isText && root.settings.hasSelection
        visible: active

        sourceComponent: Column {
            function editText() {
                textRow.edit()
            }

            spacing: 6

            TextSetting {
                id: textRow
                settings: root.settings
                name: "layer.text"
                isLive: true
                order: 58
            }

            TextBasics {
                settings: root.settings
                order: 59
            }
        }
    }

    // ---------- a drawing ----------

    Loader {
        id: layerLoader

        width: parent.width
        active: root.isDrawing && root.settings.hasSelection
        visible: active

        sourceComponent: LayerSettings {
            settings: root.settings
            order: 100
            topPadding: 12
        }
    }

    MoreSettings {
        settings: root.settings
        visible: root.look > 0
        hasHeader: !root.isDrawing
        order: 165
        names: [root.cap + ".notch", root.cap + ".lineWidth", root.cap + ".slant", root.cap + ".gap", root.cap + ".isRepeated"]
               .concat(root.isText ? extras.names : [])
        subject: root.cap + root.look

        NumberSetting {
            settings: root.settings
            visible: root.isArrow || root.isHalfArrow
            title: qsTrc("symbols", "Notch")
            name: root.cap + ".notch"
            order: 166
            step: 5
            decimals: 0
            maximum: 95
            unit: "%"
        }

        NumberSetting {
            settings: root.settings
            visible: root.hasLines
            title: qsTrc("symbols", "Line width")
            name: root.cap + ".lineWidth"
            order: 167
            step: 0.02
            minimum: 0.01
            maximum: 10
        }

        NumberSetting {
            settings: root.settings
            visible: root.isHook
            title: qsTrc("symbols", "Slant")
            name: root.cap + ".slant"
            order: 168
            step: 5
            decimals: 1
            minimum: -80
            maximum: 80
            unit: "°"
        }

        TextExtras {
            id: extras
            settings: root.settings
            visible: root.isText && root.settings.hasSelection
            order: 169
        }

        NumberSetting {
            settings: root.settings
            visible: root.isText && root.settings.hasSelection
            title: qsTrc("symbols", "Vertical position")
            name: "layer.y"
            order: 173
            minimum: -100
        }

        NumberSetting {
            settings: root.settings
            visible: !root.isHook
            title: qsTrc("symbols", "Distance to the line")
            name: root.cap + ".gap"
            order: 174
            step: 0.05
            minimum: root.isText || root.isDrawing ? -10 : 0
            maximum: 10
        }

        FlagSetting {
            settings: root.settings
            visible: root.isStart
            text: qsTrc("symbols", "Repeat in each system")
            name: "startCap.isRepeated"
            order: 175
        }

        FlagSetting {
            settings: root.settings
            visible: root.isStart && root.isText && Boolean(root.settings.values["startCap.isRepeated"])
            text: qsTrc("symbols", "In parentheses")
            name: "startCap.isRepeatedInBrackets"
            order: 176
        }

        FlatButton {
            id: drawingButton

            visible: !root.isText && !root.isDrawing
            width: parent.width
            text: qsTrc("symbols", "Turn into drawing")
            buttonType: FlatButton.TextOnly

            navigation.name: "TurnIntoDrawing"
            navigation.panel: root.settings.navigationPanel
            navigation.row: 177
            navigation.onHighlightChanged: root.settings.showRow(drawingButton, navigation.highlight)

            onClicked: root.settings.editor.turnEndIntoDrawing()
        }
    }
}
