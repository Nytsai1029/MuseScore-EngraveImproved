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

StyledDialogView {
    id: root

    property bool canSelectMultipleInstruments: true
    property string currentInstrumentId: ""

    title: root.canSelectMultipleInstruments ? qsTrc("instruments", "Add or remove instruments")
                                             : qsTrc("instruments", "Select instrument")

    objectName: "InstrumentsDialog"

    chromeMode: StyledDialogView.Custom
    chromeTitleBarHeight: 48

    contentWidth: root.canSelectMultipleInstruments ? 1000 : 640
    contentHeight: 620
    resizable: true

    background.color: frame.useNativeSidebarGlass ? "transparent" : AtStyle.homeSurface

    readonly property bool canSubmit: root.canSelectMultipleInstruments ? theInstrumentsOnScoreModel.count > 0
                                                                        : Boolean(theInstrumentsModel.selectedInstrument)

    onNavigationActivateRequested: {
        families.focusOnCurrent()
    }

    function submit() {
        if (!root.canSubmit) {
            return
        }

        var result = {}
        if (root.canSelectMultipleInstruments) {
            result["instruments"] = theInstrumentsOnScoreModel.instruments()
            result["scoreOrder"] = theInstrumentsOnScoreModel.currentOrder()
        } else {
            result["instruments"] = [ theInstrumentsModel.selectedInstrument ]
            result["scoreOrder"] = undefined
        }

        root.ret = { errcode: 0, value: result }
        root.hide()
    }

    Component.onCompleted: {
        theInstrumentsOnScoreModel.load()
        theInstrumentsModel.load(root.canSelectMultipleInstruments, root.currentInstrumentId)
    }

    InstrumentsOnScoreListModel {
        id: theInstrumentsOnScoreModel
    }

    InstrumentListModel {
        id: theInstrumentsModel

        onFocusRequested: function(groupIndex, instrumentIndex) {
            families.scrollToGroup(groupIndex)
            page.focusInstrument(instrumentIndex)
        }
    }

    AtDialogFrame {
        id: frame

        anchors.fill: parent

        dialog: root
        contentMoving: page.moving

        sidebarData: AtelierInstrumentFamilies {
            id: families

            anchors.fill: parent
            anchors.margins: 10

            instrumentsModel: theInstrumentsModel

            navigation.section: root.navigationSection
            navigation.order: 2

            onChosen: {
                page.endSearch()
            }
        }

        AtelierInstrumentsPage {
            id: page

            anchors.fill: parent

            caption: root.title
            bottomInset: frame.footerClearance

            instrumentsModel: theInstrumentsModel
            instrumentsOnScoreModel: root.canSelectMultipleInstruments ? theInstrumentsOnScoreModel : null

            navigationSection: root.navigationSection
            navigationOrderStart: 3

            onSubmitRequested: {
                root.submit()
            }
        }

        footerData: AtDialogButtons {
            anchors.fill: parent

            description: Boolean(theInstrumentsModel.selectedInstrument) ? theInstrumentsModel.selectedInstrument.description : ""

            navigationPanel.section: root.navigationSection
            navigationPanel.order: 100

            buttons: [
                { id: "cancel", title: qsTrc("global", "Cancel") },
                { id: "ok", title: qsTrc("global", "OK"), accent: true, enabled: root.canSubmit }
            ]

            onButtonClicked: function(buttonId) {
                if (buttonId === "ok") {
                    root.submit()
                } else {
                    root.reject()
                }
            }
        }
    }
}
