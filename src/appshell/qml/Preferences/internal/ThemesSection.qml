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

import "../../shared"

BaseSection {
    id: root

    sectionKey: "themes"
    title: highContrastEnabled ? qsTrc("appshell/preferences", "High contrast themes") : qsTrc("appshell/preferences", "Themes")
    navigation.direction: NavigationPanel.Both

    property bool highContrastEnabled: false

    property alias isFollowSystemThemeAvailable: followSystemThemeCheckBox.visible
    property alias isFollowSystemTheme: followSystemThemeCheckBox.checked

    property var themes: []
    property string currentThemeCode: ""

    property alias accentColors: accentColorsSection.colors
    property alias currentAccentColorIndex: accentColorsSection.currentColorIndex

    signal themeChangeRequested(var newThemeCode)
    signal highContrastChangeRequested(bool enabled)
    signal setFollowSystemThemeRequested(bool enabled)
    signal accentColorChangeRequested(var newColorIndex)

    signal ensureContentVisibleRequested(var contentRect)

    Column {
        width: parent.width
        spacing: root.atelierStyle ? 16 : 24

        // Legacy theme samples list (default / dorico skins)
        Loader {
            width: parent.width
            active: !root.atelierStyle
            visible: active

            sourceComponent: ThemeSamplesList {
                width: parent.width
                spacing: root.columnWidth + root.columnSpacing - sampleWidth

                themes: root.themes
                currentThemeCode: root.currentThemeCode

                navigationPanel: root.navigation
                navigationRow: 0

                onThemeChangeRequested: function(newThemeCode) {
                    root.themeChangeRequested(newThemeCode)
                }
            }
        }

        // Atelier macOS Tahoe 26 Appearance theme cards
        Loader {
            width: parent.width
            active: root.atelierStyle
            visible: active

            sourceComponent: Flow {
                id: atelierThemesFlow

                width: parent.width
                spacing: 14

                Repeater {
                    model: root.themes

                    delegate: FocusScope {
                        id: themeCard

                        readonly property string codeKey: modelData.codeKey
                        readonly property bool isCurrent: root.currentThemeCode === codeKey
                        readonly property bool isDarkSample: codeKey.indexOf("dark") !== -1 || codeKey.indexOf("black") !== -1
                        readonly property color sampleAccent: modelData.accentColor ? modelData.accentColor : AtStyle.accent
                        readonly property color sampleCanvas: root.highContrastEnabled
                                                              ? (isDarkSample ? "#000000" : "#FFFFFF")
                                                              : (isDarkSample ? "#18191D" : "#ECEEF4")
                        readonly property color sampleSidebar: root.highContrastEnabled
                                                               ? (isDarkSample ? "#111318" : "#F2F3F7")
                                                               : (isDarkSample ? Qt.rgba(38 / 255, 40 / 255, 48 / 255, 0.90)
                                                                               : Qt.rgba(1, 1, 1, 0.88))
                        readonly property color sampleCard: root.highContrastEnabled
                                                            ? (isDarkSample ? "#0A0B0E" : "#FFFFFF")
                                                            : (isDarkSample ? "#262830" : "#FFFFFF")
                        readonly property color sampleBorder: root.highContrastEnabled
                                                              ? (isDarkSample ? "#FFFFFF" : "#000000")
                                                              : (isDarkSample ? Qt.rgba(1, 1, 1, 0.14)
                                                                              : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.10))
                        readonly property color sampleLine: isDarkSample
                                                            ? Qt.rgba(1, 1, 1, 0.24)
                                                            : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.18)

                        width: 156
                        height: previewBox.height + 28

                        NavigationControl {
                            id: themeNav

                            name: "ThemeCard_" + themeCard.codeKey
                            panel: root.navigation
                            row: 0
                            column: model.index
                            enabled: themeCard.enabled && themeCard.visible

                            accessible.role: MUAccessible.RadioButton
                            accessible.name: modelData.title
                            accessible.checked: themeCard.isCurrent

                            onTriggered: {
                                root.themeChangeRequested(themeCard.codeKey)
                            }
                        }

                        Item {
                            id: previewBox

                            width: parent.width
                            height: 92

                            scale: themeMouse.pressed && !AtStyle.reduceMotion ? 0.975 : 1.0

                            Behavior on scale {
                                enabled: !AtStyle.reduceMotion
                                NumberAnimation {
                                    duration: AtStyle.motionFast
                                    easing.type: Easing.OutCubic
                                }
                            }

                            Rectangle {
                                anchors.fill: parent
                                radius: 10
                                color: themeCard.sampleCanvas
                                border.width: themeCard.isCurrent ? 2 : 1
                                border.color: themeCard.isCurrent
                                              ? AtStyle.accent
                                              : (themeMouse.containsMouse ? AtStyle.segmentedThumbBorder : AtStyle.dividerHairline)
                                clip: true

                                Behavior on border.color {
                                    enabled: !AtStyle.reduceMotion
                                    ColorAnimation { duration: AtStyle.motionFast }
                                }

                                // Mini floating glass sidebar
                                Rectangle {
                                    x: 7
                                    y: 7
                                    width: 36
                                    height: parent.height - 14
                                    radius: 6
                                    color: themeCard.sampleSidebar
                                    border.width: 1
                                    border.color: themeCard.sampleBorder

                                    Column {
                                        x: 5
                                        y: 7
                                        width: parent.width - 10
                                        spacing: 5

                                        Rectangle {
                                            width: parent.width
                                            height: 7
                                            radius: 3
                                            color: Utils.colorWithAlpha(themeCard.sampleAccent, 0.28)
                                        }
                                        Rectangle {
                                            width: parent.width * 0.78
                                            height: 5
                                            radius: 2.5
                                            color: themeCard.sampleLine
                                        }
                                        Rectangle {
                                            width: parent.width * 0.86
                                            height: 5
                                            radius: 2.5
                                            color: themeCard.sampleLine
                                        }
                                        Rectangle {
                                            width: parent.width * 0.65
                                            height: 5
                                            radius: 2.5
                                            color: themeCard.sampleLine
                                        }
                                    }
                                }

                                // Mini grouped Z0 settings cards on right
                                Column {
                                    x: 50
                                    y: 10
                                    width: parent.width - 58
                                    spacing: 7

                                    Rectangle {
                                        width: parent.width
                                        height: 36
                                        radius: 6
                                        color: themeCard.sampleCard
                                        border.width: 1
                                        border.color: themeCard.sampleBorder

                                        Column {
                                            x: 7
                                            y: 8
                                            width: parent.width - 14
                                            spacing: 6

                                            Rectangle {
                                                width: parent.width * 0.72
                                                height: 4
                                                radius: 2
                                                color: themeCard.sampleLine
                                            }
                                            Rectangle {
                                                width: parent.width * 0.52
                                                height: 4
                                                radius: 2
                                                color: themeCard.sampleLine
                                            }
                                        }
                                    }

                                    Rectangle {
                                        width: parent.width
                                        height: 28
                                        radius: 6
                                        color: themeCard.sampleCard
                                        border.width: 1
                                        border.color: themeCard.sampleBorder

                                        Rectangle {
                                            anchors.right: parent.right
                                            anchors.rightMargin: 7
                                            anchors.verticalCenter: parent.verticalCenter
                                            width: 24
                                            height: 11
                                            radius: 5.5
                                            color: themeCard.sampleAccent
                                        }

                                        Rectangle {
                                            anchors.left: parent.left
                                            anchors.leftMargin: 7
                                            anchors.verticalCenter: parent.verticalCenter
                                            width: parent.width * 0.44
                                            height: 4
                                            radius: 2
                                            color: themeCard.sampleLine
                                        }
                                    }
                                }

                                // Selected checkmark badge
                                Rectangle {
                                    anchors.right: parent.right
                                    anchors.rightMargin: 7
                                    anchors.bottom: parent.bottom
                                    anchors.bottomMargin: 7

                                    width: 18
                                    height: 18
                                    radius: 9
                                    visible: themeCard.isCurrent
                                    color: AtStyle.accent

                                    AtIcon {
                                        anchors.centerIn: parent
                                        size: 10
                                        name: "check"
                                        color: "#FFFFFF"
                                    }
                                }

                                NavigationFocusBorder {
                                    navigationCtrl: themeNav
                                    border.color: AtStyle.focusRing
                                    border.width: AtStyle.highContrastEffective ? 2.5 : 2
                                }
                            }
                        }

                        StyledTextLabel {
                            anchors.top: previewBox.bottom
                            anchors.topMargin: 8
                            width: parent.width

                            horizontalAlignment: Text.AlignHCenter
                            elide: Text.ElideRight

                            text: modelData.title
                            font: AtStyle.font(12, themeCard.isCurrent ? Font.DemiBold : Font.Medium)
                            color: themeCard.isCurrent ? AtStyle.ink : AtStyle.text

                            Behavior on color {
                                enabled: !AtStyle.reduceMotion
                                ColorAnimation { duration: AtStyle.motionFast }
                            }
                        }

                        MouseArea {
                            id: themeMouse

                            anchors.fill: parent
                            hoverEnabled: true

                            onClicked: {
                                themeNav.requestActiveByInteraction()
                                root.themeChangeRequested(themeCard.codeKey)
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

        Column {
            width: parent.width
            spacing: root.atelierStyle ? 6 : 12

            PrefSwitchRow {
                id: followSystemThemeCheckBox
                width: parent.width

                text: qsTrc("appshell/preferences", "Follow system theme")

                navigationName: "FollowSystemThemeBox"
                navigationPanel: root.navigation
                navigationRow: 1
                navigationColumn: 0

                onToggled: {
                    root.setFollowSystemThemeRequested(!checked)
                }
            }

            AtDivider {
                orientation: Qt.Horizontal
                sideMargin: 2
                width: parent.width
                visible: root.atelierStyle && followSystemThemeCheckBox.visible
            }

            PrefSwitchRow {
                width: parent.width

                text: qsTrc("appshell/preferences", "Enable high-contrast")
                checked: root.highContrastEnabled

                navigationName: "EnableHighContrastBox"
                navigationPanel: root.navigation
                navigationRow: 2
                navigationColumn: 0

                onToggled: {
                    root.highContrastChangeRequested(!checked)
                }
            }
        }
    }

    AtDivider {
        orientation: Qt.Horizontal
        sideMargin: 2
        width: parent.width
        visible: root.atelierStyle && accentColorsSection.visible
    }

    AccentColorsSection {
        id: accentColorsSection

        width: parent.width
        columnWidth: root.columnWidth
        spacing: root.columnSpacing

        visible: !root.highContrastEnabled

        navigation.section: root.navigation.section
        navigation.order: root.navigation.order + 1

        onAccentColorChangeRequested: function(newColorIndex) {
            root.accentColorChangeRequested(newColorIndex)
        }

        onFocusChanged: {
            if (activeFocus) {
                root.ensureContentVisibleRequested(Qt.rect(x, y, width, height))
            }
        }
    }
}
