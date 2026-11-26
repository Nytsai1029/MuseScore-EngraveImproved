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
import MuseScore.Inspector 1.0

import "../../common"

Column {
    id: root

    property QtObject model: null

    property NavigationPanel navigationPanel: null
    property int navigationRowStart: 1

    objectName: "ParenthesisSettings"

    spacing: 12

    function focusOnFirst() {
        startYOffsetSection.focusOnFirst()
    }

    Row {
        width: parent.width
        spacing: 8

        SpinBoxPropertyView {
            id: startYOffsetSection
            width: (parent.width - parent.spacing) / 2

            titleText: qsTrc("inspector", "Start offset Y")
            propertyItem: root.model ? root.model.startYOffset : null

            minValue: -99
            maxValue: 99
            step: 0.1
            decimals: 2
            measureUnitsSymbol: qsTrc("global", "sp")

            navigationName: "ParenthesisStartOffsetY"
            navigationPanel: root.navigationPanel
            navigationRowStart: root.navigationRowStart + 1
        }

        SpinBoxPropertyView {
            id: endYOffsetSection
            width: (parent.width - parent.spacing) / 2

            titleText: qsTrc("inspector", "End offset Y")
            propertyItem: root.model ? root.model.endYOffset : null

            minValue: -99
            maxValue: 99
            step: 0.1
            decimals: 2
            measureUnitsSymbol: qsTrc("global", "sp")

            navigationName: "ParenthesisEndOffsetY"
            navigationPanel: root.navigationPanel
            navigationRowStart: startYOffsetSection.navigationRowEnd + 1
        }
    }
}
