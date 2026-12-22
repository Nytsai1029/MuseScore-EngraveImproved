/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore BVBA and others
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

FocusScope {
    id: root

    property int icon: IconCode.NONE
    property string text: ""
    property int textFormat: Text.AutoText
    property int maximumLineCount: 1

    //!NOTE: used to sort buttons inside a button box
    property int buttonId: 0
    property int buttonRole: 0
    property bool isLeftSide: false

    property string toolTipTitle: ""
    property string toolTipDescription: ""
    property string toolTipShortcut: ""
    //!NOTE: Needed to avoid showing a tooltip when tour is shown, see tours provider
    property bool toolTipShowLocked: false

    property font iconFont: ui.theme.iconsFont
    property color iconColor: ui.theme.fontPrimaryColor
    property font textFont: ui.theme.bodyFont

    property bool transparent: false
    property bool accentButton: false

    property color normalColor:
        transparent ? "transparent" : accentButton ? accentColor : ui.theme.buttonColor
    property color hoverHitColor: accentButton ? accentColor : ui.theme.buttonColor
    property color accentColor: ui.theme.accentColor

    property bool isNarrow: buttonType === FlatButton.Horizontal
    property real margins: isNarrow ? 12 : 16
    property real minWidth: isNarrow ? 24 : 132

    property real backgroundRadius: ui.theme.controlRadius

    //! NOTE: if the theme asks for it, an accent button is filled with the accent color itself,
    //! and its content is white
    readonly property bool isSolidAccent: accentButton && !transparent && ui.theme.solidAccentButtons
    readonly property font contentTextFont: isSolidAccent && textFont == ui.theme.bodyFont ? ui.theme.bodyBoldFont
                                                                                           : textFont

    property bool drawFocusBorderInsideRect: false

    property int orientation: Qt.Vertical
    readonly property bool isVertical: root.orientation === Qt.Vertical

    property alias navigation: navCtrl
    property alias accessible: navCtrl.accessible

    property alias mouseArea: mouseArea

    property bool isClickOnKeyNavTriggered: true

    property Component contentItem: null
    property Component backgroundItem: defaultBackgroundComponent

    enum ButtonType {
        TextOnly,
        IconOnly,
        Horizontal,
        Vertical,
        Custom
    }

    // Can be overridden, for buttons that have a custom content component
    // but should be sized as one of the default types
    property int buttonType: {
        if (contentItem) {
            return FlatButton.Custom
        }

        if (icon !== IconCode.NONE) {
            if (Boolean(text)) {
                return isVertical ? FlatButton.Vertical : FlatButton.Horizontal
            }

            return FlatButton.IconOnly
        }

        return FlatButton.TextOnly
    }

    signal clicked(var mouse)
    // The `pressAndHold` signal is intentionally not "forwarded" here from the MouseArea for performance reasons.
    // Most buttons don't use it and Qt has optimizations if no signal is attached. If a component needs it,
    // it can hook to it directly (the mouse area is exposed via the `mouseArea` alias property).

    objectName: root.text

    implicitWidth: contentLoader.itemImplicitWidth + 2 * margins
    implicitHeight: Math.max(contentLoader.itemImplicitHeight, ui.theme.defaultButtonSize)

    opacity: root.enabled ? 1.0 : ui.theme.itemOpacityDisabled

    function doClicked(mouse) {
        Qt.callLater(root.clicked, mouse)
    }

    QtObject {
        id: atelierPrv

        readonly property bool isAtelier: ui.theme.skin === "atelier"
        readonly property bool isAtelierDark: isAtelier && ui.theme.isDark
        readonly property bool isAtelierHighContrast: isAtelier && (ui.theme.isHighContrast || ui.theme.increaseContrast)
        readonly property int motionFast: isAtelier && !ui.theme.reduceMotion ? 110 : 0
    }

    NavigationControl {
        id: navCtrl
        name: root.objectName !== "" ? root.objectName : "FlatButton"
        enabled: root.enabled && root.visible

        accessible.role: MUAccessible.Button
        accessible.name: Boolean(root.text) ? root.text : root.toolTipTitle
        accessible.description: root.toolTipDescription
        accessible.visualItem: root
        accessible.enabled: navCtrl.enabled

        onTriggered: {
            if (navCtrl.enabled && root.isClickOnKeyNavTriggered) {
                root.doClicked(null)
                navCtrl.notifyAboutControlWasTriggered()
            }
        }
    }

    Loader {
        anchors.fill: parent

        sourceComponent: root.backgroundItem
    }

    Component {
        id: defaultBackgroundComponent

        Rectangle {
            id: background

            readonly property bool useAtelierDefaultFill: atelierPrv.isAtelier && !root.isSolidAccent
                                                          && (root.transparent || Qt.colorEqual(root.normalColor, ui.theme.buttonColor))
            readonly property color atelierNormalFill: {
                if (root.transparent) {
                    return "transparent"
                }
                if (atelierPrv.isAtelierHighContrast) {
                    return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.14) : Qt.rgba(0, 0, 0, 0.09)
                }
                return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.075) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.055)
            }
            readonly property color atelierHoverFill: {
                if (root.transparent && root.accentButton) {
                    return ui.colorWithAlphaF(root.accentColor, atelierPrv.isAtelierDark ? 0.22 : 0.14)
                }
                if (atelierPrv.isAtelierHighContrast) {
                    return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.24) : Qt.rgba(0, 0, 0, 0.16)
                }
                return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.13) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.10)
            }
            readonly property color atelierPressedFill: {
                if (root.transparent && root.accentButton) {
                    return ui.colorWithAlphaF(root.accentColor, atelierPrv.isAtelierDark ? 0.32 : 0.22)
                }
                if (atelierPrv.isAtelierHighContrast) {
                    return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.34) : Qt.rgba(0, 0, 0, 0.24)
                }
                return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.19) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.15)
            }

            scale: atelierPrv.isAtelier && mouseArea.pressed && root.enabled && !ui.theme.reduceMotion ? 0.97 : 1.0

            Behavior on scale {
                enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
                NumberAnimation {
                    duration: atelierPrv.motionFast
                    easing.type: Easing.OutCubic
                }
            }

            color: {
                if (!atelierPrv.isAtelier) {
                    return root.normalColor
                }
                if (root.isSolidAccent) {
                    return mouseArea.pressed ? Qt.darker(root.accentColor, 1.12)
                                             : (mouseArea.containsMouse ? Qt.lighter(root.accentColor, 1.06) : root.accentColor)
                }
                if (useAtelierDefaultFill) {
                    if (mouseArea.pressed) {
                        return atelierPressedFill
                    }
                    if (mouseArea.containsMouse) {
                        return atelierHoverFill
                    }
                    return atelierNormalFill
                }
                return mouseArea.pressed || mouseArea.containsMouse ? root.hoverHitColor : root.normalColor
            }

            Behavior on color {
                enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
                ColorAnimation {
                    duration: atelierPrv.motionFast
                    easing.type: Easing.OutCubic
                }
            }

            opacity: {
                if (atelierPrv.isAtelier) {
                    if (!useAtelierDefaultFill && !root.isSolidAccent) {
                        if (mouseArea.pressed) {
                            return ui.theme.buttonOpacityHit
                        }
                        return mouseArea.containsMouse ? ui.theme.buttonOpacityHover : ui.theme.buttonOpacityNormal
                    }
                    return 1.0
                }
                return root.isSolidAccent ? 1.0 : ui.theme.buttonOpacityNormal
            }

            radius: root.backgroundRadius
            border.width: {
                if (!atelierPrv.isAtelier) {
                    return ui.theme.borderWidth
                }
                if (root.isSolidAccent) {
                    return 1
                }
                if (root.transparent) {
                    return atelierPrv.isAtelierHighContrast && (mouseArea.containsMouse || mouseArea.pressed) ? 1 : 0
                }
                return 1
            }
            border.color: {
                if (!atelierPrv.isAtelier) {
                    return ui.theme.strokeColor
                }
                if (root.isSolidAccent) {
                    return atelierPrv.isAtelierHighContrast ? root.accentColor
                                                            : Qt.rgba(1, 1, 1, atelierPrv.isAtelierDark ? 0.22 : 0.28)
                }
                if (atelierPrv.isAtelierHighContrast) {
                    return atelierPrv.isAtelierDark ? "#FFFFFF" : "#000000"
                }
                if (atelierPrv.isAtelierDark) {
                    return Qt.rgba(1, 1, 1, mouseArea.containsMouse ? 0.20 : 0.11)
                }
                return Qt.rgba(15 / 255, 23 / 255, 42 / 255, mouseArea.containsMouse ? 0.16 : 0.09)
            }

            Behavior on border.color {
                enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
                ColorAnimation { duration: atelierPrv.motionFast }
            }

            Rectangle {
                anchors.fill: parent
                radius: parent.radius
                visible: atelierPrv.isAtelier && root.isSolidAccent && !atelierPrv.isAtelierHighContrast

                gradient: Gradient {
                    GradientStop {
                        position: 0.0
                        color: ui.colorWithAlphaF(
                                   Qt.lighter(root.accentColor,
                                              mouseArea.pressed ? 0.96
                                                                : (mouseArea.containsMouse ? (atelierPrv.isAtelierDark ? 1.12 : 1.18)
                                                                                           : (atelierPrv.isAtelierDark ? 1.05 : 1.12))),
                                   atelierPrv.isAtelierDark ? 0.93 : 0.94)
                    }
                    GradientStop {
                        position: 1.0
                        color: ui.colorWithAlphaF(
                                   Qt.darker(root.accentColor,
                                             mouseArea.pressed ? 1.28 : (atelierPrv.isAtelierDark ? 1.24 : 1.12)),
                                   atelierPrv.isAtelierDark ? 0.88 : 0.90)
                    }
                }
            }

            Rectangle {
                anchors.top: parent.top
                anchors.topMargin: 1
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: Math.max(4, parent.radius * 0.45)
                anchors.rightMargin: Math.max(4, parent.radius * 0.45)

                height: 1
                visible: atelierPrv.isAtelier && !atelierPrv.isAtelierHighContrast
                color: atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.24) : Qt.rgba(1, 1, 1, 0.92)
                opacity: {
                    if (root.isSolidAccent) {
                        return mouseArea.pressed ? 0.18 : (mouseArea.containsMouse ? 0.72 : 0.48)
                    }
                    if (!root.transparent) {
                        return mouseArea.pressed ? 0.0 : (mouseArea.containsMouse ? (atelierPrv.isAtelierDark ? 0.52 : 0.78)
                                                                                  : (atelierPrv.isAtelierDark ? 0.28 : 0.55))
                    }
                    return mouseArea.containsMouse && root.enabled && !mouseArea.pressed
                           ? (atelierPrv.isAtelierDark ? 0.42 : 0.65)
                           : 0.0
                }

                Behavior on opacity {
                    enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
                    NumberAnimation { duration: atelierPrv.motionFast }
                }
            }

            NavigationFocusBorder {
                navigationCtrl: navCtrl
                drawOutsideParent: !root.drawFocusBorderInsideRect
            }

            states: [
                State {
                    name: "PRESSED"
                    when: !atelierPrv.isAtelier && mouseArea.pressed

                    PropertyChanges {
                        target: background
                        color: root.hoverHitColor
                        opacity: root.isSolidAccent ? 0.8 : ui.theme.buttonOpacityHit
                    }
                },

                State {
                    name: "HOVERED"
                    when: !atelierPrv.isAtelier && mouseArea.containsMouse && !mouseArea.pressed

                    PropertyChanges {
                        target: background
                        color: root.hoverHitColor
                        opacity: root.isSolidAccent ? 0.9 : ui.theme.buttonOpacityHover
                    }
                }
            ]
        }
    }

    Loader {
        id: contentLoader

        anchors.verticalCenter: parent ? parent.verticalCenter : undefined
        anchors.horizontalCenter: parent ? parent.horizontalCenter : undefined

        readonly property real itemImplicitWidth: item ? item.implicitWidth : 0
        readonly property real itemImplicitHeight: item ? item.implicitHeight : 0

        sourceComponent: root.contentItem ? root.contentItem : defaultContentComponent
        readonly property Component defaultContentComponent: root.isVertical ? verticalContentComponent : horizontalContentComponent
    }

    Component {
        id: verticalContentComponent

        ColumnLayout {
            width: Math.min(implicitWidth, root.width)
            spacing: 4
            scale: atelierPrv.isAtelier && mouseArea.pressed && root.enabled && !ui.theme.reduceMotion ? 0.97 : 1.0

            Behavior on scale {
                enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
                NumberAnimation {
                    duration: atelierPrv.motionFast
                    easing.type: Easing.OutCubic
                }
            }

            StyledIconLabel {
                Layout.alignment: Qt.AlignHCenter
                iconCode: root.icon
                font: root.iconFont
                color: root.isSolidAccent ? "#FFFFFF" : root.iconColor
                visible: !isEmpty
            }

            StyledTextLabel {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignHCenter
                text: root.text
                font: root.contentTextFont
                opacity: atelierPrv.isAtelier || enabled ? 1.0 : ui.theme.itemOpacityDisabled
                color: root.isSolidAccent ? "#FFFFFF" : ui.theme.fontPrimaryColor
                textFormat: root.textFormat
                wrapMode: Text.Wrap
                maximumLineCount: root.maximumLineCount
                visible: !isEmpty
            }
        }
    }

    Component {
        id: horizontalContentComponent

        RowLayout {
            width: Math.min(implicitWidth, root.width)
            spacing: 8
            scale: atelierPrv.isAtelier && mouseArea.pressed && root.enabled && !ui.theme.reduceMotion ? 0.97 : 1.0

            Behavior on scale {
                enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
                NumberAnimation {
                    duration: atelierPrv.motionFast
                    easing.type: Easing.OutCubic
                }
            }

            StyledIconLabel {
                Layout.alignment: Qt.AlignVCenter
                iconCode: root.icon
                font: root.iconFont
                color: root.isSolidAccent ? "#FFFFFF" : root.iconColor
                visible: !isEmpty
            }

            StyledTextLabel {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter
                text: root.text
                font: root.contentTextFont
                opacity: atelierPrv.isAtelier || enabled ? 1.0 : ui.theme.itemOpacityDisabled
                color: root.isSolidAccent ? "#FFFFFF" : ui.theme.fontPrimaryColor
                textFormat: root.textFormat
                wrapMode: Text.Wrap
                maximumLineCount: root.maximumLineCount
                visible: !isEmpty
            }
        }
    }

    states: [
        State {
            name: "ICON_ONLY"
            when: root.buttonType === FlatButton.IconOnly

            PropertyChanges {
                target: root
                implicitWidth: ui.theme.defaultButtonSize
                implicitHeight: ui.theme.defaultButtonSize
            }
        },

        State {
            name: "TEXT_ONLY"
            when: root.buttonType === FlatButton.TextOnly

            PropertyChanges {
                target: root
                implicitWidth: Math.max(contentLoader.itemImplicitWidth + 2 * root.margins,
                                        root.minWidth)
                implicitHeight: ui.theme.defaultButtonSize
            }
        },

        State {
            name: "HORIZONTAL"
            when: root.buttonType === FlatButton.Horizontal

            PropertyChanges {
                target: root
                implicitHeight: ui.theme.defaultButtonSize
            }
        },

        State {
            name: "VERTICAL"
            when: root.buttonType === FlatButton.Vertical

            PropertyChanges {
                target: root
                implicitHeight: 48
            }

        }
    ]

    MouseArea {
        id: mouseArea
        anchors.fill: parent

        enabled: root.enabled
        hoverEnabled: true

        onClicked: function(mouse) {
            navigation.requestActiveByInteraction()
            navigation.notifyAboutControlWasTriggered()

            root.doClicked(mouse)
        }

        onPressed: {
            ui.tooltip.hide(root, true)
        }

        onContainsMouseChanged: {
            if (!Boolean(root.toolTipTitle) || root.toolTipShowLocked) {
                return
            }

            if (mouseArea.containsMouse) {
                ui.tooltip.show(root, root.toolTipTitle, root.toolTipDescription, root.toolTipShortcut)
            } else {
                ui.tooltip.hide(root)
            }
        }
    }
}
