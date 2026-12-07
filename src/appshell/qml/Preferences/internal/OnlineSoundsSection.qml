/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2025 MuseScore Limited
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
import MuseScore.Atelier 1.0

BaseSection {
    id: root

    sectionKey: "onlineSounds"
    title: qsTrc("appshell/preferences", "Online sounds")

    rowSpacing: root.atelierStyle ? 12 : 16

    property alias showErrorDialog: showErrorDialogBox.checked
    property alias autoProcessOnlineSoundsInBackground: autoProcessOnlineSoundsInBackgroundBox.checked
    property int progressBarMode: 0

    signal showErrorDialogChangeRequested(bool value)
    signal autoProcessOnlineSoundsInBackgroundChangeRequested(bool value)
    signal progressBarModeChangeRequired(int mode)

    Column {
        width: parent.width

        spacing: root.atelierStyle ? 8 : 12

        PrefSwitchRow {
            id: showErrorDialogBox

            width: parent.width

            text: qsTrc("appshell/preferences", "Show error dialog when online sounds cannot be processed")

            navigationName: "ShowErrorDialogBox"
            navigationPanel: root.navigation
            navigationRow: 1

            onToggled: {
                root.showErrorDialogChangeRequested(!checked)
            }
        }

        AtDivider {
            orientation: Qt.Horizontal
            sideMargin: 2
            width: parent.width
            visible: root.atelierStyle
        }

        PrefSwitchRow {
            id: autoProcessOnlineSoundsInBackgroundBox

            width: parent.width

            text: qsTrc("appshell/preferences", "Automatically process online sounds in the background")

            navigationName: "AutoProcessOnlineSoundsInBackgroundBox"
            navigationPanel: root.navigation
            navigationRow: 2

            onToggled: {
                root.autoProcessOnlineSoundsInBackgroundChangeRequested(!checked)
            }
        }

        Rectangle {
            width: parent.width
            height: insightRow.implicitHeight + (root.atelierStyle ? 16 : 0)
            visible: !autoProcessOnlineSoundsInBackgroundBox.checked

            radius: root.atelierStyle ? 8 : 0
            color: root.atelierStyle ? AtStyle.cell : "transparent"
            border.width: root.atelierStyle ? 1 : 0
            border.color: AtStyle.dividerHairline

            Row {
                id: insightRow

                anchors.verticalCenter: parent.verticalCenter
                x: root.atelierStyle ? 10 : 0
                width: parent.width - (root.atelierStyle ? 20 : 0)
                spacing: 8

                Item {
                    width: 20
                    height: 20

                    StyledIconLabel {
                        anchors.centerIn: parent

                        iconCode: IconCode.INSIGHT
                        color: root.atelierStyle ? AtStyle.ink : ui.theme.fontPrimaryColor
                    }
                }

                StyledTextLabel {
                    width: root.atelierStyle
                           ? Math.max(0, parent.width - 28)
                           : (showProcessingVisualizationComboBox.x + showProcessingVisualizationComboBox.width - x)

                    horizontalAlignment: Text.AlignLeft
                    wrapMode: Text.WordWrap
                    maximumLineCount: 2

                    font: root.atelierStyle ? AtStyle.font(12, Font.Normal) : ui.theme.bodyFont
                    color: root.atelierStyle ? AtStyle.text2 : ui.theme.fontPrimaryColor
                    text: qsTrc("appshell/preferences", "To process online sounds, press ‘Process online sounds’ in the status bar at the bottom of the app window")
                }
            }
        }
    }

    AtDivider {
        orientation: Qt.Horizontal
        sideMargin: 2
        width: parent.width
        visible: root.atelierStyle
    }

    ComboBoxWithTitle {
        id: showProcessingVisualizationComboBox

        control.width: root.atelierStyle
                       ? (showProcessingVisualizationComboBox.isOpened && root.autoProcessOnlineSoundsInBackground ? 300 : 220)
                       : (showProcessingVisualizationComboBox.isOpened && root.autoProcessOnlineSoundsInBackground
                          ? 378 : showProcessingVisualizationComboBox.columnWidth)

        title: qsTrc("appshell/preferences", "Show processing visualization:")

        columnWidth: root.columnWidth
        currentIndex: showProcessingVisualizationComboBox.indexOfValue(root.progressBarMode)

        navigation.name: "ShowProcessingVisualization"
        navigation.panel: root.navigation
        navigation.row: 3

        model: {
            var options = [{ text: qsTrc("appshell/preferences", "Always"), value: 0 }]

            if (root.autoProcessOnlineSoundsInBackground) {
                options.push({ text: qsTrc("appshell/preferences", "Only if processing is unfinished during playback"), value: 1 })
            }

            options.push({ text: qsTrc("appshell/preferences", "Never"), value: 2 })

            return options
        }

        onValueEdited: function(newIndex, newValue) {
            root.progressBarModeChangeRequired(newValue)
        }
    }
}
