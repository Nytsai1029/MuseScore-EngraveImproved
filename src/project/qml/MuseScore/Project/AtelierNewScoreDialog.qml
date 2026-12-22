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
import MuseScore.InstrumentsScene 1.0
import MuseScore.NotationScene 1.0
import MuseScore.Atelier 1.0

import "internal/NewScore"

//! NOTE: a new score in two steps: what it is made of (instruments or a template), and its title and first bars,
//! beside the real first page of the score which will be created
StyledDialogView {
    id: root

    title: qsTrc("project", "New score")

    objectName: "NewScoreDialog"

    chromeMode: StyledDialogView.Custom
    chromeTitleBarHeight: 48

    contentWidth: 1080
    contentHeight: 700
    resizable: true

    background.color: frame.useNativeSidebarGlass ? "transparent" : AtStyle.homeSurface

    property bool isFromTemplate: false
    property bool isDetailsStep: false

    readonly property bool canCreate: root.isFromTemplate ? Boolean(theTemplatesModel.currentTemplatePath)
                                                          : theInstrumentsOnScoreModel.count > 0

    function scoreInfo() {
        var info = {
            title: details.title,
            subtitle: details.subtitle,
            composer: details.composer,
            lyricist: details.lyricist,
            copyright: details.copyright,
            keySignature: theInfoModel.keySignature,
            timeSignature: theInfoModel.timeSignature,
            timeSignatureType: theInfoModel.timeSignatureType,
            withTempo: theInfoModel.withTempo,
            tempo: theInfoModel.tempo,
            withPickupMeasure: theInfoModel.withPickupMeasure,
            pickupTimeSignature: theInfoModel.pickupTimeSignature,
            measureCount: theInfoModel.measureCount
        }

        if (root.isFromTemplate) {
            info["templatePath"] = theTemplatesModel.currentTemplatePath
        } else {
            info["scoreOrder"] = theInstrumentsOnScoreModel.currentOrder()
            info["instruments"] = theInstrumentsOnScoreModel.instruments()
        }

        return info
    }

    function createScore() {
        if (root.canCreate && newScoreModel.createScore(root.scoreInfo())) {
            root.activateParentOnClose = false
            root.accept()
        }
    }

    function focusOnStep() {
        if (root.isDetailsStep) {
            details.focusOnFirst()
        } else if (root.isFromTemplate) {
            categoriesView.navigation.requestActive()
        } else {
            families.focusOnCurrent()
        }
    }

    onNavigationActivateRequested: {
        root.focusOnStep()
    }

    onIsDetailsStepChanged: {
        Qt.callLater(root.focusOnStep)
    }

    Component.onCompleted: {
        root.isFromTemplate = newScoreModel.preferredScoreCreationMode() === "FromTemplate"
        theInstrumentsOnScoreModel.load()
        theInstrumentsModel.load(true, "")
        theTemplatesModel.load()
        theInfoModel.init()
    }

    NewScoreModel {
        id: newScoreModel
    }

    InstrumentListModel {
        id: theInstrumentsModel

        onFocusRequested: function(groupIndex, instrumentIndex) {
            families.scrollToGroup(groupIndex)
            instrumentsPage.focusInstrument(instrumentIndex)
        }
    }

    InstrumentsOnScoreListModel {
        id: theInstrumentsOnScoreModel
    }

    TemplatesModel {
        id: theTemplatesModel
    }

    AdditionalInfoModel {
        id: theInfoModel
    }

    Item {
        id: popupsAnchorItem
        anchors.fill: parent
        anchors.margins: 8
    }

    AtDialogFrame {
        id: frame

        anchors.fill: parent

        dialog: root
        sidebarWidth: root.isDetailsStep ? 364 : 224
        contentMoving: instrumentsPage.moving || templatesPage.moving

        sidebarData: [
            Item {
                anchors.fill: parent

                visible: !root.isDetailsStep

                AtSegmented {
                    id: sourceSwitch

                    x: 10
                    y: 10

                    pill: true
                    fontSize: 12.5
                    segmentWidth: (parent.width - 20 - 2 * trackPadding - segmentSpacing) / 2

                    model: [
                        { title: qsTrc("instruments", "Instruments"), value: false },
                        { title: qsTrc("project/newscore", "Template"), value: true }
                    ]
                    currentValue: root.isFromTemplate

                    navigationPanel: sourcePanel

                    onActivated: function(value) {
                        root.isFromTemplate = value
                    }

                    NavigationPanel {
                        id: sourcePanel
                        name: "ChooseTabPanel"
                        section: root.navigationSection
                        order: 1
                        enabled: sourceSwitch.visible
                        direction: NavigationPanel.Horizontal
                    }
                }

                AtelierInstrumentFamilies {
                    id: families

                    anchors.top: sourceSwitch.bottom
                    anchors.topMargin: 12
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10

                    visible: !root.isFromTemplate

                    instrumentsModel: theInstrumentsModel

                    navigation.section: root.navigationSection
                    navigation.order: 2

                    onChosen: {
                        instrumentsPage.endSearch()
                    }
                }

                StyledListView {
                    id: categoriesView

                    anchors.fill: families

                    visible: root.isFromTemplate
                    spacing: 2
                    bottomMargin: 12

                    navigation.name: "Category"
                    navigation.section: root.navigationSection
                    navigation.order: 2
                    accessible.name: qsTrc("project/newscore", "Category")

                    model: theTemplatesModel.categoriesTitles

                    delegate: AtListRow {
                        width: ListView.view.width

                        text: modelData
                        checked: theTemplatesModel.currentCategoryIndex === model.index
                        drawFocusBorderInsideRect: true

                        navigation.name: modelData
                        navigation.panel: categoriesView.navigation
                        navigation.row: model.index
                        navigation.accessible.row: model.index

                        onClicked: {
                            theTemplatesModel.currentCategoryIndex = model.index
                            templatesPage.endSearch()
                        }
                    }
                }
            },

            AtelierScoreDetails {
                id: details

                width: 364
                height: parent.height

                visible: root.isDetailsStep

                infoModel: theInfoModel
                popupsAnchorItem: popupsAnchorItem

                navigationSection: root.navigationSection
                navigationOrderStart: 2
            }
        ]

        AtelierInstrumentsPage {
            id: instrumentsPage

            anchors.fill: parent

            visible: !root.isDetailsStep && !root.isFromTemplate

            caption: root.title
            bottomInset: frame.footerClearance

            instrumentsModel: theInstrumentsModel
            instrumentsOnScoreModel: theInstrumentsOnScoreModel

            navigationSection: root.navigationSection
            navigationOrderStart: 3
        }

        AtelierTemplatesList {
            id: templatesPage

            anchors.fill: parent

            visible: !root.isDetailsStep && root.isFromTemplate

            caption: root.title
            bottomInset: frame.footerClearance

            templatesModel: theTemplatesModel

            navigation.section: root.navigationSection
            navigation.order: 3

            onSubmitRequested: {
                root.createScore()
            }
        }

        // The desk with the page: a template in the first step, the new score itself in the second one
        Rectangle {
            id: desk

            readonly property bool isShown: root.isDetailsStep || root.isFromTemplate

            x: root.isDetailsStep ? 0 : 312
            width: parent.width - x
            height: parent.height

            visible: isShown
            color: AtStyle.canvas

            Loader {
                id: pageLoader

                anchors.fill: parent
                anchors.bottomMargin: frame.footerClearance

                active: desk.isShown && root.canCreate

                sourceComponent: Item {
                    id: pageArea

                    function zoomIn() {
                        pageView.zoomIn()
                    }

                    function zoomOut() {
                        pageView.zoomOut()
                    }

                    readonly property var scoreInfo: root.scoreInfo()
                    readonly property string scoreKey: JSON.stringify(scoreInfo)

                    onScoreKeyChanged: {
                        updateTimer.restart()
                    }

                    Component.onCompleted: {
                        updateTimer.restart()
                    }

                    //! NOTE: the score is made again when the typing pauses, not with each letter
                    Timer {
                        id: updateTimer

                        interval: 180

                        onTriggered: {
                            pageView.showScore(pageArea.scoreInfo)
                            frame.markContentDirty()
                        }
                    }

                    Shortcut {
                        sequences: [StandardKey.ZoomIn]
                        onActivated: pageView.zoomIn()
                    }

                    Shortcut {
                        sequences: [StandardKey.ZoomOut]
                        onActivated: pageView.zoomOut()
                    }

                    StyledViewScrollAndZoomArea {
                        anchors.fill: parent

                        horizontalScrollbarSize: pageView.horizontalScrollbarSize
                        startHorizontalScrollPosition: pageView.startHorizontalScrollPosition

                        verticalScrollbarSize: pageView.verticalScrollbarSize
                        startVerticalScrollPosition: pageView.startVerticalScrollPosition

                        NewScorePaintView {
                            id: pageView

                            objectName: "NewScorePreview"
                            anchors.fill: parent

                            model: newScoreModel
                        }

                        onPinchToZoom: function(scale, pos) {
                            pageView.pinchToZoom(scale, pos)
                        }

                        onScrollHorizontal: function(newPos) {
                            pageView.scrollHorizontal(newPos)
                        }

                        onScrollVertical: function(newPos) {
                            pageView.scrollVertical(newPos)
                        }
                    }
                }
            }
        }

        footerData: [
            Row {
                anchors.left: parent.left
                anchors.leftMargin: -8
                anchors.verticalCenter: parent.verticalCenter

                visible: pageLoader.active
                spacing: 2

                NavigationPanel {
                    id: zoomPanel
                    name: "ZoomPanel"
                    section: root.navigationSection
                    order: 90
                    enabled: pageLoader.active
                }

                AtToolButton {
                    pill: true
                    shape: "minus"
                    toolTipTitle: qsTrc("project/newscore", "Zoom out")

                    navigation.name: "ZOOM_OUT"
                    navigation.panel: zoomPanel
                    navigation.column: 1

                    onClicked: {
                        pageLoader.item.zoomOut()
                    }
                }

                AtToolButton {
                    pill: true
                    shape: "plus"
                    toolTipTitle: qsTrc("project/newscore", "Zoom in")

                    navigation.name: "ZOOM_IN"
                    navigation.panel: zoomPanel
                    navigation.column: 2

                    onClicked: {
                        pageLoader.item.zoomIn()
                    }
                }
            },

            AtDialogButtons {
                anchors.fill: parent

                description: !root.isDetailsStep && !root.isFromTemplate && Boolean(theInstrumentsModel.selectedInstrument)
                             ? theInstrumentsModel.selectedInstrument.description : ""

                navigationPanel.section: root.navigationSection
                navigationPanel.order: 100

                buttons: [
                    { id: "cancel", title: qsTrc("global", "Cancel") },
                    { id: "back", title: qsTrc("global", "Back"), visible: root.isDetailsStep },
                    { id: "next", title: qsTrc("global", "Next"), visible: !root.isDetailsStep, enabled: root.canCreate },
                    { id: "done", title: qsTrc("global", "Done"), accent: true, enabled: root.canCreate }
                ]

                onButtonClicked: function(buttonId) {
                    switch (buttonId) {
                    case "cancel":
                        root.reject()
                        break
                    case "back":
                        root.isDetailsStep = false
                        break
                    case "next":
                        root.isDetailsStep = true
                        break
                    case "done":
                        root.createScore()
                        break
                    }
                }
            }
        ]
    }
}
