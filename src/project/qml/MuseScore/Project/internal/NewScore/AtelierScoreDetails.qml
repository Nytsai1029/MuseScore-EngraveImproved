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
import MuseScore.Atelier 1.0

//! NOTE: the title, the people and the first bars of a new score, for the sidebar of the dialog
Item {
    id: root

    required property AdditionalInfoModel infoModel
    property var popupsAnchorItem: null

    property NavigationSection navigationSection: null
    property int navigationOrderStart: 0

    //! NOTE: as in the score, an empty title is written as its default text
    readonly property alias title: titleItem.info
    readonly property alias subtitle: subtitleItem.info
    readonly property alias composer: composerItem.info
    readonly property alias lyricist: lyricistItem.info
    readonly property alias copyright: copyrightItem.info

    function focusOnFirst() {
        titleItem.focusField()
    }

    component InfoField: Item {
        id: field

        property string label: ""
        property string defaultText: ""
        property string info: defaultText
        property int column: 0

        function focusField() {
            input.navigation.requestActive()
        }

        width: parent.width
        height: 30

        StyledTextLabel {
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            width: 64

            horizontalAlignment: Text.AlignLeft
            text: field.label
            font: AtStyle.font(12, Font.Medium)
            color: AtStyle.text2
        }

        TextInputField {
            id: input

            anchors.left: parent.left
            anchors.leftMargin: 72
            anchors.right: parent.right
            height: parent.height

            hint: field.defaultText

            navigation.panel: fieldsPanel
            navigation.row: field.column
            navigation.accessible.name: field.label + " " + currentText

            onTextChanged: function(newTextValue) {
                field.info = Boolean(newTextValue) ? newTextValue : field.defaultText
            }
        }
    }

    component SettingTile: Column {
        id: tile

        property string label: ""
        default property alias tileData: slot.data

        width: (grid.width - grid.columnSpacing) / 2
        spacing: 6

        StyledTextLabel {
            width: parent.width
            horizontalAlignment: Text.AlignLeft
            text: tile.label
            font: AtStyle.font(12, Font.Medium)
            color: AtStyle.text2
        }

        Item {
            id: slot

            width: parent.width
            height: 104
        }
    }

    NavigationPanel {
        id: fieldsPanel
        name: "NewScoreInfo"
        section: root.navigationSection
        order: root.navigationOrderStart
        enabled: root.enabled && root.visible
        direction: NavigationPanel.Vertical
        accessible.name: qsTrc("project/newscore", "General score info")
    }

    NavigationPanel {
        id: tilesPanel
        name: "NewScoreOptions"
        section: root.navigationSection
        order: root.navigationOrderStart + 1
        enabled: root.enabled && root.visible
        direction: NavigationPanel.Both
        accessible.name: qsTrc("project/newscore", "Score options")
    }

    StyledFlickable {
        anchors.fill: parent

        contentWidth: width
        contentHeight: content.y + content.height + 16

        Column {
            id: content

            x: 18
            y: 8
            width: parent.width - 36
            spacing: 8

            StyledTextLabel {
                width: parent.width
                height: 34
                horizontalAlignment: Text.AlignLeft
                verticalAlignment: Text.AlignTop
                text: qsTrc("project/newscore", "Additional score information")
                font: AtStyle.font(17, Font.DemiBold)
                color: AtStyle.text
            }

            InfoField {
                id: titleItem
                column: 0
                label: qsTrc("project", "Title")
                defaultText: qsTrc("project", "Untitled score")
            }

            InfoField {
                id: subtitleItem
                column: 1
                label: qsTrc("project", "Subtitle")
                defaultText: qsTrc("project", "Subtitle")
            }

            InfoField {
                id: composerItem
                column: 2
                label: qsTrc("project", "Composer")
                defaultText: qsTrc("project", "Composer / arranger")
            }

            InfoField {
                id: lyricistItem
                column: 3
                label: qsTrc("project", "Lyricist")
            }

            Item {
                id: copyrightItem

                property string info: ""

                width: parent.width
                height: 64

                StyledTextLabel {
                    id: copyrightLabel

                    y: 7
                    width: 64
                    horizontalAlignment: Text.AlignLeft
                    //: The caption of a field to specify copyright information
                    text: qsTrc("project", "Copyright")
                    font: AtStyle.font(12, Font.Medium)
                    color: AtStyle.text2
                }

                TextInputArea {
                    anchors.left: parent.left
                    anchors.leftMargin: 72
                    anchors.right: parent.right
                    height: parent.height

                    navigation.panel: fieldsPanel
                    navigation.row: 4
                    navigation.accessible.name: copyrightLabel.text + " " + currentText

                    onTextChanged: function(newTextValue) {
                        copyrightItem.info = newTextValue
                    }
                }
            }

            Item {
                width: 1
                height: 6
            }

            Grid {
                id: grid

                width: parent.width
                columns: 2
                columnSpacing: 12
                rowSpacing: 14

                SettingTile {
                    label: qsTrc("project/newscore", "Key signature")

                    KeySignatureSettings {
                        anchors.fill: parent
                        backgroundRadius: 14

                        model: root.infoModel
                        popupAnchorItem: root.popupsAnchorItem

                        navigation.name: "KeySignatureButton"
                        navigation.panel: tilesPanel
                        navigation.row: 0
                        navigation.column: 0
                        accessible.name: parent.parent.label + " " + currentValueAccessibleName
                    }
                }

                SettingTile {
                    label: qsTrc("project/newscore", "Time signature")

                    TimeSignatureSettings {
                        anchors.fill: parent
                        backgroundRadius: 14

                        model: root.infoModel
                        popupAnchorItem: root.popupsAnchorItem

                        navigation.name: "TimeSignatureButton"
                        navigation.panel: tilesPanel
                        navigation.row: 0
                        navigation.column: 1
                        accessible.name: parent.parent.label + " " + currentValueAccessibleName
                    }
                }

                SettingTile {
                    label: qsTrc("project/newscore", "Tempo")

                    TempoSettings {
                        anchors.fill: parent
                        backgroundRadius: 14

                        model: root.infoModel
                        popupAnchorItem: root.popupsAnchorItem

                        navigation.name: "TempoSignatureButton"
                        navigation.panel: tilesPanel
                        navigation.row: 1
                        navigation.column: 0
                        accessible.name: parent.parent.label + " " + currentValueAccessibleName
                    }
                }

                SettingTile {
                    label: qsTrc("project/newscore", "Measures")

                    MeasuresSettings {
                        anchors.fill: parent
                        backgroundRadius: 14

                        model: root.infoModel
                        popupAnchorItem: root.popupsAnchorItem

                        navigation.name: "MeasuresSignatureButton"
                        navigation.panel: tilesPanel
                        navigation.row: 1
                        navigation.column: 1
                        accessible.name: parent.parent.label + " " + currentValueAccessibleName
                    }
                }
            }
        }
    }
}
