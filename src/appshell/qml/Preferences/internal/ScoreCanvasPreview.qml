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
import QtQuick.Window

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0

//! NOTE: Live interactive composite mini-stage previewing canvas background + paper + score inversion together.
Item {
    id: root

    property bool backgroundUseColor: true
    property color backgroundColor: "#E6E8EE"
    property string backgroundWallpaperPath: ""

    property bool paperUseColor: true
    property color paperColor: "#FFFFFF"
    property string paperWallpaperPath: ""

    property bool scoreInversionEnabled: false

    signal scoreInversionToggleRequested(bool enabled)

    width: parent ? parent.width : 560
    height: 152

    function toImageUrl(path) {
        if (!Boolean(path)) {
            return ""
        }
        var str = String(path)
        if (str.indexOf("file://") === 0 || str.indexOf("qrc:/") === 0) {
            return str
        }
        return "file://" + str
    }

    readonly property color effectivePaperColor: root.scoreInversionEnabled ? "#14161A" : root.paperColor
    readonly property color effectiveInkColor: root.scoreInversionEnabled ? "#F2F4F8" : "#181A20"
    readonly property color effectiveStaffLineColor: root.scoreInversionEnabled
                                                     ? Qt.rgba(242 / 255, 244 / 255, 248 / 255, 0.45)
                                                     : Qt.rgba(24 / 255, 26 / 255, 32 / 255, 0.36)

    Rectangle {
        id: stage

        anchors.fill: parent
        radius: 10
        color: root.backgroundColor
        border.width: AtStyle.highContrastEffective ? 1.5 : 1
        border.color: AtStyle.dividerHairline
        clip: true

        Behavior on color {
            enabled: !AtStyle.reduceMotion
            ColorAnimation { duration: AtStyle.motionFast }
        }

        // Background wallpaper layer when wallpaper mode is active
        Image {
            anchors.fill: parent
            anchors.margins: 1
            visible: !root.backgroundUseColor && status === Image.Ready
            source: !root.backgroundUseColor ? root.toImageUrl(root.backgroundWallpaperPath) : ""
            fillMode: Image.Tile
            asynchronous: true
            cache: true
        }

        // Subtle vignette edge inside stage for depth without glass-on-glass
        Rectangle {
            anchors.fill: parent
            anchors.margins: 1
            radius: Math.max(0, stage.radius - 1)
            visible: !AtStyle.highContrastEffective
            color: "transparent"
            border.width: 1
            border.color: AtStyle.dark ? Qt.rgba(1, 1, 1, 0.06) : Qt.rgba(0, 0, 0, 0.04)
        }

        // Paper shadow (strictly guarded against Software renderer & high contrast)
        Loader {
            anchors.fill: miniPage
            active: ui.isEffectsAllowed
                    && GraphicsInfo.api !== GraphicsInfo.Software
                    && !AtStyle.highContrastEffective
            visible: active

            sourceComponent: StyledRectangularShadow {
                radius: miniPage.radius
                offset.x: 0
                offset.y: 4
                blur: 14
                color: Qt.rgba(0, 0, 0, AtStyle.dark ? 0.44 : 0.18)
            }
        }

        // Centered miniature score sheet
        Rectangle {
            id: miniPage

            anchors.centerIn: parent
            anchors.verticalCenterOffset: 6
            width: Math.min(286, Math.max(180, stage.width - 48))
            height: 112
            radius: 4
            color: root.effectivePaperColor
            border.width: 1
            border.color: root.scoreInversionEnabled
                          ? Qt.rgba(1, 1, 1, 0.14)
                          : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.12)
            clip: true

            Behavior on color {
                enabled: !AtStyle.reduceMotion
                ColorAnimation { duration: AtStyle.motionFast }
            }

            // Paper wallpaper texture (disabled when score inversion is active)
            Image {
                anchors.fill: parent
                anchors.margins: 1
                visible: !root.scoreInversionEnabled && !root.paperUseColor && status === Image.Ready
                source: (!root.scoreInversionEnabled && !root.paperUseColor)
                        ? root.toImageUrl(root.paperWallpaperPath)
                        : ""
                fillMode: Image.Tile
                asynchronous: true
                cache: true
            }

            // Miniature title & subtitle header bars
            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 11
                width: 68
                height: 4
                radius: 2
                color: root.effectiveInkColor
                opacity: 0.72

                Behavior on color {
                    enabled: !AtStyle.reduceMotion
                    ColorAnimation { duration: AtStyle.motionFast }
                }
            }

            Rectangle {
                anchors.right: parent.right
                anchors.rightMargin: 18
                y: 19
                width: 34
                height: 2
                radius: 1
                color: root.effectiveInkColor
                opacity: 0.36
            }

            // Two crisp 5-line staves with miniature barlines & beamed notes
            Column {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: 18
                anchors.rightMargin: 18
                y: 30
                spacing: 16

                Repeater {
                    model: 2

                    Item {
                        id: staffRow

                        readonly property int staffIdx: model.index

                        width: parent.width
                        height: 25

                        // 5 staff lines
                        Repeater {
                            model: 5

                            Rectangle {
                                x: 0
                                y: model.index * 6
                                width: staffRow.width
                                height: 1
                                color: root.effectiveStaffLineColor
                            }
                        }

                        // Opening, middle, and closing barlines
                        Rectangle { x: 0; y: 0; width: 1; height: 25; color: root.effectiveInkColor; opacity: 0.65 }
                        Rectangle { x: Math.round(staffRow.width * 0.52); y: 0; width: 1; height: 25; color: root.effectiveInkColor; opacity: 0.55 }
                        Rectangle { x: staffRow.width - 1; y: 0; width: 1; height: 25; color: root.effectiveInkColor; opacity: 0.65 }
                        Rectangle {
                            visible: staffRow.staffIdx === 1
                            x: staffRow.width - 4
                            y: 0
                            width: 1
                            height: 25
                            color: root.effectiveInkColor
                            opacity: 0.55
                        }

                        // Clef silhouette block
                        Rectangle {
                            x: 6
                            y: 3
                            width: 6
                            height: 19
                            radius: 3
                            color: root.effectiveInkColor
                            opacity: 0.78
                        }

                        // Measure 1 beamed pair
                        Rectangle { x: 24; y: 15; width: 7; height: 5; radius: 2.5; color: root.effectiveInkColor }
                        Rectangle { x: 30; y: 3; width: 1.5; height: 14; color: root.effectiveInkColor }

                        Rectangle { x: 46; y: 9; width: 7; height: 5; radius: 2.5; color: root.effectiveInkColor }
                        Rectangle { x: 52; y: 0; width: 1.5; height: 11; color: root.effectiveInkColor }

                        Rectangle { x: 30; y: 1; width: 23.5; height: 2.5; radius: 1; color: root.effectiveInkColor }

                        // Selected accent notehead in first staff (shows accent contrast on paper)
                        Rectangle {
                            x: 72
                            y: staffRow.staffIdx === 0 ? 12 : 6
                            width: 7
                            height: 5
                            radius: 2.5
                            color: staffRow.staffIdx === 0 ? AtStyle.accent : root.effectiveInkColor
                        }
                        Rectangle {
                            x: 78
                            y: staffRow.staffIdx === 0 ? 0 : -4
                            width: 1.5
                            height: 14
                            color: staffRow.staffIdx === 0 ? AtStyle.accent : root.effectiveInkColor
                        }

                        // Measure 2 notes
                        Rectangle { x: Math.round(staffRow.width * 0.60); y: 9; width: 7; height: 5; radius: 2.5; color: root.effectiveInkColor }
                        Rectangle { x: Math.round(staffRow.width * 0.60) + 6; y: -2; width: 1.5; height: 13; color: root.effectiveInkColor }

                        Rectangle { x: Math.round(staffRow.width * 0.74); y: 15; width: 7; height: 5; radius: 2.5; color: root.effectiveInkColor }
                        Rectangle { x: Math.round(staffRow.width * 0.74) + 6; y: 3; width: 1.5; height: 14; color: root.effectiveInkColor }

                        Rectangle { x: Math.round(staffRow.width * 0.86); y: 12; width: 7; height: 5; radius: 2.5; color: root.effectiveInkColor; opacity: 0.85 }
                    }
                }
            }
        }

        // Top-left live preview badge (solid translucent surface, never Glass-on-Glass)
        Rectangle {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.margins: 8

            width: liveLabel.implicitWidth + 16
            height: 22
            radius: 11
            color: AtStyle.dark ? Qt.rgba(20 / 255, 22 / 255, 27 / 255, 0.84) : Qt.rgba(1, 1, 1, 0.88)
            border.width: 1
            border.color: AtStyle.dividerHairline

            StyledTextLabel {
                id: liveLabel

                anchors.centerIn: parent
                text: qsTrc("appshell/preferences", "Live preview")
                font: AtStyle.font(11, Font.Medium)
                color: AtStyle.text2
            }
        }

        // Top-right interactive quick invert pill
        Rectangle {
            id: invertQuickPill

            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 8

            width: invertQuickRow.implicitWidth + 16
            height: 22
            radius: 11
            color: root.scoreInversionEnabled
                   ? AtStyle.accent
                   : (invertMouse.containsMouse
                      ? (AtStyle.dark ? Qt.rgba(44 / 255, 47 / 255, 56 / 255, 0.92) : Qt.rgba(1, 1, 1, 0.96))
                      : (AtStyle.dark ? Qt.rgba(20 / 255, 22 / 255, 27 / 255, 0.84) : Qt.rgba(1, 1, 1, 0.88)))
            border.width: 1
            border.color: root.scoreInversionEnabled ? AtStyle.accent : AtStyle.dividerHairline

            Behavior on color {
                enabled: !AtStyle.reduceMotion
                ColorAnimation { duration: AtStyle.motionFast }
            }

            Row {
                id: invertQuickRow

                anchors.centerIn: parent
                spacing: 5

                AtIcon {
                    anchors.verticalCenter: parent.verticalCenter
                    size: 11
                    name: "eye"
                    color: root.scoreInversionEnabled ? "#FFFFFF" : AtStyle.text2
                }

                StyledTextLabel {
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTrc("appshell/preferences", "Invert score")
                    font: AtStyle.font(11, Font.Medium)
                    color: root.scoreInversionEnabled ? "#FFFFFF" : AtStyle.text
                }
            }

            MouseArea {
                id: invertMouse

                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor

                onClicked: {
                    root.scoreInversionToggleRequested(!root.scoreInversionEnabled)
                }
            }
        }
    }
}
