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
import QtQuick.Layouts 1.15

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.FontDesign 1.0
import MuseScore.Atelier 1.0

Rectangle {
    id: root

    readonly property bool atelierStyle: ui.theme.skin === "atelier"

    color: root.atelierStyle ? "transparent" : ui.theme.backgroundPrimaryColor

    GlyphBrowserModel {
        id: browserModel
    }

    Component.onCompleted: {
        browserModel.load()
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12

        spacing: 12

        StyledDropdown {
            Layout.fillWidth: true

            model: browserModel.rangeNames
            currentIndex: browserModel.currentRangeIndex

            onActivated: function(index, value) {
                browserModel.currentRangeIndex = index
            }
        }

        SearchField {
            Layout.fillWidth: true

            hint: qsTrc("fontdesign", "Name or U+XXXX")

            background.color: root.atelierStyle ? AtStyle.field : ui.theme.textFieldColor
            background.border.color: root.atelierStyle ? AtStyle.dividerHairline
                                                       : (ui.theme.controlBorderColor.valid ? ui.theme.controlBorderColor : ui.theme.strokeColor)
            background.radius: root.atelierStyle ? AtStyle.controlRadius : ui.theme.controlRadius

            onSearchTextChanged: {
                browserModel.searchText = searchText
            }
        }

        StyledGridView {
            Layout.fillWidth: true
            Layout.fillHeight: true

            clip: true

            cellWidth: 56
            cellHeight: 56

            model: browserModel

            delegate: Item {
                width: 56
                height: 56

                Rectangle {
                    id: cell

                    anchors.fill: parent
                    anchors.margins: 2

                    readonly property bool isCurrent: model.codepoint === browserModel.currentCodepoint

                    radius: root.atelierStyle ? AtStyle.controlRadius : 4
                    color: {
                        if (root.atelierStyle) {
                            if (cell.isCurrent) {
                                return AtStyle.soft
                            }
                            if (cellMouseArea.pressed) {
                                return AtStyle.controlPressed
                            }
                            return cellMouseArea.containsMouse ? AtStyle.controlHover : AtStyle.cell
                        }
                        return cellMouseArea.containsMouse ? ui.theme.buttonColor : "transparent"
                    }
                    border.width: cell.isCurrent ? 2 : (root.atelierStyle ? 1 : 0)
                    border.color: cell.isCurrent
                                  ? (root.atelierStyle ? AtStyle.accent : ui.theme.accentColor)
                                  : (root.atelierStyle ? AtStyle.dividerHairline : "transparent")

                    Behavior on color {
                        enabled: root.atelierStyle && !AtStyle.reduceMotion
                        ColorAnimation { duration: AtStyle.motionFast }
                    }

                    GlyphCellView {
                        anchors.fill: parent
                        anchors.margins: 2

                        codepoint: model.codepoint
                        color: root.atelierStyle ? AtStyle.text : ui.theme.fontPrimaryColor
                    }

                    StyledTextLabel {
                        anchors.centerIn: parent

                        visible: !model.hasOutline

                        text: model.hex
                        font: root.atelierStyle
                              ? AtStyle.tabularFont(9, Font.Medium)
                              : Qt.font({ family: ui.theme.bodyFont.family, pixelSize: 9 })
                        color: root.atelierStyle ? AtStyle.text3 : ui.theme.fontPrimaryColor
                        opacity: root.atelierStyle ? 1.0 : 0.4
                    }

                    MouseArea {
                        id: cellMouseArea

                        anchors.fill: parent
                        hoverEnabled: true

                        onClicked: {
                            browserModel.selectGlyph(model.index)
                        }
                    }
                }
            }
        }

        SeparatorLine {
            color: root.atelierStyle ? AtStyle.dividerHairline : ui.theme.strokeColor
        }

        StyledTextLabel {
            Layout.fillWidth: true

            font: root.atelierStyle ? AtStyle.tabularFont(11, Font.Medium) : ui.theme.bodyFont
            color: root.atelierStyle ? AtStyle.text2 : ui.theme.fontPrimaryColor
            text: browserModel.currentGlyphInfo
            horizontalAlignment: Text.AlignLeft
        }
    }
}
