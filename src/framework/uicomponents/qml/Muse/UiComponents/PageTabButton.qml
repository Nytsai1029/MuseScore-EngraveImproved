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

    property Component iconComponent: null
    property string title: ""
    property bool iconOnly: false

    property int orientation: Qt.Vertical
    readonly property bool isVertical: orientation === Qt.Vertical

    //! NOTE: a segment of a segmented control: the selected button is filled instead of underlined,
    //! and the track behind the buttons is drawn by the owner
    property bool segmented: false

    property font normalStateFont: ui.theme.largeBodyFont
    property font selectedStateFont: ui.theme.largeBodyBoldFont

    property alias navigation: navCtrl

    height: isVertical ? 36 : 44

    spacing: 30
    leftPadding: 0
    rightPadding: 0

    onToggled: {
        navigation.requestActiveByInteraction()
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
        name: root.objectName
        enabled: root.enabled && root.visible

        accessible.role: MUAccessible.RadioButton
        accessible.name: root.title
        accessible.checked: root.checked

        onActiveChanged: {
            if (navCtrl.active) {
                root.forceActiveFocus()
            }
        }

        onTriggered: root.toggled()
    }

    background: Rectangle {
        id: backgroundRect
        anchors.fill: parent

        color: {
            if (!atelierPrv.isAtelier) {
                return root.segmented ? "transparent" : ui.theme.backgroundPrimaryColor
            }
            if (root.checked) {
                if (root.segmented) {
                    if (atelierPrv.isAtelierHighContrast) {
                        return atelierPrv.isAtelierDark ? "#2E323D" : "#FFFFFF"
                    }
                    return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.18) : Qt.rgba(1, 1, 1, 0.94)
                }
                return ui.colorWithAlphaF(ui.theme.accentColor, ui.theme.accentOpacityNormal)
            }
            if (root.pressed) {
                if (atelierPrv.isAtelierHighContrast) {
                    return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.34) : Qt.rgba(0, 0, 0, 0.24)
                }
                return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.18) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.13)
            }
            if (root.hovered) {
                if (atelierPrv.isAtelierHighContrast) {
                    return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.24) : Qt.rgba(0, 0, 0, 0.16)
                }
                return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.12) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.085)
            }
            return "transparent"
        }

        Behavior on color {
            enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
            ColorAnimation {
                duration: atelierPrv.motionFast
                easing.type: Easing.OutCubic
            }
        }

        opacity: atelierPrv.isAtelier ? 1.0 : ui.theme.buttonOpacityNormal
        radius: atelierPrv.isAtelier || root.segmented ? ui.theme.controlRadius : 0

        border.color: {
            if (navCtrl.highlight) {
                return atelierPrv.isAtelier
                       ? ui.colorWithAlphaF(ui.theme.accentColor, atelierPrv.isAtelierHighContrast ? 1.0 : (atelierPrv.isAtelierDark ? 0.65 : 0.55))
                       : ui.theme.fontPrimaryColor
            }
            if (atelierPrv.isAtelier && root.checked && root.segmented) {
                if (atelierPrv.isAtelierHighContrast) {
                    return atelierPrv.isAtelierDark ? "#FFFFFF" : "#000000"
                }
                return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.22) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.08)
            }
            return ui.theme.strokeColor
        }
        border.width: navCtrl.highlight
                      ? (atelierPrv.isAtelierHighContrast ? 2.5 : ui.theme.navCtrlBorderWidth)
                      : (atelierPrv.isAtelier && root.checked && root.segmented ? 1 : ui.theme.borderWidth)

        Rectangle {
            id: line
            color: ui.theme.accentColor
            visible: false
            anchors.margins: backgroundRect.border.width

            states: [
                State {
                    name: "vertical"
                    when: root.isVertical

                    AnchorChanges {
                        target: line
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                    }

                    PropertyChanges {
                        target: line
                        height: 2
                    }
                },

                State {
                    name: "horizontal"
                    when: !root.isVertical

                    AnchorChanges {
                        target: line
                        anchors.top: parent.top
                        anchors.left: parent.left
                        anchors.bottom: parent.bottom
                    }

                    PropertyChanges {
                        target: line
                        width: 2
                    }
                }
            ]
        }
    }

    contentItem: Item {
        anchors.fill: parent
        anchors.leftMargin: root.leftPadding
        anchors.rightMargin: root.rightPadding
        anchors.bottomMargin: root.isVertical && !atelierPrv.isAtelier ? 2 : 0

        implicitWidth: root.leftPadding + contentRow.implicitWidth + root.rightPadding
        implicitHeight: contentRow.implicitHeight

        TextMetrics {
            id: textMetricsNormal
            font: root.normalStateFont
            text: root.title
        }

        TextMetrics {
            id: textMetricsSelected
            font: root.selectedStateFont
            text: root.title
        }

        Row {
            id: contentRow
            anchors.fill: parent
            spacing: root.spacing

            Loader {
                anchors.verticalCenter: parent.verticalCenter
                sourceComponent: root.iconComponent
                visible: Boolean(root.iconComponent)
            }

            StyledTextLabel {
                id: textLabel
                anchors.verticalCenter: parent.verticalCenter

                horizontalAlignment: root.isVertical ? Text.AlignHCenter : Text.AlignLeft
                font: root.checked ? root.selectedStateFont : root.normalStateFont
                text: root.title
                width: Math.max(textMetricsNormal.advanceWidth, textMetricsSelected.advanceWidth)

                visible: !root.iconOnly
            }
        }
    }

    indicator: Item {}

    states: [
        State {
            name: "HOVERED"
            when: !atelierPrv.isAtelier && root.hovered && !root.checked && !root.pressed

            PropertyChanges {
                target: backgroundRect
                color: ui.theme.buttonColor
                opacity: ui.theme.buttonOpacityHover
            }
        },

        State {
            name: "PRESSED"
            when: !atelierPrv.isAtelier && root.pressed && !root.checked

            PropertyChanges {
                target: backgroundRect
                color: ui.theme.buttonColor
                opacity: ui.theme.buttonOpacityHit
            }
        },

        State {
            name: "SELECTED"
            when: !atelierPrv.isAtelier && root.checked

            PropertyChanges {
                target: backgroundRect
                color: (root.segmented && ui.theme.projectTabColor.valid) ? ui.theme.projectTabColor
                                                                          : Utils.colorWithAlpha(ui.theme.accentColor, 0.1)
                opacity: 1.0
            }

            PropertyChanges {
                target: line
                visible: !root.segmented
            }

            PropertyChanges {
                target: textLabel
                font: root.selectedStateFont
            }
        }
    ]
}
