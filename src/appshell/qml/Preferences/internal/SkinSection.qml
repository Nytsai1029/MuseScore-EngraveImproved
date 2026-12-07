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
import QtQuick.Controls 2.15
import QtQuick.Window

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import Muse.GraphicalEffects 1.0
import MuseScore.Atelier 1.0

BaseSection {
    id: root

    sectionKey: "skin"
    title: qsTrc("appshell/preferences", "Interface skin")
    navigation.direction: NavigationPanel.Horizontal

    property alias skins: skinsRepeater.model
    property string currentSkinCode: ""

    //! NOTE: some skins are applied only when the app starts
    property bool restartRequired: false
    property string restartText: ""

    property string glassAppearance: ""

    signal skinChangeRequested(string newSkinCode)
    signal restartRequested()
    signal glassAppearanceChangeRequested(string newAppearance)

    readonly property color softAccentColor: root.atelierStyle
                                             ? AtStyle.soft
                                             : Utils.colorWithAlpha(ui.theme.accentColor, ui.theme.accentOpacityNormal)

    StyledTextLabel {
        width: parent.width

        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.WordWrap
        font: root.atelierStyle ? AtStyle.font(12, Font.Normal) : ui.theme.bodyFont
        color: root.atelierStyle ? AtStyle.text2 : ui.theme.fontPrimaryColor
        opacity: root.atelierStyle ? 1.0 : 0.75

        text: qsTrc("appshell/preferences", "How the window is arranged. Themes and accent color apply to every skin.")
    }

    Flow {
        id: cardsFlow

        //! NOTE: in Atelier, skin cards share the full card width evenly; in legacy skins they cap at columnWidth
        readonly property real cardWidth: {
            var count = Math.max(skinsRepeater.count, 1)
            var equalWidth = Math.floor((width - (count - 1) * spacing) / count)
            return root.atelierStyle ? equalWidth : Math.min(root.columnWidth, equalWidth)
        }

        width: parent.width
        spacing: root.columnSpacing

        Repeater {
            id: skinsRepeater

            delegate: FocusScope {
                id: card

                readonly property string code: modelData["code"]
                readonly property bool checked: root.currentSkinCode === code

                width: cardsFlow.cardWidth
                height: cardContent.height + 17

                NavigationControl {
                    id: navCtrl

                    name: "SkinButton_" + card.code
                    panel: root.navigation
                    row: 0
                    column: model.index
                    enabled: card.enabled && card.visible

                    accessible.role: MUAccessible.RadioButton
                    accessible.name: modelData["title"]
                    accessible.description: modelData["description"]
                    accessible.checked: card.checked

                    onTriggered: {
                        root.skinChangeRequested(card.code)
                    }
                }

                Rectangle {
                    id: cardBackground

                    anchors.fill: parent

                    scale: root.atelierStyle && cardMouseArea.pressed && !AtStyle.reduceMotion ? 0.985 : 1.0

                    Behavior on scale {
                        enabled: root.atelierStyle && !AtStyle.reduceMotion
                        NumberAnimation {
                            duration: AtStyle.motionFast
                            easing.type: Easing.OutCubic
                        }
                    }

                    radius: 10
                    color: {
                        if (root.atelierStyle) {
                            if (card.checked) {
                                return AtStyle.soft
                            }
                            if (cardMouseArea.pressed) {
                                return AtStyle.controlPressed
                            }
                            return cardMouseArea.containsMouse ? AtStyle.controlHover : AtStyle.cell
                        }

                        return card.checked ? root.softAccentColor
                                            : (cardMouseArea.containsMouse ? Utils.colorWithAlpha(ui.theme.buttonColor, ui.theme.buttonOpacityNormal)
                                                                           : "transparent")
                    }

                    Behavior on color {
                        enabled: root.atelierStyle && !AtStyle.reduceMotion
                        ColorAnimation { duration: AtStyle.motionFast }
                    }

                    border.width: card.checked ? 1.5 : 1
                    border.color: {
                        if (root.atelierStyle) {
                            if (card.checked) {
                                return AtStyle.accent
                            }
                            return cardMouseArea.containsMouse ? AtStyle.segmentedThumbBorder : AtStyle.dividerHairline
                        }

                        return card.checked ? ui.theme.accentColor
                                            : (ui.theme.controlBorderColor.valid ? ui.theme.controlBorderColor
                                                                                 : ui.theme.strokeColor)
                    }

                    Behavior on border.color {
                        enabled: root.atelierStyle && !AtStyle.reduceMotion
                        ColorAnimation { duration: AtStyle.motionFast }
                    }

                    NavigationFocusBorder {
                        navigationCtrl: navCtrl
                        border.color: root.atelierStyle ? AtStyle.focusRing : ui.theme.fontPrimaryColor
                    }
                }

                Column {
                    id: cardContent

                    x: 8
                    y: 8
                    width: parent.width - 16
                    spacing: 0

                    //! NOTE: a small diagram of how the skin arranges the window
                    Rectangle {
                        id: diagram

                        readonly property color panelColor: root.atelierStyle ? AtStyle.cardSurface : ui.theme.backgroundPrimaryColor
                        readonly property color canvasColor: root.atelierStyle
                                                             ? AtStyle.canvas
                                                             : (ui.theme.isDark ? "#4A4B52" : "#D5D6DC")
                        readonly property color paperColor: ui.theme.isDark ? "#F4F4F6" : "#FFFFFF"
                        readonly property color glassFill: ui.theme.isDark
                                                           ? Qt.rgba(36 / 255, 39 / 255, 48 / 255, 0.84)
                                                           : Qt.rgba(1, 1, 1, 0.84)
                        readonly property color glassBorder: ui.theme.isDark
                                                             ? Qt.rgba(1, 1, 1, 0.24)
                                                             : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.16)

                        width: parent.width
                        height: 104

                        radius: root.atelierStyle ? 7 : 6
                        color: canvasColor
                        border.width: root.atelierStyle ? 1 : 0
                        border.color: AtStyle.dividerHairline
                        clip: true

                        layer.enabled: ui.isEffectsAllowed && GraphicsInfo.api !== GraphicsInfo.Software
                        layer.effect: RoundedCornersEffect {
                            radius: diagram.radius
                        }

                        // The classic arrangement: toolbars on top, the panels on the left
                        Item {
                            anchors.fill: parent
                            visible: card.code !== "dorico" && card.code !== "atelier"

                            Rectangle { width: parent.width; height: 11; color: diagram.panelColor }
                            Rectangle { y: 12; width: parent.width; height: 9; color: diagram.panelColor }
                            Rectangle { y: 22; width: 44; height: parent.height - 22; color: diagram.panelColor }
                            Rectangle { x: 76; y: 30; width: 62; height: parent.height - 20; color: diagram.paperColor }
                        }

                        // Dorico: the tools on the left, the palettes on the right, the properties below
                        Item {
                            anchors.fill: parent
                            visible: card.code === "dorico"

                            Rectangle { width: parent.width; height: 11; color: diagram.panelColor }
                            Rectangle { y: 12; width: 12; height: parent.height - 12; color: diagram.panelColor }
                            Rectangle { x: parent.width - 10; y: 12; width: 10; height: parent.height - 12; color: diagram.panelColor }
                            Rectangle { x: 13; y: parent.height - 26; width: parent.width - 24; height: 26; color: diagram.panelColor }
                            Rectangle { x: 62; y: 20; width: 62; height: 66; color: diagram.paperColor }
                        }

                        // Atelier: full-bleed score beneath floating Liquid Glass capsules and detached sidebars
                        Item {
                            anchors.fill: parent
                            visible: card.code === "atelier"

                            // Full-bleed paper sheet flowing behind floating chrome
                            Rectangle {
                                x: Math.round((parent.width - width) / 2)
                                y: 9
                                width: Math.min(72, Math.round(parent.width * 0.44))
                                height: parent.height - 12
                                radius: 2
                                color: diagram.paperColor

                                Column {
                                    anchors.fill: parent
                                    anchors.topMargin: 20
                                    anchors.leftMargin: 8
                                    anchors.rightMargin: 8
                                    spacing: 10

                                    Repeater {
                                        model: 4

                                        Rectangle {
                                            width: parent.width
                                            height: 1
                                            color: "#000000"
                                            opacity: 0.14
                                        }
                                    }
                                }
                            }

                            // Top floating capsule clusters
                            Rectangle {
                                x: 4
                                y: 4
                                width: 20
                                height: 7
                                radius: 3.5
                                color: diagram.glassFill
                                border.width: 1
                                border.color: diagram.glassBorder
                            }

                            Rectangle {
                                x: Math.round((parent.width - width) / 2)
                                y: 4
                                width: 42
                                height: 7
                                radius: 3.5
                                color: diagram.glassFill
                                border.width: 1
                                border.color: diagram.glassBorder

                                Rectangle {
                                    x: 14
                                    y: 1
                                    width: 14
                                    height: 5
                                    radius: 2.5
                                    color: ui.theme.accentColor
                                }
                            }

                            Rectangle {
                                x: parent.width - 26
                                y: 4
                                width: 22
                                height: 7
                                radius: 3.5
                                color: diagram.glassFill
                                border.width: 1
                                border.color: diagram.glassBorder
                            }

                            // Centered floating contextual tool island
                            Rectangle {
                                x: Math.round((parent.width - width) / 2)
                                y: 14
                                width: Math.min(54, Math.max(32, parent.width - 80))
                                height: 7
                                radius: 3.5
                                color: diagram.glassFill
                                border.width: 1
                                border.color: diagram.glassBorder
                            }

                            // Detached floating left glass pane
                            Rectangle {
                                x: 4
                                y: 14
                                width: 32
                                height: parent.height - 18
                                radius: 5
                                color: diagram.glassFill
                                border.width: 1
                                border.color: diagram.glassBorder
                            }

                            // Detached floating right glass pane
                            Rectangle {
                                x: parent.width - 36
                                y: 14
                                width: 32
                                height: parent.height - 18
                                radius: 5
                                color: diagram.glassFill
                                border.width: 1
                                border.color: diagram.glassBorder
                            }

                            // Detached bottom dual status pills
                            Rectangle {
                                x: 40
                                y: parent.height - 10
                                width: 22
                                height: 6
                                radius: 3
                                color: diagram.glassFill
                                border.width: 1
                                border.color: diagram.glassBorder
                            }

                            Rectangle {
                                x: parent.width - 66
                                y: parent.height - 10
                                width: 26
                                height: 6
                                radius: 3
                                color: diagram.glassFill
                                border.width: 1
                                border.color: diagram.glassBorder
                            }
                        }
                    }

                    Item { width: 1; height: 8 }

                    StyledTextLabel {
                        x: 2
                        width: parent.width - 4

                        horizontalAlignment: Text.AlignLeft
                        font: root.atelierStyle ? AtStyle.font(13, Font.DemiBold) : ui.theme.bodyBoldFont
                        color: root.atelierStyle
                               ? (card.checked ? AtStyle.ink : AtStyle.text)
                               : ui.theme.fontPrimaryColor
                        text: modelData["title"]
                    }

                    Item { width: 1; height: 2 }

                    StyledTextLabel {
                        x: 2
                        width: parent.width - 4

                        horizontalAlignment: Text.AlignLeft
                        wrapMode: Text.WordWrap
                        maximumLineCount: 2
                        font: root.atelierStyle ? AtStyle.font(11, Font.Normal) : ui.theme.bodyFont
                        color: root.atelierStyle ? AtStyle.text2 : ui.theme.fontPrimaryColor
                        opacity: root.atelierStyle ? 1.0 : 0.75

                        text: modelData["description"]
                    }
                }

                MouseArea {
                    id: cardMouseArea

                    anchors.fill: parent
                    hoverEnabled: true

                    onClicked: {
                        navCtrl.requestActiveByInteraction()
                        root.skinChangeRequested(card.code)
                    }
                }
            }
        }
    }

    AtDivider {
        orientation: Qt.Horizontal
        sideMargin: 2
        width: parent.width
        visible: root.atelierStyle && glassAppearanceRow.visible
    }

    Item {
        id: glassAppearanceRow

        width: parent.width
        height: visible ? 34 : 0
        visible: root.currentSkinCode === "atelier"

        StyledTextLabel {
            anchors.left: parent.left
            anchors.right: glassControlHost.left
            anchors.rightMargin: 16
            anchors.verticalCenter: parent.verticalCenter

            horizontalAlignment: Text.AlignLeft
            text: qsTrc("appshell/preferences", "Glass appearance")
            font: root.atelierStyle ? AtStyle.font(13, Font.Medium) : ui.theme.bodyBoldFont
            color: root.atelierStyle ? AtStyle.text : ui.theme.fontPrimaryColor
        }

        Item {
            id: glassControlHost

            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter

            width: root.atelierStyle
                   ? (atelierGlassSegmentedLoader.item ? atelierGlassSegmentedLoader.item.implicitWidth : 0)
                   : (legacyGlassToggleLoader.item ? legacyGlassToggleLoader.item.implicitWidth : 0)
            height: 30

            Loader {
                id: atelierGlassSegmentedLoader

                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                active: root.atelierStyle

                sourceComponent: AtSegmented {
                    pill: true
                    segmentWidth: 0
                    minSegmentWidth: 84
                    segmentHeight: 26
                    currentValue: root.glassAppearance

                    navigationPanel: root.navigation
                    navigationRow: 1
                    navigationOrderStart: 0
                    navigationNamePrefix: "GlassAppearance"

                    model: [
                        { value: "standard", title: qsTrc("appshell/preferences", "Standard") },
                        { value: "tinted", title: qsTrc("appshell/preferences", "Tinted") }
                    ]

                    onActivated: function(value) {
                        root.glassAppearanceChangeRequested(value)
                    }
                }
            }

            Loader {
                id: legacyGlassToggleLoader

                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                active: !root.atelierStyle

                sourceComponent: Rectangle {
                    id: glassToggleTrack

                    implicitWidth: glassToggleRow.implicitWidth + 6
                    width: implicitWidth
                    height: 30
                    radius: height / 2

                    color: Utils.colorWithAlpha(ui.theme.buttonColor, ui.theme.buttonOpacityNormal)
                    border.width: 1
                    border.color: ui.theme.controlBorderColor.valid ? ui.theme.controlBorderColor : ui.theme.strokeColor

                    Row {
                        id: glassToggleRow

                        x: 3
                        y: 3
                        spacing: 2

                        Repeater {
                            model: [
                                { value: "standard", title: qsTrc("appshell/preferences", "Standard") },
                                { value: "tinted", title: qsTrc("appshell/preferences", "Tinted") }
                            ]

                            delegate: Item {
                                id: optionItem

                                readonly property bool isCurrent: root.glassAppearance === modelData.value

                                width: Math.max(82, optionLabel.implicitWidth + 20)
                                height: 24

                                NavigationControl {
                                    id: optionNav

                                    name: "GlassAppearance_" + modelData.value
                                    panel: root.navigation
                                    row: 1
                                    column: model.index
                                    enabled: glassAppearanceRow.visible && root.enabled

                                    accessible.role: MUAccessible.RadioButton
                                    accessible.name: modelData.title
                                    accessible.checked: optionItem.isCurrent

                                    onTriggered: {
                                        root.glassAppearanceChangeRequested(modelData.value)
                                    }
                                }

                                Rectangle {
                                    anchors.fill: parent
                                    radius: height / 2

                                    color: optionItem.isCurrent
                                           ? root.softAccentColor
                                           : (optionMouse.containsMouse ? Utils.colorWithAlpha(ui.theme.buttonColor, ui.theme.buttonOpacityHover)
                                                                        : "transparent")
                                    border.width: optionItem.isCurrent ? 1 : 0
                                    border.color: ui.theme.accentColor

                                    NavigationFocusBorder { navigationCtrl: optionNav }
                                }

                                StyledTextLabel {
                                    id: optionLabel

                                    anchors.centerIn: parent
                                    text: modelData.title
                                    font: optionItem.isCurrent ? ui.theme.bodyBoldFont : ui.theme.bodyFont
                                    color: optionItem.isCurrent ? ui.theme.linkColor : ui.theme.fontPrimaryColor
                                }

                                MouseArea {
                                    id: optionMouse

                                    anchors.fill: parent
                                    hoverEnabled: true

                                    onClicked: {
                                        optionNav.requestActiveByInteraction()
                                        root.glassAppearanceChangeRequested(modelData.value)
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    Rectangle {
        width: parent.width
        height: Math.max(restartLabel.height, restartButton.height) + 18

        visible: root.restartRequired

        radius: root.atelierStyle ? 10 : 9
        color: root.softAccentColor
        border.width: root.atelierStyle ? 1 : 0
        border.color: root.atelierStyle
                      ? Utils.colorWithAlpha(AtStyle.accent, AtStyle.highContrastEffective ? 1.0 : 0.30)
                      : "transparent"

        AtIcon {
            id: atelierRestartIcon

            anchors.left: parent.left
            anchors.leftMargin: 12
            anchors.verticalCenter: parent.verticalCenter

            visible: root.atelierStyle
            size: 15
            name: "restart"
            color: AtStyle.ink
        }

        StyledIconLabel {
            id: restartIcon

            anchors.left: parent.left
            anchors.leftMargin: 12
            anchors.verticalCenter: parent.verticalCenter

            visible: !root.atelierStyle
            iconCode: IconCode.UPDATE
            color: ui.theme.linkColor
        }

        StyledTextLabel {
            id: restartLabel

            anchors.left: root.atelierStyle ? atelierRestartIcon.right : restartIcon.right
            anchors.leftMargin: 9
            anchors.right: restartButton.left
            anchors.rightMargin: 14
            anchors.verticalCenter: parent.verticalCenter

            horizontalAlignment: Text.AlignLeft
            wrapMode: Text.WordWrap
            maximumLineCount: 2

            font: root.atelierStyle ? AtStyle.font(12, Font.Normal) : ui.theme.bodyFont
            color: root.atelierStyle ? AtStyle.text : ui.theme.fontPrimaryColor
            textFormat: Text.StyledText
            text: "<b>" + qsTrc("appshell/preferences", "Restart required") + "</b> · " + root.restartText
        }

        FlatButton {
            id: restartButton

            anchors.right: parent.right
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter

            height: 26
            minWidth: 0
            margins: 12

            text: qsTrc("appshell/preferences", "Restart now")
            accentButton: true

            navigation.name: "RestartNowButton"
            navigation.panel: root.navigation
            navigation.row: 0
            navigation.column: skinsRepeater.count

            onClicked: {
                root.restartRequested()
            }
        }
    }
}
