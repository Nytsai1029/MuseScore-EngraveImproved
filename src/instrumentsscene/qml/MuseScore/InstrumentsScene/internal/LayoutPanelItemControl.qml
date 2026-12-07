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
import QtQuick.Layouts 1.15

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0

ListItemBlank {
    id: root

    property int sideMargin: 12
    readonly property bool atelierStyle: ui.theme.skin === "atelier"

    normalColor: atelierStyle ? "transparent" : ui.theme.textFieldColor
    radius: atelierStyle ? AtStyle.controlRadius : 0
    background.anchors.leftMargin: atelierStyle ? 8 : 0
    background.anchors.rightMargin: atelierStyle ? 8 : 0
    background.anchors.topMargin: atelierStyle ? 1 : 0
    background.anchors.bottomMargin: atelierStyle ? 1 : 0
    navigation.column: 0
    navigation.accessible.name: titleLabel.text

    anchors.verticalCenter: parent ? parent.verticalCenter : undefined
    anchors.horizontalCenter: parent ? parent.horizontalCenter : undefined

    height: parent ? parent.height : implicitHeight
    width: parent ? parent.width : implicitWidth

    implicitHeight: 38
    implicitWidth: 248

    background.border.width: 0

    RowLayout {
        anchors.fill: parent

        // 70 = 32+2+32+4 for the buttons and spacing in LayoutPanelItemDelegate
        // to make sure that the Add button aligns vertically with the text of the item above it
        anchors.leftMargin: sideMargin + 70 + 12 * styleData.depth
        spacing: 4

        FlatButton {
            id: addButton

            Layout.preferredWidth: 24
            Layout.preferredHeight: 24
            transparent: root.atelierStyle

            icon: IconCode.PLUS
            onClicked: root.clicked(null)
        }

        StyledTextLabel {
            id: titleLabel
            Layout.fillWidth: true

            font: root.atelierStyle ? AtStyle.font(12, Font.Medium) : ui.theme.bodyFont
            color: root.atelierStyle ? AtStyle.text2 : ui.theme.fontPrimaryColor
            text: model ? model.itemRole.title : ""
            horizontalAlignment: Text.AlignLeft
        }
    }

    SeparatorLine {
        anchors.bottom: parent.bottom
        anchors.leftMargin: root.atelierStyle ? 12 : 0
        anchors.rightMargin: root.atelierStyle ? 12 : 0
        color: root.atelierStyle ? AtStyle.dividerHairline : ui.theme.strokeColor
    }
}
