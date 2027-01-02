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

//! NOTE: the name of a setting, and its control on the right
Item {
    id: root

    //! NOTE: the SymbolSettings it belongs to
    required property var settings
    property string title: ""
    property string name: ""
    property int order: 0
    property int controlWidth: 126
    readonly property var value: root.settings.values[root.name]

    default property alias control: slot.data

    function showIf(isFocused) {
        root.settings.showRow(root, isFocused)
    }

    width: parent ? parent.width : 0
    height: 30

    StyledTextLabel {
        anchors.left: parent.left
        anchors.right: slot.left
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        horizontalAlignment: Text.AlignLeft
        text: root.title
        font: AtStyle.font(12.5)
        color: AtStyle.text
    }

    Item {
        id: slot
        anchors.right: parent.right
        width: root.controlWidth
        height: parent.height
    }
}
