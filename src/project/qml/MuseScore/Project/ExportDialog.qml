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
import QtQuick.Layouts 1.15

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Project 1.0
import MuseScore.Atelier 1.0

import "internal/Export"

StyledDialogView {
    id: root

    readonly property bool isAtelier: ui.theme.skin === "atelier"

    title: qsTrc("project/export", "Export")

    contentWidth: isAtelier ? 780 : 756
    contentHeight: isAtelier ? 416 : 372
    margins: isAtelier ? 20 : 24

    ExportDialogModel {
        id: exportModel
    }

    Component.onCompleted: {
        exportModel.load()
    }

    onNavigationActivateRequested: {
        exportScoresListView.focusOnFirst()
    }

    onClosed: {
        exportModel.updateExportInfo()
    }

    RowLayout {
        anchors.fill: parent
        spacing: root.isAtelier ? 16 : 2 * root.margins

        ColumnLayout {
            Layout.fillWidth: true
            Layout.preferredWidth: (parent.width - parent.spacing) / 2
            spacing: root.isAtelier ? 12 : 18

            StyledTextLabel {
                text: qsTrc("project/export", "Select parts to export")
                font: root.isAtelier ? AtStyle.font(13, Font.DemiBold) : ui.theme.bodyBoldFont
                color: root.isAtelier ? AtStyle.text : ui.theme.fontPrimaryColor
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: root.isAtelier ? 12 : 0
                color: root.isAtelier ? AtStyle.cardSurface : "transparent"
                border.width: root.isAtelier ? (AtStyle.highContrastEffective ? 1.5 : 1) : 0
                border.color: AtStyle.cardBorder
                clip: root.isAtelier

                ExportScoresListView {
                    id: exportScoresListView
                    anchors.fill: parent
                    anchors.margins: root.isAtelier ? 8 : 0

                    scoresModel: exportModel
                    navigation.section: root.navigationSection
                    navigation.order: 1
                }
            }

            RowLayout {
                spacing: root.isAtelier ? 8 : 12

                NavigationPanel {
                    id: leftButtonsNavPanel
                    name: "Export dialog left buttons"
                    section: root.navigationSection
                    order: 2
                    direction: NavigationPanel.Horizontal
                }

                FlatButton {
                    Layout.fillWidth: true

                    text: qsTrc("project/export", "Select all")
                    backgroundRadius: root.isAtelier ? height / 2 : ui.theme.controlRadius

                    navigation.name: "Select all"
                    navigation.panel: leftButtonsNavPanel
                    navigation.column: 1

                    onClicked: {
                        exportModel.setAllSelected(true)
                    }
                }

                FlatButton {
                    Layout.fillWidth: true

                    text: qsTrc("project/export", "Clear selection")
                    backgroundRadius: root.isAtelier ? height / 2 : ui.theme.controlRadius

                    navigation.name: "Clear selection"
                    navigation.panel: leftButtonsNavPanel
                    navigation.order: 2

                    onClicked: {
                        exportModel.setAllSelected(false)
                    }
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.preferredWidth: parent.width / 2 - parent.spacing / 2
            spacing: root.isAtelier ? 12 : 18

            StyledTextLabel {
                text: qsTrc("project/export", "Export settings")
                font: root.isAtelier ? AtStyle.font(13, Font.DemiBold) : ui.theme.bodyBoldFont
                color: root.isAtelier ? AtStyle.text : ui.theme.fontPrimaryColor
            }

            Rectangle {
                Layout.fillHeight: true
                Layout.fillWidth: true
                radius: root.isAtelier ? 12 : 0
                color: root.isAtelier ? AtStyle.cardSurface : "transparent"
                border.width: root.isAtelier ? (AtStyle.highContrastEffective ? 1.5 : 1) : 0
                border.color: AtStyle.cardBorder
                clip: root.isAtelier

                ExportOptionsView {
                    anchors.fill: parent
                    anchors.margins: root.isAtelier ? 12 : 0

                    exportModel: exportModel
                    navigation.section: root.navigationSection
                    navigation.order: 3
                }
            }

            RowLayout {
                Layout.alignment: Qt.AlignRight
                spacing: 12

                ButtonBox {
                    Layout.fillWidth: true

                    buttons: [ ButtonBoxModel.Cancel ]

                    navigationPanel.section: root.navigationSection
                    navigationPanel.order: 4

                    FlatButton {
                        text: qsTrc("project/export", "Export…")
                        buttonRole: ButtonBoxModel.AcceptRole
                        buttonId: ButtonBoxModel.Done
                        enabled: exportModel.selectionLength > 0
                        accentButton: true

                        onClicked: {
                            if (exportModel.exportScores()) {
                                root.hide();
                            }
                        }
                    }

                    onStandardButtonClicked: function(buttonId) {
                        if (buttonId === ButtonBoxModel.Cancel) {
                            root.hide()
                        }
                    }
                }
            }
        }
    }
}
