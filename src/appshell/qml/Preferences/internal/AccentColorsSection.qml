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

import "../../shared"

Item {
    id: root

    readonly property bool atelierStyle: ui.theme.skin === "atelier"

    property var colors: []
    property int currentColorIndex: -1

    property NavigationPanel navigation: NavigationPanel {
        name: titleLabel.text
        enabled: root.enabled && root.visible
        direction: NavigationPanel.Horizontal
        accessible.name: titleLabel.text

        onActiveChanged: function(active) {
            if (active) {
                root.forceActiveFocus()
            }
        }

        onNavigationEvent: function(event) {
            if (event.type === NavigationEvent.AboutActive && root.currentColorIndex >= 0) {
                event.setData("controlIndex", [0, root.currentColorIndex])
            }
        }
    }

    property int columnWidth: 0
    property int spacing: 12

    signal accentColorChangeRequested(var newColorIndex)

    height: atelierStyle ? 34 : (legacyColorsLoader.item ? legacyColorsLoader.item.height : 36)

    StyledTextLabel {
        id: titleLabel
        x: 0
        width: root.atelierStyle
               ? Math.max(0, root.width - atelierColorsLoader.width - root.spacing)
               : root.columnWidth

        anchors.verticalCenter: parent.verticalCenter
        horizontalAlignment: Qt.AlignLeft

        font: root.atelierStyle ? AtStyle.font(13, Font.Normal) : ui.theme.bodyFont
        color: root.atelierStyle ? AtStyle.text : ui.theme.fontPrimaryColor
        text: qsTrc("appshell/preferences", "Accent color:")
    }

    // Legacy AccentColorsList (default / dorico skins)
    Loader {
        id: legacyColorsLoader

        x: titleLabel.width + root.spacing
        anchors.verticalCenter: parent.verticalCenter
        active: !root.atelierStyle
        visible: active

        sourceComponent: AccentColorsList {
            colors: root.colors
            currentColorIndex: root.currentColorIndex

            navigationPanel: root.navigation

            sampleSize: 30

            onAccentColorChangeRequested: function(newColorIndex) {
                root.accentColorChangeRequested(newColorIndex)
            }
        }
    }

    // Atelier macOS Tahoe 26 sleek right-aligned circular color swatches
    Loader {
        id: atelierColorsLoader

        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        active: root.atelierStyle
        visible: active

        sourceComponent: Row {
            spacing: 8

            Repeater {
                model: root.colors

                delegate: Item {
                    id: swatch

                    readonly property color accentColor: modelData
                    readonly property bool isCurrent: root.currentColorIndex === model.index

                    width: 28
                    height: 28

                    NavigationControl {
                        id: swatchNav

                        name: "AccentColourButton_" + model.index
                        panel: root.navigation
                        row: 0
                        column: model.index
                        enabled: root.enabled && root.visible

                        accessible.role: MUAccessible.RadioButton
                        accessible.name: Utils.accessibleColorDescription(swatch.accentColor)
                        accessible.checked: swatch.isCurrent

                        onTriggered: {
                            root.accentColorChangeRequested(model.index)
                        }
                    }

                    Rectangle {
                        anchors.fill: parent
                        radius: width / 2
                        color: "transparent"
                        border.width: swatch.isCurrent ? 2 : 0
                        border.color: AtStyle.highContrastEffective ? AtStyle.text : swatch.accentColor

                        NavigationFocusBorder {
                            navigationCtrl: swatchNav
                            border.color: AtStyle.focusRing
                            border.width: AtStyle.highContrastEffective ? 2.5 : 2
                        }
                    }

                    Rectangle {
                        anchors.centerIn: parent

                        width: 20
                        height: 20
                        radius: 10
                        color: swatch.accentColor

                        border.width: 1
                        border.color: Qt.rgba(0, 0, 0, AtStyle.dark ? 0.35 : 0.14)

                        scale: {
                            if (AtStyle.reduceMotion) {
                                return 1.0
                            }
                            if (swatchMouse.pressed) {
                                return 0.90
                            }
                            return swatchMouse.containsMouse ? 1.10 : 1.0
                        }

                        Behavior on scale {
                            enabled: !AtStyle.reduceMotion
                            NumberAnimation {
                                duration: AtStyle.motionFast
                                easing.type: Easing.OutCubic
                            }
                        }

                        // Subtle inner specular top ring
                        Rectangle {
                            anchors.fill: parent
                            anchors.margins: 1
                            radius: width / 2
                            visible: !AtStyle.highContrastEffective
                            color: "transparent"
                            border.width: 1
                            border.color: Qt.rgba(1, 1, 1, 0.28)
                        }

                        AtIcon {
                            anchors.centerIn: parent
                            visible: swatch.isCurrent
                            size: 10
                            name: "check"
                            color: "#FFFFFF"
                        }
                    }

                    MouseArea {
                        id: swatchMouse

                        anchors.fill: parent
                        hoverEnabled: true

                        onClicked: {
                            swatchNav.requestActiveByInteraction()
                            root.accentColorChangeRequested(model.index)
                        }
                    }
                }
            }
        }
    }
}
