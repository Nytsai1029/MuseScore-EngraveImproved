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

import Muse.UiComponents 1.0
import Muse.Ui 1.0
import MuseScore.Inspector 1.0

import "../../../common"

Column {
    id: root

    property PropertyItem gapAbove: null
    property PropertyItem gapBelow: null
    property PropertyItem notationGapAbove: null
    property PropertyItem notationGapBelow: null

    property NavigationPanel navigationPanel: null
    property int navigationRowStart: 1
    property int navigationRowEnd: gapNotationBelow.navigationRowEnd

    width: parent.width
    spacing: 8

    function focusOnFirst() {
        gapAbove.focusOnFirst()
    }

    StyledTextLabel {
        id: gapToStaff
        width: parent.width
        horizontalAlignment: Text.AlignLeft
        text: qsTrc("inspector", "Gap to staff/frames")
        font: ui.theme.bodyBoldFont
    }

    InspectorAdaptiveRow {
        collapseThreshold: 224

        first: SpinBoxPropertyView {
            id: gapAbove

            titleText: qsTrc("inspector", "Above")
            propertyItem: root.gapAbove

            icon: IconCode.GAP_ABOVE
            measureUnitsSymbol: qsTrc("global", "sp")

            navigationPanel: root.navigationPanel
            navigationRowStart: root.navigationRowStart + 1
            accessibleName: qsTrc("inspector", "Gap to staff/frames above")
        }

        second: SpinBoxPropertyView {
            id: gapBelow

            titleText: qsTrc("inspector", "Below")
            propertyItem: root.gapBelow

            icon: IconCode.GAP_BELOW
            measureUnitsSymbol: qsTrc("global", "sp")

            navigationPanel: root.navigationPanel
            navigationRowStart: gapAbove.navigationRowEnd + 1
            accessibleName: qsTrc("inspector", "Gap to staff/frames below")
        }
    }

    StyledTextLabel {
        id: notationPadding
        width: parent.width
        topPadding: 4
        horizontalAlignment: Text.AlignLeft
        text: qsTrc("inspector", "Clearance for notation")
        font: ui.theme.bodyBoldFont
    }

    InspectorAdaptiveRow {
        collapseThreshold: 224

        first: SpinBoxPropertyView {
            id: gapNotationAbove

            titleText: qsTrc("inspector", "Above")
            propertyItem: root.notationGapAbove

            icon: IconCode.GAP_ABOVE
            measureUnitsSymbol: qsTrc("global", "sp")

            navigationPanel: root.navigationPanel
            navigationRowStart: gapBelow.navigationRowEnd + 1
            accessibleName: qsTrc("inspector", "Clearance for notation above")
        }

        second: SpinBoxPropertyView {
            id: gapNotationBelow

            titleText: qsTrc("inspector", "Below")
            propertyItem: root.notationGapBelow

            icon: IconCode.GAP_BELOW
            measureUnitsSymbol: qsTrc("global", "sp")

            navigationPanel: root.navigationPanel
            navigationRowStart: gapNotationAbove.navigationRowEnd + 1
            accessibleName: qsTrc("inspector", "Clearance for notation below")
        }
    }
}
