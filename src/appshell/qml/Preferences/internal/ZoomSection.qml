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

    sectionKey: "zoom"
    title: qsTrc("appshell/preferences", "Zoom")

    navigation.direction: NavigationPanel.Both

    property var defaultZoom: null
    property var zoomTypes: []
    property alias mouseZoomPrecision: mouseZoomPrecisionControl.currentValue

    signal defaultZoomTypeChangeRequested(int zoomType)
    signal defaultZoomLevelChangeRequested(int zoomLevel)
    signal mouseZoomPrecisionChangeRequested(int zoomPrecision)

    // Legacy fixed-column row (default / dorico skins)
    Loader {
        width: parent.width
        active: !root.atelierStyle
        visible: active

        sourceComponent: Row {
            spacing: root.columnSpacing

            ComboBoxWithTitle {
                id: defaultZoomTypesBox

                fullWidth: false
                title: qsTrc("appshell/preferences", "Default zoom:")
                columnWidth: root.columnWidth

                model: root.zoomTypes
                control.textRole: "title"
                control.valueRole: "value"

                currentIndex: control.indexOfValue(root.defaultZoom ? root.defaultZoom.type : 0)

                navigation.name: "DefaultZoomBox"
                navigation.panel: root.navigation
                navigation.row: 0
                navigation.column: 0

                onValueEdited: function(newIndex, newValue) {
                    root.defaultZoomTypeChangeRequested(newValue)
                }
            }

            IncrementalPropertyControl {
                id: defaultZoomControl
                width: 64

                maxValue: 1600
                minValue: 10
                step: 10
                decimals: 0

                measureUnitsSymbol: "%"

                currentValue: root.defaultZoom ? root.defaultZoom.level : 100
                enabled: root.defaultZoom ? root.defaultZoom.isPercentage : false

                navigation.name: "DefaultZoomControl"
                navigation.panel: root.navigation
                navigation.row: 0
                navigation.column: 1

                onValueEdited: function(newValue) {
                    root.defaultZoomLevelChangeRequested(newValue)
                }
            }
        }
    }

    // Atelier full-width right-aligned zoom controls row
    Loader {
        width: parent.width
        active: root.atelierStyle
        visible: active

        sourceComponent: PrefRow {
            title: qsTrc("appshell/preferences", "Default zoom:")

            Row {
                spacing: 8

                StyledDropdown {
                    id: atelierZoomDropdown

                    width: 156
                    anchors.verticalCenter: parent.verticalCenter

                    model: root.zoomTypes
                    textRole: "title"
                    valueRole: "value"
                    indeterminateText: ""
                    currentIndex: indexOfValue(root.defaultZoom ? root.defaultZoom.type : 0)

                    navigation.name: "DefaultZoomBox"
                    navigation.panel: root.navigation
                    navigation.row: 0
                    navigation.column: 0
                    navigation.accessible.name: qsTrc("appshell/preferences", "Default zoom:") + " " + currentText

                    onActivated: function(index, value) {
                        root.defaultZoomTypeChangeRequested(value)
                    }
                }

                IncrementalPropertyControl {
                    width: 78
                    anchors.verticalCenter: parent.verticalCenter

                    maxValue: 1600
                    minValue: 10
                    step: 10
                    decimals: 0

                    measureUnitsSymbol: "%"

                    currentValue: root.defaultZoom ? root.defaultZoom.level : 100
                    enabled: root.defaultZoom ? root.defaultZoom.isPercentage : false

                    navigation.name: "DefaultZoomControl"
                    navigation.panel: root.navigation
                    navigation.row: 0
                    navigation.column: 1

                    onValueEdited: function(newValue) {
                        root.defaultZoomLevelChangeRequested(newValue)
                    }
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

    IncrementalPropertyControlWithTitle {
        id: mouseZoomPrecisionControl

        title: qsTrc("appshell/preferences", "Mouse zoom precision:")

        columnWidth: root.columnWidth
        control.width: root.atelierStyle ? 96 : 60

        minValue: 1
        maxValue: 16

        navigation.name: "MouseZoomPrecisionControl"
        navigation.panel: root.navigation
        navigation.row: 1
        navigation.column: 0

        onValueEdited: function(newValue) {
            root.mouseZoomPrecisionChangeRequested(newValue)
        }
    }
}
