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

//! NOTE: the layers of the drawing, the uppermost first. A row is dragged to another place
Item {
    id: root

    required property SymbolEditorModel editor

    property NavigationPanel navigationPanel: NavigationPanel {
        name: "SymbolLayers"
        direction: NavigationPanel.Vertical
        accessible.name: qsTrc("symbols", "Layers")
    }

    AtSectionTitle {
        id: title

        anchors.left: parent.left
        anchors.verticalCenter: buttons.verticalCenter
        text: qsTrc("symbols", "Layers")
    }

    Row {
        id: buttons

        anchors.top: parent.top
        anchors.right: parent.right

        AtToolButton {
            id: duplicateButton

            width: 26
            height: 26
            enabled: root.editor.selectedCount > 0
            opacity: enabled ? 1.0 : ui.theme.itemOpacityDisabled
            toolTipTitle: qsTrc("symbols", "Duplicate")
            navigation.panel: root.navigationPanel
            navigation.name: "DuplicateLayer"
            navigation.row: 1000
            onClicked: root.editor.duplicateSelected()

            SymbolToolIcon {
                anchors.centerIn: parent
                width: 14
                height: 14
                name: "duplicate"
                color: AtStyle.text2
            }
        }

        AtToolButton {
            width: 26
            height: 26
            shape: "trash"
            enabled: root.editor.selectedCount > 0
            opacity: enabled ? 1.0 : ui.theme.itemOpacityDisabled
            toolTipTitle: qsTrc("symbols", "Delete")
            navigation.panel: root.navigationPanel
            navigation.name: "DeleteLayer"
            navigation.row: 1001
            onClicked: root.editor.removeSelected()
        }
    }

    ListView {
        id: list

        readonly property int rowHeight: 38
        property int draggedRow: -1
        property int targetRow: -1

        anchors.top: buttons.bottom
        anchors.topMargin: 6
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom

        clip: true
        boundsBehavior: Flickable.StopAtBounds
        spacing: 2
        model: root.editor.layers

        delegate: Item {
            id: row

            readonly property bool isDragged: list.draggedRow === model.index
            //! NOTE: the others make room for the one that is dragged
            readonly property int shift: {
                if (list.draggedRow < 0 || row.isDragged) {
                    return 0
                }
                if (model.index > list.draggedRow && model.index <= list.targetRow) {
                    return -1
                }
                return model.index < list.draggedRow && model.index >= list.targetRow ? 1 : 0
            }

            width: list.width
            height: list.rowHeight
            z: row.isDragged ? 2 : 1

            Rectangle {
                id: content

                width: parent.width
                height: parent.height
                y: row.isDragged ? mouseArea.dragOffset : row.shift * (list.rowHeight + list.spacing)

                Behavior on y {
                    enabled: !row.isDragged && list.draggedRow >= 0 && !AtStyle.reduceMotion
                    NumberAnimation { duration: AtStyle.motionFast }
                }

                radius: AtStyle.controlRadius
                color: modelData.isSelected ? AtStyle.soft
                                            : (mouseArea.containsMouse ? AtStyle.controlHover
                                                                       : (row.isDragged ? AtStyle.controlPressed : "transparent"))

                NavigationControl {
                    id: navigationControl
                    name: "Layer" + model.index
                    panel: root.navigationPanel
                    row: model.index
                    accessible.role: MUAccessible.ListItem
                    accessible.name: modelData.title
                    onTriggered: root.editor.selectLayer(modelData.index, false)
                    onHighlightChanged: {
                        if (navigationControl.highlight) {
                            list.positionViewAtIndex(model.index, ListView.Contain)
                        }
                    }
                }

                NavigationFocusBorder {
                    navigationCtrl: navigationControl
                    drawOutsideParent: false
                }

                SymbolView {
                    id: picture

                    anchors.left: parent.left
                    anchors.leftMargin: 6
                    anchors.verticalCenter: parent.verticalCenter
                    width: 34
                    height: 28

                    definition: modelData.definition
                    color: AtStyle.text
                    maxStaffSpace: 7
                }

                StyledTextLabel {
                    anchors.left: picture.right
                    anchors.leftMargin: 8
                    anchors.right: parent.right
                    anchors.rightMargin: 8
                    anchors.verticalCenter: parent.verticalCenter

                    horizontalAlignment: Text.AlignLeft
                    text: modelData.title
                    font: AtStyle.font(12.5, modelData.isSelected ? Font.DemiBold : Font.Normal)
                    color: modelData.isSelected ? AtStyle.ink : AtStyle.text
                }
            }

            MouseArea {
                id: mouseArea

                property real startY: 0
                property real dragOffset: 0

                anchors.fill: parent
                hoverEnabled: true
                preventStealing: true

                onPressed: function(mouse) {
                    startY = mouse.y
                    dragOffset = 0
                }

                onPositionChanged: function(mouse) {
                    if (!pressed || (list.draggedRow < 0 && Math.abs(mouse.y - startY) < 5)) {
                        return
                    }
                    dragOffset = mouse.y - startY
                    list.draggedRow = model.index
                    var moved = Math.round(dragOffset / (list.rowHeight + list.spacing))
                    list.targetRow = Math.max(0, Math.min(list.count - 1, model.index + moved))
                }

                onReleased: function(mouse) {
                    var from = list.draggedRow
                    var to = list.targetRow
                    list.draggedRow = -1
                    list.targetRow = -1
                    dragOffset = 0
                    if (from < 0) {
                        root.editor.selectLayer(modelData.index, mouse.modifiers & (Qt.ShiftModifier | Qt.ControlModifier))
                    } else if (from !== to) {
                        root.editor.moveLayerRow(from, to)
                    }
                }

                onCanceled: {
                    list.draggedRow = -1
                    list.targetRow = -1
                }
            }
        }
    }
}
