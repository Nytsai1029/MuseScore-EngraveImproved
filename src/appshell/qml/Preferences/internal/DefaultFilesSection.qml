/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited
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
import QtQuick.Layouts 1.15

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0

BaseSection {
    id: root

    sectionKey: "defaultFiles"
    title: qsTrc("appshell/preferences", "Default files")

    navigation.direction: NavigationPanel.Both

    property alias model: view.model

    StyledTextLabel {
        width: parent.width
        visible: root.atelierStyle

        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.WordWrap
        font: AtStyle.font(12, Font.Normal)
        color: AtStyle.text2
        text: qsTrc("appshell/preferences", "Applied automatically when creating new scores.")
    }

    StyledListView {
        id: view

        width: parent.width
        height: contentHeight

        spacing: root.atelierStyle ? 0 : 4
        interactive: false

        delegate: Column {
            width: ListView.view.width

            Rectangle {
                width: parent.width
                height: 1
                visible: root.atelierStyle && model.index > 0
                color: AtStyle.dividerHairline
            }

            RowLayout {
                width: parent.width
                height: root.atelierStyle ? 42 : 30

                spacing: root.columnSpacing

                StyledTextLabel {
                    id: titleLabel
                    Layout.preferredWidth: root.columnWidth
                    text: model.title + ":"
                    horizontalAlignment: Text.AlignLeft
                    font: root.atelierStyle ? AtStyle.font(13, Font.Normal) : ui.theme.bodyFont
                    color: root.atelierStyle ? AtStyle.text : ui.theme.fontPrimaryColor
                }

                FilePicker {
                    Layout.fillWidth: true

                    dialogTitle: model.chooseTitle
                    filter: model.pathFilter
                    dir: model.directory

                    path: model.path

                    navigation: root.navigation
                    navigationRowOrderStart: model.index
                    pathFieldTitle: titleLabel.text

                    onPathEdited: function(newPath) {
                        model.path = newPath
                    }
                }
            }
        }
    }
}
