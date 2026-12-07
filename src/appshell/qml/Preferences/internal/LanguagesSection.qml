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

    sectionKey: "languages"
    title: qsTrc("appshell/preferences", "Languages")

    navigation.direction: NavigationPanel.Horizontal

    property var languages: []
    property string currentLanguageCode: ""
    property bool restartRequired: false

    signal languageSelected(string languageCode)

    // Legacy layout (default / dorico skins)
    Loader {
        width: parent.width
        active: !root.atelierStyle
        visible: active

        sourceComponent: Column {
            width: parent.width
            spacing: root.rowSpacing

            StyledDropdown {
                id: legacyDropdown

                width: root.columnWidth
                model: root.languages

                textRole: "name"
                valueRole: "code"

                popupItemsCount: 11
                currentIndex: indexOfValue(root.currentLanguageCode)

                navigation.name: "LanguagesBox"
                navigation.panel: root.navigation
                navigation.column: 1

                indeterminateText: ""

                onActivated: function(index, value) {
                    root.languageSelected(value)
                }
            }

            StyledTextLabel {
                text: qsTrc("appshell/preferences", "Restart required")
                visible: root.restartRequired
            }
        }
    }

    // Atelier full-width Apple System Settings row
    Loader {
        width: parent.width
        active: root.atelierStyle
        visible: active

        sourceComponent: PrefRow {
            title: qsTrc("appshell/preferences", "Interface language")

            Row {
                spacing: 10

                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: root.restartRequired

                    width: restartBadgeRow.implicitWidth + 16
                    height: 24
                    radius: 12

                    color: AtStyle.soft
                    border.width: 1
                    border.color: Utils.colorWithAlpha(AtStyle.accent, AtStyle.highContrastEffective ? 1.0 : 0.30)

                    Row {
                        id: restartBadgeRow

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
                    anchors.verticalCenter: parent.verticalCenter

                    model: root.languages
                    textRole: "name"
                    valueRole: "code"

                    popupItemsCount: 11
                    currentIndex: indexOfValue(root.currentLanguageCode)

                    navigation.name: "LanguagesBox"
                    navigation.panel: root.navigation
                    navigation.column: 1

                    indeterminateText: ""

                    onActivated: function(index, value) {
                        root.languageSelected(value)
                    }
                }
            }
        }
    }
}
