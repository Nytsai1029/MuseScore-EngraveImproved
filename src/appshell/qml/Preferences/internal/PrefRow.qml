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

//! NOTE: Unified Apple System Settings property row (left title + optional subtitle, right-aligned control).
Item {
    id: root

    readonly property bool atelierStyle: ui.theme.skin === "atelier"

    property string title: ""
    property string description: ""
    property int titleSpacing: 16
    property int minimumHeight: 34

    default property alias controlData: controlSlot.data

    width: parent ? parent.width : implicitWidth
    implicitWidth: textColumn.implicitWidth + root.titleSpacing + controlSlot.implicitWidth
    implicitHeight: Math.max(root.minimumHeight, Math.max(textColumn.implicitHeight, controlSlot.implicitHeight) + 6)
    height: implicitHeight

    opacity: root.enabled ? 1.0 : ui.theme.itemOpacityDisabled

    Column {
        id: textColumn

        anchors.left: parent.left
        anchors.right: controlSlot.left
        anchors.rightMargin: root.titleSpacing
        anchors.verticalCenter: parent.verticalCenter
        spacing: 2

        StyledTextLabel {
            id: titleLabel

            width: parent.width
            horizontalAlignment: Text.AlignLeft
            wrapMode: Text.WordWrap
            maximumLineCount: 2

            text: root.title
            font: root.atelierStyle ? AtStyle.font(13, Font.Normal) : ui.theme.bodyFont
            color: root.atelierStyle ? AtStyle.text : ui.theme.fontPrimaryColor
        }

        StyledTextLabel {
            id: descriptionLabel

            width: parent.width
            visible: Boolean(root.description)
            horizontalAlignment: Text.AlignLeft
            wrapMode: Text.WordWrap
            maximumLineCount: 2

            text: root.description
            font: root.atelierStyle ? AtStyle.font(11, Font.Normal) : ui.theme.bodyFont
            color: root.atelierStyle ? AtStyle.text3 : ui.theme.fontSecondaryColor
        }
    }

    Item {
        id: controlSlot

        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter

        implicitWidth: childrenRect.width
        implicitHeight: childrenRect.height
        width: implicitWidth
        height: implicitHeight
    }
}
