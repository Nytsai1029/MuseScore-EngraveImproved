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

ScrollBar {
    id: root

    property alias color: handle.color
    property alias border: handle.border

    property real thickness: ui.theme.skin === "atelier" ? 6 : 8
    property real minimumSizeInPixels: 30

    readonly property bool isVertical: orientation === Qt.Vertical
    readonly property bool isScrollbarNeeded: size > 0.0 && size < 1.0

    visible: isScrollbarNeeded
    padding: ui.theme.skin === "atelier" ? 3 : 4
    minimumSize: minimumSizeInPixels / (isVertical ? height : width)

    contentItem: Rectangle {
        id: handle

        readonly property bool isAtelier: ui.theme.skin === "atelier"
        readonly property bool isAtelierDark: isAtelier && ui.theme.isDark
        readonly property bool isAtelierHighContrast: isAtelier && (ui.theme.isHighContrast || ui.theme.increaseContrast)

        implicitWidth: root.thickness
        implicitHeight: root.thickness

        radius: root.thickness / 2
        color: {
            if (!isAtelier) {
                return ui.theme.fontPrimaryColor
            }
            if (isAtelierHighContrast) {
                return isAtelierDark ? "#FFFFFF" : "#000000"
            }
            return isAtelierDark ? "#FFFFFF" : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 1.0)
        }
        opacity: 0.0
        visible: false

        property bool forcedActive: false

        states: [
            State {
                name: "active"
                when: root.policy === ScrollBar.AlwaysOn || (root.active && root.isScrollbarNeeded) || handle.forcedActive

                PropertyChanges {
                    target: handle
                    visible: true
                    opacity: handle.isAtelier
                             ? (root.pressed ? 0.58 : (root.hovered ? 0.42 : 0.28))
                             : (root.pressed ? 0.7 : 0.3)
                }
            }
        ]

        transitions: Transition {
            from: "active"

            SequentialAnimation {
                PauseAnimation { duration: handle.isAtelier && ui.theme.reduceMotion ? 0 : 200 }

                NumberAnimation {
                    target: handle
                    property: "opacity"
                    duration: handle.isAtelier && ui.theme.reduceMotion ? 0 : 100
                    to: 0.0
                }

                PropertyAction {
                    target: handle
                    property: "visible"
                }
            }
        }
    }

    function activate() {
        handle.forcedActive = true
        Qt.callLater(function() {
            handle.forcedActive = false
        })
    }
}
