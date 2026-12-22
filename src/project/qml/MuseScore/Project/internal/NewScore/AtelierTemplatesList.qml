/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited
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
import MuseScore.Project 1.0
import MuseScore.Atelier 1.0

//! NOTE: the templates of a category (or those which a search has found), beside the first page of the chosen one
Item {
    id: root

    required property TemplatesModel templatesModel

    property string caption: ""
    property int bottomInset: 0

    property alias navigation: templatesView.navigation
    readonly property alias moving: templatesView.moving

    signal submitRequested()

    function endSearch() {
        if (searchField.hasText) {
            root.templatesModel.saveCurrentCategory()
            searchField.clear()
        }
    }

    AtDialogTitle {
        id: title

        anchors.left: parent.left
        anchors.leftMargin: 24
        width: listColumn.width

        caption: root.caption
        text: {
            var titles = root.templatesModel.categoriesTitles
            var index = root.templatesModel.currentCategoryIndex
            return index >= 0 && index < titles.length ? titles[index] : ""
        }
    }

    Item {
        id: listColumn

        anchors.top: title.bottom
        anchors.topMargin: 14
        anchors.left: parent.left
        anchors.leftMargin: 20
        anchors.bottom: parent.bottom
        width: 272

        SearchField {
            id: searchField

            anchors.left: parent.left
            anchors.right: parent.right

            navigation.name: "Search"
            navigation.panel: templatesView.navigation
            navigation.row: 1

            onSearchTextChanged: {
                root.templatesModel.setSearchText(searchText)
            }
        }

        StyledListView {
            id: templatesView

            anchors.top: searchField.bottom
            anchors.topMargin: 10
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom

            spacing: 2
            bottomMargin: root.bottomInset

            navigation.name: "Template"
            accessible.name: qsTrc("project/newscore", "Template")

            model: root.templatesModel.templatesTitles
            currentIndex: root.templatesModel.currentTemplateIndex

            delegate: ListItemBlank {
                id: item

                implicitHeight: 36
                radius: 10
                isSelected: root.templatesModel.currentTemplateIndex === model.index

                navigation.name: modelData
                navigation.panel: templatesView.navigation
                navigation.row: 2 + model.index
                navigation.accessible.name: nameLabel.text
                navigation.accessible.row: model.index

                StyledTextLabel {
                    id: nameLabel

                    anchors.fill: parent
                    anchors.leftMargin: 14
                    anchors.rightMargin: 8

                    horizontalAlignment: Text.AlignLeft
                    text: modelData
                    font: AtStyle.font(13, item.isSelected ? Font.DemiBold : Font.Normal)
                    color: item.isSelected ? AtStyle.ink : AtStyle.text
                }

                onClicked: {
                    root.templatesModel.currentTemplateIndex = model.index
                }

                onDoubleClicked: {
                    root.templatesModel.currentTemplateIndex = model.index
                    root.submitRequested()
                }
            }
        }

        StyledTextLabel {
            anchors.centerIn: templatesView
            visible: templatesView.count === 0
            text: qsTrc("global", "No results found")
            font: AtStyle.font(13)
            color: AtStyle.text2
        }
    }
}
