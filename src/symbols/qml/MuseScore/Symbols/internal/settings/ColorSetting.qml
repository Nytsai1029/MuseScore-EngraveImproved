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

//! NOTE: without a color of its own, it has the one of the music
SettingRow {
    id: root

    readonly property bool hasOwn: Boolean(root.value)
    property color usual: "#000000"

    AtToolButton {
        anchors.right: picker.left
        anchors.rightMargin: 4
        anchors.verticalCenter: parent.verticalCenter
        width: 24
        height: 24
        visible: root.hasOwn

        shape: "undo"
        toolTipTitle: qsTrc("symbols", "Color of the music")
        contentColor: AtStyle.text2

        navigation.name: root.name + ".reset"
        navigation.panel: root.settings.navigationPanel
        navigation.row: root.order
        navigation.column: 1
        navigation.onHighlightChanged: root.showIf(navigation.highlight)

        onClicked: root.settings.editor.setValue(root.name, "")
    }

    ColorPicker {
        id: picker

        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        width: 64
        height: 26

        color: root.hasOwn ? root.value : root.usual

        navigation.name: root.name
        navigation.panel: root.settings.navigationPanel
        navigation.row: root.order
        navigation.accessible.name: root.title
        navigation.onHighlightChanged: root.showIf(navigation.highlight)

        onNewColorSelected: function(newColor) {
            root.settings.editor.setValue(root.name, newColor.toString())
        }
    }
}
