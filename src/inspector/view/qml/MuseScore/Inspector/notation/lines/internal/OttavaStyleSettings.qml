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

import Muse.UiComponents 1.0
import Muse.Ui 1.0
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

        DropdownPropertyView {
            id: typeSection
            titleText: qsTrc("inspector", "Type")
            propertyItem: root.model ? root.model.ottavaType : null
            model: root.model ? root.model.possibleOttavaTypes() : null

            navigationPanel: root.navigationPanel
            navigationRowStart: root.navigationRowStart
        }

        PropertyCheckBox {
            id: showNumbersOnlyCheckBox
            text: qsTrc("inspector", "Show numbers only")
            propertyItem: root.model ? root.model.showNumbersOnly : null

            navigation.name: "ShowNumbersOnly"
            navigation.panel: root.navigationPanel
            navigation.row: typeSection.navigationRowEnd + 1
        }

        PropertyCheckBox {
            id: allowBrokenLineCheckBox
            text: qsTrc("inspector", "Allow broken line")
            propertyItem: root.model ? root.model.allowBrokenLine : null

            navigation.name: "AllowBrokenLine"
            navigation.panel: root.navigationPanel
            navigation.row: showNumbersOnlyCheckBox.navigation.row + 1
        }

        SpinBoxPropertyView {
            id: turningPointsCountSection

            titleText: qsTrc("inspector", "Turning points")
            propertyItem: root.model ? root.model.turningPointsCount : null

            minValue: 0
            maxValue: root.model ? root.model.maxTurningPointsCount : 4
            step: 1
            decimals: 0

            visible: Boolean(root.model)
                     && Boolean(root.model.allowBrokenLine)
                     && !Boolean(root.model.allowBrokenLine.isUndefined)
                     && Boolean(root.model.allowBrokenLine.value)

            navigationPanel: root.navigationPanel
            navigationRowStart: allowBrokenLineCheckBox.navigation.row + 1
        }

        Repeater {
            id: turningPointOffsetsRepeater

            model: turningPointsCountSection.visible
                   && Boolean(root.model)
                   && Boolean(root.model.turningPointsCount)
                   && !Boolean(root.model.turningPointsCount.isUndefined)
                   ? Math.max(0, Math.min(root.model.maxTurningPointsCount,
                                          Number(root.model.turningPointsCount.value)))
                   : 0

            delegate: OffsetSection {
                required property int index

                width: contentColumn.width
                titleText: qsTrc("inspector", "Turning point %1 offset").arg(index + 1)
                propertyItem: root.model ? root.model.turningPointOffset(index) : null

                horizontalOffsetControl.step: 0.1
                verticalOffsetControl.step: 0.1
                horizontalOffsetControl.navigation.name: "TurningPoint" + (index + 1) + "OffsetHorizontal"
                verticalOffsetControl.navigation.name: "TurningPoint" + (index + 1) + "OffsetVertical"

                navigationName: "TurningPoint" + (index + 1) + "Offset"
                navigationPanel: root.navigationPanel
                navigationRowStart: turningPointsCountSection.navigationRowEnd + 1 + index * 3
            }
        }

        SeparatorLine { anchors.margins: -12 }

        LineWithHooksCommonStyleSettings {
            model: root.model

            navigationPanel: root.navigationPanel
            navigationRowStart: turningPointsCountSection.navigationRowEnd
                                + 1 + turningPointOffsetsRepeater.count * 3
        }
    }
}
