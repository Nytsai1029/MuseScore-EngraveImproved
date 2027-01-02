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

//! NOTE: what is not needed often. It is open from the start if one of the settings in it is in use
Column {
    id: root

    required property var settings
    property int order: 0
    //! NOTE: of the settings in it
    property var names: []
    //! NOTE: another one: look again whether it should be open
    property var subject: null
    property bool isOpen: false
    //! NOTE: otherwise its settings are always shown
    property bool hasHeader: true

    default property alias content: contentColumn.data

    function update() {
        root.isOpen = root.settings.editor.isAnyAdjusted(root.names)
    }

    onSubjectChanged: Qt.callLater(root.update)
    Component.onCompleted: root.update()

    width: parent ? parent.width : 0
    spacing: 6

    ListItemBlank {
        id: header

        width: parent.width
        height: 28
        radius: 8
        visible: root.hasHeader

        navigation.name: "More"
        navigation.panel: root.settings.navigationPanel
        navigation.row: root.order
        navigation.accessible.name: moreLabel.text
        navigation.onHighlightChanged: root.settings.showRow(header, navigation.highlight)

        onClicked: root.isOpen = !root.isOpen

        StyledIconLabel {
            id: arrow
            anchors.left: parent.left
            anchors.leftMargin: 2
            anchors.verticalCenter: parent.verticalCenter
            iconCode: root.isOpen ? IconCode.SMALL_ARROW_DOWN : IconCode.SMALL_ARROW_RIGHT
            color: AtStyle.text2
        }

        StyledTextLabel {
            id: moreLabel
            anchors.left: arrow.right
            anchors.leftMargin: 4
            anchors.verticalCenter: parent.verticalCenter
            text: qsTrc("symbols", "More options")
            font: AtStyle.font(12.5)
            color: AtStyle.text2
        }
    }

    Column {
        id: contentColumn
        width: parent.width
        spacing: 6
        visible: root.isOpen || !root.hasHeader
    }
}
