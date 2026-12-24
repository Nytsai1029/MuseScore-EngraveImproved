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

//! NOTE: a symbol of the library with its name
ListItemBlank {
    id: root

    property var item: ({})

    signal menuRequested(real x, real y)

    radius: 12
    normalColor: AtStyle.cell

    navigation.accessible.name: root.item.name

    //! NOTE: the names are short of room, the whole one is in the tooltip
    onHovered: function(isHovered, mouseX, mouseY) {
        if (isHovered && label.truncated) {
            ui.tooltip.show(root, root.item.name)
        } else {
            ui.tooltip.hide(root)
        }
    }

    mouseArea.acceptedButtons: Qt.LeftButton | Qt.RightButton

    SymbolView {
        id: picture

        anchors.top: parent.top
        anchors.topMargin: 8
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        height: 34

        definition: root.item.definition
        color: AtStyle.text
        maxStaffSpace: 11
        scale: pressSpring.value
    }

    StyledTextLabel {
        id: label

        anchors.top: picture.bottom
        anchors.topMargin: 3
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 4
        anchors.rightMargin: 4
        height: 28

        text: root.item.name
        font: AtStyle.font(10.5)
        color: AtStyle.text2
        wrapMode: Text.Wrap
        maximumLineCount: 2
        lineHeight: 0.92
        verticalAlignment: Text.AlignVCenter
    }

    AtSpring {
        id: pressSpring
        target: root.mouseArea.pressed && !AtStyle.reduceMotion ? 1.12 : 1.0
        preset: root.mouseArea.pressed ? AtStyle.springPress : AtStyle.springBouncy
    }
}
