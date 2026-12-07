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
import MuseScore.Atelier 1.0

//! NOTE: Unified boolean toggle row. Renders a right-aligned Atelier switch row (with optional subtitle)
//! under the Atelier skin, and falls back to the standard CheckBox under legacy skins.
Item {
    id: root

    readonly property bool atelierStyle: ui.theme.skin === "atelier"

    property string text: ""
    property string description: ""
    property bool checked: false

    property string navigationName: ""
    property NavigationPanel navigationPanel: null
    property int navigationRow: 0
    property int navigationColumn: 0
    property int navigationOrder: 0

    signal toggled()

    width: parent ? parent.width : implicitWidth
    implicitWidth: atelierStyle
                   ? (atelierLoader.item ? atelierLoader.item.implicitWidth : 0)
                   : (legacyLoader.item ? legacyLoader.item.implicitWidth : 0)
    implicitHeight: atelierStyle
                    ? (atelierLoader.item ? atelierLoader.item.implicitHeight : 30)
                    : (legacyLoader.item ? legacyLoader.item.implicitHeight : 20)
    height: implicitHeight

    Loader {
        id: atelierLoader

        anchors.fill: parent
        active: root.atelierStyle
        visible: active

        sourceComponent: Item {
            id: atelierRow

            implicitWidth: textCol.implicitWidth + 12 + toggle.implicitWidth
            implicitHeight: Math.max(Boolean(root.description) ? 40 : 30, textCol.implicitHeight + 8)
            opacity: root.enabled ? 1.0 : ui.theme.itemOpacityDisabled

            Rectangle {
                anchors.fill: parent
                anchors.leftMargin: -6
                anchors.rightMargin: -6

                radius: AtStyle.controlRadius
                color: {
                    if (!root.enabled) {
                        return "transparent"
                    }

                    if (rowMouseArea.pressed) {
                        return AtStyle.controlPressed
                    }

                    return rowMouseArea.containsMouse ? AtStyle.controlHover : "transparent"
                }

                Behavior on color {
                    enabled: !AtStyle.reduceMotion
                    ColorAnimation {
                        duration: AtStyle.motionFast
                        easing.type: Easing.OutCubic
                    }
                }
            }

            Column {
                id: textCol

                anchors.left: parent.left
                anchors.right: toggle.left
                anchors.rightMargin: 12
                anchors.verticalCenter: parent.verticalCenter
                spacing: 2

                StyledTextLabel {
                    width: parent.width

                    horizontalAlignment: Text.AlignLeft
                    wrapMode: Text.WordWrap
                    maximumLineCount: 2

                    text: root.text
                    font: AtStyle.font(13, Font.Normal)
                    color: AtStyle.text
                }

                StyledTextLabel {
                    width: parent.width
                    visible: Boolean(root.description)

                    horizontalAlignment: Text.AlignLeft
                    wrapMode: Text.WordWrap
                    maximumLineCount: 2

                    text: root.description
                    font: AtStyle.font(11, Font.Normal)
                    color: AtStyle.text3
                }
            }

            MouseArea {
                id: rowMouseArea

                anchors.fill: textCol
                hoverEnabled: true
                enabled: root.enabled

                onClicked: {
                    toggle.navigation.requestActiveByInteraction()
                    root.toggled()
                }
            }

            AtSwitch {
                id: toggle

                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter

                enabled: root.enabled
                checked: root.checked
                opacity: 1.0

                navigation.name: root.navigationName !== "" ? root.navigationName : root.text
                navigation.panel: root.navigationPanel
                navigation.row: root.navigationRow
                navigation.column: root.navigationColumn
                navigation.order: root.navigationOrder
                navigation.accessible.name: root.text

                onToggled: {
                    root.toggled()
                }
            }
        }
    }

    Loader {
        id: legacyLoader

        anchors.fill: parent
        active: !root.atelierStyle
        visible: active

        sourceComponent: CheckBox {
            width: parent.width
            enabled: root.enabled
            checked: root.checked
            text: root.text

            navigation.name: root.navigationName !== "" ? root.navigationName : root.text
            navigation.panel: root.navigationPanel
            navigation.row: root.navigationRow
            navigation.column: root.navigationColumn
            navigation.order: root.navigationOrder

            onClicked: {
                root.toggled()
            }
        }
    }
}
