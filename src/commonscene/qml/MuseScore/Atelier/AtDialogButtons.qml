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

//! NOTE: the buttons in the glass capsule of a dialog (see AtDialogFrame), with a description on their left.
//! A button is { "id", "title", "accent", "enabled", "visible" }
Item {
    id: root

    property string description: ""
    property var buttons: []

    property NavigationPanel navigationPanel: NavigationPanel {
        name: "DialogButtons"
        enabled: root.enabled && root.visible
        direction: NavigationPanel.Horizontal
    }

    signal buttonClicked(string buttonId)

    StyledTextLabel {
        anchors.left: parent.left
        anchors.right: row.left
        anchors.rightMargin: 16
        anchors.verticalCenter: parent.verticalCenter

        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.WordWrap
        maximumLineCount: 2

        text: root.description
        font: AtStyle.font(12)
        color: AtStyle.text2
    }

    Row {
        id: row

        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter

        spacing: 8

        Repeater {
            model: root.buttons.length

            delegate: Loader {
                id: slot

                readonly property var button: root.buttons[model.index]
                readonly property int column: model.index

                visible: button.visible !== false
                enabled: button.enabled !== false

                sourceComponent: button.accent ? accentComp : plainComp

                Component {
                    id: plainComp

                    AtOutlineButton {
                        width: Math.max(84, implicitWidth)
                        height: 30
                        pill: true

                        text: slot.button.title

                        navigation.name: slot.button.id
                        navigation.panel: root.navigationPanel
                        navigation.column: slot.column

                        onClicked: {
                            root.buttonClicked(slot.button.id)
                        }
                    }
                }

                Component {
                    id: accentComp

                    AtToolButton {
                        width: Math.max(88, implicitWidth)
                        height: 30
                        pill: true
                        checked: true
                        checkedStyle: "accentGlass"

                        text: slot.button.title
                        textFont: AtStyle.font(13, Font.DemiBold)

                        navigation.name: slot.button.id
                        navigation.panel: root.navigationPanel
                        navigation.column: slot.column

                        onClicked: {
                            root.buttonClicked(slot.button.id)
                        }
                    }
                }
            }
        }
    }
}
