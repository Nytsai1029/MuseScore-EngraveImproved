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
import QtQuick

import Muse.Ui
import Muse.GraphicalEffects

Rectangle {
    id: root

    property Item background: null
    property alias canClose: closeButton.visible

    property alias navigation: navPanel
    property NavigationControl navigationParentControl: null

    property alias accessible: navPanel.accessible

    signal opened()
    signal closed()

    color: atelierPrv.isAtelier ? "transparent" : ui.theme.popupBackgroundColor
    border.width: atelierPrv.isAtelier ? 0 : 1
    border.color: ui.theme.strokeColor

    topLeftRadius: atelierPrv.isAtelier ? 16 : 20
    topRightRadius: atelierPrv.isAtelier ? 16 : 20

    clip: true

    anchors.left: parent.left
    anchors.right: parent.right
    anchors.bottom: parent.bottom

    QtObject {
        id: atelierPrv

        readonly property bool isAtelier: ui.theme.skin === "atelier"
        readonly property bool isAtelierDark: isAtelier && ui.theme.isDark
        readonly property bool isAtelierHighContrast: isAtelier && (ui.theme.isHighContrast || ui.theme.increaseContrast)
        readonly property bool isAtelierTinted: isAtelier && ui.theme.glassAppearance === "tinted"
        readonly property bool isAtelierReduceTransparency: isAtelier && ui.theme.reduceTransparency
        readonly property bool useBlurEffect: (!isAtelier || (!isAtelierHighContrast && !isAtelierReduceTransparency))
                                              && ui.isEffectsAllowed
                                              && root.GraphicsInfo.api !== GraphicsInfo.Software
        readonly property bool hasActiveBlur: useBlurEffect && Boolean(root.background)

        readonly property color atelierTopColor: {
            if (isAtelierHighContrast) {
                return isAtelierDark ? "#000000" : "#FFFFFF"
            }
            if (isAtelierReduceTransparency) {
                return isAtelierDark ? "#282A32" : "#FFFFFF"
            }
            if (hasActiveBlur) {
                if (isAtelierDark) {
                    return Qt.rgba(34 / 255, 37 / 255, 46 / 255, isAtelierTinted ? 0.68 : 0.46)
                }
                return Qt.rgba(1, 1, 1, isAtelierTinted ? 0.74 : 0.56)
            }
            if (isAtelierDark) {
                return Qt.rgba(34 / 255, 37 / 255, 45 / 255, isAtelierTinted ? 0.92 : 0.84)
            }
            return Qt.rgba(1, 1, 1, isAtelierTinted ? 0.92 : 0.86)
        }

        readonly property color atelierBottomColor: {
            if (isAtelierHighContrast) {
                return isAtelierDark ? "#000000" : "#FFFFFF"
            }
            if (isAtelierReduceTransparency) {
                return isAtelierDark ? "#202229" : "#F3F5FA"
            }
            if (hasActiveBlur) {
                if (isAtelierDark) {
                    return Qt.rgba(22 / 255, 24 / 255, 31 / 255, isAtelierTinted ? 0.74 : 0.56)
                }
                return Qt.rgba(244 / 255, 246 / 255, 251 / 255, isAtelierTinted ? 0.66 : 0.46)
            }
            if (isAtelierDark) {
                return Qt.rgba(22 / 255, 24 / 255, 30 / 255, isAtelierTinted ? 0.94 : 0.88)
            }
            return Qt.rgba(244 / 255, 246 / 255, 251 / 255, isAtelierTinted ? 0.90 : 0.82)
        }

        readonly property Gradient atelierGradient: Gradient {
            GradientStop { position: 0.0; color: atelierPrv.atelierTopColor }
            GradientStop { position: 1.0; color: atelierPrv.atelierBottomColor }
        }
    }

    function setContentData(data) {
        if (contentLoader.status === Loader.Ready) {
            contentLoader.item.setData(data)
        }
    }

    function open(navigationCtrl) {
        if (navigationCtrl) {
            root.navigationParentControl = navigationCtrl
        }

        root.visible = true
        root.opened()
    }

    function close() {
        if (!root.canClose) {
            return
        }

        root.visible = false

        if (root.navigationParentControl) {
            root.navigationParentControl.requestActive()
        }

        root.closed()
    }

    property NavigationSection navigationSection: NavigationSection {
        name: root.objectName !== "" ? root.objectName : "PopupPanel"
        type: NavigationSection.Exclusive
        enabled: root.enabled && root.visible
        order: 1

        onActiveChanged: function(active) {
            if (active) {
                root.forceActiveFocus()
            }
        }

        onNavigationEvent: function(event) {
            if (event.type === NavigationEvent.Escape) {
                root.close()
            }
        }
    }

    NavigationPanel {
        id: navPanel
        name: root.objectName || "PopupPanel"

        enabled: root.visible
        section: root.navigationSection
        order: 2

        onActiveChanged: {
            if (navPanel.active) {
                root.forceActiveFocus()
            }
        }
    }

    Loader {
        anchors.fill: parent
        z: -1
        active: root.visible && atelierPrv.hasActiveBlur

        sourceComponent: Item {
            anchors.fill: parent

            // Extend below root by topLeftRadius (clipped by root.clip) so RoundedCornersEffect
            // rounds only the top corners while keeping the bottom edge flush with the window.
            Item {
                x: 0
                y: 0
                width: parent.width
                height: parent.height + (atelierPrv.isAtelier ? root.topLeftRadius : 0)

                layer.enabled: atelierPrv.isAtelier
                layer.effect: RoundedCornersEffect {
                    radius: root.topLeftRadius
                }

                ShaderEffectSource {
                    id: effectSource
                    x: 0
                    y: 0
                    width: parent.width
                    height: root.height
                    sourceItem: root.background
                    live: root.visible && atelierPrv.hasActiveBlur
                    sourceRect: root.parent && root.background
                                ? root.parent.mapToItem(root.background, root.x, root.y, root.width, root.height)
                                : Qt.rect(0, 0, root.width, root.height)
                }

                EffectFastBlur {
                    anchors.fill: effectSource
                    source: effectSource
                    radius: atelierPrv.isAtelier ? 64 : 100
                    transparentBorder: !atelierPrv.isAtelier
                }
            }
        }
    }

    Rectangle {
        anchors.fill: parent

        color: atelierPrv.isAtelier
               ? atelierPrv.atelierTopColor
               : Utils.colorWithAlpha(ui.theme.popupBackgroundColor, 0.75)
        gradient: atelierPrv.isAtelier ? atelierPrv.atelierGradient : null
        border.width: atelierPrv.isAtelierHighContrast ? 1.5 : 1
        border.color: {
            if (!atelierPrv.isAtelier) {
                return ui.theme.strokeColor
            }
            if (atelierPrv.isAtelierHighContrast) {
                return atelierPrv.isAtelierDark ? "#FFFFFF" : "#000000"
            }
            return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.14) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.10)
        }

        topLeftRadius: root.topLeftRadius
        topRightRadius: root.topRightRadius

        // Subtle luminous top glass sheen
        Rectangle {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 1
            height: 36
            visible: atelierPrv.isAtelier && !atelierPrv.isAtelierHighContrast && !atelierPrv.isAtelierReduceTransparency
            topLeftRadius: Math.max(0, root.topLeftRadius - 1)
            topRightRadius: Math.max(0, root.topRightRadius - 1)
            gradient: Gradient {
                GradientStop {
                    position: 0.0
                    color: atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.10) : Qt.rgba(1, 1, 1, 0.36)
                }
                GradientStop {
                    position: 1.0
                    color: "transparent"
                }
            }
        }

        // Delicate concentric inner specular rim along top & sides
        Rectangle {
            x: 1
            y: 1
            width: Math.max(0, parent.width - 2)
            height: parent.height + root.topLeftRadius
            visible: atelierPrv.isAtelier && !atelierPrv.isAtelierHighContrast
            color: "transparent"
            topLeftRadius: Math.max(0, root.topLeftRadius - 1)
            topRightRadius: Math.max(0, root.topRightRadius - 1)
            border.width: 1
            border.color: atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.22) : Qt.rgba(1, 1, 1, 0.78)
        }
    }

    FlatButton {
        id: closeButton

        anchors.top: parent.top
        anchors.topMargin: 20
        anchors.right: parent.right
        anchors.rightMargin: 20

        icon: IconCode.CLOSE_X_ROUNDED
        transparent: true

        navigation.name: "CloseButton"
        navigation.panel: navPanel
        navigation.column: 1
        navigation.accessible.name: qsTrc("global", "Close")

        onClicked: {
            root.close()
        }
    }
}
