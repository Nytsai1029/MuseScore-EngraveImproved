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

//! NOTE: a box or a contour
SettingsSection {
    id: root

    required property var settings
    readonly property bool isBox: root.settings.isBox
    readonly property int dash: root.settings.values["shape.dash"] ?? 0
    readonly property bool canBeFilled: root.isBox || Boolean(root.settings.values["shape.closed"])

    title: qsTrc("symbols", "Shape")

    SegmentSetting {
        settings: root.settings
        title: qsTrc("symbols", "Type")
        name: "shape.type"
        order: 20
        segments: [
            { title: qsTrc("symbols", "Box"), value: 0 },
            { title: qsTrc("symbols", "Contour"), value: 1 }
        ]
    }

    SegmentSetting {
        settings: root.settings
        title: qsTrc("symbols", "Style")
        name: "shape.dash"
        order: 21
        segments: [
            { title: qsTrc("symbols", "Solid"), value: 0 },
            { title: qsTrc("symbols", "Dashed"), value: 1 },
            { title: qsTrc("symbols", "Dotted"), value: 2 }
        ]
    }

    NumberSetting {
        settings: root.settings
        title: qsTrc("symbols", "Line width")
        name: "shape.width"
        order: 22
        step: 0.02
        maximum: 10
    }

    SettingRow {
        settings: root.settings
        visible: root.isBox
        title: qsTrc("symbols", "Sides")

        Row {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            spacing: 2

            Repeater {
                model: [
                    { name: "shape.left", icon: "sideLeft", title: qsTrc("symbols", "Left") },
                    { name: "shape.top", icon: "sideTop", title: qsTrc("symbols", "Top") },
                    { name: "shape.right", icon: "sideRight", title: qsTrc("symbols", "Right") },
                    { name: "shape.bottom", icon: "sideBottom", title: qsTrc("symbols", "Bottom") }
                ]

                delegate: AtToolButton {
                    id: sideButton
                    width: 30
                    toolTipTitle: modelData.title
                    checked: Boolean(root.settings.values[modelData.name])
                    checkedStyle: "soft"
                    navigation.panel: root.settings.navigationPanel
                    navigation.name: modelData.name
                    navigation.row: 23
                    navigation.column: model.index
                    onClicked: root.settings.editor.setValue(modelData.name, !checked)

                    SymbolToolIcon {
                        anchors.centerIn: parent
                        name: modelData.icon
                        color: sideButton.checked ? AtStyle.ink : AtStyle.text
                    }
                }
            }
        }
    }

    NumberSetting {
        settings: root.settings
        visible: root.isBox
        title: qsTrc("symbols", "Corner radius")
        name: "shape.radius"
        order: 24
        maximum: 10
    }

    NumberSetting {
        settings: root.settings
        visible: root.isBox
        title: qsTrc("symbols", "Distance to the notes")
        name: "shape.padding"
        order: 25
        maximum: 10
    }

    FlagSetting {
        settings: root.settings
        visible: !root.isBox
        text: qsTrc("symbols", "Closed")
        name: "shape.closed"
        order: 26
    }

    FlagSetting {
        settings: root.settings
        visible: !root.isBox
        text: qsTrc("symbols", "Curved")
        name: "shape.curved"
        order: 27
    }

    ColorSetting {
        settings: root.settings
        title: qsTrc("symbols", "Color")
        name: "color"
        order: 28
    }

    NumberSetting {
        settings: root.settings
        visible: root.canBeFilled
        title: qsTrc("symbols", "Fill")
        name: "shape.fill"
        order: 29
        step: 5
        decimals: 0
        maximum: 100
        unit: "%"
    }

    ColorSetting {
        settings: root.settings
        visible: root.canBeFilled && root.settings.values["shape.fill"] > 0
        title: qsTrc("symbols", "Fill color")
        name: "shape.fillColor"
        usual: root.settings.values["color"] || "#000000"
        order: 30
    }

    MoreSettings {
        settings: root.settings
        visible: root.isBox || root.dash > 0
        order: 31
        names: ["shape.verticalPadding", "shape.dashLength", "shape.dashGap"]

        NumberSetting {
            settings: root.settings
            visible: root.isBox
            title: qsTrc("symbols", "Vertical distance")
            name: "shape.verticalPadding"
            order: 32
            maximum: 10
        }

        NumberSetting {
            settings: root.settings
            visible: root.dash === 1
            title: qsTrc("symbols", "Dash length")
            name: "shape.dashLength"
            order: 33
            minimum: 0.05
        }

        NumberSetting {
            settings: root.settings
            visible: root.dash > 0
            title: qsTrc("symbols", "Gap length")
            name: "shape.dashGap"
            order: 34
            minimum: 0.05
        }
    }
}
