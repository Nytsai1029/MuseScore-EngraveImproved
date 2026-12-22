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
import QtQuick.Controls 2.15

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Palette 1.0
import MuseScore.Atelier 1.0

import "internal"

//! NOTE: the special characters for the edited text: the categories in the sidebar, the characters as tiles,
//! and what is known about the one under the pointer in the capsule
StyledDialogView {
    id: root

    title: qsTrc("palette", "Special characters")

    objectName: "SpecialCharactersDialog"

    chromeMode: StyledDialogView.Custom
    chromeTitleBarHeight: 48

    contentWidth: 820
    contentHeight: 600
    resizable: true
    modal: false

    background.color: frame.useNativeSidebarGlass ? "transparent" : AtStyle.homeSurface

    readonly property bool isSearching: searchField.hasText

    //! NOTE: the character which the capsule tells about
    property int shownRow: 0
    readonly property var shownCharacter: charactersModel.count > 0
                                          ? charactersModel.character(Math.min(root.shownRow, charactersModel.count - 1))
                                          : ({})

    function categoryTitle() {
        for (var i = 0; i < charactersModel.groups.length; ++i) {
            var categories = charactersModel.groups[i].categories
            for (var j = 0; j < categories.length; ++j) {
                if (categories[j].id === charactersModel.currentCategory) {
                    return categories[j].title
                }
            }
        }
        return ""
    }

    function groupOfCategory(category) {
        for (var i = 0; i < charactersModel.groups.length; ++i) {
            var categories = charactersModel.groups[i].categories
            if (categories.length > 0 && category >= categories[0].id && category <= categories[categories.length - 1].id) {
                return i
            }
        }
        return 0
    }

    onNavigationActivateRequested: {
        searchField.navigation.requestActive()
    }

    Component.onCompleted: {
        charactersModel.load()
    }

    SpecialCharactersModel {
        id: charactersModel

        searchText: searchField.searchText

        onModelReset: {
            root.shownRow = 0
            charactersView.positionViewAtBeginning()
        }
    }

    AtDialogFrame {
        id: frame

        anchors.fill: parent

        dialog: root
        sidebarWidth: 228
        contentMoving: charactersView.moving

        sidebarData: [
            SearchField {
                id: searchField

                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.margins: 10

                hint: qsTrc("palette", "Search by name or code")

                navigation.name: "Search"
                navigation.panel: categoriesView.navigation
                navigation.row: 0
            },

            StyledListView {
                id: categoriesView

                //! NOTE: one group is open at a time
                property int openGroup: 0

                anchors.top: searchField.bottom
                anchors.topMargin: 12
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.leftMargin: 10
                anchors.rightMargin: 10

                spacing: 2
                bottomMargin: 12

                navigation.name: "Categories"
                navigation.section: root.navigationSection
                navigation.order: 1

                model: {
                    var lines = []
                    for (var i = 0; i < charactersModel.groups.length; ++i) {
                        var group = charactersModel.groups[i]
                        var hasList = group.categories.length > 1
                        lines.push({ title: group.title, detail: group.detail, group: i, isGroup: hasList,
                                     category: hasList ? -1 : group.categories[0].id })
                        if (hasList && categoriesView.openGroup === i) {
                            for (var j = 0; j < group.categories.length; ++j) {
                                lines.push({ title: group.categories[j].title, detail: "", group: i, isGroup: false, isInGroup: true,
                                             category: group.categories[j].id })
                            }
                        }
                    }
                    return lines
                }

                delegate: ListItemBlank {
                    id: line

                    readonly property bool isOpen: modelData.isGroup && categoriesView.openGroup === modelData.group
                    readonly property bool isInGroup: Boolean(modelData.isInGroup)

                    implicitHeight: line.isInGroup ? 28 : 32
                    radius: AtStyle.controlRadius
                    isSelected: !root.isSearching && charactersModel.currentCategory === modelData.category

                    navigation.name: modelData.title
                    navigation.panel: categoriesView.navigation
                    navigation.row: 1 + model.index
                    navigation.accessible.name: modelData.title
                    navigation.accessible.row: model.index

                    onClicked: {
                        if (modelData.isGroup) {
                            var group = modelData.group
                            categoriesView.openGroup = line.isOpen ? -1 : group
                            return
                        }

                        searchField.clear()
                        charactersModel.currentCategory = modelData.category
                    }

                    StyledTextLabel {
                        id: titleLabel

                        anchors.left: parent.left
                        anchors.leftMargin: line.isInGroup ? 20 : 10
                        anchors.right: detailLabel.visible ? detailLabel.left : (arrow.visible ? arrow.left : parent.right)
                        anchors.rightMargin: 6
                        anchors.verticalCenter: parent.verticalCenter

                        horizontalAlignment: Text.AlignLeft
                        text: modelData.title
                        font: AtStyle.font(line.isInGroup ? 12 : 13, (line.isSelected || !line.isInGroup) ? Font.DemiBold : Font.Normal)
                        color: line.isSelected ? AtStyle.ink : (line.isInGroup ? AtStyle.text2 : AtStyle.text)
                    }

                    StyledTextLabel {
                        id: detailLabel

                        anchors.right: arrow.left
                        anchors.rightMargin: 4
                        anchors.verticalCenter: parent.verticalCenter
                        width: Math.min(implicitWidth, 92)

                        visible: Boolean(modelData.detail)
                        horizontalAlignment: Text.AlignRight
                        text: modelData.detail
                        font: AtStyle.font(11)
                        color: AtStyle.text3
                    }

                    AtIcon {
                        id: arrow

                        anchors.right: parent.right
                        anchors.rightMargin: 6
                        anchors.verticalCenter: parent.verticalCenter

                        width: 12
                        height: 12
                        visible: modelData.isGroup
                        name: "chevron-right"
                        color: AtStyle.text3
                        rotation: line.isOpen ? 90 : 0
                    }
                }
            }
        ]

        AtDialogTitle {
            id: titleItem

            anchors.left: parent.left
            anchors.leftMargin: 24
            anchors.right: parent.right
            anchors.rightMargin: 24

            caption: root.title
            text: root.isSearching ? searchField.searchText : root.categoryTitle()
        }

        GridView {
            id: charactersView

            readonly property int columns: Math.max(1, Math.floor(width / 60))

            anchors.top: titleItem.bottom
            anchors.topMargin: 14
            anchors.left: parent.left
            anchors.leftMargin: 22
            anchors.right: parent.right
            anchors.rightMargin: 14
            anchors.bottom: parent.bottom

            clip: true
            boundsBehavior: Flickable.StopAtBounds
            maximumFlickVelocity: ui.theme.flickableMaxVelocity
            bottomMargin: frame.footerClearance

            cellWidth: Math.floor((width - 10) / columns)
            cellHeight: 60

            model: charactersModel

            ScrollBar.vertical: StyledScrollBar {
                policy: ScrollBar.AsNeeded
                bottomPadding: frame.footerClearance
            }

            NavigationPanel {
                id: charactersPanel
                name: "Characters"
                section: root.navigationSection
                order: 2
                enabled: charactersView.visible
                direction: NavigationPanel.Both
                accessible.name: titleItem.text
            }

            delegate: Item {
                width: charactersView.cellWidth
                height: charactersView.cellHeight

                ListItemBlank {
                    id: tile

                    anchors.fill: parent
                    anchors.margins: 2

                    radius: 12
                    normalColor: AtStyle.cell

                    navigation.name: model.glyphCode
                    navigation.panel: charactersPanel
                    navigation.row: Math.floor(model.index / charactersView.columns)
                    navigation.column: model.index % charactersView.columns
                    navigation.accessible.name: Boolean(model.glyphName) ? model.glyphName : model.glyphText

                    navigation.onActiveChanged: {
                        if (navigation.active) {
                            root.shownRow = model.index
                            charactersView.positionViewAtIndex(model.index, GridView.Contain)
                        }
                    }

                    onHovered: function(isHovered) {
                        if (isHovered) {
                            root.shownRow = model.index
                        }
                    }

                    onClicked: {
                        charactersModel.insert(model.index)
                    }

                    SpecialCharacterGlyph {
                        anchors.fill: parent
                        anchors.margins: 6

                        text: model.glyphText
                        glyphFont: model.glyphFont
                        maximumPixelSize: 30

                        scale: pressSpring.value
                    }

                    AtSpring {
                        id: pressSpring
                        target: tile.mouseArea.pressed && !AtStyle.reduceMotion ? 1.18 : 1.0
                        preset: tile.mouseArea.pressed ? AtStyle.springPress : AtStyle.springBouncy
                    }
                }
            }
        }

        StyledTextLabel {
            anchors.centerIn: charactersView

            visible: charactersModel.count === 0
            text: qsTrc("global", "No results found")
            font: AtStyle.font(13)
            color: AtStyle.text2
        }

        footerData: Item {
            anchors.fill: parent

            SpecialCharacterGlyph {
                id: shownGlyph

                anchors.left: parent.left
                anchors.leftMargin: -8
                anchors.verticalCenter: parent.verticalCenter
                width: 44
                height: 38

                visible: charactersModel.count > 0
                text: root.shownCharacter.text ?? ""
                glyphFont: root.shownCharacter.font ?? ui.theme.bodyFont
                maximumPixelSize: 34
            }

            StyledTextLabel {
                anchors.left: shownGlyph.right
                anchors.leftMargin: 10
                anchors.right: codeLabel.left
                anchors.rightMargin: 12
                anchors.verticalCenter: parent.verticalCenter

                horizontalAlignment: Text.AlignLeft
                text: root.shownCharacter.name ?? ""
                font: AtStyle.font(13, Font.Medium)
                color: AtStyle.text
            }

            StyledTextLabel {
                id: codeLabel

                anchors.right: parent.right
                anchors.rightMargin: 12
                anchors.verticalCenter: parent.verticalCenter

                text: root.shownCharacter.code ?? ""
                font: AtStyle.tabularFont(12, Font.Medium)
                color: AtStyle.text2
            }
        }
    }
}
