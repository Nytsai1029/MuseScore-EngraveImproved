/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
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
import QtQuick
import QtQuick.Controls

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0
import MuseScore.Symbols 1.0

import "internal"

//! NOTE: the symbols in the library pane (the Atelier skin): what the score uses, what was used last, the ones
//! of the user, and the ones that come with the app. A click puts a symbol at the selection
Item {
    id: root

    property NavigationSection navigationSection: null
    property int navigationOrderStart: 1

    SymbolLibraryModel {
        id: libraryModel

        searchText: searchField.searchText
        active: root.visible
        columns: Math.max(2, Math.floor(symbolsView.width / 84))

        Component.onCompleted: load()
    }

    NavigationPanel {
        id: headerPanel
        name: "SymbolLibraryHeader"
        section: root.navigationSection
        order: root.navigationOrderStart
        enabled: root.enabled && root.visible
        direction: NavigationPanel.Horizontal
    }

    NavigationPanel {
        id: symbolsPanel
        name: "SymbolLibrary"
        section: root.navigationSection
        order: root.navigationOrderStart + 1
        enabled: root.enabled && root.visible
        direction: NavigationPanel.Both
        accessible.name: qsTrc("symbols", "Symbols")
    }

    Item {
        id: header

        width: parent.width
        height: 46

        SearchField {
            id: searchField

            anchors.left: parent.left
            anchors.leftMargin: 10
            anchors.right: addButton.left
            anchors.rightMargin: 6
            anchors.verticalCenter: parent.verticalCenter
            height: 30

            hint: qsTrc("symbols", "Search symbols")

            background.color: AtStyle.field
            background.radius: height / 2
            background.border.color: AtStyle.dividerHairline

            navigation.name: "SearchSymbols"
            navigation.panel: headerPanel
            navigation.order: 1

            Keys.onEscapePressed: searchField.clear()
        }

        AtToolButton {
            id: addButton

            anchors.right: parent.right
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter

            shape: "plus"
            contentColor: AtStyle.text
            checked: addMenu.isMenuOpened
            checkedStyle: "soft"
            toolTipTitle: qsTrc("symbols", "New symbol")

            navigation.name: "AddSymbol"
            navigation.panel: headerPanel
            navigation.order: 2

            onClicked: {
                addMenu.toggleOpened([
                    { id: "0", title: qsTrc("symbols", "New symbol…") },
                    { id: "1", title: qsTrc("symbols", "New line…") },
                    { id: "2", title: qsTrc("symbols", "New notehead…") },
                    { id: "3", title: qsTrc("symbols", "New box or contour…") },
                    { id: "", title: "" },
                    { id: "performanceNotes", title: qsTrc("symbols", "Add performance notes") },
                    { id: "", title: "" },
                    { id: "import", title: qsTrc("symbols", "Import symbols…") },
                    { id: "export", title: qsTrc("symbols", "Export My symbols…"), enabled: libraryModel.hasOwn() }
                ])
            }

            StyledMenuLoader {
                id: addMenu

                onHandleMenuItem: function(itemId) {
                    switch (itemId) {
                    case "performanceNotes": Qt.callLater(libraryModel.addPerformanceNotes); break
                    case "import": Qt.callLater(libraryModel.importFile); break
                    case "export": Qt.callLater(libraryModel.exportOwn); break
                    default: Qt.callLater(libraryModel.create, parseInt(itemId))
                    }
                }
            }
        }
    }

    StyledListView {
        id: symbolsView

        readonly property int tileHeight: 78

        anchors.top: header.bottom
        anchors.bottom: errorBar.visible ? errorBar.top : parent.bottom
        anchors.left: parent.left
        anchors.leftMargin: 10
        anchors.right: parent.right
        anchors.rightMargin: 10

        clip: true
        spacing: 0
        bottomMargin: 10
        scrollBarThickness: 4
        scrollBarPolicy: ScrollBar.AsNeeded

        model: libraryModel

        function showRow(row) {
            symbolsView.positionViewAtIndex(row, ListView.Contain)
        }

        //! NOTE: a click changes the groups at the top; what is under the mouse stays there
        property string firstKey: ""
        property real firstOffset: 0

        Connections {
            target: libraryModel

            function onModelAboutToBeReset() {
                var row = symbolsView.indexAt(1, symbolsView.contentY + 1)
                var item = row >= 0 ? symbolsView.itemAtIndex(row) : null
                symbolsView.firstKey = item && symbolsView.contentY > 0 ? libraryModel.rowKey(row) : ""
                symbolsView.firstOffset = item ? symbolsView.contentY - item.y : 0
            }

            function onRowsChanged() {
                var row = symbolsView.firstKey ? libraryModel.rowOf(symbolsView.firstKey) : -1
                if (row >= 0) {
                    symbolsView.forceLayout()
                    symbolsView.positionViewAtIndex(row, ListView.Beginning)
                    symbolsView.contentY += symbolsView.firstOffset
                    symbolsView.returnToBounds()
                }
            }
        }

        delegate: Item {
            id: row

            readonly property int rowIndex: model.index

            width: ListView.view ? ListView.view.width : 0
            height: model.isTitle ? 32 : symbolsView.tileHeight + 4

            FlatButton {
                id: titleButton

                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 26
                visible: model.isTitle

                transparent: true
                isClickOnKeyNavTriggered: true

                navigation.name: "Group_" + model.group
                navigation.panel: symbolsPanel
                navigation.row: row.rowIndex
                navigation.column: 0
                navigation.enabled: titleButton.visible
                navigation.accessible.name: model.title
                navigation.onHighlightChanged: {
                    if (navigation.highlight) {
                        symbolsView.showRow(row.rowIndex)
                    }
                }

                backgroundItem: Rectangle {
                    radius: AtStyle.controlRadius
                    color: titleButton.mouseArea.containsMouse ? AtStyle.controlHover : "transparent"

                    NavigationFocusBorder {
                        navigationCtrl: titleButton.navigation
                        border.color: AtStyle.focusRing
                    }
                }

                contentItem: Item {
                    implicitWidth: 0
                    implicitHeight: 0
                }

                AtIcon {
                    id: arrow

                    anchors.left: parent.left
                    anchors.leftMargin: 4
                    anchors.verticalCenter: parent.verticalCenter
                    size: 12
                    name: "chevron-right"
                    color: AtStyle.text3
                    rotation: model.isOpen ? 90 : 0
                }

                AtSectionTitle {
                    anchors.left: arrow.right
                    anchors.leftMargin: 4
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    text: model.title
                }

                onClicked: libraryModel.toggleGroup(model.group)
            }

            Row {
                anchors.fill: parent
                anchors.topMargin: 2
                visible: !model.isTitle
                spacing: 4

                Repeater {
                    model: row.visible && Boolean(items) ? items : []

                    delegate: SymbolTile {
                        width: Math.floor((row.width - (libraryModel.columns - 1) * 4) / libraryModel.columns)
                        height: symbolsView.tileHeight

                        item: modelData

                        navigation.name: modelData.id
                        navigation.panel: symbolsPanel
                        navigation.row: row.rowIndex
                        navigation.column: model.index
                        navigation.onHighlightChanged: {
                            if (navigation.highlight) {
                                symbolsView.showRow(row.rowIndex)
                            }
                        }

                        onClicked: function(mouse) {
                            if (mouse && mouse.button === Qt.RightButton) {
                                var pos = mapToItem(symbolsView, mouse.x, mouse.y)
                                contextMenu.item = modelData
                                contextMenu.show(Qt.point(pos.x, pos.y), libraryModel.menuItems(modelData))
                                return
                            }
                            libraryModel.insert(modelData)
                        }
                    }
                }
            }
        }

        ContextMenuLoader {
            id: contextMenu

            property var item: ({})

            onHandleMenuItem: function(itemId) {
                Qt.callLater(libraryModel.handleMenuItem, itemId, contextMenu.item)
            }
        }
    }

    StyledTextLabel {
        anchors.top: header.bottom
        anchors.topMargin: 16
        anchors.left: parent.left
        anchors.leftMargin: 14

        visible: symbolsView.count === 0 && Boolean(searchField.searchText)
        text: qsTrc("global", "No results found")
        color: AtStyle.text2
    }

    Rectangle {
        id: errorBar

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 8
        height: errorLabel.implicitHeight + 16

        visible: Boolean(libraryModel.error)
        radius: AtStyle.controlRadius
        color: AtStyle.controlPressed

        StyledTextLabel {
            id: errorLabel

            anchors.fill: parent
            anchors.margins: 8
            text: libraryModel.error
            font: AtStyle.font(12, Font.Medium)
            color: AtStyle.text
            wrapMode: Text.WordWrap
        }
    }
}
