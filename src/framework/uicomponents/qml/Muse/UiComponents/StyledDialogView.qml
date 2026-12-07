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

import Muse.Ui 1.0
import Muse.UiComponents 1.0

DialogView {
    id: root

    default property alias contentData: contentBody.data

    property alias background: contentBackground

    property alias width: rootContainer.width
    property alias height: rootContainer.height

    property int margins: 0

    property alias navigationSection: navSec

    property bool closeOnEscape : true

    property bool showChromeTitle: root.chromeMode === DialogView.Standard

    contentWidth: 240
    contentHeight: contentBody.childrenRect.height

    onOpened: {
        navSec.requestActive()
        root.navigationActivateRequested()
        accessibilityActiveTimer.start()
    }

    signal navigationActivateRequested()
    signal accessibilityActivateRequested()

    property Timer accessibilityActiveTimer: Timer {
        interval: 500
        repeat: false

        onTriggered: {
            root.accessibilityActivateRequested()
        }
    }

    contentItem: FocusScope {
        id: rootContainer
        width: implicitWidth
        height: implicitHeight

        implicitWidth: contentBody.implicitWidth + root.margins * 2 + framelessShadowPadding * 2
        implicitHeight: contentBody.implicitHeight + integratedHeaderHeight + root.margins * 2 + framelessShadowPadding * 2

        //! NOTE: must to be inside QQuickItem to define a window by parent
        NavigationSection {
            id: navSec
            name: root.objectName !== "" ? root.objectName : "StyledDialogView"
            type: NavigationSection.Exclusive
            enabled: root.isOpened
            order: 1

            onActiveChanged: {
                if (navSec.active) {
                    rootContainer.forceActiveFocus()
                }
            }

            onNavigationEvent: function(event) {
                if (event.type === NavigationEvent.Escape && root.closeOnEscape) {
                    root.close()
                }
            }
        }

        readonly property bool isAtelier: ui.theme.skin === "atelier"
        readonly property bool isAtelierDark: isAtelier && ui.theme.isDark
        readonly property bool isAtelierHighContrast: isAtelier && (ui.theme.isHighContrast || ui.theme.increaseContrast)
        readonly property bool isAtelierTinted: isAtelier && ui.theme.glassAppearance === "tinted"
        readonly property bool isAtelierReduceTransparency: isAtelier && ui.theme.reduceTransparency
        readonly property bool isNativeGlassBacking: isAtelier
                                                     && root.nativeGlassActive
                                                     && !isAtelierHighContrast
                                                     && !isAtelierReduceTransparency
        readonly property bool isCustomChrome: root.chromeMode === DialogView.Custom
        readonly property bool showIntegratedHeader: isAtelier
                                                     && root.titleBarMerged
                                                     && !root.frameless
                                                     && root.chromeMode === DialogView.Standard
        readonly property int integratedHeaderHeight: showIntegratedHeader ? root.chromeTitleBarHeight : 0
        readonly property int framelessShadowPadding: (isAtelier && root.frameless) ? 16 : 0

        readonly property color atelierGlassTopColor: isAtelierDark
                                                      ? Qt.rgba(24 / 255, 25 / 255, 31 / 255, isAtelierTinted ? 0.84 : 0.68)
                                                      : Qt.rgba(248 / 255, 249 / 255, 253 / 255, isAtelierTinted ? 0.82 : 0.66)
        readonly property color atelierGlassBottomColor: isAtelierDark
                                                         ? Qt.rgba(20 / 255, 21 / 255, 27 / 255, isAtelierTinted ? 0.90 : 0.74)
                                                         : Qt.rgba(240 / 255, 243 / 255, 250 / 255, isAtelierTinted ? 0.88 : 0.72)

        readonly property Gradient atelierGlassGradient: Gradient {
            GradientStop { position: 0.0; color: rootContainer.atelierGlassTopColor }
            GradientStop { position: 1.0; color: rootContainer.atelierGlassBottomColor }
        }

        StyledRectangularShadow {
            anchors.fill: contentBackground
            visible: root.frameless
                     && (!rootContainer.isAtelier || !rootContainer.isAtelierHighContrast)
                     && ui.isEffectsAllowed
                     && GraphicsInfo.api !== GraphicsInfo.Software
            blur: rootContainer.isAtelier ? 22 : 10
            offset.y: rootContainer.isAtelier ? 6 : 2
            color: rootContainer.isAtelier
                   ? (rootContainer.isAtelierDark ? Qt.rgba(0, 0, 0, 0.56) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.18))
                   : Qt.rgba(0.0, 0.0, 0.0, 0.25)
            radius: contentBackground.radius
        }

        Rectangle {
            id: contentBackground
            anchors.fill: parent
            anchors.margins: rootContainer.framelessShadowPadding

            color: {
                if (!rootContainer.isAtelier) {
                    return ui.theme.backgroundPrimaryColor
                }
                if (rootContainer.isAtelierHighContrast) {
                    return rootContainer.isAtelierDark ? "#000000" : "#FFFFFF"
                }
                if (rootContainer.isNativeGlassBacking) {
                    return rootContainer.isCustomChrome ? "transparent" : rootContainer.atelierGlassTopColor
                }
                return rootContainer.isAtelierDark ? "#18191D" : "#F5F6F9"
            }
            gradient: (rootContainer.isNativeGlassBacking && !rootContainer.isCustomChrome)
                      ? rootContainer.atelierGlassGradient
                      : null
            radius: root.frameless ? (rootContainer.isAtelier ? 16 : 4) : 0
            border.width: root.frameless ? (rootContainer.isAtelierHighContrast ? 1.5 : 1) : 0
            border.color: {
                if (!rootContainer.isAtelier || !root.frameless) {
                    return ui.theme.strokeColor
                }
                if (rootContainer.isAtelierHighContrast) {
                    return rootContainer.isAtelierDark ? "#FFFFFF" : "#000000"
                }
                return rootContainer.isAtelierDark ? Qt.rgba(0, 0, 0, 0.56) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.14)
            }

            // Top 1px specular rim for Standard & Alert native glass shells
            Rectangle {
                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right
                height: 1
                visible: rootContainer.isNativeGlassBacking && !rootContainer.isCustomChrome && !root.frameless
                color: rootContainer.isAtelierDark ? Qt.rgba(1, 1, 1, 0.24) : Qt.rgba(1, 1, 1, 0.92)
            }

            // Concentric 1px inner specular border for frameless Atelier dialogs (Win/Linux fallback)
            Rectangle {
                anchors.fill: parent
                anchors.margins: 1
                visible: rootContainer.isAtelier && root.frameless && !rootContainer.isAtelierHighContrast
                color: "transparent"
                radius: Math.max(0, contentBackground.radius - 1)
                border.width: 1
                border.color: rootContainer.isAtelierDark ? Qt.rgba(1, 1, 1, 0.24) : Qt.rgba(1, 1, 1, 0.92)
            }
        }

        // Unified Atelier header (non-interactive so y = 0..chromeTitleBarHeight stays native macOS drag space)
        Item {
            id: integratedHeader
            anchors.top: contentBackground.top
            anchors.left: contentBackground.left
            anchors.right: contentBackground.right
            height: rootContainer.integratedHeaderHeight
            visible: rootContainer.showIntegratedHeader

            readonly property int sideInset: Math.max(Math.max(root.titleBarLeftInset, root.titleBarRightInset) + 12, 16)

            StyledTextLabel {
                id: integratedTitleLabel
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: integratedHeader.sideInset
                anchors.rightMargin: integratedHeader.sideInset

                visible: root.showChromeTitle && Boolean(root.title) && !root.usingFallbackTitle
                text: root.title
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight

                font.family: ui.theme.bodyFont.family
                font.pixelSize: 14
                font.weight: Font.DemiBold
                color: rootContainer.isAtelierHighContrast
                       ? (rootContainer.isAtelierDark ? "#FFFFFF" : "#000000")
                       : (rootContainer.isAtelierDark
                          ? Qt.rgba(248 / 255, 249 / 255, 252 / 255, 0.94)
                          : Qt.rgba(18 / 255, 20 / 255, 26 / 255, 0.90))
            }

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 1
                visible: integratedTitleLabel.visible
                color: rootContainer.isAtelierHighContrast
                       ? (rootContainer.isAtelierDark ? Qt.rgba(1, 1, 1, 0.45) : Qt.rgba(0, 0, 0, 0.35))
                       : (rootContainer.isAtelierDark
                          ? Qt.rgba(1, 1, 1, 0.09)
                          : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.08))
            }
        }

        Item {
            id: contentBody
            anchors.fill: contentBackground
            anchors.topMargin: rootContainer.integratedHeaderHeight + root.margins
            anchors.leftMargin: root.margins
            anchors.rightMargin: root.margins
            anchors.bottomMargin: root.margins

            implicitWidth: root.contentWidth
            implicitHeight: root.contentHeight
        }
    }
}
