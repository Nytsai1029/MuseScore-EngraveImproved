/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2024 MuseScore Limited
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
import Muse.GraphicalEffects 1.0
import MuseScore.NotationScene 1.0
import MuseScore.Atelier 1.0

Item {
    id: root

    required property var model
    required property int panelWidth

    property NavigationSection navigationSection: null
    property int navigationOrderStart: 1

    QtObject {
        id: prv
        readonly property bool atelierStyle: ui.theme.skin === "atelier"

        // The central buttons are placed centrally relative to the panel, not the toolbar area
        readonly property int tabAreaLength: root.panelWidth - root.width
        readonly property int centerX: (root.panelWidth / 2) - prv.tabAreaLength

        readonly property int spacing: 4
    }

    NavigationPanel {
        id: centralNavPanel
        name: "PercussionPanelToolBarCentral"
        section: root.navigationSection
        order: root.navigationOrderStart
    }

    Rectangle {
        id: atelierSegmentTrack

        anchors.centerIn: centralButtonsRow
        width: centralButtonsRow.width + 4
        height: centralButtonsRow.height + 4
        visible: prv.atelierStyle && centralButtonsRow.visible

        radius: AtStyle.controlRadius
        color: AtStyle.controlNormal
        border.width: 1
        border.color: AtStyle.dividerHairline
    }

    Row {
        id: centralButtonsRow

        readonly property int buttonWidth: Math.max(writeButton.implicitWidth, previewButton.implicitWidth)

        anchors.verticalCenter: parent.verticalCenter
        x: prv.centerX - (centralButtonsRow.width / 2)
        spacing: prv.atelierStyle ? 2 : 0

        visible: root.model.currentPanelMode !== PanelMode.EDIT_LAYOUT

        FlatButton {
            id: writeButton

            readonly property bool isSelected: root.model.currentPanelMode === PanelMode.WRITE

            width: centralButtonsRow.buttonWidth

            enabled: root.model.enabled

            icon: IconCode.EDIT
            text: qsTrc("notation/percussion", "Write")
            orientation: Qt.Horizontal
            accentButton: !prv.atelierStyle && writeButton.isSelected
            backgroundRadius: 0
            iconColor: prv.atelierStyle ? (writeButton.isSelected ? AtStyle.text : AtStyle.text2) : ui.theme.fontPrimaryColor
            textFont: prv.atelierStyle ? AtStyle.font(12, writeButton.isSelected ? Font.DemiBold : Font.Medium) : ui.theme.bodyFont

            navigation.panel: centralNavPanel
            navigation.row: 0

            backgroundItem: RoundedRectangle {
                id: writeButtonBackground

                property real backgroundOpacity: ui.theme.buttonOpacityNormal
                color: {
                    if (prv.atelierStyle) {
                        if (writeButton.isSelected) {
                            return AtStyle.segmentedThumb
                        }
                        if (writeButton.mouseArea.pressed) {
                            return AtStyle.controlPressed
                        }
                        return writeButton.mouseArea.containsMouse ? AtStyle.controlHover : "transparent"
                    }
                    return Utils.colorWithAlpha(writeButton.accentButton ? ui.theme.accentColor : ui.theme.buttonColor, backgroundOpacity)
                }

                border.width: prv.atelierStyle && writeButton.isSelected ? 1 : 0
                border.color: prv.atelierStyle && writeButton.isSelected ? AtStyle.segmentedThumbBorder : "transparent"

                topLeftRadius: prv.atelierStyle ? 6 : 3
                topRightRadius: prv.atelierStyle ? 6 : 0
                bottomLeftRadius: prv.atelierStyle ? 6 : 3
                bottomRightRadius: prv.atelierStyle ? 6 : 0

                Behavior on color {
                    enabled: prv.atelierStyle && !AtStyle.reduceMotion
                    ColorAnimation { duration: AtStyle.motionFast }
                }

                NavigationFocusBorder {
                    drawOutsideParent: false
                    navigationCtrl: writeButton.navigation
                }

                states: [
                    State {
                        name: "PRESSED"
                        when: !prv.atelierStyle && writeButton.mouseArea.pressed

                        PropertyChanges {
                            target: writeButtonBackground
                            backgroundOpacity: ui.theme.buttonOpacityHit
                        }
                    },

                    State {
                        name: "HOVERED"
                        when: !prv.atelierStyle && !writeButton.mouseArea.pressed && writeButton.mouseArea.containsMouse

                        PropertyChanges {
                            target: writeButtonBackground
                            backgroundOpacity: ui.theme.buttonOpacityHover
                        }
                    }
                ]
            }

            onClicked: {
                root.model.currentPanelMode = PanelMode.WRITE
            }
        }

        Rectangle {
            id: separator
            visible: !prv.atelierStyle
            height: parent.height
            width: 1
            color: ui.theme.strokeColor
        }

        FlatButton {
            id: previewButton

            readonly property bool isSelected: root.model.currentPanelMode === PanelMode.SOUND_PREVIEW

            width: centralButtonsRow.buttonWidth

            enabled: root.model.enabled

            icon: IconCode.PLAY
            text: qsTrc("notation/percussion", "Preview")
            orientation: Qt.Horizontal
            accentButton: !prv.atelierStyle && previewButton.isSelected
            backgroundRadius: 0
            iconColor: prv.atelierStyle ? (previewButton.isSelected ? AtStyle.text : AtStyle.text2) : ui.theme.fontPrimaryColor
            textFont: prv.atelierStyle ? AtStyle.font(12, previewButton.isSelected ? Font.DemiBold : Font.Medium) : ui.theme.bodyFont

            navigation.panel: centralNavPanel
            navigation.row: 1

            backgroundItem: RoundedRectangle {
                id: previewButtonBackground

                property real backgroundOpacity: ui.theme.buttonOpacityNormal
                color: {
                    if (prv.atelierStyle) {
                        if (previewButton.isSelected) {
                            return AtStyle.segmentedThumb
                        }
                        if (previewButton.mouseArea.pressed) {
                            return AtStyle.controlPressed
                        }
                        return previewButton.mouseArea.containsMouse ? AtStyle.controlHover : "transparent"
                    }
                    return Utils.colorWithAlpha(previewButton.accentButton ? ui.theme.accentColor : ui.theme.buttonColor, backgroundOpacity)
                }

                border.width: prv.atelierStyle && previewButton.isSelected ? 1 : 0
                border.color: prv.atelierStyle && previewButton.isSelected ? AtStyle.segmentedThumbBorder : "transparent"

                topLeftRadius: prv.atelierStyle ? 6 : 0
                topRightRadius: prv.atelierStyle ? 6 : 3
                bottomLeftRadius: prv.atelierStyle ? 6 : 0
                bottomRightRadius: prv.atelierStyle ? 6 : 3

                Behavior on color {
                    enabled: prv.atelierStyle && !AtStyle.reduceMotion
                    ColorAnimation { duration: AtStyle.motionFast }
                }

                NavigationFocusBorder {
                    drawOutsideParent: false
                    navigationCtrl: previewButton.navigation
                }

                states: [
                    State {
                        name: "PRESSED"
                        when: !prv.atelierStyle && previewButton.mouseArea.pressed

                        PropertyChanges {
                            target: previewButtonBackground
                            backgroundOpacity: ui.theme.buttonOpacityHit
                        }
                    },

                    State {
                        name: "HOVERED"
                        when: !prv.atelierStyle && !previewButton.mouseArea.pressed && previewButton.mouseArea.containsMouse

                        PropertyChanges {
                            target: previewButtonBackground
                            backgroundOpacity: ui.theme.buttonOpacityHover
                        }
                    }
                ]
            }
            onClicked: {
                root.model.currentPanelMode = PanelMode.SOUND_PREVIEW
            }
        }
    }

    FlatButton {
        id: finishEditingButton

        anchors.verticalCenter: parent.verticalCenter
        x: prv.centerX - (finishEditingButton.width / 2)

        enabled: root.model.enabled

        visible: root.model.currentPanelMode === PanelMode.EDIT_LAYOUT
        text: qsTrc("notation/percussion", "Finish editing")
        orientation: Qt.Horizontal
        accentButton: true

        navigation.panel: centralNavPanel
        navigation.row: 0

        onClicked: {
            root.model.finishEditing()
        }
    }

    NavigationPanel {
        id: rightSideNavPanel
        name: "PercussionPanelToolBarRightSide"
        section: root.navigationSection
        order: centralNavPanel.order + 1
    }

    Row {
        id: rightSideButtonsRow

        anchors.verticalCenter: parent.verticalCenter
        anchors.right: parent.right
        anchors.rightMargin: prv.spacing

        spacing: prv.spacing

        FlatButton {
            enabled: root.model.enabled

            icon: IconCode.SPLIT_VIEW_HORIZONTAL
            text: qsTrc("notation/percussion", "Layout")
            orientation: Qt.Horizontal

            navigation.panel: rightSideNavPanel
            navigation.row: 0

            onClicked: {
                menuLoader.toggleOpened(root.model.layoutMenuItems)
            }

            StyledMenuLoader {
                id: menuLoader

                onHandleMenuItem: function(itemId) {
                    root.model.handleMenuItem(itemId)
                }
            }
        }

        FlatButton {
            enabled: root.model.enabled && root.model.currentPanelMode !== PanelMode.EDIT_LAYOUT
            text: qsTrc("notation/percussion", "Customize kit")
            orientation: Qt.Horizontal

            navigation.panel: rightSideNavPanel
            navigation.row: 1

            onClicked: {
                root.model.customizeKit()
            }
        }
    }
}
