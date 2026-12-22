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

//! NOTE: the content of a dialog where instruments are chosen, beside the families in its sidebar:
//! the instruments of the family, and the score which is made of them
Item {
    id: root

    required property InstrumentListModel instrumentsModel

    //! NOTE: null if only one instrument is wanted
    property InstrumentsOnScoreListModel instrumentsOnScoreModel: null

    property string caption: ""
    property int bottomInset: 0

    property NavigationSection navigationSection: null
    property int navigationOrderStart: 0

    readonly property bool hasScore: Boolean(root.instrumentsOnScoreModel)
    readonly property bool moving: picker.moving || (Boolean(scoreLoader.item) && scoreLoader.item.moving)

    //! NOTE: the one instrument which is wanted has been chosen
    signal submitRequested()

    function endSearch() {
        if (picker.searching) {
            root.instrumentsModel.saveCurrentGroup()
            picker.clearSearch()
        }
    }

    function focusInstrument(instrumentIndex) {
        picker.focusInstrument(instrumentIndex)
    }

    AtDialogTitle {
        id: title

        anchors.left: parent.left
        anchors.leftMargin: 24
        anchors.right: picker.right

        caption: root.caption
        text: {
            var groups = root.instrumentsModel.groups
            var index = root.instrumentsModel.currentGroupIndex
            return index >= 0 && index < groups.length ? groups[index] : ""
        }
    }

    AtelierInstrumentPicker {
        id: picker

        anchors.top: title.bottom
        anchors.topMargin: 14
        anchors.left: parent.left
        anchors.leftMargin: 20
        anchors.bottom: parent.bottom
        width: root.hasScore ? Math.round((root.width - 60) * 0.46) : root.width - 40

        instrumentsModel: root.instrumentsModel
        canAdd: root.hasScore
        bottomInset: root.bottomInset

        navigation.section: root.navigationSection
        navigation.order: root.navigationOrderStart

        onSubmitRequested: {
            if (!root.hasScore) {
                root.submitRequested()
                return
            }

            root.instrumentsOnScoreModel.addInstruments(root.instrumentsModel.selectedInstrumentIdList())
            Qt.callLater(scoreLoader.item.scrollViewToEnd)
        }
    }

    Rectangle {
        anchors.top: parent.top
        anchors.topMargin: 20
        anchors.left: picker.right
        anchors.leftMargin: 20
        anchors.right: parent.right
        anchors.rightMargin: 20
        anchors.bottom: parent.bottom
        anchors.bottomMargin: root.bottomInset

        visible: root.hasScore
        radius: AtStyle.paneRadius
        color: AtStyle.cardSurface
        border.width: 1
        border.color: AtStyle.cardBorder

        Loader {
            id: scoreLoader

            anchors.fill: parent
            anchors.margins: 14

            active: root.hasScore

            sourceComponent: AtelierInstrumentsOnScore {
                instrumentsOnScoreModel: root.instrumentsOnScoreModel

                navigation.section: root.navigationSection
                navigation.order: root.navigationOrderStart + 1
            }
        }
    }
}
