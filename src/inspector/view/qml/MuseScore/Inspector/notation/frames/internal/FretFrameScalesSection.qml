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
import MuseScore.Inspector 1.0

import "../../../common"

InspectorAdaptiveRow {
    id: root

    property PropertyItem textScale: null
    property PropertyItem diagramScale: null

    property NavigationPanel navigationPanel: null
    property int navigationRowStart: 1
    property int navigationRowEnd: diagramScaleView.navigationRowEnd

    collapseThreshold: 216

    function focusOnFirst() {
        textScaleView.focusOnFirst()
    }

    first: SpinBoxPropertyView {
        id: textScaleView

        titleText: qsTrc("inspector", "Text scale")
        propertyItem: root.textScale

        measureUnitsSymbol: "%"
        step: 1
        decimals: 0
        maxValue: 300
        minValue: 1

        navigationPanel: root.navigationPanel
        navigationRowStart: root.navigationRowStart + 1
    }

    second: SpinBoxPropertyView {
        id: diagramScaleView

        titleText: qsTrc("inspector", "Diagram scale")
        propertyItem: root.diagramScale

        measureUnitsSymbol: "%"
        step: 1
        decimals: 0
        maxValue: 300
        minValue: 1

        navigationPanel: root.navigationPanel
        navigationRowStart: textScaleView.navigationRowEnd + 1
    }
}
