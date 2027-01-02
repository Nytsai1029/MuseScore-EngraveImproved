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

//! NOTE: ways to begin, as long as nothing is drawn
Row {
    id: root

    property NavigationPanel navigationPanel: NavigationPanel {
        name: "EmptyCanvas"
        enabled: root.visible
        direction: NavigationPanel.Horizontal
        accessible.name: qsTrc("symbols", "Tools")
    }

    //! NOTE: how wide it can be
    property int maximumWidth: 1000

    signal chosen(string what)

    spacing: 8

    Repeater {
        model: [
            { what: "text", icon: "text", title: qsTrc("symbols", "Text") },
            { what: "glyph", icon: "glyph", title: qsTrc("symbols", "Glyph") },
            { what: "draw", icon: "freehand", title: qsTrc("symbols", "Draw") },
            { what: "import", icon: "import", title: qsTrc("symbols", "Import SVG") }
        ]

        delegate: ListItemBlank {
            width: Math.min(92, (root.maximumWidth - 3 * root.spacing) / 4)
            height: 64
            radius: 12
            normalColor: AtStyle.dark ? "#2C2F37" : "#F3F4F8"

            navigation.name: modelData.what
            navigation.panel: root.navigationPanel
            navigation.column: model.index
            navigation.accessible.name: modelData.title

            onClicked: root.chosen(modelData.what)

            SymbolToolIcon {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: parent.top
                anchors.topMargin: 14
                name: modelData.icon
                color: AtStyle.text
            }

            StyledTextLabel {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 10
                text: modelData.title
                font: AtStyle.font(12)
                color: AtStyle.text
            }
        }
    }
}
