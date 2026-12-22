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
import MuseScore.InstrumentsScene 1.0
import MuseScore.Atelier 1.0

//! NOTE: the instruments of a family, or those which a search has found
Item {
    id: root

    required property InstrumentListModel instrumentsModel

    //! NOTE: with a button on each line which adds the instrument to the score
    property bool canAdd: true

    property int bottomInset: 0

    property alias navigation: instrumentsView.navigation
    property alias searching: searchField.hasText
    readonly property alias moving: instrumentsView.moving

    //! NOTE: the selected instruments should be added to the score, or the dialog is done if only one is wanted
    signal submitRequested()

    function clearSearch() {
        searchField.clear()
    }

    function focusInstrument(instrumentIndex) {
        instrumentsView.positionViewAtIndex(instrumentIndex, ListView.Center)
    }

    SearchField {
        id: searchField

        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right

        navigation.name: "SearchInstruments"
        navigation.panel: instrumentsView.navigation
        navigation.row: 1
        navigation.column: 0

        onSearchTextChanged: {
            root.instrumentsModel.setSearchText(searchText)
        }
    }

    StyledListView {
        id: instrumentsView

        anchors.top: searchField.bottom
        anchors.topMargin: 10
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom

        spacing: 2
        bottomMargin: root.bottomInset

        model: root.instrumentsModel

        navigation.name: "InstrumentsView"
        accessible.name: qsTrc("instruments", "Instruments")

        delegate: ListItemBlank {
            id: item

            property var itemModel: model

            readonly property bool isAddShown: root.canAdd && (mouseArea.containsMouse || addButton.mouseArea.containsMouse
                                                               || item.isSelected)

            implicitHeight: 36
            radius: 10

            isSelected: model.isSelected

            navigation.name: model.name
            navigation.panel: instrumentsView.navigation
            navigation.row: 2 + model.index
            navigation.column: 0
            navigation.accessible.name: nameLabel.text
            navigation.accessible.description: model.description
            navigation.accessible.row: model.index

            onNavigationTriggered: {
                root.submitRequested()
            }

            onClicked: {
                root.instrumentsModel.selectInstrument(model.index)
            }

            onDoubleClicked: {
                root.submitRequested()
            }

            StyledTextLabel {
                id: nameLabel

                anchors.left: parent.left
                anchors.leftMargin: 14
                anchors.right: traitsBox.visible ? traitsBox.left : (root.canAdd ? addButton.left : parent.right)
                anchors.rightMargin: 6
                anchors.verticalCenter: parent.verticalCenter

                horizontalAlignment: Text.AlignLeft
                text: model.name
                font: AtStyle.font(13, item.isSelected ? Font.DemiBold : Font.Normal)
                color: item.isSelected ? AtStyle.ink : AtStyle.text
            }

            StyledDropdown {
                id: traitsBox

                anchors.right: root.canAdd ? addButton.left : parent.right
                anchors.rightMargin: 6
                anchors.verticalCenter: parent.verticalCenter

                width: 88
                height: 24
                background.radius: height / 2

                label.anchors.leftMargin: 10
                dropIcon.anchors.rightMargin: 6

                visible: traitsBox.count > 1

                navigation.name: "TraitsBox"
                navigation.panel: instrumentsView.navigation
                navigation.row: item.navigation.row
                navigation.column: 1
                navigation.accessible.name: nameLabel.text + " " + qsTrc("instruments", "traits")
                navigation.accessible.row: item.itemModel.index

                model: item.itemModel.traits
                currentIndex: item.itemModel.currentTraitIndex

                onActivated: function(index, value) {
                    item.itemModel.currentTraitIndex = index
                }
            }

            AtToolButton {
                id: addButton

                anchors.right: parent.right
                anchors.rightMargin: 6
                anchors.verticalCenter: parent.verticalCenter

                width: 24
                height: 24
                pill: true
                shape: "plus"
                checked: item.isSelected
                checkedStyle: "accentGlass"
                visible: root.canAdd
                opacity: item.isAddShown ? 1.0 : 0.0

                toolTipTitle: qsTrc("instruments", "Add selected instruments to score")

                navigation.name: "Add"
                navigation.panel: instrumentsView.navigation
                navigation.row: item.navigation.row
                navigation.column: 2
                navigation.enabled: item.isAddShown

                onClicked: {
                    if (!item.isSelected) {
                        root.instrumentsModel.selectInstrument(item.itemModel.index)
                    }
                    root.submitRequested()
                }

                Behavior on opacity {
                    enabled: !AtStyle.reduceMotion
                    NumberAnimation { duration: AtStyle.motionFast }
                }
            }
        }
    }
}
