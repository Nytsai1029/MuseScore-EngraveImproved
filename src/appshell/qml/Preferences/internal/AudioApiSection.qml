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

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0

BaseSection {
    id: root

    sectionKey: "audioApi"
    title: qsTrc("appshell/preferences", "Audio")

    property int currentAudioApiIndex: -1
    property var audioApiList: null

    signal currentAudioApiIndexChangeRequested(int newIndex)

    QtObject {
        id: prv

        property int initialIndex: -1
        readonly property bool hasMultipleApis: Boolean(root.audioApiList) && root.audioApiList.length > 1
        readonly property bool restartRequired: initialIndex !== -1 && root.currentAudioApiIndex !== initialIndex
    }

    Component.onCompleted: {
        prv.initialIndex = root.currentAudioApiIndex
    }

    onCurrentAudioApiIndexChanged: {
        if (prv.initialIndex === -1 && currentAudioApiIndex !== -1) {
            prv.initialIndex = currentAudioApiIndex
        }
    }

    // Legacy fixed-column row (default / dorico skins)
    Loader {
        width: parent.width
        active: !root.atelierStyle
        visible: active

        sourceComponent: Row {
            spacing: 8

            ComboBoxWithTitle {
                fullWidth: false
                title: qsTrc("appshell/preferences", "Audio API:")
                columnWidth: root.columnWidth

                visible: prv.hasMultipleApis

                currentIndex: root.currentAudioApiIndex
                model: root.audioApiList

                navigation.name: "AudioApiBox"
                navigation.panel: root.navigation
                navigation.row: 1

                onValueEdited: function(newIndex, newValue) {
                    root.currentAudioApiIndexChangeRequested(newIndex)
                }
            }

            StyledTextLabel {
                anchors.verticalCenter: parent.verticalCenter
                visible: prv.restartRequired
                text: qsTrc("appshell/preferences", "Restart required")
            }
        }
    }

    // Atelier full-width Apple System Settings row
    Loader {
        id: atelierApiLoader

        width: parent.width
        active: root.atelierStyle && (prv.hasMultipleApis || prv.restartRequired)
        visible: active

        sourceComponent: PrefRow {
            title: qsTrc("appshell/preferences", "Audio API:")

            Row {
                spacing: 10

                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: prv.restartRequired

                    width: atelierRestartRow.implicitWidth + 16
                    height: 24
                    radius: 12
                    color: AtStyle.soft
                    border.width: 1
                    border.color: Utils.colorWithAlpha(AtStyle.accent, AtStyle.highContrastEffective ? 1.0 : 0.30)

                    Row {
                        id: atelierRestartRow

                        anchors.centerIn: parent
                        spacing: 5

                        AtIcon {
                            anchors.verticalCenter: parent.verticalCenter
                            size: 12
                            name: "restart"
                            color: AtStyle.ink
                        }

                        StyledTextLabel {
                            anchors.verticalCenter: parent.verticalCenter
                            text: qsTrc("appshell/preferences", "Restart required")
                            font: AtStyle.font(12, Font.Medium)
                            color: AtStyle.ink
                        }
                    }
                }

                StyledDropdown {
                    width: 220
                    visible: prv.hasMultipleApis
                    anchors.verticalCenter: parent.verticalCenter

                    currentIndex: root.currentAudioApiIndex
                    model: root.audioApiList
                    indeterminateText: ""

                    navigation.name: "AudioApiBox"
                    navigation.panel: root.navigation
                    navigation.row: 1
                    navigation.accessible.name: qsTrc("appshell/preferences", "Audio API:") + " " + currentText

                    onActivated: function(index, value) {
                        root.currentAudioApiIndexChangeRequested(index)
                    }
                }
            }
        }
    }

    AtDivider {
        orientation: Qt.Horizontal
        sideMargin: 2
        width: parent.width
        visible: root.atelierStyle && atelierApiLoader.visible
    }

    CommonAudioApiConfiguration {
        columnWidth: root.columnWidth

        navigation: root.navigation
        navigationOrderStart: 2
    }
}
