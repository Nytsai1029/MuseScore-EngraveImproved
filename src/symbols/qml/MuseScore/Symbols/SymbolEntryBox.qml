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

//! NOTE: the box in which a symbol is typed, close to what is selected in the score, with the symbols that are meant.
//! It fills the page, and only the box itself takes the mouse
Item {
    id: root

    property var backdrop: null
    //! NOTE: the paint view of the score
    property var notationView: null
    //! NOTE: the part of the page which the panes leave free
    property rect freeArea: Qt.rect(0, 0, width, height)

    property NavigationSection navigationSection: null
    property int navigationOrder: 0

    readonly property bool isOpen: entryModel.isOpen

    signal closed()

    SymbolEntryModel {
        id: entryModel

        viewMatrix: Boolean(root.notationView) ? root.notationView.matrix : undefined

        Component.onCompleted: load()

        onIsOpenChanged: {
            if (entryModel.isOpen) {
                prv.updatePlace()
                Qt.callLater(prv.startTyping)
            } else {
                root.closed()
            }
        }

        onSelectionRectChanged: {
            if (entryModel.isOpen) {
                prv.updatePlace()
            }
        }
    }

    QtObject {
        id: prv

        property real boxX: 0
        property real boxY: 0
        property bool isAbove: false
        readonly property real maxHeight: field.height + 20 + 6 * list.rowHeight + 12

        //! NOTE: while the box is open, what is typed must never reach the score
        function closeWithoutKeyboard() {
            if (entryModel.isOpen && !field.activeFocus) {
                entryModel.close()
            }
        }

        function startTyping() {
            field.navigation.requestActive()
            field.ensureActiveFocus() // it can be the active control without having the keyboard
            field.selectAll()
        }

        //! NOTE: under the selection, or over it if there is no room; in the middle if nothing is selected
        function updatePlace() {
            var area = root.freeArea
            var selection = entryModel.selectionRect
            var hasSelection = selection.width > 0 || selection.height > 0
            var left = area.x + (area.width - box.width) / 2
            var top = area.y + area.height / 3
            prv.isAbove = false

            if (hasSelection && Boolean(root.notationView)) {
                var pos = root.notationView.mapToItem(root, selection.x, selection.y)
                left = pos.x - 16
                top = pos.y + selection.height + 14
                if (top + prv.maxHeight > area.y + area.height) {
                    prv.isAbove = true
                    top = pos.y - 14
                }
            }

            prv.boxX = Math.max(area.x + 8, Math.min(area.x + area.width - box.width - 8, left))
            prv.boxY = prv.isAbove ? Math.max(area.y + prv.maxHeight, top)
                                   : Math.max(area.y + 8, Math.min(area.y + area.height - prv.maxHeight, top))
        }
    }

    //! NOTE: a press beside the box closes it, and still does what it does in the score
    MouseArea {
        anchors.fill: parent
        enabled: entryModel.isOpen
        propagateComposedEvents: true
        onPressed: function(mouse) {
            entryModel.close()
            mouse.accepted = false
        }
    }

    AtSpring {
        id: openSpring
        target: entryModel.isOpen ? 1.0 : 0.0
        preset: entryModel.isOpen ? AtStyle.springPopover : AtStyle.springRetract
    }

    AtGlassSurface {
        id: box

        tier: "popover"
        backdrop: root.backdrop
        radius: AtStyle.popoverRadius
        clipContent: true
        materialize: Math.max(0.0, Math.min(1.0, openSpring.value))

        x: Math.round(prv.boxX)
        y: Math.round(prv.isAbove ? prv.boxY - height : prv.boxY)
        width: 364
        height: field.height + 20 + (list.count > 0 ? list.height + 8 : 0) + (errorLabel.visible ? errorLabel.height + 8 : 0)

        visible: openSpring.value > 0.004
        enabled: entryModel.isOpen

        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
            onWheel: function(wheel) { wheel.accepted = true }
        }

        NavigationPanel {
            id: entryPanel
            name: "SymbolEntry"
            section: root.navigationSection
            order: root.navigationOrder
            enabled: entryModel.isOpen
            accessible.name: qsTrc("symbols", "Enter symbol")
        }

        TextInputField {
            id: field

            anchors.top: parent.top
            anchors.topMargin: 10
            anchors.left: parent.left
            anchors.leftMargin: 10
            anchors.right: parent.right
            anchors.rightMargin: 10
            height: 34

            hint: qsTrc("symbols", "Symbol")
            currentText: entryModel.text
            inputField.font: AtStyle.font(15)

            background.color: AtStyle.field
            background.radius: 10

            navigation.name: "SymbolEntryField"
            navigation.panel: entryPanel
            navigation.order: 1
            navigation.accessible.name: qsTrc("symbols", "Enter symbol")
            navigation.accessible.value: list.count > 0 && Boolean(list.currentItem) ? list.currentItem.title : field.currentText

            navigation.onNavigationEvent: function(event) {
                if (event.type === NavigationEvent.Up || event.type === NavigationEvent.Down) {
                    entryModel.moveCurrent(event.type === NavigationEvent.Up ? -1 : 1)
                    event.accepted = true
                }
            }

            onActiveFocusChanged: {
                if (!field.activeFocus) {
                    Qt.callLater(Qt.callLater, prv.closeWithoutKeyboard)
                }
            }

            onTextEdited: function(newTextValue) {
                entryModel.text = newTextValue
            }
            //! NOTE: the field gives up the keyboard after Return, whatever came of it
            onAccepted: {
                entryModel.accept()
                if (entryModel.isOpen) {
                    Qt.callLater(prv.startTyping)
                }
            }
            onEscaped: entryModel.close()
        }

        StyledTextLabel {
            id: errorLabel

            anchors.top: field.bottom
            anchors.topMargin: 8
            anchors.left: parent.left
            anchors.leftMargin: 16
            anchors.right: parent.right
            anchors.rightMargin: 16

            visible: Boolean(entryModel.error)
            horizontalAlignment: Text.AlignLeft
            wrapMode: Text.WordWrap
            text: entryModel.error
            font: AtStyle.font(12, Font.Medium)
            color: AtStyle.guide
        }

        ListView {
            id: list

            readonly property int rowHeight: 42

            anchors.top: errorLabel.visible ? errorLabel.bottom : field.bottom
            anchors.topMargin: 8
            anchors.left: parent.left
            anchors.leftMargin: 6
            anchors.right: parent.right
            anchors.rightMargin: 6
            height: Math.min(6, count) * rowHeight

            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: entryModel
            currentIndex: entryModel.currentRow
            highlightFollowsCurrentItem: false
            onCurrentIndexChanged: positionViewAtIndex(currentIndex, ListView.Contain)

            ScrollBar.vertical: StyledScrollBar { policy: ScrollBar.AsNeeded }

            delegate: Item {
                id: row

                readonly property string title: model.title
                readonly property bool isCurrent: ListView.isCurrentItem
                readonly property var steps: model.steps

                width: list.width
                height: list.rowHeight

                Rectangle {
                    anchors.fill: parent
                    anchors.margins: 1
                    radius: AtStyle.concentric(AtStyle.popoverRadius, 6)
                    color: row.isCurrent ? AtStyle.accent : (rowMouseArea.containsMouse ? AtStyle.controlHover : "transparent")
                }

                Row {
                    id: pictures

                    anchors.left: parent.left
                    anchors.leftMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    width: Math.min(110, implicitWidth)
                    spacing: 3

                    Repeater {
                        model: Math.min(3, row.steps.length)

                        delegate: Row {
                            spacing: 3

                            AtIcon {
                                anchors.verticalCenter: parent.verticalCenter
                                visible: model.index > 0
                                size: 10
                                name: "arrow-right"
                                color: row.isCurrent ? "#FFFFFF" : AtStyle.text3
                            }

                            SymbolView {
                                width: row.steps.length > 1 ? 28 : 48
                                height: 32
                                definition: row.steps[model.index].definition
                                color: row.isCurrent ? "#FFFFFF" : AtStyle.text
                                maxStaffSpace: 7
                            }
                        }
                    }
                }

                Column {
                    anchors.left: pictures.right
                    anchors.leftMargin: 10
                    anchors.right: parent.right
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter

                    StyledTextLabel {
                        width: parent.width
                        horizontalAlignment: Text.AlignLeft
                        text: model.title
                        font: AtStyle.font(13, row.isCurrent ? Font.DemiBold : Font.Medium)
                        color: row.isCurrent ? "#FFFFFF" : AtStyle.text
                    }

                    StyledTextLabel {
                        width: parent.width
                        horizontalAlignment: Text.AlignLeft
                        text: model.detail
                        font: AtStyle.font(11)
                        color: row.isCurrent ? Qt.rgba(1, 1, 1, 0.82) : AtStyle.text2
                    }
                }

                MouseArea {
                    id: rowMouseArea

                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        entryModel.currentRow = model.index
                        entryModel.accept()
                    }
                }
            }
        }
    }
}
