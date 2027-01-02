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
import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0
import MuseScore.Symbols 1.0

//! NOTE: pictures to choose from
Grid {
    id: root

    required property var settings
    property string name: ""
    property int order: 0
    property var looks: []

    width: parent ? parent.width : 0
    columns: root.looks.length > 10 ? 6 : 5
    spacing: 4
    bottomPadding: 4

    Repeater {
        model: root.looks

        delegate: ListItemBlank {
            id: tile

            width: Math.floor((root.width - root.spacing * (root.columns - 1)) / root.columns)
            height: 38
            radius: 9
            normalColor: AtStyle.cell
            isSelected: root.settings.values[root.name] === modelData.value

            navigation.name: root.name + "." + modelData.value
            navigation.panel: root.settings.navigationPanel
            navigation.row: root.order + Math.floor(model.index / root.columns)
            navigation.column: model.index % root.columns
            navigation.accessible.name: modelData.title
            navigation.onHighlightChanged: root.settings.showRow(tile, navigation.highlight)

            onHovered: function(isHovered) {
                if (isHovered) {
                    ui.tooltip.show(tile, modelData.title)
                } else {
                    ui.tooltip.hide(tile)
                }
            }

            onClicked: root.settings.editor.setValue(root.name, modelData.value)

            SymbolView {
                anchors.fill: parent
                anchors.leftMargin: 5
                anchors.rightMargin: 5
                anchors.topMargin: 8
                anchors.bottomMargin: 8
                definition: modelData.definition
                color: AtStyle.text
                maxStaffSpace: 9
            }
        }
    }
}
