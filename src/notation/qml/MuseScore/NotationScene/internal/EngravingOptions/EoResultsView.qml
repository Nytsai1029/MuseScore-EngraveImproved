/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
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
import MuseScore.NotationScene 1.0
import MuseScore.Atelier 1.0

//! NOTE: the options of all the pages which a search finds, or which are changed, page by page
StyledFlickable {
    id: root

    //! NOTE: the EoPage objects
    required property var pages

    //! NOTE: how many options of each page are found, in the order of the pages
    required property var shownCounts

    //! NOTE: text styles matching the active search / changed-only filter
    property var matchedTextStyles: []

    //! NOTE: the EngravingOptionsModel
    required property var optionsModel

    property var searchWords: []
    property bool modifiedOnly: false

    property var session: null

    property NavigationPanel navigationPanel: null

    property int topInset: 0
    property int bottomInset: 0

    readonly property bool isScrolled: contentY > 4
    readonly property bool isActivelyScrolling: moving || dragging
    readonly property real scrollPosition: contentY

    readonly property int sideMargin: 24
    readonly property int maxContentWidth: 780

    function scrollToPage(pageIndex) {
        var item = pagesRepeater.itemAt(pageIndex)
        if (!Boolean(item) || !item.visible) {
            return
        }

        var maxContentY = Math.max(0, contentHeight - height)
        var target = pagesColumn.y + item.y - root.topInset - 10
        contentY = Math.max(0, Math.min(target, maxContentY))
    }

    contentWidth: width
    contentHeight: pagesColumn.y + pagesColumn.height + root.bottomInset + 24

    Column {
        id: pagesColumn

        x: root.sideMargin
        y: root.topInset + 8
        width: Math.min(Math.max(0, root.width - 2 * root.sideMargin), root.maxContentWidth)

        spacing: 28

        Repeater {
            id: pagesRepeater

            model: root.pages

            delegate: Column {
                id: pageItem

                readonly property var page: modelData
                readonly property int pageIndex: index
                readonly property int shownCount: root.shownCounts[index] === undefined ? 0 : root.shownCounts[index]

                width: pagesColumn.width
                visible: shownCount > 0
                spacing: 10

                Item {
                    width: parent.width
                    height: Math.max(28, pageHeaderRow.implicitHeight)

                    Row {
                        id: pageHeaderRow

                        anchors.left: parent.left
                        anchors.right: openPageBtn.left
                        anchors.rightMargin: 12
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 6

                        StyledTextLabel {
                            anchors.baseline: pageTitleLabel.baseline

                            visible: Boolean(pageItem.page.group)
                            text: pageItem.page.group
                            font: AtStyle.font(12, Font.Medium)
                            color: AtStyle.text3
                        }

                        StyledTextLabel {
                            anchors.baseline: pageTitleLabel.baseline

                            visible: Boolean(pageItem.page.group)
                            text: "›"
                            font: AtStyle.font(12)
                            color: AtStyle.text3
                        }

                        StyledTextLabel {
                            id: pageTitleLabel

                            text: pageItem.page.title
                            font: AtStyle.font(16, Font.DemiBold)
                            color: AtStyle.text
                        }
                    }

                    AtToolButton {
                        id: openPageBtn

                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        height: 24
                        pill: true

                        text: qsTrc("notation/engravingoptions", "Open page ›")
                        textFont: AtStyle.font(12, Font.Medium)
                        contentColor: AtStyle.ink

                        navigation.panel: root.navigationPanel
                        navigation.row: (pageItem.pageIndex + 1) * 500000 - 1
                        navigation.column: 1
                        navigation.name: "OpenPage_" + pageItem.page.code

                        onClicked: {
                            if (Boolean(root.session)) {
                                root.session.openPage(pageItem.page.code, "")
                            }
                        }
                    }
                }

                //! NOTE: the options of a page are made when the page has something to show
                Loader {
                    width: parent.width

                    active: pageItem.shownCount > 0 && pageItem.page.code !== "text-styles"
                    visible: active

                    sourceComponent: EoPageContent {
                        page: pageItem.page
                        optionsModel: root.optionsModel
                        session: root.session

                        searchWords: root.searchWords
                        modifiedOnly: root.modifiedOnly

                        navigationPanel: root.navigationPanel
                        navigationRowStart: (pageItem.pageIndex + 1) * 500000
                    }
                }

                //! NOTE: matching text styles appear inside an elevated Z0 card as clickable jump rows
                Rectangle {
                    width: parent.width
                    height: textStyleMatchesColumn.implicitHeight + 12
                    visible: pageItem.page.code === "text-styles" && root.matchedTextStyles.length > 0

                    radius: 12
                    color: AtStyle.cardSurface
                    border.width: 1
                    border.color: AtStyle.cardBorder

                    Column {
                        id: textStyleMatchesColumn

                        x: 8
                        y: 6
                        width: parent.width - 16
                        spacing: 0

                        Repeater {
                            model: pageItem.page.code === "text-styles" ? root.matchedTextStyles : []

                            delegate: Column {
                                width: textStyleMatchesColumn.width
                                spacing: 0

                                Rectangle {
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.leftMargin: 8
                                    anchors.rightMargin: 8
                                    height: 1
                                    visible: index > 0
                                    color: AtStyle.dividerHairline
                                }

                                FlatButton {
                                    id: styleMatchRow

                                    width: parent.width
                                    height: 36
                                    transparent: true
                                    isClickOnKeyNavTriggered: true

                                    backgroundItem: Rectangle {
                                        radius: AtStyle.controlRadius
                                        color: styleMatchRow.mouseArea.pressed
                                               ? AtStyle.controlPressed
                                               : (styleMatchRow.mouseArea.containsMouse ? AtStyle.controlHover : "transparent")

                                        NavigationFocusBorder {
                                            navigationCtrl: styleMatchRow.navigation
                                            border.color: AtStyle.focusRing
                                        }
                                    }

                                    contentItem: Item {
                                        implicitWidth: 0
                                        implicitHeight: 0
                                    }

                                    Rectangle {
                                        id: styleMatchDot
                                        anchors.left: parent.left
                                        anchors.leftMargin: 10
                                        anchors.verticalCenter: parent.verticalCenter
                                        width: 6
                                        height: 6
                                        radius: 3
                                        visible: modelData.modifiedCount > 0
                                        color: AtStyle.accent
                                    }

                                    StyledTextLabel {
                                        anchors.left: parent.left
                                        anchors.leftMargin: modelData.modifiedCount > 0 ? 22 : 10
                                        anchors.right: styleMatchRight.left
                                        anchors.rightMargin: 8
                                        anchors.verticalCenter: parent.verticalCenter

                                        horizontalAlignment: Text.AlignLeft
                                        text: modelData.name
                                        font: AtStyle.font(13, Font.Medium)
                                        color: AtStyle.text
                                    }

                                    Row {
                                        id: styleMatchRight

                                        anchors.right: parent.right
                                        anchors.rightMargin: 10
                                        anchors.verticalCenter: parent.verticalCenter
                                        spacing: 8

                                        StyledTextLabel {
                                            anchors.verticalCenter: parent.verticalCenter
                                            visible: modelData.modifiedCount > 0
                                            text: qsTrc("notation/engravingoptions", "%n changed option(s)", "",
                                                        modelData.modifiedCount)
                                            font: AtStyle.font(12)
                                            color: AtStyle.ink
                                        }

                                        StyledTextLabel {
                                            anchors.verticalCenter: parent.verticalCenter
                                            text: qsTrc("notation/engravingoptions", "Edit text style ›")
                                            font: AtStyle.font(12, Font.Medium)
                                            color: AtStyle.text2
                                        }
                                    }

                                    navigation.panel: root.navigationPanel
                                    navigation.row: (pageItem.pageIndex + 1) * 500000 + index
                                    navigation.column: 1
                                    navigation.name: "MatchedTextStyle_" + modelData.code
                                    navigation.accessible.name: modelData.name

                                    onClicked: {
                                        if (Boolean(root.session)) {
                                            root.session.openPage("text-styles", modelData.code)
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
