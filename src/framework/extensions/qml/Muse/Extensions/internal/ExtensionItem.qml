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
import QtQuick.Window 2.15

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import Muse.GraphicalEffects 1.0

Item {
    id: root

    property alias name: nameLabel.text
    property alias thumbnailUrl: thumbnailImage.source
    property bool selected: false

    readonly property bool isAtelier: ui.theme.skin === "atelier"
    readonly property bool isDark: ui.theme.isDark
    readonly property bool highContrastEffective: ui.theme.isHighContrast || ui.theme.increaseContrast
    readonly property bool reduceMotion: ui.theme.reduceMotion
    readonly property color atelierCardSurface: ui.theme.isHighContrast
                                                ? (isDark ? "#0A0B0E" : "#FFFFFF")
                                                : (isDark ? "#22242A" : "#FFFFFF")
    readonly property color atelierCardBorder: highContrastEffective
                                               ? (isDark ? "#FFFFFF" : "#000000")
                                               : (isDark ? Qt.rgba(1, 1, 1, 0.10) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.08))
    readonly property color atelierCardHoverBorder: highContrastEffective
                                                    ? (isDark ? "#FFFFFF" : "#000000")
                                                    : (isDark ? Qt.rgba(1, 1, 1, 0.20) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.16))

    signal clicked()

    property NavigationControl navigation: NavigationControl {
        accessible.role: MUAccessible.ListItem
        accessible.name: root.name
        enabled: root.enabled && root.visible

        onActiveChanged: function(active) {
            if (active) {
                root.forceActiveFocus()
            }
        }

        onTriggered: root.clicked()
    }

    StyledRectangularShadow {
        anchors.fill: atelierCard
        visible: root.isAtelier && ui.isEffectsAllowed && GraphicsInfo.api !== GraphicsInfo.Software && !root.highContrastEffective
        radius: atelierCard.radius
        blur: mouseArea.containsMouse ? 14 : 10
        offset: Qt.vector2d(0, mouseArea.containsMouse ? 4 : 2)
        color: Qt.rgba(0, 0, 0, root.isDark ? 0.34 : 0.08)
    }

    Rectangle {
        id: atelierCard

        anchors.fill: parent
        visible: root.isAtelier
        radius: 14
        color: root.atelierCardSurface
        border.width: root.selected ? 2 : 1
        border.color: root.selected
                      ? ui.theme.accentColor
                      : (mouseArea.containsMouse ? root.atelierCardHoverBorder : root.atelierCardBorder)

        Behavior on border.color {
            enabled: !root.reduceMotion
            ColorAnimation { duration: 110 }
        }
    }

    Item {
        id: thumbnail

        anchors.top: parent.top
        anchors.topMargin: root.isAtelier ? 8 : 0
        anchors.left: parent.left
        anchors.leftMargin: root.isAtelier ? 8 : 0
        anchors.right: parent.right
        anchors.rightMargin: root.isAtelier ? 8 : 0
        height: root.isAtelier ? 142 : 144

        property real radius: root.isAtelier ? 8 : 10

        Image {
            id: thumbnailImage

            anchors.fill: parent

            fillMode: Image.PreserveAspectCrop

            sourceSize: Qt.size(width * Screen.devicePixelRatio, height * Screen.devicePixelRatio)

            layer.enabled: ui.isEffectsAllowed && GraphicsInfo.api !== GraphicsInfo.Software
            layer.effect: RoundedCornersEffect {
                radius: thumbnail.radius
            }
        }

        Rectangle {
            id: selectionBorder

            readonly property real padding: 2 // add some padding between image and border, to make border better distinguishable

            anchors.fill: parent
            anchors.margins: -border.width - padding

            visible: !root.isAtelier && root.selected

            color: "transparent"

            border.color: ui.theme.fontPrimaryColor
            border.width: 2
            radius: thumbnail.radius - anchors.margins
        }

        NavigationFocusBorder {
            navigationCtrl: root.navigation

            padding: 2
        }
    }

    StyledTextLabel {
        id: nameLabel

        anchors.top: thumbnail.bottom
        anchors.topMargin: root.isAtelier ? 12 : 16
        anchors.left: parent.left
        anchors.leftMargin: root.isAtelier ? 12 : 0
        anchors.right: parent.right
        anchors.rightMargin: root.isAtelier ? 12 : 0

        font: root.isAtelier
              ? Qt.font({ family: ui.theme.bodyFont.family, pixelSize: 13, weight: Font.DemiBold })
              : ui.theme.bodyFont
        color: root.isAtelier
               ? (root.isDark ? Qt.rgba(248 / 255, 249 / 255, 252 / 255, 0.94)
                              : Qt.rgba(18 / 255, 20 / 255, 26 / 255, 0.90))
               : ui.theme.fontPrimaryColor
        horizontalAlignment: root.isAtelier ? Text.AlignLeft : Text.AlignHCenter
    }

    states: [
        State {
            name: "HOVERED"
            when: !root.isAtelier && mouseArea.containsMouse && !mouseArea.pressed

            PropertyChanges {
                target: thumbnail
                opacity: 0.7
            }
        },

        State {
            name: "PRESSED"
            when: !root.isAtelier && mouseArea.pressed

            PropertyChanges {
                target: thumbnail
                opacity: 0.5
            }
        }
    ]

    MouseArea {
        id: mouseArea
        anchors.fill: parent

        enabled: root.enabled
        hoverEnabled: true

        onClicked: {
            root.clicked()
        }
    }
}
