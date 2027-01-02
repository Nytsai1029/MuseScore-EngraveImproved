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
import QtQuick.Controls

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0
import MuseScore.Symbols 1.0

//! NOTE: what there is already, to start from one of them
Item {
    id: root

    required property SymbolEditorModel editor

    property NavigationPanel navigationPanel: NavigationPanel {
        name: "ReadyLooks"
        direction: NavigationPanel.Both
        accessible.name: title.text
    }

    AtSectionTitle {
        id: title

        anchors.top: parent.top
        anchors.left: parent.left
        text: qsTrc("symbols", "Start from")
    }

    GridView {
        id: view

        readonly property int columns: 2

        anchors.top: title.bottom
        anchors.topMargin: 8
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.rightMargin: -8
        anchors.bottom: parent.bottom

        clip: true
        boundsBehavior: Flickable.StopAtBounds
        cellWidth: Math.floor((width - 8) / columns)
        cellHeight: 84

        model: root.editor.readyLooks

        ScrollBar.vertical: StyledScrollBar { policy: ScrollBar.AsNeeded }

        delegate: Item {
            width: view.cellWidth
            height: view.cellHeight

            SymbolTile {
                anchors.fill: parent
                anchors.margins: 2

                item: modelData

                navigation.name: modelData.id
                navigation.panel: root.navigationPanel
                navigation.row: Math.floor(model.index / view.columns)
                navigation.column: model.index % view.columns
                navigation.onActiveChanged: {
                    if (navigation.active) {
                        view.positionViewAtIndex(model.index, GridView.Contain)
                    }
                }

                onClicked: root.editor.takeLook(modelData.id)
            }
        }
    }
}
