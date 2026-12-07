/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited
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
import QtQuick.Controls 2.15
import QtQuick.Layouts

import MuseScore.NotationScene 1.0
import Muse.UiComponents 1.0
import Muse.Ui 1.0
import MuseScore.Atelier 1.0

import "internal"

Item {
    id: root

    property NavigationSection navigationSection: null
    property int navigationOrderStart: 0

    readonly property bool atelierStyle: ui.theme.skin === "atelier"
    readonly property bool isScrolled: flickable.contentY > 2
    readonly property bool isAllSelected: notesInChordModel.isAllSelected && elementsModel.isAllSelected
    readonly property bool isNoneSelected: notesInChordModel.isNoneSelected && elementsModel.isNoneSelected

    StyledFlickable {
        id: flickable

        anchors {
            top: root.top
            left: root.left
            bottom: clearAllSelectAllRow.top
        }

        width: root.width

        contentWidth: flickable.width
        contentHeight: contentColumn.implicitHeight + (root.atelierStyle ? 14 : 0)
        clip: true

        Component.onCompleted: {
            voicesModel.load()
            notesInChordModel.load()
            elementsModel.load()
        }

        Column {
            id: contentColumn

            readonly property real buttonHeight: root.atelierStyle ? 26 : 24
            readonly property int cardPad: root.atelierStyle ? 10 : 0

            anchors {
                top: parent.top
                topMargin: root.atelierStyle ? 6 : 0
                left: parent.left
                leftMargin: root.atelierStyle ? 8 : 12
                right: parent.right
                rightMargin: root.atelierStyle ? 8 : 12
            }

            spacing: root.atelierStyle ? 8 : 10

            Rectangle {
                width: parent.width
                height: voicesSection.implicitHeight + 2 * contentColumn.cardPad
                radius: root.atelierStyle ? AtStyle.controlRadius : 0
                color: root.atelierStyle ? AtStyle.cell : "transparent"
                border.width: root.atelierStyle ? 1 : 0
                border.color: root.atelierStyle ? AtStyle.dividerHairline : "transparent"

                SelectionFilterSection {
                    id: voicesSection

                    x: contentColumn.cardPad
                    y: contentColumn.cardPad
                    width: parent.width - 2 * contentColumn.cardPad

                    sectionTitle: qsTrc("notation", "Voices")

                    navigation {
                        section: root.navigationSection
                        order: root.navigationOrderStart + 1
                        direction: NavigationPanel.Horizontal
                    }

                    RowLayout {
                        id: voiceButtonsRow

                        width: parent.width
                        spacing: root.atelierStyle ? 6 : voicesSection.spacing

                        Repeater {
                            model: VoicesSelectionFilterModel {
                                id: voicesModel
                            }

                            delegate: FlatButton {
                                Layout.fillWidth: true
                                Layout.preferredHeight: contentColumn.buttonHeight
                                backgroundRadius: root.atelierStyle ? 6 : ui.theme.controlRadius

                                text: model.title

                                navigation.panel: voicesSection.navigation
                                navigation.column: model.index

                                accentButton: model.isSelected
                                onClicked: {
                                    model.isSelected = !model.isSelected
                                }
                            }
                        }
                    }
                }
            }

            SeparatorLine { visible: !root.atelierStyle }

            Rectangle {
                width: parent.width
                visible: notesInChordModel.enabled
                height: visible ? notesInChordSection.implicitHeight + 2 * contentColumn.cardPad : 0
                radius: root.atelierStyle ? AtStyle.controlRadius : 0
                color: root.atelierStyle ? AtStyle.cell : "transparent"
                border.width: root.atelierStyle ? 1 : 0
                border.color: root.atelierStyle ? AtStyle.dividerHairline : "transparent"

                SelectionFilterSection {
                    id: notesInChordSection

                    x: contentColumn.cardPad
                    y: contentColumn.cardPad
                    width: parent.width - 2 * contentColumn.cardPad

                    visible: notesInChordModel.enabled
                    sectionTitle: qsTrc("notation", "Chords")

                    navigation {
                        section: root.navigationSection
                        order: root.navigationOrderStart + 2
                        direction: NavigationPanel.Vertical
                    }

                    ColumnLayout {
                        id: notesInChordButtonsColumn

                        width: parent.width
                        spacing: 6

                        Repeater {
                            model: NotesInChordSelectionFilterModel {
                                id: notesInChordModel
                            }

                            delegate: FlatButton {
                                Layout.fillWidth: true
                                Layout.preferredHeight: contentColumn.buttonHeight
                                backgroundRadius: root.atelierStyle ? 6 : ui.theme.controlRadius

                                visible: model.isAllowed
                                text: model.title

                                navigation.panel: notesInChordSection.navigation
                                navigation.row: model.index

                                accentButton: model.isSelected
                                onClicked: {
                                    model.isSelected = !model.isSelected
                                }
                            }
                        }

                        RowLayout {
                            id: singleNotesToggleRow

                            Layout.fillWidth: true
                            layoutDirection: root.atelierStyle ? Qt.RightToLeft : Qt.LeftToRight
                            spacing: notesInChordSection.spacing

                            ToggleButton {
                                id: singleNotesToggle

                                checked: notesInChordModel.includeSingleNotes

                                navigation.name: "SingleNotesToggle"
                                navigation.panel: notesInChordSection.navigation
                                navigation.row: 100

                                onToggled: {
                                    notesInChordModel.includeSingleNotes = !notesInChordModel.includeSingleNotes
                                }
                            }

                            StyledTextLabel {
                                id: singleNotesInfo

                                Layout.fillWidth: true

                                horizontalAlignment: Text.AlignLeft
                                verticalAlignment: Text.AlignVCenter

                                font: root.atelierStyle ? AtStyle.font(12) : ui.theme.bodyFont
                                color: root.atelierStyle ? AtStyle.text : ui.theme.fontPrimaryColor
                                wrapMode: Text.Wrap
                                text: qsTrc("notation", "Include single notes")
                            }
                        }
                    }
                }
            }

            SeparatorLine { visible: !root.atelierStyle && notesInChordModel.enabled }

            Rectangle {
                width: parent.width
                height: notationElementsSection.implicitHeight + 2 * contentColumn.cardPad
                radius: root.atelierStyle ? AtStyle.controlRadius : 0
                color: root.atelierStyle ? AtStyle.cell : "transparent"
                border.width: root.atelierStyle ? 1 : 0
                border.color: root.atelierStyle ? AtStyle.dividerHairline : "transparent"

                SelectionFilterSection {
                    id: notationElementsSection

                    x: contentColumn.cardPad
                    y: contentColumn.cardPad
                    width: parent.width - 2 * contentColumn.cardPad

                    sectionTitle: qsTrc("notation", "Notation elements")

                    navigation {
                        section: root.navigationSection
                        order: root.navigationOrderStart + 3
                        direction: NavigationPanel.Vertical
                    }

                    StyledListView {
                        width: parent.width
                        height: contentHeight

                        spacing: root.atelierStyle ? 6 : notationElementsSection.spacing
                        clip: false

                        model: ElementsSelectionFilterModel {
                            id: elementsModel
                        }

                        interactive: false

                        delegate: CheckBox {
                            width: ListView.view.width

                            showAsSwitch: root.atelierStyle
                            switchOnRight: root.atelierStyle

                            text: model.title

                            navigation.panel: notationElementsSection.navigation
                            navigation.row: model.index

                            checked: model.isSelected
                            isIndeterminate: model.isIndeterminate
                            onClicked: {
                                model.isSelected = !checked
                            }
                        }
                    }
                }
            }
        }
    }

    Rectangle {
        visible: root.atelierStyle
        anchors.bottom: clearAllSelectAllRow.top
        anchors.left: root.left
        anchors.right: root.right
        height: 1
        color: AtStyle.dividerHairline
    }

    Row {
        id: clearAllSelectAllRow

        property NavigationPanel navigation: NavigationPanel {
            name: "ClearAllSelectAllRow"
            section: root.navigationSection
            order: root.navigationOrderStart + 4
            direction: NavigationPanel.Horizontal
        }

        readonly property real buttonHeight: root.atelierStyle ? 28 : 30
        readonly property real buttonWidth: (clearAllSelectAllRow.width / 2) - (clearAllSelectAllRow.spacing / 2)

        topPadding: root.atelierStyle ? 10 : 12

        spacing: 8
        anchors {
            margins: 12
            bottom: root.bottom
            left: root.left
            right: root.right
        }

        FlatButton {
            id: clearAllbutton

            navigation.panel: clearAllSelectAllRow.navigation
            navigation.column: 0

            height: clearAllSelectAllRow.buttonHeight
            width: clearAllSelectAllRow.buttonWidth
            backgroundRadius: root.atelierStyle ? AtStyle.controlRadius : ui.theme.controlRadius

            text: qsTrc("notation", "Clear all")
            enabled: !root.isNoneSelected

            onClicked: {
                //! NOTE: By design voicesModel is exempt from clear/select all
                notesInChordModel.clearAll()
                elementsModel.clearAll()
            }
        }

        FlatButton {
            id: selectAllButton

            navigation.panel: clearAllSelectAllRow.navigation
            navigation.column: 1

            height: clearAllSelectAllRow.buttonHeight
            width: clearAllSelectAllRow.buttonWidth
            backgroundRadius: root.atelierStyle ? AtStyle.controlRadius : ui.theme.controlRadius

            text: qsTrc("notation", "Select all")
            enabled: !root.isAllSelected

            onClicked: {
                //! NOTE: By design voicesModel is exempt from clear/select all
                notesInChordModel.selectAll()
                elementsModel.selectAll()
            }
        }
    }
}
