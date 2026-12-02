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

    readonly property int sideMargin: 28
    readonly property int maxContentWidth: 780

    function scrollToPage(pageIndex) {
        var item = pagesRepeater.itemAt(pageIndex)
        if (!Boolean(item) || !item.visible) {
            return
        }

        var maxContentY = Math.max(0, contentHeight - height)
        contentY = Math.min(pagesColumn.y + item.y - 8, maxContentY)
    }

    contentWidth: width
    contentHeight: pagesColumn.y + pagesColumn.height + 32

    Column {
        id: pagesColumn

        x: root.sideMargin
        y: 8
        width: Math.min(root.width - 2 * root.sideMargin, root.maxContentWidth)

        spacing: 36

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
                spacing: 14

                Row {
                    spacing: 8

                    StyledTextLabel {
                        anchors.baseline: pageTitleLabel.baseline

                        visible: Boolean(pageItem.page.group)
                        text: pageItem.page.group
                        font: AtStyle.font(13)
                        color: AtStyle.text3
                    }

                    StyledTextLabel {
                        anchors.baseline: pageTitleLabel.baseline

                        visible: Boolean(pageItem.page.group)
                        text: "›"
                        font: AtStyle.font(13)
                        color: AtStyle.text3
                    }

                    StyledTextLabel {
                        id: pageTitleLabel

                        text: pageItem.page.title
                        font: AtStyle.font(18, Font.DemiBold)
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

                //! NOTE: matching text styles appear as clickable jump rows opening that style in Text styles
                Column {
                    width: parent.width
                    spacing: 4
                    visible: pageItem.page.code === "text-styles" && root.matchedTextStyles.length > 0

                    Repeater {
                        model: pageItem.page.code === "text-styles" ? root.matchedTextStyles : []

                        delegate: FlatButton {
                            id: styleMatchRow

                            width: parent.width
                            height: 32
                            transparent: true
                            isClickOnKeyNavTriggered: true

                            backgroundItem: Rectangle {
                                radius: 7
                                color: styleMatchRow.mouseArea.pressed
                                       ? AtStyle.pressed
                                       : (styleMatchRow.mouseArea.containsMouse ? AtStyle.hover : AtStyle.cell)

                                NavigationFocusBorder {
                                    navigationCtrl: styleMatchRow.navigation
                                }
                            }

                            contentItem: Item {
                                implicitWidth: 0
                                implicitHeight: 0
                            }

                            StyledTextLabel {
                                anchors.left: parent.left
                                anchors.leftMargin: 12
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
                                anchors.rightMargin: 12
                                anchors.verticalCenter: parent.verticalCenter
                                spacing: 8

                                StyledTextLabel {
                                    anchors.verticalCenter: parent.verticalCenter
                                    visible: modelData.modifiedCount > 0
                                    text: qsTrc("notation/engravingoptions", "%n changed option(s)", "",
                                                modelData.modifiedCount)
                                    font: AtStyle.font(11.5)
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
