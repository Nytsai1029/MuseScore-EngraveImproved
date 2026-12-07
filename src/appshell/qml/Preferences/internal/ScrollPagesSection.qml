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

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0

BaseSection {
    id: root

    sectionKey: "scrollPages"
    title: qsTrc("appshell/preferences", "Scroll pages")

    property int orientation: Qt.Horizontal
    property alias limitScrollArea: limitScrollAreaBox.checked

    signal orientationChangeRequested(int orientation)
    signal limitScrollAreaChangeRequested(bool limit)

    // Legacy vertical radio buttons (default / dorico skins)
    Loader {
        width: parent.width
        active: !root.atelierStyle
        visible: active

        sourceComponent: RadioButtonGroup {
            id: radioButtonList

            width: parent.width
            height: implicitHeight

            spacing: 12
            orientation: ListView.Vertical

            model: [
                { title: qsTrc("appshell/preferences", "Horizontal"), value: Qt.Horizontal },
                { title: qsTrc("appshell/preferences", "Vertical"), value: Qt.Vertical }
            ]

            delegate: RoundedRadioButton {
                leftPadding: 0
                spacing: 6

                property string title: modelData["title"]

                checked: root.orientation === modelData["value"]

                navigation.name: "ScrollPagesOrientationButton"
                navigation.panel: root.navigation
                navigation.row: model.index
                navigation.accessible.name: title

                StyledTextLabel {
                    text: title
                    horizontalAlignment: Text.AlignLeft
                    font: ui.theme.bodyFont
                    color: ui.theme.fontPrimaryColor
                }

                onToggled: {
                    root.orientationChangeRequested(modelData["value"])
                }
            }
        }
    }

    // Atelier interactive visual scroll-direction cards (Horizontal vs Vertical page flow diagrams)
    Loader {
        width: parent.width
        active: root.atelierStyle
        visible: active

        sourceComponent: Row {
            id: directionCardsRow

            width: parent.width
            spacing: 12

            readonly property real cardWidth: Math.floor((width - spacing) / 2)

            Repeater {
                model: [
                    {
                        value: Qt.Horizontal,
                        title: qsTrc("appshell/preferences", "Horizontal"),
                        caption: qsTrc("appshell/preferences", "Pages flow left to right")
                    },
                    {
                        value: Qt.Vertical,
                        title: qsTrc("appshell/preferences", "Vertical"),
                        caption: qsTrc("appshell/preferences", "Pages flow top to bottom")
                    }
                ]

                delegate: FocusScope {
                    id: dirCard

                    readonly property bool isHorizontal: modelData.value === Qt.Horizontal
                    readonly property bool isSelected: root.orientation === modelData.value
                    readonly property color sheetFill: AtStyle.dark ? "#F2F3F6" : "#FFFFFF"
                    readonly property color sheetBorder: AtStyle.dark ? Qt.rgba(1, 1, 1, 0.20) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.14)
                    readonly property color staffTint: Qt.rgba(24 / 255, 26 / 255, 32 / 255, 0.24)

                    width: directionCardsRow.cardWidth
                    height: cardInner.height + 16

                    NavigationControl {
                        id: dirNav

                        name: "ScrollPagesOrientationButton_" + (dirCard.isHorizontal ? "Horizontal" : "Vertical")
                        panel: root.navigation
                        row: 0
                        column: model.index
                        enabled: root.enabled && root.visible

                        accessible.role: MUAccessible.RadioButton
                        accessible.name: modelData.title
                        accessible.description: modelData.caption
                        accessible.checked: dirCard.isSelected

                        onTriggered: {
                            root.orientationChangeRequested(modelData.value)
                        }
                    }

                    Rectangle {
                        anchors.fill: parent
                        radius: 10
                        scale: dirMouse.pressed && !AtStyle.reduceMotion ? 0.985 : 1.0

                        Behavior on scale {
                            enabled: !AtStyle.reduceMotion
                            NumberAnimation {
                                duration: AtStyle.motionFast
                                easing.type: Easing.OutCubic
                            }
                        }

                        color: {
                            if (dirCard.isSelected) {
                                return AtStyle.soft
                            }
                            if (dirMouse.pressed) {
                                return AtStyle.controlPressed
                            }
                            return dirMouse.containsMouse ? AtStyle.controlHover : AtStyle.cell
                        }

                        Behavior on color {
                            enabled: !AtStyle.reduceMotion
                            ColorAnimation { duration: AtStyle.motionFast }
                        }

                        border.width: dirCard.isSelected ? 1.5 : 1
                        border.color: dirCard.isSelected
                                      ? AtStyle.accent
                                      : (dirMouse.containsMouse ? AtStyle.segmentedThumbBorder : AtStyle.dividerHairline)

                        Behavior on border.color {
                            enabled: !AtStyle.reduceMotion
                            ColorAnimation { duration: AtStyle.motionFast }
                        }

                        NavigationFocusBorder {
                            navigationCtrl: dirNav
                            border.color: AtStyle.focusRing
                            border.width: AtStyle.highContrastEffective ? 2.5 : 2
                        }
                    }

                    Column {
                        id: cardInner

                        x: 8
                        y: 8
                        width: parent.width - 16
                        spacing: 8

                        // Miniature page-flow diagram viewport
                        Rectangle {
                            id: diagramStage

                            width: parent.width
                            height: 82
                            radius: 7
                            color: AtStyle.canvas
                            border.width: 1
                            border.color: AtStyle.dividerHairline
                            clip: true

                            // Horizontal: two pages side-by-side with arrow between them
                            Row {
                                anchors.centerIn: parent
                                spacing: 10
                                visible: dirCard.isHorizontal

                                Repeater {
                                    model: 2

                                    Rectangle {
                                        width: 44
                                        height: 58
                                        radius: 3
                                        color: dirCard.sheetFill
                                        border.width: 1
                                        border.color: dirCard.sheetBorder

                                        Column {
                                            anchors.fill: parent
                                            anchors.margins: 7
                                            spacing: 7

                                            Repeater {
                                                model: 4
                                                Rectangle {
                                                    width: parent.width
                                                    height: 1.5
                                                    radius: 0.75
                                                    color: dirCard.staffTint
                                                }
                                            }
                                        }
                                    }
                                }
                            }

                            Rectangle {
                                anchors.centerIn: parent
                                visible: dirCard.isHorizontal
                                width: 22
                                height: 22
                                radius: 11
                                color: dirCard.isSelected ? AtStyle.accent : AtStyle.cardSurface
                                border.width: 1
                                border.color: dirCard.isSelected ? AtStyle.accent : AtStyle.dividerHairline

                                AtIcon {
                                    anchors.centerIn: parent
                                    size: 11
                                    name: "arrow-right"
                                    color: dirCard.isSelected ? "#FFFFFF" : AtStyle.text2
                                }
                            }

                            // Vertical: two pages stacked with downward flow arrow
                            Column {
                                anchors.centerIn: parent
                                spacing: 6
                                visible: !dirCard.isHorizontal

                                Repeater {
                                    model: 2

                                    Rectangle {
                                        width: 58
                                        height: 31
                                        radius: 3
                                        color: dirCard.sheetFill
                                        border.width: 1
                                        border.color: dirCard.sheetBorder

                                        Column {
                                            anchors.fill: parent
                                            anchors.margins: 6
                                            spacing: 5

                                            Repeater {
                                                model: 3
                                                Rectangle {
                                                    width: parent.width
                                                    height: 1.5
                                                    radius: 0.75
                                                    color: dirCard.staffTint
                                                }
                                            }
                                        }
                                    }
                                }
                            }

                            Rectangle {
                                anchors.centerIn: parent
                                visible: !dirCard.isHorizontal
                                width: 22
                                height: 22
                                radius: 11
                                color: dirCard.isSelected ? AtStyle.accent : AtStyle.cardSurface
                                border.width: 1
                                border.color: dirCard.isSelected ? AtStyle.accent : AtStyle.dividerHairline

                                AtIcon {
                                    anchors.centerIn: parent
                                    size: 11
                                    name: "arrow-down"
                                    color: dirCard.isSelected ? "#FFFFFF" : AtStyle.text2
                                }
                            }

                            // Selected checkmark badge
                            Rectangle {
                                anchors.right: parent.right
                                anchors.rightMargin: 6
                                anchors.bottom: parent.bottom
                                anchors.bottomMargin: 6
                                visible: dirCard.isSelected

                                width: 18
                                height: 18
                                radius: 9
                                color: AtStyle.accent

                                AtIcon {
                                    anchors.centerIn: parent
                                    size: 10
                                    name: "check"
                                    color: "#FFFFFF"
                                }
                            }
                        }

                        Column {
                            x: 2
                            width: parent.width - 4
                            spacing: 2

                            StyledTextLabel {
                                width: parent.width
                                horizontalAlignment: Text.AlignLeft
                                elide: Text.ElideRight

                                text: modelData.title
                                font: AtStyle.font(13, Font.DemiBold)
                                color: dirCard.isSelected ? AtStyle.ink : AtStyle.text
                            }

                            StyledTextLabel {
                                width: parent.width
                                horizontalAlignment: Text.AlignLeft
                                elide: Text.ElideRight

                                text: modelData.caption
                                font: AtStyle.font(11, Font.Normal)
                                color: AtStyle.text3
                            }
                        }
                    }

                    MouseArea {
                        id: dirMouse

                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor

                        onClicked: {
                            dirNav.requestActiveByInteraction()
                            root.orientationChangeRequested(modelData.value)
                        }
                    }
                }
            }
        }
    }

    AtDivider {
        orientation: Qt.Horizontal
        sideMargin: 2
        width: parent.width
        visible: root.atelierStyle
    }

    PrefSwitchRow {
        id: limitScrollAreaBox
        width: parent.width

        text: qsTrc("appshell/preferences", "Limit scroll area to page borders")

        navigationName: "LimitScrollAreaBox"
        navigationPanel: root.navigation
        navigationRow: 2

        onToggled: {
            root.limitScrollAreaChangeRequested(!checked)
        }
    }
}
