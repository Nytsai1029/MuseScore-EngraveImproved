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

FocusableControl {
    id: root

    property string hint

    property bool isSelected: false
    property bool useCustomStates: false
    // HACK: Workaround debug assert failure "coreIndex >= 0" (https://bugreports.qt.io/browse/QTBUG-124476)
    //property alias radius: background.radius
    property double radius: ui.theme.skin === "atelier" ? 8 : 0
    background.radius: radius

    property color normalColor: "transparent"
    property color hoverHitColor: ui.theme.buttonColor
    property color selectedColor: ui.theme.accentColor

    signal clicked(var mouse)
    signal doubleClicked(var mouse)
    signal hovered(var isHovered, real mouseX, real mouseY)
    signal removeSelectionRequested()

    function scrollIntoView() {
        if (!ListView.view) {
            return
        }

        ListView.view.positionViewAtIndex(index, ListView.Contain)
    }

    implicitHeight: 30
    implicitWidth: Boolean(ListView.view) ? ListView.view.width : 30

    navigation.accessible.role: MUAccessible.ListItem
    navigation.accessible.selected: isSelected

    background.color: normalColor
    background.opacity: root.enabled ? 1 : ui.theme.itemOpacityDisabled

    focusBorder.drawOutsideParent: false

    mouseArea.enabled: root.visible && root.enabled
    mouseArea.hoverEnabled: true
    mouseArea.onHoveredChanged: root.hovered(mouseArea.containsMouse, mouseArea.mouseX, mouseArea.mouseY)

    mouseArea.onClicked: function(mouse) {
        navigation.requestActiveByInteraction()

        root.clicked(mouse)
    }
    mouseArea.onDoubleClicked: function(mouse) { root.doubleClicked(mouse) }

    mouseArea.onContainsMouseChanged: {
        if (!Boolean(root.hint)) {
            return
        }

        if (mouseArea.containsMouse) {
            ui.tooltip.show(root, root.hint)
        } else {
            ui.tooltip.hide(root)
        }
    }

    mouseArea.onPressed: {
        ui.tooltip.hide(root, true)
    }

    onNavigationTriggered: root.clicked(null)

    Keys.onShortcutOverride: function(event) {
        switch (event.key) {
        case Qt.Key_Backspace:
        case Qt.Key_Delete:
            event.accepted = true
            root.removeSelectionRequested()
            break
        default:
            break
        }
    }

    QtObject {
        id: atelierPrv

        readonly property bool isAtelier: ui.theme.skin === "atelier"
        readonly property bool isAtelierDark: isAtelier && ui.theme.isDark
        readonly property bool isAtelierHighContrast: isAtelier && (ui.theme.isHighContrast || ui.theme.increaseContrast)
        readonly property bool useAtelierDefaultHover: isAtelier && Qt.colorEqual(root.hoverHitColor, ui.theme.buttonColor)
        readonly property color atelierHoverColor: {
            if (useAtelierDefaultHover) {
                if (isAtelierHighContrast) {
                    return isAtelierDark ? Qt.rgba(1, 1, 1, 0.22) : Qt.rgba(0, 0, 0, 0.14)
                }
                return isAtelierDark ? Qt.rgba(1, 1, 1, 0.10) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.065)
            }
            return ui.colorWithAlphaF(root.hoverHitColor, ui.theme.buttonOpacityHover)
        }
        readonly property color atelierPressedColor: {
            if (useAtelierDefaultHover) {
                if (isAtelierHighContrast) {
                    return isAtelierDark ? Qt.rgba(1, 1, 1, 0.32) : Qt.rgba(0, 0, 0, 0.22)
                }
                return isAtelierDark ? Qt.rgba(1, 1, 1, 0.16) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.11)
            }
            return ui.colorWithAlphaF(root.hoverHitColor, ui.theme.buttonOpacityHit)
        }
    }

    states: [
        State {
            name: "HOVERED"
            when: !root.useCustomStates && mouseArea.containsMouse && !mouseArea.pressed && !root.isSelected

            PropertyChanges {
                target: root.background
                opacity: atelierPrv.isAtelier ? (root.enabled ? 1.0 : ui.theme.itemOpacityDisabled) : ui.theme.buttonOpacityHover
                color: atelierPrv.isAtelier ? atelierPrv.atelierHoverColor : root.hoverHitColor
            }
        },

        State {
            name: "PRESSED"
            when: !root.useCustomStates && mouseArea.pressed && !root.isSelected

            PropertyChanges {
                target: root.background
                opacity: atelierPrv.isAtelier ? (root.enabled ? 1.0 : ui.theme.itemOpacityDisabled) : ui.theme.buttonOpacityHit
                color: atelierPrv.isAtelier ? atelierPrv.atelierPressedColor : root.hoverHitColor
            }
        },

        State {
            name: "SELECTED"
            when: !root.useCustomStates && !mouseArea.containsMouse && !mouseArea.pressed && root.isSelected

            PropertyChanges {
                target: root.background
                opacity: atelierPrv.isAtelier ? (root.enabled ? 1.0 : ui.theme.itemOpacityDisabled) : ui.theme.accentOpacityNormal
                color: atelierPrv.isAtelier ? ui.colorWithAlphaF(root.selectedColor, ui.theme.accentOpacityNormal) : ui.theme.accentColor
            }
        },

        State {
            name: "SELECTED_HOVERED"
            when: !root.useCustomStates && mouseArea.containsMouse && !mouseArea.pressed && root.isSelected

            PropertyChanges {
                target: root.background
                opacity: atelierPrv.isAtelier ? (root.enabled ? 1.0 : ui.theme.itemOpacityDisabled) : ui.theme.accentOpacityHover
                color: atelierPrv.isAtelier ? ui.colorWithAlphaF(root.selectedColor, ui.theme.accentOpacityHover) : ui.theme.accentColor
            }
        },

        State {
            name: "SELECTED_PRESSED"
            when: !root.useCustomStates && mouseArea.pressed && root.isSelected

            PropertyChanges {
                target: root.background
                opacity: atelierPrv.isAtelier ? (root.enabled ? 1.0 : ui.theme.itemOpacityDisabled) : ui.theme.accentOpacityHit
                color: atelierPrv.isAtelier ? ui.colorWithAlphaF(root.selectedColor, ui.theme.accentOpacityHit) : ui.theme.accentColor
            }
        }
    ]

    transitions: Transition {
        enabled: atelierPrv.isAtelier && !root.useCustomStates && !ui.theme.reduceMotion
        ColorAnimation {
            target: root.background
            property: "color"
            duration: 110
            easing.type: Easing.OutCubic
        }
    }
}
