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

Column {
    id: root

    required property var settings
    property string title: ""
    property string name: ""
    property int order: 0
    property alias hint: input.hint
    //! NOTE: the drawing follows while it is typed
    property bool isLive: false

    function edit() {
        input.navigation.requestActive()
        input.selectAll()
    }

    width: parent ? parent.width : 0
    spacing: 4

    StyledTextLabel {
        visible: Boolean(root.title)
        width: parent.width
        horizontalAlignment: Text.AlignLeft
        text: root.title
        font: AtStyle.font(12.5)
        color: AtStyle.text
    }

    TextInputField {
        id: input

        width: parent.width
        currentText: root.settings.values[root.name] ?? ""

        navigation.name: root.name
        navigation.panel: root.settings.navigationPanel
        navigation.row: root.order
        navigation.accessible.name: Boolean(root.title) ? root.title : qsTrc("symbols", "Text")
        navigation.onHighlightChanged: root.settings.showRow(root, navigation.highlight)

        onTextEdited: function(newTextValue) {
            if (root.isLive) {
                root.settings.editor.setValue(root.name, newTextValue)
            }
        }

        onTextEditingFinished: function(newTextValue) {
            root.settings.editor.setValue(root.name, newTextValue)
        }
    }
}
