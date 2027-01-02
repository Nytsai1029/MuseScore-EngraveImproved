/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited and others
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

    objectName: "UserSymbolSettings"

    spacing: 12

    function focusOnFirst() {
        editButton.visible ? editButton.navigation.requestActive() : placementSection.focusOnFirst()
    }

    FlatButton {
        id: editButton

        width: parent.width
        // The editor belongs to the Atelier interface
        visible: ui.theme.skin === "atelier" && Boolean(root.model) && root.model.canEditSymbol

        text: qsTrc("inspector", "Edit symbol…")

        navigation.name: "EditSymbol"
        navigation.panel: root.navigationPanel
        navigation.row: root.navigationRowStart

        onClicked: root.model.editSymbol(false)
    }

    FlatButton {
        width: parent.width
        visible: editButton.visible

        text: Boolean(root.model) && root.model.selectedCount > 1 ? qsTrc("inspector", "Edit only these…")
                                                                  : qsTrc("inspector", "Edit only this one…")

        navigation.name: "EditOnlySelected"
        navigation.panel: root.navigationPanel
        navigation.row: root.navigationRowStart + 1

        onClicked: root.model.editSymbol(true)
    }

    PlacementSection {
        id: placementSection

        propertyItem: root.model ? root.model.placement : null

        navigationName: "Placement"
        navigationPanel: root.navigationPanel
        navigationRowStart: root.navigationRowStart + 2
    }

    InspectorAdaptiveRow {
        collapseThreshold: 216
        visible: Boolean(root.model) && root.model.size.isVisible

        first: SpinBoxPropertyView {
            navigationName: "Scale"
            navigationPanel: root.navigationPanel
            navigationRowStart: placementSection.navigationRowEnd + 1

            titleText: qsTrc("inspector", "Scale")
            measureUnitsSymbol: "%"
            propertyItem: root.model ? root.model.size : null

            decimals: 0
            step: 1
            minValue: 1
            maxValue: 1000
        }

        second: SpinBoxPropertyView {
            navigationName: "Rotation"
            navigationPanel: root.navigationPanel
            navigationRowStart: placementSection.navigationRowEnd + 5

            titleText: qsTrc("inspector", "Rotation")
            measureUnitsSymbol: "°"
            propertyItem: root.model ? root.model.angle : null

            decimals: 0
            step: 1
            minValue: 0
            maxValue: 360
            wrap: true
        }
    }

    TextSection {
        id: lineTextSection

        visible: Boolean(root.model) && root.model.lineText.isVisible
        titleText: qsTrc("inspector", "Text")
        propertyItem: root.model ? root.model.lineText : null

        navigationName: "LineText"
        navigationPanel: root.navigationPanel
        navigationRowStart: placementSection.navigationRowEnd + 8
    }

    FlatRadioButtonGroupPropertyView {
        id: anchorSection

        titleText: qsTrc("inspector", "Attached to")
        propertyItem: root.model ? root.model.lineAnchor : null
        showButton: false

        navigationName: "LineAnchor"
        navigationPanel: root.navigationPanel
        navigationRowStart: placementSection.navigationRowEnd + 10

        model: [
            { text: qsTrc("inspector", "Beats"), value: 0 },
            { text: qsTrc("inspector", "Notes"), value: 3 }
        ]
    }

    PropertyCheckBox {
        id: autoHeight

        text: qsTrc("inspector", "Height follows the notes")
        propertyItem: root.model ? root.model.isAutoHeight : null

        navigation.name: "AutoHeight"
        navigation.panel: root.navigationPanel
        navigation.row: anchorSection.navigationRowEnd + 1
    }

    SpinBoxPropertyView {
        id: continuationSection

        titleText: qsTrc("inspector", "Arrow length (measures)")
        propertyItem: root.model ? root.model.continuation : null

        navigationName: "Continuation"
        navigationPanel: root.navigationPanel
        navigationRowStart: anchorSection.navigationRowEnd + 2

        decimals: 0
        step: 1
        minValue: 0
        maxValue: 999
    }

    FlatButton {
        width: parent.width
        visible: Boolean(root.model) && root.model.hasOwnForm

        text: qsTrc("inspector", "Reset shape")

        navigation.name: "ResetForm"
        navigation.panel: root.navigationPanel
        navigation.row: continuationSection.navigationRowEnd + 1

        onClicked: root.model.resetForm()
    }
}
