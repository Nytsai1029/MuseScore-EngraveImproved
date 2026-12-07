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
import QtQuick.Controls 2.15

import Muse.UiComponents 1.0
import Muse.Ui 1.0
import MuseScore.Inspector 1.0
import MuseScore.Atelier 1.0

import "../../common"

InspectorPropertyView {
    id: root

    readonly property bool atelierStyle: ui.theme.skin === "atelier"

    navigationRowEnd: navigationRowStart + gridView.count + 1 /*menu button*/

    FocusableItem {
        width: parent.width
        height: gridView.implicitHeight + 2 * gridView.anchors.margins

        Rectangle {
            anchors.fill: parent

            color: root.atelierStyle ? AtStyle.field : ui.theme.textFieldColor
            radius: root.atelierStyle ? AtStyle.controlRadius : 3
            border.width: root.atelierStyle ? 1 : 0
            border.color: root.atelierStyle ? AtStyle.dividerHairline : "transparent"
        }

        StyledGridView {
            id: gridView
            anchors.fill: parent
            anchors.margins: 8

            implicitHeight: Math.min(contentHeight, 3 * cellHeight)

            readonly property int cellRadius: root.atelierStyle ? 6 : 2

            cellHeight: 40
            cellWidth: 40

            model: [
                { value: Beam.MODE_AUTO, iconCode: IconCode.AUTO_TEXT, hint: qsTrc("inspector", "Auto") },
                { value: Beam.MODE_NONE, iconCode: IconCode.BEAM_NONE, hint: qsTrc("inspector", "No beam") },
                { value: Beam.MODE_BEGIN, iconCode: IconCode.BEAM_BREAK_LEFT, hint: qsTrc("inspector", "Break beam left") },
                { value: Beam.MODE_BEGIN32, iconCode: IconCode.BEAM_BREAK_INNER_8TH, hint: qsTrc("inspector", "Break inner beams (8th)") },
                { value: Beam.MODE_BEGIN64, iconCode: IconCode.BEAM_BREAK_INNER_16TH, hint: qsTrc("inspector", "Break inner beams (16th)") },
                { value: Beam.MODE_MID, iconCode: IconCode.BEAM_JOIN, hint: qsTrc("inspector", "Join beams") },
            ]

            delegate: ListItemBlank {
                implicitHeight: gridView.cellHeight
                implicitWidth: gridView.cellWidth

                hint: modelData["hint"] ?? ""
                background.radius: gridView.cellRadius

                navigation.name: "BeamType" + hint
                navigation.panel: root.navigationPanel
                navigation.row: root.navigationRowStart + 1 + index
                navigation.accessible.name: hint
                navigation.onActiveChanged: {
                    if (navigation.active) {
                        gridView.positionViewAtIndex(index, ListView.Contain)
                    }
                }

                StyledIconLabel {
                    anchors.centerIn: parent
                    iconCode: modelData["iconCode"] ?? IconCode.NONE
                    font.pixelSize: 32
                }

                onClicked: {
                    if (root.propertyItem) {
                        root.propertyItem.value = modelData["value"]
                    }
                }
            }

            highlight: Rectangle {
                color: root.atelierStyle ? AtStyle.soft : ui.theme.accentColor
                opacity: root.atelierStyle ? 1.0 : ui.theme.accentOpacityNormal
                radius: gridView.cellRadius
                border.width: root.atelierStyle ? 1 : 0
                border.color: root.atelierStyle
                              ? Utils.colorWithAlpha(AtStyle.accent, AtStyle.highContrastEffective ? 1.0 : (AtStyle.dark ? 0.50 : 0.35))
                              : "transparent"
            }

            currentIndex: root.propertyItem && !root.propertyItem.isUndefined
                          ? model.findIndex((modelData) => (modelData["value"] === root.propertyItem.value))
                          : -1
        }
    }
}
