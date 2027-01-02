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

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0
import MuseScore.Symbols 1.0

//! NOTE: the tools over the canvas: those that there is something for. Glyph and SVG are no tools of the mouse: they put
//! something there at once
Rectangle {
    id: root

    required property SymbolEditorModel editor
    property bool glyphPickerOpened: false
    property alias glyphButton: glyphTool

    //! NOTE: how wide it can be
    property int maximumWidth: 1000
    readonly property int buttonWidth: root.maximumWidth < 460 ? 24 : 32

    property NavigationPanel navigationPanel: NavigationPanel {
        name: "SymbolTools"
        direction: NavigationPanel.Horizontal
        accessible.name: qsTrc("symbols", "Tools")
    }

    signal glyphRequested()

    width: row.width + 12
    height: 42
    radius: height / 2

    color: AtStyle.cardSurface
    border.width: 1
    border.color: AtStyle.cardBorder

    component ToolButton: AtToolButton {
        id: button

        property string iconName: ""
        property string toolKey: ""

        anchors.verticalCenter: parent.verticalCenter
        width: root.buttonWidth
        height: 30
        checkedStyle: "soft"
        opacity: enabled ? 1.0 : ui.theme.itemOpacityDisabled

        toolTipShortcut: toolKey

        navigation.panel: root.navigationPanel
        navigation.name: iconName
        navigation.accessible.name: toolTipTitle

        SymbolToolIcon {
            anchors.centerIn: parent
            name: button.iconName
            color: button.checked ? AtStyle.ink : AtStyle.text
        }
    }

    Row {
        id: row

        anchors.centerIn: parent
        height: parent.height
        spacing: 2

        Repeater {
            model: [
                { tool: 0, icon: "select", title: qsTrc("symbols", "Select"), key: "V", isForPoints: true },
                { tool: 1, icon: "nodes", title: qsTrc("symbols", "Edit nodes"), key: "N", isForPoints: false }
            ]

            delegate: ToolButton {
                iconName: modelData.icon
                toolKey: modelData.key
                toolTipTitle: modelData.title
                checked: root.editor.tool === modelData.tool
                visible: root.editor.hasLayers || (root.editor.hasPoints && modelData.isForPoints)
                navigation.order: model.index
                onClicked: root.editor.tool = modelData.tool
            }
        }

        AtDivider {
            anchors.verticalCenter: parent.verticalCenter
            visible: root.editor.hasLayers || root.editor.hasPoints
        }

        ToolButton {
            id: glyphTool

            iconName: "glyph"
            toolTipTitle: qsTrc("symbols", "Glyph of the music font")
            checked: root.glyphPickerOpened
            visible: root.editor.hasLayers
            navigation.order: 10
            onClicked: root.glyphRequested()
        }

        Repeater {
            model: [
                { tool: 2, icon: "text", title: qsTrc("symbols", "Text"), key: "T", isForPoints: false },
                { tool: 3, icon: "line", title: qsTrc("symbols", "Straight line"), key: "L", isForPoints: false },
                { tool: 4, icon: "rectangle", title: qsTrc("symbols", "Rectangle"), key: "R", isForPoints: false },
                { tool: 5, icon: "ellipse", title: qsTrc("symbols", "Ellipse"), key: "E", isForPoints: false },
                { tool: 6, icon: "pen", title: qsTrc("symbols", "Pen"), key: "P", isForPoints: true },
                { tool: 7, icon: "freehand", title: qsTrc("symbols", "Freehand"), key: "F", isForPoints: true }
            ]

            delegate: ToolButton {
                iconName: modelData.icon
                toolKey: modelData.key
                toolTipTitle: modelData.title
                checked: root.editor.tool === modelData.tool
                visible: root.editor.hasLayers || (root.editor.hasPoints && modelData.isForPoints)
                navigation.order: 11 + model.index
                onClicked: root.editor.tool = modelData.tool
            }
        }

        ToolButton {
            iconName: "import"
            toolTipTitle: qsTrc("symbols", "Import SVG")
            visible: root.editor.hasLayers
            navigation.order: 20
            onClicked: root.editor.importSvg()
        }

        AtDivider {
            anchors.verticalCenter: parent.verticalCenter
            visible: root.editor.hasLayers || root.editor.hasPoints
        }

        AtToolButton {
            anchors.verticalCenter: parent.verticalCenter
            width: root.buttonWidth
            shape: "undo"
            contentColor: AtStyle.text
            toolTipTitle: qsTrc("symbols", "Undo")
            enabled: root.editor.canUndo
            opacity: enabled ? 1.0 : ui.theme.itemOpacityDisabled
            navigation.panel: root.navigationPanel
            navigation.name: "undo"
            navigation.order: 21
            onClicked: root.editor.undo()
        }

        AtToolButton {
            anchors.verticalCenter: parent.verticalCenter
            width: root.buttonWidth
            shape: "redo"
            contentColor: AtStyle.text
            toolTipTitle: qsTrc("symbols", "Redo")
            enabled: root.editor.canRedo
            opacity: enabled ? 1.0 : ui.theme.itemOpacityDisabled
            navigation.panel: root.navigationPanel
            navigation.name: "redo"
            navigation.order: 22
            onClicked: root.editor.redo()
        }
    }
}
