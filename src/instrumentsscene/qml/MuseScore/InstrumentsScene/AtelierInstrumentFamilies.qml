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

//! NOTE: the families of instruments, for the sidebar of a dialog
Item {
    id: root

    required property InstrumentListModel instrumentsModel

    property alias navigation: groupsView.navigation

    //! NOTE: a family has been chosen, so a search should end
    signal chosen()

    function focusOnCurrent() {
        var item = groupsView.itemAtIndex(Math.max(0, root.instrumentsModel.currentGroupIndex))
        if (item && item.navigation) {
            item.navigation.requestActive()
        }
    }

    function scrollToGroup(groupIndex) {
        groupsView.positionViewAtIndex(groupIndex, ListView.Contain)
    }

    StyledDropdown {
        id: genreBox

        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right

        navigation.name: "genreBox"
        navigation.panel: groupsView.navigation
        navigation.row: 1

        background.radius: height / 2

        model: root.instrumentsModel.genres
        currentIndex: root.instrumentsModel.currentGenreIndex

        onActivated: function(index, value) {
            root.instrumentsModel.currentGenreIndex = index
            root.chosen()
        }
    }

    StyledListView {
        id: groupsView

        anchors.top: genreBox.bottom
        anchors.topMargin: 10
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom

        spacing: 2
        bottomMargin: 12

        navigation.name: "FamilyView"
        accessible.name: qsTrc("instruments", "Family")

        model: root.instrumentsModel.groups

        delegate: AtListRow {
            width: ListView.view.width

            text: modelData
            checked: root.instrumentsModel.currentGroupIndex === model.index
            drawFocusBorderInsideRect: true

            navigation.name: modelData
            navigation.panel: groupsView.navigation
            navigation.row: 2 + model.index
            navigation.accessible.row: model.index

            onClicked: {
                root.instrumentsModel.currentGroupIndex = model.index
                root.chosen()
            }
        }
    }
}
