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

    sectionKey: "autoSave"
    title: qsTrc("appshell/preferences", "Auto save")

    navigation.direction: root.atelierStyle ? NavigationPanel.Vertical : NavigationPanel.Horizontal

    property bool isAutoSaveEnabled: false
    property int autoSaveInterval: 1

    signal autoSaveEnabledChanged(bool enabled)
    signal intervalChanged(int minutes)

    // Legacy inline checkbox + interval control (default / dorico skins)
    Loader {
        width: parent.width
        active: !root.atelierStyle
        visible: active

        sourceComponent: Row {
            spacing: 12

            CheckBox {
                width: root.columnWidth
                anchors.verticalCenter: parent.verticalCenter

                checked: root.isAutoSaveEnabled
                text: qsTrc("appshell/preferences", "Auto save every:")

                navigation.name: "AutoSaveCheckBox"
                navigation.panel: root.navigation
                navigation.column: 1

                onClicked: {
                    root.autoSaveEnabledChanged(!root.isAutoSaveEnabled)
                }
            }

            IncrementalPropertyControl {
                width: 96
                anchors.verticalCenter: parent.verticalCenter

                enabled: root.isAutoSaveEnabled
                currentValue: root.autoSaveInterval

                minValue: 1
                maxValue: 100
                step: 1
                decimals: 0

                measureUnitsSymbol: " " + qsTrc("global", "min", /*disambiguation*/ "abbreviation of minutes")

                navigation.name: "AutoSavePeriodControl"
                navigation.panel: root.navigation
                navigation.column: 2

                onValueEdited: function(newValue) {
                    root.intervalChanged(newValue)
                }
            }
        }
    }

    // Atelier unified switch row + right-aligned interval row
    Loader {
        width: parent.width
        active: root.atelierStyle
        visible: active

        sourceComponent: Column {
            width: parent.width
            spacing: root.rowSpacing

            PrefSwitchRow {
                width: parent.width

                text: qsTrc("appshell/preferences", "Auto save")
                description: qsTrc("appshell/preferences", "Periodically back up open scores while you work")
                checked: root.isAutoSaveEnabled

                navigationName: "AutoSaveCheckBox"
                navigationPanel: root.navigation
                navigationRow: 0

                onToggled: {
                    root.autoSaveEnabledChanged(!root.isAutoSaveEnabled)
                }
            }

            AtDivider {
                orientation: Qt.Horizontal
                sideMargin: 2
                width: parent.width
            }

            IncrementalPropertyControlWithTitle {
                title: qsTrc("appshell/preferences", "Auto save every:")
                enabled: root.isAutoSaveEnabled
                currentValue: root.autoSaveInterval

                minValue: 1
                maxValue: 100
                control.step: 1
                control.decimals: 0
                control.width: 112

                measureUnitsSymbol: " " + qsTrc("global", "min", /*disambiguation*/ "abbreviation of minutes")

                navigation.name: "AutoSavePeriodControl"
                navigation.panel: root.navigation
                navigation.row: 1

                onValueEdited: function(newValue) {
                    root.intervalChanged(newValue)
                }
            }
        }
    }
}
