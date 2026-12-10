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
import QtQuick

import Muse.Ui 1.0
import Muse.UiComponents 1.0

//! NOTE: In-window Apple Liquid Glass morphing popover (SwiftUI glassEffectID equivalent).
//! Physically morphs a single GPU AtGlassSurface from the source pill button's exact geometry
//! into a floating menu popover (and back) via an interruptible, velocity-preserving AtSpring.
Item {
    id: root

    property var backdrop: null

    readonly property bool isOpened: prv.openTarget
    readonly property Item anchorItem: prv.anchorItem

    visible: prv.openTarget || morphSpring.value > 0.004

    function openMenu(anchor, items, callback, options) {
        if (!anchor || !items || items.length === 0) {
            close()
            return
        }

        var opts = options || {}
        var list = []
        var hasCheck = false
        var maxTextW = 0
        var totalH = 10 // top + bottom 5px padding

        for (var i = 0; i < items.length; ++i) {
            var entry = items[i]
            if (!entry) {
                continue
            }
            var titleStr = entry.title !== undefined ? String(entry.title) : ""
            var isSep = titleStr.length === 0
            var isChecked = Boolean(entry.checked) || Boolean(entry.selected)
                            || (entry.state !== undefined && Boolean(entry.state.checked))
            var isCheckable = Boolean(entry.checkable) || Boolean(entry.selectable) || isChecked
            list.push({
                id: entry.id !== undefined ? String(entry.id) : "",
                title: titleStr,
                isSeparator: isSep,
                checkable: isCheckable,
                checked: isChecked,
                enabled: entry.enabled === undefined ? true : Boolean(entry.enabled)
            })
            if (isSep) {
                totalH += 9
            } else {
                totalH += 28
                if (isCheckable) {
                    hasCheck = true
                }
                labelMetrics.text = titleStr
                maxTextW = Math.max(maxTextW, labelMetrics.advanceWidth)
            }
        }

        if (list.length === 0) {
            close()
            return
        }

        var pt = anchor.mapToItem(root, 0, 0)
        var pt2 = anchor.mapToItem(root, anchor.width, anchor.height)
        var aw = Math.max(24, Math.abs(pt2.x - pt.x))
        var ah = Math.max(22, Math.abs(pt2.y - pt.y))
        var ax = pt.x
        var ay = pt.y
        var aRadius = opts.anchorRadius !== undefined ? opts.anchorRadius : (ah * 0.5)

        var minW = opts.minWidth !== undefined ? opts.minWidth : 156
        var padExtra = hasCheck ? 52 : 32
        var tw = Math.max(minW, Math.min(340, Math.max(aw, Math.ceil(maxTextW) + padExtra)))
        var maxH = Math.max(96, root.height - 24)
        var th = Math.min(maxH, totalH)

        var align = opts.align || "left"
        var tx = ax
        if (align === "right") {
            tx = ax + aw - tw
        } else if (align === "center") {
            tx = ax + (aw - tw) * 0.5
        }
        tx = Math.max(10, Math.min(root.width - tw - 10, tx))

        var gap = 6
        var preferAbove = (opts.placement === "above")
        var tyAbove = ay - th - gap
        var tyBelow = ay + ah + gap
        var ty = preferAbove
                 ? (tyAbove >= 10 ? tyAbove : Math.min(root.height - th - 10, tyBelow))
                 : (tyBelow + th <= root.height - 10 ? tyBelow : Math.max(10, tyAbove))

        var switchingAnchor = prv.openTarget && prv.anchorItem !== anchor
        prv.anchorItem = anchor
        prv.items = list
        prv.hasCheckColumn = hasCheck
        prv.callback = callback || null

        prv.anchorX = ax
        prv.anchorY = ay
        prv.anchorW = aw
        prv.anchorH = ah
        prv.anchorRadius = aRadius

        prv.targetX = tx
        prv.targetY = ty
        prv.targetW = tw
        prv.targetH = th

        if (!prv.openTarget || switchingAnchor) {
            morphSpring.snap(0.0)
        }
        prv.openTarget = true
        Qt.callLater(function() {
            if (prv.openTarget) {
                popoverSurface.forceActiveFocus()
                navPanel.requestActive()
            }
        })
    }

    Shortcut {
        sequences: [StandardKey.Cancel]
        enabled: prv.openTarget
        onActivated: root.close()
    }

    function toggleMenu(anchor, items, callback, options) {
        if (prv.openTarget && prv.anchorItem === anchor) {
            close()
            return
        }
        openMenu(anchor, items, callback, options)
    }

    function close() {
        if (!prv.openTarget) {
            return
        }
        prv.openTarget = false
    }

    TextMetrics {
        id: labelMetrics
        font: AtStyle.font(13, Font.DemiBold)
    }

    AtSpring {
        id: morphSpring
        target: prv.openTarget ? 1.0 : 0.0
        preset: prv.openTarget ? AtStyle.springMorph : AtStyle.springSnappy
    }

    QtObject {
        id: prv

        property bool openTarget: false
        property Item anchorItem: null
        property var items: []
        property bool hasCheckColumn: false
        property var callback: null

        property real anchorX: 0
        property real anchorY: 0
        property real anchorW: 80
        property real anchorH: 30
        property real anchorRadius: 15

        property real targetX: 0
        property real targetY: 0
        property real targetW: 180
        property real targetH: 120
    }

    NavigationSection {
        id: navSection
        name: "AtGlassPopover"
        type: NavigationSection.Exclusive
        enabled: prv.openTarget
        order: 1

        onNavigationEvent: function(event) {
            if (event.type === NavigationEvent.Escape) {
                root.close()
            }
        }
    }

    NavigationPanel {
        id: navPanel
        name: "AtGlassPopoverMenu"
        section: navSection
        direction: NavigationPanel.Vertical
        enabled: prv.openTarget
        order: 1
    }

    // Outside click & wheel dismiss catcher
    MouseArea {
        anchors.fill: parent
        enabled: prv.openTarget
        acceptedButtons: Qt.AllButtons

        onPressed: function(mouse) {
            mouse.accepted = true
            root.close()
        }

        onWheel: function(wheel) {
            wheel.accepted = true
            root.close()
        }
    }

    AtGlassSurface {
        id: popoverSurface

        readonly property real p: morphSpring.value
        readonly property real pClamped: Math.max(0.0, Math.min(1.0, p))

        tier: "popover"
        backdrop: root.backdrop
        interactive: true
        pressScaleTarget: 1.0
        clipContent: true
        focus: prv.openTarget

        x: prv.anchorX + (prv.targetX - prv.anchorX) * p
        y: prv.anchorY + (prv.targetY - prv.anchorY) * p
        width: Math.max(16, prv.anchorW + (prv.targetW - prv.anchorW) * p)
        height: Math.max(16, prv.anchorH + (prv.targetH - prv.anchorH) * p)
        radius: Math.max(6, prv.anchorRadius + (AtStyle.popoverRadius - prv.anchorRadius) * pClamped)
        materialize: Math.max(0.0, Math.min(1.0, p * 1.18))

        Keys.onEscapePressed: root.close()

        // Absorb pointer events inside popover so they don't hit the dismiss layer
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
            onWheel: function(wheel) {
                if (menuFlick.contentHeight > menuFlick.height) {
                    var maxY = Math.max(0, menuFlick.contentHeight - menuFlick.height)
                    menuFlick.contentY = Math.max(0, Math.min(maxY, menuFlick.contentY - wheel.angleDelta.y * 0.5))
                }
                wheel.accepted = true
            }
        }

        Flickable {
            id: menuFlick

            anchors.fill: parent
            anchors.margins: 5

            contentWidth: width
            contentHeight: menuColumn.implicitHeight
            interactive: contentHeight > height
            boundsBehavior: Flickable.StopAtBounds
            clip: true

            opacity: Math.max(0.0, Math.min(1.0, (popoverSurface.p - 0.24) / 0.60))

            Column {
                id: menuColumn

                width: menuFlick.width
                spacing: 0

                Repeater {
                    model: prv.items

                    delegate: Item {
                        id: rowHost

                        readonly property bool isSep: Boolean(modelData.isSeparator)
                        readonly property bool isEnabled: Boolean(modelData.enabled)
                        readonly property bool isChecked: Boolean(modelData.checked)

                        width: menuColumn.width
                        height: isSep ? 9 : 28

                        // Apple hairline separator
                        Rectangle {
                            visible: rowHost.isSep
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            anchors.verticalCenter: parent.verticalCenter
                            height: 1
                            color: AtStyle.dividerHairline
                        }

                        // Menu action row
                        Item {
                            id: rowBtn

                            visible: !rowHost.isSep
                            anchors.fill: parent
                            enabled: rowHost.isEnabled
                            opacity: rowHost.isEnabled ? 1.0 : ui.theme.itemOpacityDisabled

                            AtSpring {
                                id: rowPressSpring
                                target: (rowMouse.pressed && rowHost.isEnabled && !AtStyle.reduceMotion) ? 1.022 : 1.0
                                preset: rowMouse.pressed ? AtStyle.springPress : AtStyle.springBouncy
                            }

                            NavigationControl {
                                id: rowNav

                                name: "AtGlassMenuItem_" + index
                                panel: navPanel
                                row: index
                                enabled: !rowHost.isSep && rowHost.isEnabled && prv.openTarget

                                accessible.role: MUAccessible.MenuItem
                                accessible.name: modelData.title
                                accessible.checked: rowHost.isChecked

                                onTriggered: rowBtn.activate()
                            }

                            function activate() {
                                if (!rowHost.isEnabled) {
                                    return
                                }
                                var cb = prv.callback
                                var itemId = modelData.id
                                root.close()
                                if (typeof cb === "function") {
                                    Qt.callLater(cb, itemId)
                                }
                            }

                            Rectangle {
                                anchors.fill: parent
                                radius: AtStyle.concentric(AtStyle.popoverRadius, 5)
                                scale: rowPressSpring.value

                                color: {
                                    if (rowMouse.pressed) {
                                        return AtStyle.soft
                                    }
                                    if (rowMouse.containsMouse || rowNav.highlight) {
                                        return AtStyle.soft
                                    }
                                    return "transparent"
                                }

                                Behavior on color {
                                    enabled: !AtStyle.reduceMotion
                                    ColorAnimation { duration: AtStyle.motionFast }
                                }

                                NavigationFocusBorder {
                                    navigationCtrl: rowNav
                                    border.color: AtStyle.focusRing
                                }
                            }

                            Item {
                                anchors.fill: parent
                                scale: rowPressSpring.value

                                AtIcon {
                                    id: checkIcon

                                    anchors.left: parent.left
                                    anchors.leftMargin: 8
                                    anchors.verticalCenter: parent.verticalCenter

                                    width: 13
                                    height: 13
                                    name: "check"
                                    visible: prv.hasCheckColumn && rowHost.isChecked
                                    color: (rowMouse.containsMouse || rowNav.highlight) ? AtStyle.ink : AtStyle.text
                                }

                                StyledTextLabel {
                                    anchors.left: parent.left
                                    anchors.leftMargin: prv.hasCheckColumn ? 28 : 10
                                    anchors.right: parent.right
                                    anchors.rightMargin: 10
                                    anchors.verticalCenter: parent.verticalCenter

                                    horizontalAlignment: Text.AlignLeft
                                    elide: Text.ElideRight

                                    text: modelData.title
                                    font: AtStyle.font(13, rowHost.isChecked ? Font.DemiBold : Font.Normal)
                                    color: (rowMouse.containsMouse || rowNav.highlight || rowHost.isChecked)
                                           ? ((rowMouse.containsMouse || rowNav.highlight) ? AtStyle.ink : AtStyle.text)
                                           : AtStyle.text
                                }
                            }

                            MouseArea {
                                id: rowMouse

                                anchors.fill: parent
                                hoverEnabled: true
                                enabled: rowHost.isEnabled

                                onClicked: {
                                    rowNav.requestActiveByInteraction()
                                    rowBtn.activate()
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
