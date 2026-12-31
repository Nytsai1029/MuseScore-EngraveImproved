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
import MuseScore.Inspector 1.0

import "../../../common"

InspectorPropertyView {
    id: root

    property QtObject model: null

    readonly property var texts: propertyItem && propertyItem.value ? propertyItem.value : []

    titleText: qsTrc("inspector", "Middle texts")
    propertyItem: root.model ? root.model.middleTexts : null
    showButton: false

    navigationName: "MiddleTextsSection"
    navigationRowEnd: addButton.navigation.row

    Repeater {
        id: repeater

        // Only the number: a changed text must not take the focus away from the next one
        model: root.texts.length

        delegate: Row {
            id: row

            readonly property var middleText: index < root.texts.length ? root.texts[index] : null
            readonly property int navigationRow: root.navigationRowStart + 1 + index * 3

            function editText() {
                textField.navigation.requestActive()
                textField.selectAll()
            }

            width: parent.width
            spacing: 4

            TextInputField {
                id: textField

                width: parent.width - resetButton.width - deleteButton.width - 2 * parent.spacing

                currentText: row.middleText ? row.middleText.text : ""

                navigation.name: "MiddleText" + index
                navigation.panel: root.navigationPanel
                navigation.row: row.navigationRow
                navigation.accessible.name: root.titleText + " " + (index + 1) + " " + currentText

                onTextEditingFinished: function(newTextValue) {
                    if (row.middleText && newTextValue !== row.middleText.text) {
                        root.model.setMiddleText(index, newTextValue)
                    }
                }
            }

            PropertyResetButton {
                id: resetButton

                anchors.verticalCenter: textField.verticalCenter

                enabled: row.middleText ? row.middleText.position !== "" : false
                toolTipTitle: qsTrc("inspector", "Reset position")

                navigation.name: "ResetMiddleTextPosition" + index
                navigation.panel: root.navigationPanel
                navigation.row: row.navigationRow + 1

                onClicked: {
                    root.model.resetMiddleTextPosition(index)
                }
            }

            FlatButton {
                id: deleteButton

                width: resetButton.width
                height: width
                anchors.verticalCenter: textField.verticalCenter

                icon: IconCode.DELETE_TANK
                transparent: true
                toolTipTitle: qsTrc("inspector", "Delete middle text")

                navigation.name: "DeleteMiddleText" + index
                navigation.panel: root.navigationPanel
                navigation.row: row.navigationRow + 2

                onClicked: {
                    root.model.removeMiddleText(index)
                }
            }
        }
    }

    FlatButton {
        id: addButton

        width: parent.width

        text: qsTrc("inspector", "Add middle text")

        navigation.name: "AddMiddleText"
        navigation.panel: root.navigationPanel
        navigation.row: root.navigationRowStart + 1 + repeater.count * 3

        onClicked: {
            root.model.addMiddleText()
            if (repeater.count > 0) {
                repeater.itemAt(repeater.count - 1).editText()
            }
        }
    }
}
