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
import MuseScore.Atelier 1.0

Item {
    id: root

    readonly property bool atelierStyle: ui.theme.skin === "atelier"
    property bool fullWidth: atelierStyle

    property alias title: titleLabel.text

    property real columnWidth: 208
    property int spacing: 12

    property alias currentValue: control.currentValue
    property alias minValue: control.minValue
    property alias maxValue: control.maxValue
    property alias measureUnitsSymbol: control.measureUnitsSymbol

    property alias control: control

    property alias navigation: control.navigation

    signal valueEdited(var newValue)

    implicitWidth: (fullWidth ? titleLabel.implicitWidth : columnWidth) + spacing + control.width
    implicitHeight: Math.max(fullWidth ? 32 : 0, titleLabel.implicitHeight, control.height)
    width: fullWidth ? (parent ? parent.width : implicitWidth) : (titleLabel.width + spacing + control.width)
    height: implicitHeight

    opacity: root.enabled ? 1.0 : ui.theme.itemOpacityDisabled

    StyledTextLabel {
        id: titleLabel

        x: 0
        width: root.fullWidth
               ? Math.max(0, root.width - control.width - root.spacing)
               : root.columnWidth
        anchors.verticalCenter: parent.verticalCenter

        horizontalAlignment: Qt.AlignLeft
        wrapMode: Text.WordWrap
        maximumLineCount: 2

        font: root.atelierStyle ? AtStyle.font(13, Font.Normal) : ui.theme.bodyFont
        color: root.atelierStyle ? AtStyle.text : ui.theme.fontPrimaryColor
    }

    IncrementalPropertyControl {
        id: control

        x: root.fullWidth
           ? Math.max(0, root.width - width)
           : (titleLabel.width + root.spacing)
        width: root.atelierStyle ? 112 : 96
        anchors.verticalCenter: parent.verticalCenter

        decimals: 0
        step: 1

        navigation.accessible.name: titleLabel.text + " " + currentValue + " " + measureUnitsSymbol

        onValueEdited: function(newValue) {
            root.valueEdited(newValue)
        }
    }
}
