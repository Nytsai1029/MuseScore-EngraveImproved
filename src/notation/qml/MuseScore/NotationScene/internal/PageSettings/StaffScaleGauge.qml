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

//! NOTE: True-ratio 5-line staff scale gauge with clickable Rastral 0–8 engraver presets.
//! Pure GPU QML primitives (zero Canvas, zero QQuickShape binding loops).
Rectangle {
    id: root

    required property var model
    property NavigationPanel navigationPanel: null
    property int navigationRow: 10

    readonly property real spatiumMm: Boolean(model) ? model.spatiumMm : 1.75
    readonly property real staffHeightMm: spatiumMm * 4.0
    //! NOTE: 96 DPI ≈ 3.78 px/mm gives an intuitive true-to-life 1:1 visual staff scale
    readonly property real pxPerMm: 3.78
    readonly property real lineStepPx: Math.max(2.0, Math.min(13.0, spatiumMm * pxPerMm))
    readonly property real staffPx: lineStepPx * 4.0

    radius: 14
    color: AtStyle.cardSurface
    border.width: AtStyle.highContrastEffective ? 1.5 : 1
    border.color: AtStyle.cardBorder

    implicitHeight: 132

    Column {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        // Header: title + tabular staff height readout
        Item {
            width: parent.width
            height: 20

            StyledTextLabel {
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter

                text: qsTrc("notation/pagesettings", "Staff scale (1:1)")
                font: AtStyle.font(12, Font.DemiBold)
                color: AtStyle.text
            }

            StyledTextLabel {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter

                text: Boolean(root.model)
                      ? qsTrc("notation/pagesettings", "Staff height %1 %2 · sp %3 %2")
                            .arg(root.model.staffHeight.toFixed(root.model.metricUnit ? 2 : 3))
                            .arg(root.model.unitSuffix)
                            .arg(root.model.spatium.toFixed(root.model.spatiumDecimals))
                      : ""
                font: AtStyle.tabularFont(11, Font.Medium)
                color: AtStyle.ink
            }
        }

        // Crisp paper strip displaying the 5-line staff + caliper indicators
        Rectangle {
            id: staffStrip

            width: parent.width
            height: 54
            radius: 8
            color: "#FFFFFF"
            border.width: 1
            border.color: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.45) : AtStyle.cardBorder
            clip: true

            // Left caliper: total 5-line staff height (4 sp)
            Item {
                id: totalCaliper

                anchors.left: parent.left
                anchors.leftMargin: 12
                anchors.verticalCenter: parent.verticalCenter
                width: 48
                height: Math.max(12, root.staffPx)

                Rectangle {
                    anchors.right: parent.right
                    anchors.top: parent.top
                    width: 6; height: 1
                    color: AtStyle.accent
                }
                Rectangle {
                    anchors.right: parent.right
                    anchors.rightMargin: 2
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    width: 1
                    color: AtStyle.accent
                }
                Rectangle {
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    width: 6; height: 1
                    color: AtStyle.accent
                }

                StyledTextLabel {
                    anchors.right: parent.right
                    anchors.rightMargin: 9
                    anchors.verticalCenter: parent.verticalCenter
                    text: Boolean(root.model)
                          ? root.model.staffHeight.toFixed(root.model.metricUnit ? 1 : 2)
                          : root.staffHeightMm.toFixed(1)
                    font: AtStyle.tabularFont(10, Font.DemiBold)
                    color: AtStyle.accent
                }
            }

            // 5-line staff + clean notehead/stem silhouettes
            Item {
                id: staffArea

                anchors.left: totalCaliper.right
                anchors.leftMargin: 8
                anchors.right: spCaliper.left
                anchors.rightMargin: 8
                anchors.verticalCenter: parent.verticalCenter
                height: root.staffPx

                Repeater {
                    model: 5
                    delegate: Rectangle {
                        x: 0
                        y: Math.round(index * root.lineStepPx)
                        width: staffArea.width
                        height: 1
                        color: "#1B1E26"
                    }
                }

                // Opening & closing barlines
                Rectangle {
                    x: 0; y: 0
                    width: 1
                    height: Math.max(1, Math.round(root.staffPx))
                    color: "#1B1E26"
                }
                Rectangle {
                    x: Math.max(0, staffArea.width - 1); y: 0
                    width: 1
                    height: Math.max(1, Math.round(root.staffPx))
                    color: "#1B1E26"
                }

                // Minimalist quarter-note silhouettes scaled proportionally to spatium
                Repeater {
                    model: [
                        { xRatio: 0.22, linePos: 3.0, stemUp: true },
                        { xRatio: 0.42, linePos: 2.5, stemUp: true },
                        { xRatio: 0.62, linePos: 1.5, stemUp: false },
                        { xRatio: 0.80, linePos: 2.0, stemUp: false }
                    ]

                    delegate: Item {
                        readonly property real headW: Math.max(3, root.lineStepPx * 1.24)
                        readonly property real headH: Math.max(2, root.lineStepPx * 0.94)
                        readonly property real stemH: Math.max(8, root.lineStepPx * 3.2)

                        x: Math.round(staffArea.width * modelData.xRatio)
                        y: Math.round(modelData.linePos * root.lineStepPx - headH * 0.5)
                        width: headW
                        height: headH

                        Rectangle {
                            anchors.fill: parent
                            radius: height * 0.5
                            rotation: -18
                            color: "#14161D"
                        }

                        Rectangle {
                            x: modelData.stemUp ? (parent.width - 1) : 0
                            y: modelData.stemUp ? (-stemH + parent.height * 0.5) : (parent.height * 0.5)
                            width: Math.max(1, root.lineStepPx * 0.13)
                            height: stemH
                            color: "#14161D"
                        }
                    }
                }
            }

            // Right caliper: single staff space (1 sp)
            Item {
                id: spCaliper

                anchors.right: parent.right
                anchors.rightMargin: 12
                y: staffArea.y + Math.round(root.lineStepPx)
                width: 44
                height: Math.max(2, Math.round(root.lineStepPx))

                Rectangle { x: 0; y: 0; width: 6; height: 1; color: AtStyle.guide }
                Rectangle { x: 2; y: 0; width: 1; height: parent.height; color: AtStyle.guide }
                Rectangle { x: 0; y: parent.height - 1; width: 6; height: 1; color: AtStyle.guide }

                StyledTextLabel {
                    anchors.left: parent.left
                    anchors.leftMargin: 9
                    anchors.verticalCenter: parent.verticalCenter
                    text: "1 " + qsTrc("global", "sp")
                    font: AtStyle.tabularFont(10, Font.DemiBold)
                    color: AtStyle.guide
                }
            }
        }

        // Clickable Rastral 0–8 quick preset pills
        Flow {
            id: rastralRow

            width: parent.width
            spacing: 4

            StyledTextLabel {
                height: 22
                verticalAlignment: Text.AlignVCenter
                text: qsTrc("notation/pagesettings", "Rastral")
                font: AtStyle.font(11, Font.Medium)
                color: AtStyle.text3
                rightPadding: 4
            }

            Repeater {
                model: Boolean(root.model) ? root.model.rastralPresets : []

                delegate: AtChip {
                    readonly property bool isCurrent: Boolean(root.model) && root.model.activeRastralIndex === index

                    height: 22
                    width: 28

                    text: modelData.title
                    checked: isCurrent
                    toolTipTitle: qsTrc("notation/pagesettings", "Rastral %1 · %2 mm staff")
                                      .arg(modelData.number)
                                      .arg(Number(modelData.staffHeightMm).toFixed(1))

                    navigation.panel: root.navigationPanel
                    navigation.row: root.navigationRow
                    navigation.column: index
                    navigation.name: "Rastral_" + modelData.number

                    onClicked: {
                        if (Boolean(root.model)) {
                            root.model.spatiumMm = modelData.spatiumMm
                        }
                    }
                }
            }
        }
    }
}
