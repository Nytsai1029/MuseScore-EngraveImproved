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
import QtQuick.Layouts 1.15

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import Muse.Audio 1.0
import MuseScore.Atelier 1.0

Item {
    id: root

    property QtObject resourceItemModel: null

    property var menuAnchorItem: undefined

    readonly property string title: root.resourceItemModel ? root.resourceItemModel.title : ""
    readonly property bool isActive: root.resourceItemModel ? root.resourceItemModel.isActive : false
    readonly property bool isBlank: root.resourceItemModel ? root.resourceItemModel.isBlank : true

    property bool supportsByPassing: !isBlank
    readonly property bool supportsTitle: !isBlank || !showAdditionalButtons
    readonly property bool supportsMenu: true

    readonly property bool atelierStyle: ui.theme.skin === "atelier"
    readonly property real cornerRadius: atelierStyle ? 6 : 3
    readonly property color separatorColor: atelierStyle
                                            ? AtStyle.dividerHairline
                                            : (ui.theme.borderWidth > 0 ? ui.theme.strokeColor : Utils.colorWithAlpha(ui.theme.fontPrimaryColor, 0.3))

    function atelierFillColor(isHovered, isPressed) {
        if (root.isActive) {
            if (isPressed) {
                return Utils.colorWithAlpha(AtStyle.accent, AtStyle.dark ? 0.40 : 0.28)
            }
            if (isHovered) {
                return Utils.colorWithAlpha(AtStyle.accent, AtStyle.dark ? 0.30 : 0.20)
            }
            return AtStyle.soft
        }

        if (isPressed) {
            return AtStyle.controlPressed
        }
        if (isHovered) {
            return AtStyle.controlHover
        }
        return AtStyle.controlNormal
    }

    property bool resourcePickingActive: false

    readonly property bool showAdditionalButtons: rootMouseArea.containsMouse || (navigationPanel ? navigationPanel.highlight : false) || resourcePickingActive

    property NavigationPanel navigationPanel: null
    property int navigationRowStart: 0
    readonly property int navigationRowEnd: navigationRowStart + 2
    property string navigationName: ""
    property string accessibleName: ""

    signal turnedOn()
    signal turnedOff()

    signal titleClicked()

    signal navigateControlIndexChanged(var index)

    height: 24
    width: atelierStyle ? 94 : 96

    QtObject {
        id: prv

        // We can't just check the containsMouse property of the mouseAreas of the buttons themselves,
        // because that property will always be false because this MouseArea is (and must be) on top
        readonly property bool isActivityButtonHovered: rootMouseArea.containsMouse && activityLoader.visible && rootMouseArea.mouseX < root.height // activityLoader.visible && activityLoader.contains(rootMouseArea.mapToItem(activityLoader, rootMouseArea.mouseX, rootMouseArea.mouseY))
        readonly property bool isTitleButtonHovered: rootMouseArea.containsMouse && titleLoader.visible && titleLoader.contains(rootMouseArea.mapToItem(titleLoader, rootMouseArea.mouseX, rootMouseArea.mouseY))
        readonly property bool isSelectorButtonHovered: rootMouseArea.containsMouse && selectorLoader.visible && selectorLoader.contains(rootMouseArea.mapToItem(selectorLoader, rootMouseArea.mouseX, rootMouseArea.mouseY))
    }

    RowLayout {
        anchors.fill: parent

        spacing: 0

        Loader {
            id: activityLoader

            Layout.fillHeight: true
            Layout.preferredWidth: root.height
            Layout.alignment: Qt.AlignLeft

            visible: root.supportsByPassing && root.showAdditionalButtons
            active: visible

            sourceComponent: FlatButton {
                id: activityButton

                icon: IconCode.BYPASS

                navigation.panel: root.navigationPanel
                navigation.name: root.navigationName + "ActivityButton"
                navigation.row: root.navigationRowStart + 1
                navigation.accessible.name: root.accessibleName + " " + root.title + " " + qsTrc("playback", "Bypass")
                navigation.onActiveChanged: {
                    if (navigation.active) {
                        root.navigateControlIndexChanged({row: navigation.row, column: navigation.column})
                    }
                }

                backgroundItem: RoundedRectangle {
                    id: activityButtonBackground

                    property real backgroundOpacity: ui.theme.buttonOpacityNormal
                    color: root.atelierStyle
                           ? root.atelierFillColor(prv.isActivityButtonHovered, activityButton.mouseArea.pressed)
                           : Utils.colorWithAlpha(root.isActive ? ui.theme.accentColor : ui.theme.buttonColor, backgroundOpacity)

                    topLeftRadius: root.cornerRadius
                    topRightRadius: 0
                    bottomLeftRadius: root.cornerRadius
                    bottomRightRadius: 0

                    Behavior on color {
                        enabled: root.atelierStyle && !AtStyle.reduceMotion
                        ColorAnimation { duration: AtStyle.motionFast }
                    }

                    NavigationFocusBorder {
                        navigationCtrl: activityButton.navigation
                    }

                    states: [
                        State {
                            name: "PRESSED"
                            when: activityButton.mouseArea.pressed

                            PropertyChanges {
                                target: activityButtonBackground
                                backgroundOpacity: ui.theme.buttonOpacityHit
                            }
                        },

                        State {
                            name: "HOVERED"
                            when: !activityButton.mouseArea.pressed && prv.isActivityButtonHovered

                            PropertyChanges {
                                target: activityButtonBackground
                                backgroundOpacity: ui.theme.buttonOpacityHover
                            }
                        }
                    ]

                    SeparatorLine {
                        anchors.right: parent.right
                        orientation: Qt.Vertical
                        color: root.separatorColor
                    }
                }

                onClicked: {
                    if (root.isActive) {
                        root.turnedOff()
                    } else {
                        root.turnedOn()
                    }
                }
            }
        }

        Loader {
            id: titleLoader

            Layout.fillWidth: true
            Layout.fillHeight: true

            visible: root.supportsTitle
            active: visible

            sourceComponent: FlatButton {
                id: titleButton

                anchors.fill: parent

                enabled: root.showAdditionalButtons
                         ? (root.resourceItemModel ? root.resourceItemModel.hasNativeEditorSupport : false)
                         : true

                navigation.panel: root.navigationPanel
                navigation.name: root.navigationName + "TitleButton"
                navigation.row: root.navigationRowStart + 2
                navigation.accessible.name: root.accessibleName + " " + root.title
                navigation.onActiveChanged: {
                    if (navigation.active) {
                        root.navigateControlIndexChanged({row: navigation.row, column: navigation.column})
                    }
                }

                backgroundItem: RoundedRectangle {
                    id: titleButtonBackground

                    property real backgroundOpacity: ui.theme.buttonOpacityNormal
                    color: root.atelierStyle
                           ? root.atelierFillColor(prv.isTitleButtonHovered, titleButton.mouseArea.pressed)
                           : Utils.colorWithAlpha(root.isActive ? ui.theme.accentColor : ui.theme.buttonColor, backgroundOpacity)

                    topLeftRadius: activityLoader.visible ? 0 : root.cornerRadius
                    topRightRadius: selectorLoader.visible ? 0 : root.cornerRadius
                    bottomLeftRadius: topLeftRadius
                    bottomRightRadius: topRightRadius

                    Behavior on color {
                        enabled: root.atelierStyle && !AtStyle.reduceMotion
                        ColorAnimation { duration: AtStyle.motionFast }
                    }

                    NavigationFocusBorder {
                        navigationCtrl: titleButton.navigation
                    }

                    states: [
                        State {
                            name: "DISABLED"
                            when: !titleButton.enabled
                        },

                        State {
                            name: "PRESSED"
                            when: titleButton.mouseArea.pressed

                            PropertyChanges {
                                target: titleButtonBackground
                                backgroundOpacity: ui.theme.buttonOpacityHit
                            }
                        },

                        State {
                            name: "HOVERED"
                            when: !titleButton.mouseArea.pressed && prv.isTitleButtonHovered

                            PropertyChanges {
                                target: titleButtonBackground
                                backgroundOpacity: ui.theme.buttonOpacityHover
                            }
                        }
                    ]
                }

                contentItem: StyledTextLabel {
                    width: titleButton.width - 8 // 4px padding on each side
                    height: titleButton.height

                    font: root.atelierStyle ? AtStyle.font(11, Font.Medium) : ui.theme.bodyFont
                    color: root.atelierStyle ? (root.isActive ? AtStyle.ink : AtStyle.text) : ui.theme.fontPrimaryColor
                    text: root.title
                }

                onClicked: {
                    root.titleClicked()
                }
            }
        }

        Loader {
            id: selectorLoader

            Layout.fillWidth: !titleLoader.visible
            Layout.fillHeight: true
            Layout.preferredWidth: root.height
            Layout.alignment: Qt.AlignRight

            visible: root.showAdditionalButtons && root.supportsMenu
            active: visible

            sourceComponent: FlatButton {
                id: menuButton

                navigation.panel: root.navigationPanel
                navigation.name: root.navigationName + "MenuButton"
                navigation.row: root.navigationRowStart + 3
                navigation.accessible.name: root.accessibleName + " " + qsTrc("playback", "Menu")
                navigation.onActiveChanged: {
                    if (navigation.active) {
                        root.navigateControlIndexChanged({row: navigation.row, column: navigation.column})
                    }
                }

                contentItem: Item {
                    width: menuButton.width
                    height: menuButton.height

                    StyledIconLabel {
                        anchors.right: parent.right
                        width: titleLoader.visible ? parent.width : parent.height
                        height: parent.height
                        iconCode: IconCode.SMALL_ARROW_DOWN
                    }
                }

                backgroundItem: RoundedRectangle {
                    id: menuButtonBackground

                    property real backgroundOpacity: ui.theme.buttonOpacityNormal
                    color: root.atelierStyle
                           ? root.atelierFillColor(prv.isSelectorButtonHovered, menuButton.mouseArea.pressed || menuLoader.isMenuOpened)
                           : Utils.colorWithAlpha(root.isActive ? ui.theme.accentColor : ui.theme.buttonColor, backgroundOpacity)

                    topLeftRadius: titleLoader.visible ? 0 : root.cornerRadius
                    bottomLeftRadius: topLeftRadius
                    topRightRadius: root.cornerRadius
                    bottomRightRadius: topRightRadius

                    Behavior on color {
                        enabled: root.atelierStyle && !AtStyle.reduceMotion
                        ColorAnimation { duration: AtStyle.motionFast }
                    }

                    NavigationFocusBorder {
                        navigationCtrl: menuButton.navigation
                    }

                    states: [
                        State {
                            name: "PRESSED"
                            when: menuButton.mouseArea.pressed || menuLoader.isMenuOpened

                            PropertyChanges {
                                target: menuButtonBackground
                                backgroundOpacity: ui.theme.buttonOpacityHit
                            }
                        },

                        State {
                            name: "HOVERED"
                            when: !menuButton.mouseArea.pressed && prv.isSelectorButtonHovered

                            PropertyChanges {
                                target: menuButtonBackground
                                backgroundOpacity: ui.theme.buttonOpacityHover
                            }
                        }
                    ]

                    SeparatorLine {
                        visible: titleLoader.visible
                        anchors.left: parent.left
                        orientation: Qt.Vertical
                        color: root.separatorColor
                    }
                }

                StyledMenuLoader {
                    id: menuLoader

                    onHandleMenuItem: function(itemId) {
                        if (root.resourceItemModel) {
                            Qt.callLater(root.resourceItemModel.handleMenuItem, itemId)
                        }
                    }

                    onOpened: {
                        root.resourcePickingActive = true
                    }

                    onClosed: {
                        root.resourcePickingActive = false
                    }
                }

                Connections {
                    target: root.resourceItemModel
                    function onAvailableResourceListResolved(resources) {
                        menuLoader.toggleOpened(resources)
                    }
                }

                onClicked: {
                    if (root.resourceItemModel) {
                        root.resourceItemModel.requestAvailableResources()
                    }
                }
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        color: "transparent"
        border.color: root.atelierStyle
                      ? (root.isActive
                         ? Utils.colorWithAlpha(AtStyle.accent, AtStyle.highContrastEffective ? 1.0 : (AtStyle.dark ? 0.48 : 0.34))
                         : AtStyle.dividerHairline)
                      : ui.theme.strokeColor
        border.width: root.atelierStyle ? 1 : (root.isBlank ? 1 : ui.theme.borderWidth)
        radius: root.cornerRadius
    }

    MouseArea {
        id: rootMouseArea
        anchors.fill: parent

        enabled: parent.enabled
        acceptedButtons: Qt.NoButton
        hoverEnabled: true
    }
}
