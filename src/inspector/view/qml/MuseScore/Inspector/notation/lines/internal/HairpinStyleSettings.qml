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

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Inspector 1.0

import "../../../common"

FocusableItem {
    id: root

    property QtObject model: null

    property NavigationPanel navigationPanel: null
    property int navigationRowStart: 1

    implicitHeight: contentColumn.height
    width: parent.width

    Column {
        id: contentColumn

        width: parent.width

        spacing: 12

        InspectorAdaptiveRow {
            id: hairpinToggleRow
            collapseThreshold: ui.theme.skin === "atelier" ? 9999 : 260

            first: PropertyCheckBox {
                text: qsTrc("inspector", "Niente circle")
                propertyItem: root.model ? root.model.isNienteCircleVisible : null

                navigation.name: "NienteCircleCheckBox"
                navigation.panel: root.navigationPanel
                navigation.row: root.navigationRowStart + 1
            }

            second: PropertyCheckBox {
                text: qsTrc("inspector", "Allow diagonal")
                propertyItem: root.model ? root.model.allowDiagonal : null

                navigation.name: "AllowDiagonalCheckBox"
                navigation.panel: root.navigationPanel
                navigation.row: root.navigationRowStart + 2
            }
        }

        Item {
            height: verticalEndsCheckBox.height
            width: parent.width

            PropertyCheckBox {
                id: verticalEndsCheckBox

                x: hairpinToggleRow.isStacked ? 12 : (Math.floor((parent.width - 8) / 2) + 8)
                width: Math.max(0, parent.width - x)

                enabled: root.model ? Boolean(root.model.allowDiagonal.value) : false

                text: qsTrc("inspector", "Vertical ends")
                propertyItem: root.model ? root.model.verticalEnds : null

                navigation.name: "VerticalEndsCheckBox"
                navigation.panel: root.navigationPanel
                navigation.row: root.navigationRowStart + 3
            }
        }

        LineStyleSection {
            id: lineStyleSection
            lineStyle: root.model ? root.model.lineStyle : null
            dashLineLength: root.model ? root.model.dashLineLength : null
            dashGapLength: root.model ? root.model.dashGapLength : null

            navigationPanel: root.navigationPanel
            navigationRowStart: root.navigationRowStart + 4
        }

        SeparatorLine { anchors.margins: -12 }

        InspectorAdaptiveRow {
            collapseThreshold: 216

            first: SpinBoxPropertyView {
                id: thicknessSection

                titleText: qsTrc("inspector", "Thickness")
                propertyItem: root.model ? root.model.thickness : null

                step: 0.1
                maxValue: 10
                minValue: 0.1
                decimals: 2

                navigationPanel: root.navigationPanel
                navigationRowStart: lineStyleSection.navigationRowEnd + 1
            }

            second: SpinBoxPropertyView {
                id: heightSection

                titleText: qsTrc("inspector", "Height")
                propertyItem: root.model ? root.model.height : null

                step: 0.1
                maxValue: 10
                minValue: 0.1
                decimals: 2

                navigationPanel: root.navigationPanel
                navigationRowStart: thicknessSection.navigationRowEnd + 1
            }
        }

        Item {
            height: childrenRect.height
            width: parent.width

            SpinBoxPropertyView {
                id: continuousHeightSection
                anchors.left: parent.left
                anchors.right: parent.right

                titleText: qsTrc("inspector", "Height (new system)")
                propertyItem: root.model ? root.model.continuousHeight : null

                step: 0.1
                maxValue: 10
                minValue: 0.1
                decimals: 2

                navigationPanel: root.navigationPanel
                navigationRowStart: heightSection.navigationRowEnd + 1
            }
        }
    }
}

