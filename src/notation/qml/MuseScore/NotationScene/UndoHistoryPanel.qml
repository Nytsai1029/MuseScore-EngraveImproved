/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2024 MuseScore Limited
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
import QtQuick.Layouts

import Muse.Ui
import Muse.UiComponents

import MuseScore.NotationScene
import MuseScore.Atelier

Item {
    id: root

    property var navigationSection: null
    property int navigationOrderStart: 0

    readonly property bool atelierStyle: ui.theme.skin === "atelier"
    readonly property bool isScrolled: listView.contentY > 2

    StyledListView {
        id: listView

        objectName: "Undo/redo history"

        anchors.fill: parent
        topMargin: root.atelierStyle ? 6 : 0
        bottomMargin: root.atelierStyle ? 8 : 0
        spacing: root.atelierStyle ? 2 : 0

        currentIndex: undoHistoryModel.currentIndex

        navigation.section: root.navigationSection
        navigation.order: root.navigationOrderStart

        model: UndoHistoryModel {
            id: undoHistoryModel
        }

        delegate: ListItemBlank {
            id: listItem
            isSelected: ListView.isCurrentItem

            x: root.atelierStyle ? 8 : 0
            width: ListView.view ? ListView.view.width - (root.atelierStyle ? 16 : 0) : 0
            radius: root.atelierStyle ? AtStyle.controlRadius : 0

            readonly property bool isRedoable: model.index > undoHistoryModel.currentIndex

            navigation.panel: listView.navigation
            navigation.order: model.index
            navigation.accessible.name: model.text
            navigation.accessible.row: model.index

            onClicked: {
                undoHistoryModel.undoRedoToIndex(model.index)
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: root.atelierStyle ? 10 : 12
                anchors.rightMargin: root.atelierStyle ? 10 : 12

                spacing: 6

                Item {
                    implicitWidth: 16
                    implicitHeight: checkMark.implicitHeight

                    StyledIconLabel {
                        id: checkMark
                        anchors.centerIn: parent
                        iconCode: IconCode.TICK_RIGHT_ANGLE
                        color: root.atelierStyle ? AtStyle.ink : ui.theme.fontPrimaryColor
                        visible: listItem.ListView.isCurrentItem
                    }
                }

                StyledTextLabel {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignLeft

                    text: model.text
                    font: {
                        if (root.atelierStyle) {
                            if (listItem.ListView.isCurrentItem) {
                                return AtStyle.font(12, Font.DemiBold)
                            }
                            if (listItem.isRedoable) {
                                return Qt.font(Object.assign({}, AtStyle.font(12), { italic: true }))
                            }
                            return AtStyle.font(12)
                        }

                        if (listItem.ListView.isCurrentItem) {
                            return ui.theme.bodyBoldFont
                        }

                        if (listItem.isRedoable) {
                            return Qt.font(Object.assign({}, ui.theme.bodyFont, { italic: true }))
                        }

                        return ui.theme.bodyFont
                    }

                    color: {
                        if (!root.atelierStyle) {
                            return ui.theme.fontPrimaryColor
                        }
                        if (listItem.ListView.isCurrentItem) {
                            return AtStyle.ink
                        }
                        return listItem.isRedoable ? AtStyle.text3 : AtStyle.text
                    }

                    opacity: root.atelierStyle ? 1.0 : (listItem.isRedoable ? 0.7 : 1)
                }
            }
        }
    }
}
