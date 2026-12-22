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

//! NOTE: the instruments of the score from top to bottom, held together by a bracket as at the start of a system
Item {
    id: root

    required property InstrumentsOnScoreListModel instrumentsOnScoreModel

    property int bottomInset: 0

    property alias navigation: instrumentsView.navigation
    readonly property alias moving: instrumentsView.moving

    //! NOTE: the upper end of a bracket: a wing which gets thinner outwards
    component BracketHook: Canvas {
        readonly property color ink: AtStyle.text2

        x: 4
        width: 13
        height: 8

        onInkChanged: requestPaint()

        onPaint: {
            var ctx = getContext("2d")
            ctx.reset()
            ctx.fillStyle = ink
            ctx.beginPath()
            ctx.moveTo(0, 8)
            ctx.lineTo(0, 4)
            ctx.quadraticCurveTo(8, 4, 13, 0)
            ctx.quadraticCurveTo(9, 6.5, 3, 7)
            ctx.lineTo(3, 8)
            ctx.closePath()
            ctx.fill()
        }
    }

    function scrollViewToEnd() {
        instrumentsView.positionViewAtEnd()
    }

    StyledTextLabel {
        id: titleLabel

        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: buttons.left
        anchors.rightMargin: 12
        height: buttons.height

        horizontalAlignment: Text.AlignLeft
        text: qsTrc("instruments", "Your score")
        font: AtStyle.font(15, Font.DemiBold)
        color: AtStyle.text
    }

    Rectangle {
        id: buttons

        anchors.top: parent.top
        anchors.right: parent.right

        width: buttonsRow.width + 6
        height: 32
        radius: height / 2
        color: AtStyle.controlNormal

        Row {
            id: buttonsRow

            anchors.centerIn: parent
            spacing: 2

            AtToolButton {
                width: 30
                height: 26
                pill: true
                shape: "arrow-up"
                enabled: root.instrumentsOnScoreModel.isMovingUpAvailable

                toolTipTitle: qsTrc("instruments", "Move selected instruments up")

                navigation.name: "Up"
                navigation.panel: instrumentsView.navigation
                navigation.row: 0
                navigation.column: 1

                onClicked: {
                    root.instrumentsOnScoreModel.moveSelectionUp()
                }
            }

            AtToolButton {
                width: 30
                height: 26
                pill: true
                shape: "arrow-down"
                enabled: root.instrumentsOnScoreModel.isMovingDownAvailable

                toolTipTitle: qsTrc("instruments", "Move selected instruments down")

                navigation.name: "Down"
                navigation.panel: instrumentsView.navigation
                navigation.row: 0
                navigation.column: 2

                onClicked: {
                    root.instrumentsOnScoreModel.moveSelectionDown()
                }
            }

            AtToolButton {
                width: 30
                height: 26
                pill: true
                shape: "trash"
                enabled: root.instrumentsOnScoreModel.isRemovingAvailable

                toolTipTitle: qsTrc("instruments", "Remove selected instruments from score")

                navigation.name: "Delete"
                navigation.panel: instrumentsView.navigation
                navigation.row: 0
                navigation.column: 3

                onClicked: {
                    root.instrumentsOnScoreModel.removeSelection()
                }
            }
        }
    }

    StyledDropdown {
        id: ordersDropdown

        anchors.top: buttons.bottom
        anchors.topMargin: 10
        anchors.left: parent.left
        anchors.right: parent.right

        background.radius: height / 2

        navigation.name: "Orders"
        navigation.panel: instrumentsView.navigation
        navigation.row: 0
        navigation.column: 0

        model: root.instrumentsOnScoreModel.orders
        currentIndex: root.instrumentsOnScoreModel.currentOrderIndex
        displayText: qsTrc("instruments", "Order:") + " " + currentText

        onActivated: function(index, value) {
            root.instrumentsOnScoreModel.currentOrderIndex = index
        }
    }

    StyledListView {
        id: instrumentsView

        anchors.top: ordersDropdown.bottom
        anchors.topMargin: 12
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom

        topMargin: 8
        bottomMargin: root.bottomInset + 8

        model: root.instrumentsOnScoreModel

        accessible.name: titleLabel.text

        delegate: Item {
            id: line

            readonly property bool isFirst: model.index === 0
            readonly property bool isLast: model.index === instrumentsView.count - 1
            readonly property bool isSelected: item.isSelected
            readonly property alias navigation: item.navigation

            width: ListView.view.width
            height: 38

            // The part of the bracket which belongs to this line
            Rectangle {
                x: 4
                width: 3
                height: parent.height
                color: AtStyle.text2
            }

            BracketHook {
                y: -height
                visible: line.isFirst
            }

            BracketHook {
                y: line.height
                visible: line.isLast
                rotation: 180
                transform: Scale { origin.x: 6.5; xScale: -1 }
            }

            ListItemBlank {
                id: item

                anchors.fill: parent
                anchors.leftMargin: 18
                anchors.topMargin: 1
                anchors.bottomMargin: 1

                radius: 10
                isSelected: model.isSelected

                navigation.name: model.name
                navigation.panel: instrumentsView.navigation
                navigation.row: 1 + model.index
                navigation.column: 0
                navigation.accessible.name: nameLabel.text
                navigation.accessible.description: model.description
                navigation.accessible.row: model.index

                onClicked: {
                    root.instrumentsOnScoreModel.selectRow(model.index)
                }

                onDoubleClicked: {
                    root.instrumentsOnScoreModel.removeSelection()
                }

                onRemoveSelectionRequested: {
                    root.instrumentsOnScoreModel.removeSelection()
                }

                StyledTextLabel {
                    id: nameLabel

                    anchors.left: parent.left
                    anchors.leftMargin: 12
                    anchors.right: soloistButton.visible ? soloistButton.left : parent.right
                    anchors.rightMargin: 6
                    anchors.verticalCenter: parent.verticalCenter

                    horizontalAlignment: Text.AlignLeft
                    text: model.isSoloist ? qsTrc("instruments", "Soloist:") + " " + model.name : model.name
                    font: AtStyle.font(13, item.isSelected ? Font.DemiBold : Font.Normal)
                    color: item.isSelected ? AtStyle.ink : AtStyle.text
                }

                AtOutlineButton {
                    id: soloistButton

                    anchors.right: parent.right
                    anchors.rightMargin: 6
                    anchors.verticalCenter: parent.verticalCenter

                    height: 24
                    pill: true
                    visible: item.isSelected

                    text: model.isSoloist ? qsTrc("instruments", "Undo soloist") : qsTrc("instruments", "Make soloist")
                    textFont: AtStyle.font(12, Font.Medium)

                    navigation.name: model.name + "MakeSoloist"
                    navigation.panel: instrumentsView.navigation
                    navigation.row: 1 + model.index
                    navigation.column: 1

                    onClicked: {
                        model.isSoloist = !model.isSoloist
                    }
                }
            }
        }
    }

    // An empty system
    Column {
        anchors.centerIn: instrumentsView
        anchors.verticalCenterOffset: -root.bottomInset / 2
        width: Math.min(260, parent.width - 24)
        spacing: 20

        visible: instrumentsView.count === 0

        Item {
            anchors.horizontalCenter: parent.horizontalCenter
            width: 132
            height: 29

            Rectangle {
                width: 3
                height: parent.height
                color: AtStyle.text3
            }

            Repeater {
                model: 5

                Rectangle {
                    x: 7
                    y: model.index * 7
                    width: 125
                    height: 1
                    color: AtStyle.text3
                }
            }
        }

        StyledTextLabel {
            width: parent.width

            text: qsTrc("instruments", "Choose your instruments by adding them to this list")
            font: AtStyle.font(13)
            color: AtStyle.text2
            wrapMode: Text.WordWrap
            maximumLineCount: 3
        }
    }
}
