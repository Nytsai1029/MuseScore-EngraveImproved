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
import QtQuick.Controls 2.15

import Muse.Ui 1.0
import Muse.UiComponents 1.0

RadioDelegate {
    id: root

    //! NOTE Don't use the `icon` property.
    //!      It's a property of the ancestor of RadioDelegate
    //!      and has the wrong type (QQuickIcon).
    //!      It can't be overridden either, as it is marked `FINAL`.
    property int iconCode: IconCode.NONE
    property int iconFontSize: ui.theme.iconsFont.pixelSize

    property string toolTipTitle: ""
    property string toolTipDescription: ""
    property string toolTipShortcut: ""

    property alias radius: backgroundRect.radius

    property bool transparent: false
    property color normalColor: transparent ? "transparent" : ui.theme.buttonColor
    property color hoverHitColor: ui.theme.buttonColor
    property color checkedColor: ui.theme.accentColor

    property alias navigation: navCtrl
    property alias navigationFocusBorder: navigationFocusBorder

    //! NOTE: if the theme asks for it, the buttons of a horizontal list are joined into one strip:
    //! they fill the spacing between them (except for a thin divider), and only the ends of the strip are rounded
    readonly property bool isJoined: ui.theme.joinedButtonGroups && !transparent && Boolean(ListView.view)
                                     && ListView.view.orientation === ListView.Horizontal && ListView.view.count > 1
    //! NOTE: if the theme asks for it, the checked button of a strip is drawn as a raised key on the strip,
    //! instead of being filled with the accent color
    readonly property bool isRaisedChecked: isJoined && checked && ui.theme.raisedCheckedSegments
    readonly property bool isFilledChecked: checked && !isRaisedChecked

    readonly property bool isFirstInStrip: !isJoined || root.x < 1
    readonly property bool isLastInStrip: !isJoined || root.x + root.width > ListView.view.contentWidth - 1

    ButtonGroup.group: ListView.view && ListView.view instanceof RadioButtonGroup ? ListView.view.radioButtonGroup : null

    implicitHeight: {
        if (ListView.view && ListView.view.orientation === ListView.Horizontal) {
            return ListView.view.height
        } else {
            return ui.theme.defaultButtonSize
        }
    }
    implicitWidth: {
        if (ListView.view) {
            if (ListView.view.orientation === ListView.Horizontal) {
                return (ListView.view.width - (ListView.view.spacing * (ListView.view.count - 1))) / ListView.view.count
            } else {
                return ListView.view.width
            }
        } else {
            return ui.theme.defaultButtonSize
        }
    }

    hoverEnabled: root.enabled

    onClicked: {
        navigation.requestActiveByInteraction()
    }

    onPressedChanged: {
        ui.tooltip.hide(root, true)
    }

    onHoveredChanged: {
        if (!Boolean(root.toolTipTitle)) {
            return
        }

        if (hovered) {
            ui.tooltip.show(root, root.toolTipTitle, root.toolTipDescription, root.toolTipShortcut)
        } else {
            ui.tooltip.hide(root)
        }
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
        name: root.objectName != "" ? root.objectName : "FlatRadioButton"
        enabled: root.enabled && root.visible

        accessible.role: MUAccessible.RadioButton
        accessible.name: root.text
        accessible.checked: root.checked

        onTriggered: root.toggled()
    }

    background: Item {
        id: backgroundItem

        readonly property real dividerWidth: atelierPrv.isAtelier ? 0 : 1
        readonly property real spacingToFill: root.isJoined ? Math.max(root.ListView.view.spacing - dividerWidth, 0)
                                                            : 0
        readonly property bool useAtelierDefaultFill: atelierPrv.isAtelier && !root.isFilledChecked
                                                      && (root.transparent || Qt.colorEqual(root.normalColor, ui.theme.buttonColor))
        readonly property color atelierTrackNormal: {
            if (root.transparent) {
                return "transparent"
            }
            if (atelierPrv.isAtelierHighContrast) {
                return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.14) : Qt.rgba(0, 0, 0, 0.09)
            }
            return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.075) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.055)
        }
        readonly property color atelierTrackHover: {
            if (atelierPrv.isAtelierHighContrast) {
                return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.24) : Qt.rgba(0, 0, 0, 0.16)
            }
            return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.13) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.10)
        }
        readonly property color atelierTrackPressed: {
            if (atelierPrv.isAtelierHighContrast) {
                return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.34) : Qt.rgba(0, 0, 0, 0.24)
            }
            return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.19) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.15)
        }

        //! NOTE: used by the navigation focus border
        readonly property real radius: backgroundRect.radius

        anchors.fill: parent
        anchors.leftMargin: root.isFirstInStrip ? 0 : -Math.floor(spacingToFill / 2)
        anchors.rightMargin: root.isLastInStrip ? 0 : -Math.ceil(spacingToFill / 2)

        Item {
            anchors.fill: parent

            //! NOTE: clips the rounded corners away from the sides at which the strip continues
            clip: root.isJoined

            Rectangle {
                id: backgroundRect

                anchors.fill: parent
                anchors.leftMargin: root.isFirstInStrip ? 0 : -radius
                anchors.rightMargin: root.isLastInStrip ? 0 : -radius

                color: {
                    if (!atelierPrv.isAtelier) {
                        return root.isFilledChecked ? root.checkedColor : root.normalColor
                    }
                    if (root.isFilledChecked) {
                        return root.pressed ? Qt.darker(root.checkedColor, 1.12)
                                            : (root.hovered ? Qt.lighter(root.checkedColor, 1.06) : root.checkedColor)
                    }
                    if (backgroundItem.useAtelierDefaultFill) {
                        if (!root.isRaisedChecked && root.pressed) {
                            return backgroundItem.atelierTrackPressed
                        }
                        if (!root.isRaisedChecked && root.hovered) {
                            return backgroundItem.atelierTrackHover
                        }
                        return backgroundItem.atelierTrackNormal
                    }
                    return root.normalColor
                }

                Behavior on color {
                    enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
                    ColorAnimation {
                        duration: atelierPrv.motionFast
                        easing.type: Easing.OutCubic
                    }
                }

                opacity: atelierPrv.isAtelier
                         ? 1.0
                         : (root.isJoined && root.isFilledChecked ? 1.0 : ui.theme.buttonOpacityNormal)

                border.width: atelierPrv.isAtelier
                              ? (atelierPrv.isAtelierHighContrast ? 1 : (root.isJoined || root.transparent ? 0 : 1))
                              : ui.theme.borderWidth
                border.color: {
                    if (!atelierPrv.isAtelier) {
                        return ui.theme.strokeColor
                    }
                    if (atelierPrv.isAtelierHighContrast) {
                        return atelierPrv.isAtelierDark ? "#FFFFFF" : "#000000"
                    }
                    return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.11) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.09)
                }
                radius: atelierPrv.isAtelier || root.isJoined ? ui.theme.controlRadius : 2

                Rectangle {
                    anchors.fill: parent
                    radius: parent.radius
                    visible: atelierPrv.isAtelier && root.isFilledChecked && !atelierPrv.isAtelierHighContrast

                    gradient: Gradient {
                        GradientStop {
                            position: 0.0
                            color: ui.colorWithAlphaF(Qt.lighter(root.checkedColor, atelierPrv.isAtelierDark ? 1.05 : 1.12),
                                                      atelierPrv.isAtelierDark ? 0.93 : 0.94)
                        }
                        GradientStop {
                            position: 1.0
                            color: ui.colorWithAlphaF(Qt.darker(root.checkedColor, atelierPrv.isAtelierDark ? 1.24 : 1.12),
                                                      atelierPrv.isAtelierDark ? 0.88 : 0.90)
                        }
                    }
                }

                states: [
                    State {
                        name: "HOVERED"
                        when: !atelierPrv.isAtelier && root.hovered && !root.pressed && !root.isRaisedChecked

                        PropertyChanges {
                            target: backgroundRect
                            color: root.isFilledChecked ? root.checkedColor : root.hoverHitColor
                            opacity: root.isJoined && root.isFilledChecked ? 0.9 : ui.theme.buttonOpacityHover
                        }
                    },

                    State {
                        name: "PRESSED"
                        when: !atelierPrv.isAtelier && root.pressed && !root.isRaisedChecked

                        PropertyChanges {
                            target: backgroundRect
                            color: root.isFilledChecked ? root.checkedColor : root.hoverHitColor
                            opacity: root.isJoined && root.isFilledChecked ? 0.8 : ui.theme.buttonOpacityHit
                        }
                    }
                ]
            }
        }

        Rectangle {
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            width: 1
            height: Math.max(0, parent.height - 10)
            visible: atelierPrv.isAtelier && root.isJoined && !root.isFirstInStrip && !root.isRaisedChecked
            color: atelierPrv.isAtelierHighContrast
                   ? (atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.45) : Qt.rgba(0, 0, 0, 0.35))
                   : (atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.09) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.08))
        }

        StyledRectangularShadow {
            anchors.fill: raisedThumb
            visible: atelierPrv.isAtelier && root.isRaisedChecked && !atelierPrv.isAtelierHighContrast
                     && ui.isEffectsAllowed && GraphicsInfo.api !== GraphicsInfo.Software
            radius: raisedThumb.radius
            offset.y: 1
            blur: atelierPrv.isAtelierDark ? 4 : 6
            color: atelierPrv.isAtelierDark ? Qt.rgba(0, 0, 0, 0.28) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.12)
        }

        Rectangle {
            id: raisedThumb

            anchors.fill: parent
            anchors.margins: 2

            visible: root.isRaisedChecked

            color: {
                if (!atelierPrv.isAtelier) {
                    return ui.theme.popupBackgroundColor
                }
                if (atelierPrv.isAtelierHighContrast) {
                    return atelierPrv.isAtelierDark ? "#2E323D" : "#FFFFFF"
                }
                return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.18) : Qt.rgba(1, 1, 1, 0.94)
            }
            border.width: 1
            border.color: {
                if (!atelierPrv.isAtelier) {
                    return ui.theme.strokeColor
                }
                if (atelierPrv.isAtelierHighContrast) {
                    return atelierPrv.isAtelierDark ? "#FFFFFF" : "#000000"
                }
                return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.22) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.08)
            }
            radius: Math.max(backgroundRect.radius - 2, 0)

            Rectangle {
                anchors.top: parent.top
                anchors.topMargin: 1
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: Math.max(4, parent.radius * 0.5)
                anchors.rightMargin: Math.max(4, parent.radius * 0.5)
                height: 1
                visible: atelierPrv.isAtelier && !atelierPrv.isAtelierHighContrast
                color: atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.24) : Qt.rgba(1, 1, 1, 0.92)
                opacity: atelierPrv.isAtelierDark ? 0.55 : 0.72
            }
        }

        NavigationFocusBorder {
            id: navigationFocusBorder
            navigationCtrl: navCtrl
            opacity: backgroundRect.opacity
        }
    }

    contentItem: Loader {
        id: contentLoader

        scale: atelierPrv.isAtelier && root.pressed && root.enabled && !root.isRaisedChecked && !ui.theme.reduceMotion ? 0.965 : 1.0

        Behavior on scale {
            enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
            NumberAnimation {
                duration: atelierPrv.motionFast
                easing.type: Easing.OutCubic
            }
        }

        sourceComponent: {
            if (root.iconCode && root.iconCode !== IconCode.NONE) {
                return iconComponent
            }

            if (root.text) {
                return textComponent
            }

            return null
        }

        Component {
            id: iconComponent

            StyledIconLabel {
                iconCode: root.iconCode
                font.pixelSize: root.iconFontSize
                color: (atelierPrv.isAtelier || root.isJoined) && root.isFilledChecked ? "#FFFFFF" : ui.theme.fontPrimaryColor
            }
        }

        Component {
            id: textComponent

            StyledTextLabel {
                text: root.text
                maximumLineCount: 1
                color: (atelierPrv.isAtelier || root.isJoined) && root.isFilledChecked ? "#FFFFFF" : ui.theme.fontPrimaryColor
            }
        }
    }

    indicator: null
}
