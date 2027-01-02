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

SettingRow {
    id: root

    property var choices: []
    //! NOTE: what is chosen is a line, which can be opened
    property bool isLine: false

    AtToolButton {
        anchors.right: dropdown.left
        anchors.rightMargin: 4
        anchors.verticalCenter: parent.verticalCenter
        visible: root.isLine

        icon: IconCode.EDIT
        toolTipTitle: qsTrc("symbols", "Edit line…")
        contentColor: AtStyle.text

        navigation.name: root.name + ".edit"
        navigation.panel: root.settings.navigationPanel
        navigation.row: root.order
        navigation.column: 1
        navigation.onHighlightChanged: root.showIf(navigation.highlight)

        onClicked: root.settings.editor.editLine(root.name)
    }

    StyledDropdown {
        id: dropdown

        anchors.fill: parent

        model: root.choices
        currentIndex: indexOfValue(root.value)

        navigation.name: root.name
        navigation.panel: root.settings.navigationPanel
        navigation.row: root.order
        navigation.accessible.name: root.title + " " + currentText
        navigation.onHighlightChanged: root.showIf(navigation.highlight)

        onActivated: function(index, value) {
            root.settings.editor.setValue(root.name, value)
        }
    }
}
