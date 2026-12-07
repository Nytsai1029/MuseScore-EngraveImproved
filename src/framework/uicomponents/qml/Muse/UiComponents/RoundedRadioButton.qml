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

    default property Component contentComponent

    property alias navigation: keynavCtrl

    ButtonGroup.group: ListView.view && ListView.view instanceof RadioButtonGroup ? ListView.view.radioButtonGroup : null

    implicitWidth: leftPadding + implicitIndicatorWidth + (implicitIndicatorWidth > 0 && implicitContentWidth > 0 ? spacing : 0) + implicitContentWidth + rightPadding
    implicitHeight: topPadding + Math.max(implicitIndicatorHeight, implicitContentHeight) + bottomPadding

    spacing: atelierPrv.isAtelier ? 8 : 6
    padding: 0

    font: ui.theme.bodyFont

    hoverEnabled: root.enabled

    opacity: root.enabled ? 1.0 : ui.theme.itemOpacityDisabled

    onToggled: {
        navigation.requestActiveByInteraction()
    }

    QtObject {
        id: atelierPrv

        readonly property bool isAtelier: ui.theme.skin === "atelier"
        readonly property bool isAtelierDark: isAtelier && ui.theme.isDark
        readonly property bool isAtelierHighContrast: isAtelier && (ui.theme.isHighContrast || ui.theme.increaseContrast)
        readonly property bool isAtelierReduceTransparency: isAtelier && ui.theme.reduceTransparency
        readonly property int motionFast: isAtelier && !ui.theme.reduceMotion ? 110 : 0
    }

    NavigationControl {
        id: keynavCtrl
        name: root.objectName != "" ? root.objectName : "RoundedRadioButton"
        enabled: root.enabled && root.visible

        accessible.role: MUAccessible.RadioButton
        accessible.name: Boolean(contentLoader.item) ? contentLoader.item.accessibleName : ""
        accessible.checked: root.checked

        onActiveChanged: {
            if (keynavCtrl.active) {
                root.forceActiveFocus()
            }
        }

        onTriggered: root.toggled()
    }

    contentItem: Item {
        anchors.fill: parent
        anchors.leftMargin: root.indicator.width + root.spacing + root.leftPadding

        implicitWidth: contentLoader.implicitWidth
        implicitHeight: contentLoader.implicitHeight

        Loader {
            id: contentLoader

            anchors.fill: parent

            sourceComponent: Boolean(root.contentComponent) ? root.contentComponent : textLabel

            Component {
                id: textLabel

                StyledTextLabel {
                    property string accessibleName: text

                    text: root.text
                    font: root.font
                    horizontalAlignment: Qt.AlignLeft
                    wrapMode: Text.WordWrap
                }
            }
        }
    }

    indicator: Item {
        x: root.leftPadding
        y: Boolean(parent) ? parent.height / 2 - height / 2 : 0

        implicitWidth: atelierPrv.isAtelier ? 16 : 20
        implicitHeight: implicitWidth

        Rectangle {
            id: backgroundRect
            anchors.centerIn: parent
            width: 2 * radius
            height: width
            radius: atelierPrv.isAtelier ? 8 : 10

            property real borderColorOpacity: ui.theme.buttonOpacityNormal

            scale: atelierPrv.isAtelier && root.pressed && root.enabled && !ui.theme.reduceMotion ? 0.93 : 1.0

            Behavior on scale {
                enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
                NumberAnimation {
                    duration: atelierPrv.motionFast
                    easing.type: Easing.OutCubic
                }
            }

            NavigationFocusBorder { navigationCtrl: keynavCtrl }

            color: {
                if (!atelierPrv.isAtelier) {
                    return ui.theme.textFieldColor
                }
                if (root.checked) {
                    if (root.pressed) {
                        return Qt.darker(ui.theme.accentColor, 1.12)
                    }
                    return root.hovered ? Qt.lighter(ui.theme.accentColor, 1.06) : ui.theme.accentColor
                }
                if (atelierPrv.isAtelierHighContrast || atelierPrv.isAtelierReduceTransparency) {
                    return ui.theme.textFieldColor
                }
                if (root.pressed) {
                    return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.16) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.10)
                }
                if (root.hovered) {
                    return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.11) : Qt.rgba(1, 1, 1, 0.92)
                }
                return atelierPrv.isAtelierDark ? Qt.rgba(12 / 255, 13 / 255, 17 / 255, 0.46) : Qt.rgba(1, 1, 1, 0.78)
            }

            Behavior on color {
                enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
                ColorAnimation {
                    duration: atelierPrv.motionFast
                    easing.type: Easing.OutCubic
                }
            }

            border.color: {
                if (!atelierPrv.isAtelier) {
                    return Utils.colorWithAlpha(ui.theme.fontPrimaryColor, borderColorOpacity)
                }
                if (atelierPrv.isAtelierHighContrast) {
                    return atelierPrv.isAtelierDark ? "#FFFFFF" : "#000000"
                }
                if (root.checked) {
                    return Qt.rgba(1, 1, 1, atelierPrv.isAtelierDark ? 0.22 : 0.28)
                }
                if (root.hovered) {
                    return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.34) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.32)
                }
                return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.22) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.22)
            }

            Behavior on border.color {
                enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
                ColorAnimation { duration: atelierPrv.motionFast }
            }

            border.width: 1

            Rectangle {
                anchors.fill: parent
                radius: parent.radius
                visible: atelierPrv.isAtelier && root.checked && !atelierPrv.isAtelierHighContrast

                gradient: Gradient {
                    GradientStop {
                        position: 0.0
                        color: ui.colorWithAlphaF(Qt.lighter(ui.theme.accentColor, atelierPrv.isAtelierDark ? 1.05 : 1.12),
                                                  atelierPrv.isAtelierDark ? 0.94 : 0.95)
                    }
                    GradientStop {
                        position: 1.0
                        color: ui.colorWithAlphaF(Qt.darker(ui.theme.accentColor, atelierPrv.isAtelierDark ? 1.20 : 1.10),
                                                  atelierPrv.isAtelierDark ? 0.90 : 0.92)
                    }
                }
            }
        }

        Rectangle {
            id: highlightRect
            anchors.centerIn: parent
            width: 2 * radius
            height: width
            radius: atelierPrv.isAtelier ? 3 : 5

            color: atelierPrv.isAtelier
                   ? (atelierPrv.isAtelierHighContrast && atelierPrv.isAtelierDark ? "#000000" : "#FFFFFF")
                   : ui.theme.accentColor
            scale: atelierPrv.isAtelier ? (root.checked ? 1.0 : 0.0) : 1.0
            visible: atelierPrv.isAtelier ? scale > 0.01 : root.checked

            Behavior on scale {
                enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
                NumberAnimation {
                    duration: atelierPrv.motionFast
                    easing.type: Easing.OutCubic
                }
            }
        }
    }

    background: Item { }

    states: [
        State {
            name: "PRESSED"
            when: !atelierPrv.isAtelier && root.pressed

            PropertyChanges {
                target: backgroundRect
                borderColorOpacity: ui.theme.buttonOpacityHit
            }

            PropertyChanges {
                target: highlightRect
                visible: true
            }
        },

        State {
            name: "SELECTED"
            when: !atelierPrv.isAtelier && root.checked && !root.hovered

            PropertyChanges {
                target: backgroundRect
                borderColorOpacity: ui.theme.buttonOpacityNormal
            }

            PropertyChanges {
                target: highlightRect
                visible: true
            }
        },

        State {
            name: "HOVERED"
            when: !atelierPrv.isAtelier && root.hovered && !root.checked && !root.pressed

            PropertyChanges {
                target: backgroundRect
                borderColorOpacity: ui.theme.buttonOpacityHover
            }
        },

        State {
            name: "SELECTED_HOVERED"
            when: !atelierPrv.isAtelier && root.hovered && root.checked

            PropertyChanges {
                target: backgroundRect
                borderColorOpacity: ui.theme.buttonOpacityHover
            }

            PropertyChanges {
                target: highlightRect
                visible: true
            }
        }
    ]
}
