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
//! Smoothly blooms a GPU AtGlassSurface from the anchor button's opening edge with an
//! interruptible 120 Hz damped spring, fixed-width crisp typography (zero frame-by-frame
//! re-eliding), critically-damped retraction, cascading submenus, and right-click actions.
Item {
    id: root

    property var backdrop: null

    readonly property bool isOpened: prv.openTarget
    readonly property Item anchorItem: prv.anchorItem

    visible: prv.openTarget || morphSpring.value > 0.004 || subSpring.value > 0.004

    function openMenu(anchor, items, callback, options) {
        if (!anchor || !items || items.length === 0) {
            close()
            return
        }

        var opts = options || {}
        var parsed = prv.normalizeItems(items)
        if (parsed.items.length === 0) {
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
        var tw = Math.max(minW, Math.min(340, Math.max(aw, parsed.contentW)))
        var maxH = Math.max(96, root.height - 24)
        var th = Math.min(maxH, parsed.totalH)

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
        var actualAbove = preferAbove ? (tyAbove >= 10) : (tyBelow + th > root.height - 10 && tyAbove >= 10)
        var ty = actualAbove
                 ? Math.max(10, tyAbove)
                 : Math.min(root.height - th - 10, tyBelow)

        // Calibrated edge-anchored bloom start geometry: never collapses into a tiny grey smudge
        // on 30px icon buttons, while staying tightly anchored to the opening edge.
        var sw = Math.max(aw, Math.min(tw, Math.max(aw * 1.15, tw * 0.58)))
        var sh = Math.max(ah, Math.min(th, Math.max(ah * 1.15, th * 0.46)))
        var sx = tx
        if (align === "right") {
            sx = tx + tw - sw
        } else if (align === "center") {
            sx = tx + (tw - sw) * 0.5
        }
        var sy = actualAbove ? (ty + th - sh + 7) : (ty - 7)

        var wasOpen = prv.openTarget
        var switchingAnchor = wasOpen && prv.anchorItem !== anchor

        prv.closeSubImmediate()
        prv.anchorItem = anchor
        prv.items = parsed.items
        prv.hasCheckColumn = parsed.hasCheckColumn
        prv.hasSubColumn = parsed.hasSubColumn
        prv.hasShortcutColumn = parsed.hasShortcutColumn
        prv.callback = callback || null
        prv.contextCallback = opts.onContextAction || null
        prv.align = align
        prv.openingAbove = actualAbove

        prv.startX = sx
        prv.startY = sy
        prv.startW = sw
        prv.startH = sh
        prv.anchorRadius = Math.min(AtStyle.popoverRadius + 4, aRadius)

        prv.targetX = tx
        prv.targetY = ty
        prv.targetW = tw
        prv.targetH = th

        menuFlick.contentY = 0
        prv.openTarget = true

        if (!wasOpen || switchingAnchor) {
            morphSpring.restart(0.0, 1.4)
        }

        Qt.callLater(function() {
            if (prv.openTarget) {
                popoverSurface.forceActiveFocus()
                navPanel.requestActive()
            }
        })
    }

    function toggleMenu(anchor, items, callback, options) {
        if (prv.openTarget && prv.anchorItem === anchor) {
            close()
            return
        }
        openMenu(anchor, items, callback, options)
    }

    function close() {
        prv.closeSub()
        if (!prv.openTarget) {
            return
        }
        prv.openTarget = false
    }

    Shortcut {
        sequences: [StandardKey.Cancel]
        enabled: prv.openTarget
        onActivated: {
            if (prv.subOpenTarget) {
                prv.closeSub()
            } else {
                root.close()
            }
        }
    }

    TextMetrics {
        id: labelMetrics
        font: AtStyle.font(13, Font.DemiBold)
    }

    TextMetrics {
        id: shortcutMetrics
        font: AtStyle.font(11.5, Font.Normal)
    }

    AtSpring {
        id: morphSpring
        target: prv.openTarget ? 1.0 : 0.0
        preset: prv.openTarget ? AtStyle.springPopover : AtStyle.springRetract
    }

    AtSpring {
        id: subSpring
        target: prv.subOpenTarget ? 1.0 : 0.0
        preset: prv.subOpenTarget ? AtStyle.springPopover : AtStyle.springRetract
    }

    Timer {
        id: hoverSubTimer
        interval: 85
        repeat: false
        onTriggered: {
            if (prv.pendingSubIndex >= 0 && prv.pendingSubRow && prv.openTarget) {
                var rowData = prv.items[prv.pendingSubIndex]
                if (rowData && rowData.subitems && rowData.subitems.length > 0) {
                    prv.openSubMenu(prv.pendingSubIndex, prv.pendingSubRow, rowData.subitems,
                                    prv.callback, false, rowData.id)
                }
            }
        }
    }

    Timer {
        id: closeSubTimer
        interval: 140
        repeat: false
        onTriggered: {
            if (!prv.subIsContext && !subHoverHandler.hovered) {
                prv.closeSub()
            }
        }
    }

    QtObject {
        id: prv

        property bool openTarget: false
        property Item anchorItem: null
        property var items: []
        property bool hasCheckColumn: false
        property bool hasSubColumn: false
        property bool hasShortcutColumn: false
        property var callback: null
        property var contextCallback: null
        property string align: "left"
        property bool openingAbove: false

        property real startX: 0
        property real startY: 0
        property real startW: 120
        property real startH: 60
        property real anchorRadius: 14

        property real targetX: 0
        property real targetY: 0
        property real targetW: 180
        property real targetH: 120

        // Cascading submenu / right-click context menu state
        property bool subOpenTarget: false
        property bool subIsContext: false
        property int subParentIndex: -1
        property string subParentId: ""
        property var subItems: []
        property bool subHasCheckColumn: false
        property bool subHasShortcutColumn: false
        property var subCallback: null
        property bool subOpeningLeft: false

        property real subStartX: 0
        property real subStartY: 0
        property real subStartW: 100
        property real subStartH: 36
        property real subTargetX: 0
        property real subTargetY: 0
        property real subTargetW: 160
        property real subTargetH: 38

        property int pendingSubIndex: -1
        property Item pendingSubRow: null

        function normalizeItems(rawItems) {
            var list = []
            var hasCheck = false
            var hasIcon = false
            var hasSub = false
            var hasShortcut = false
            var maxTextW = 0
            var maxShortcutW = 0
            var totalH = 10

            for (var i = 0; i < rawItems.length; ++i) {
                var entry = rawItems[i]
                if (!entry) {
                    continue
                }
                var titleStr = entry.title !== undefined ? String(entry.title) : ""
                var isSep = titleStr.length === 0
                var isChecked = Boolean(entry.checked) || Boolean(entry.selected)
                                || (entry.state !== undefined && Boolean(entry.state.checked))
                var isCheckable = Boolean(entry.checkable) || Boolean(entry.selectable) || isChecked
                var subRaw = (entry.subitems && entry.subitems.length > 0) ? entry.subitems : null
                var ctxRaw = (entry.contextItems && entry.contextItems.length > 0) ? entry.contextItems : null
                var shortcutStr = entry.shortcuts ? AtStyle.keyHint(entry.shortcuts) : ""
                var iconName = entry.iconName ? String(entry.iconName) : ""

                list.push({
                    id: entry.id !== undefined ? String(entry.id) : "",
                    title: titleStr,
                    isSeparator: isSep,
                    checkable: isCheckable,
                    checked: isChecked,
                    enabled: entry.enabled === undefined ? true : Boolean(entry.enabled),
                    subitems: subRaw,
                    contextItems: ctxRaw,
                    shortcut: shortcutStr,
                    iconName: iconName
                })

                if (isSep) {
                    totalH += 9
                } else {
                    totalH += 28
                    if (isCheckable) {
                        hasCheck = true
                    }
                    if (iconName.length > 0) {
                        hasIcon = true
                    }
                    if (subRaw) {
                        hasSub = true
                    }
                    if (shortcutStr.length > 0) {
                        hasShortcut = true
                        shortcutMetrics.text = shortcutStr
                        maxShortcutW = Math.max(maxShortcutW, shortcutMetrics.advanceWidth)
                    }
                    labelMetrics.text = titleStr
                    maxTextW = Math.max(maxTextW, labelMetrics.advanceWidth)
                }
            }

            var leftPad = (hasCheck || hasIcon) ? 28 : 10
            var rightPad = 12
            if (hasSub) {
                rightPad = Math.max(26, hasShortcut ? Math.ceil(maxShortcutW) + 34 : 26)
            } else if (hasShortcut) {
                rightPad = Math.ceil(maxShortcutW) + 24
            }

            return {
                items: list,
                hasCheckColumn: hasCheck || hasIcon,
                hasSubColumn: hasSub,
                hasShortcutColumn: hasShortcut,
                contentW: Math.ceil(maxTextW) + leftPad + rightPad + 14,
                totalH: totalH
            }
        }

        function openSubMenu(rowIndex, rowItem, rawItems, cb, isContext, parentId) {
            if (!openTarget || !rowItem || !rawItems || rawItems.length === 0) {
                closeSub()
                return
            }

            var parsed = normalizeItems(rawItems)
            if (parsed.items.length === 0) {
                closeSub()
                return
            }

            closeSubTimer.stop()
            hoverSubTimer.stop()

            var rowPt = rowItem.mapToItem(root, 0, 0)
            var tw = Math.max(144, Math.min(300, parsed.contentW))
            var maxH = Math.max(48, root.height - 24)
            var th = Math.min(maxH, parsed.totalH)

            var gap = 4
            var rightX = prv.targetX + prv.targetW + gap
            var leftX = prv.targetX - tw - gap
            var openLeft = (rightX + tw > root.width - 10) && (leftX >= 10)
            var tx = openLeft
                     ? Math.max(10, leftX)
                     : Math.min(root.width - tw - 10, rightX)
            var ty = Math.max(10, Math.min(root.height - th - 10, rowPt.y - 5))

            var sw = Math.max(84, tw * 0.62)
            var sh = Math.max(30, th * 0.56)
            var sx = openLeft ? (tx + tw - sw + 6) : (tx - 6)
            var sy = ty

            var wasSubOpen = subOpenTarget
            var changedRow = subParentIndex !== rowIndex || subIsContext !== isContext

            subParentIndex = rowIndex
            subParentId = parentId || ""
            subIsContext = isContext
            subItems = parsed.items
            subHasCheckColumn = parsed.hasCheckColumn
            subHasShortcutColumn = parsed.hasShortcutColumn
            subCallback = cb || null
            subOpeningLeft = openLeft

            subStartX = sx
            subStartY = sy
            subStartW = sw
            subStartH = sh
            subTargetX = tx
            subTargetY = ty
            subTargetW = tw
            subTargetH = th

            subFlick.contentY = 0
            subOpenTarget = true

            if (!wasSubOpen || changedRow) {
                subSpring.restart(0.0, 1.5)
            }
        }

        function closeSub() {
            hoverSubTimer.stop()
            closeSubTimer.stop()
            pendingSubIndex = -1
            pendingSubRow = null
            if (!subOpenTarget) {
                return
            }
            subOpenTarget = false
            subParentIndex = -1
            subIsContext = false
        }

        function activeRowIndex() {
            for (var i = 0; i < menuRepeater.count; ++i) {
                var item = menuRepeater.itemAt(i)
                if (item && item.rowActive) {
                    return i
                }
            }
            return -1
        }

        function closeSubImmediate() {
            hoverSubTimer.stop()
            closeSubTimer.stop()
            pendingSubIndex = -1
            pendingSubRow = null
            subOpenTarget = false
            subParentIndex = -1
            subIsContext = false
            subSpring.snap(0.0)
        }
    }

    NavigationSection {
        id: navSection
        name: "AtGlassPopover"
        type: NavigationSection.Exclusive
        enabled: prv.openTarget
        order: 1

        onNavigationEvent: function(event) {
            if (event.type === NavigationEvent.Escape) {
                if (prv.subOpenTarget) {
                    prv.closeSub()
                } else {
                    root.close()
                }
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

        onNavigationEvent: function(event) {
            if (event.type === NavigationEvent.Right) {
                var idx = prv.activeRowIndex()
                if (idx >= 0 && idx < menuRepeater.count) {
                    var rowItem = menuRepeater.itemAt(idx)
                    var rowData = prv.items[idx]
                    if (rowItem && rowData) {
                        if (rowData.subitems && rowData.subitems.length > 0) {
                            prv.openSubMenu(idx, rowItem, rowData.subitems, prv.callback, false, rowData.id)
                            Qt.callLater(subNavPanel.requestActive)
                            event.accepted = true
                        } else if (rowData.contextItems && rowData.contextItems.length > 0) {
                            prv.openSubMenu(idx, rowItem, rowData.contextItems, prv.contextCallback, true, rowData.id)
                            Qt.callLater(subNavPanel.requestActive)
                            event.accepted = true
                        }
                    }
                }
            }
        }
    }

    NavigationPanel {
        id: subNavPanel
        name: "AtGlassPopoverSubMenu"
        section: navSection
        direction: NavigationPanel.Vertical
        enabled: prv.openTarget && prv.subOpenTarget
        order: 2

        onNavigationEvent: function(event) {
            if (event.type === NavigationEvent.Left) {
                prv.closeSub()
                navPanel.requestActive()
                event.accepted = true
            }
        }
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

    // ---------- Primary Liquid Glass popover surface ----------

    AtGlassSurface {
        id: popoverSurface

        readonly property real p: morphSpring.value
        readonly property real pClamped: Math.max(0.0, Math.min(1.0, p))
        readonly property real contentReveal: prv.openTarget
                                              ? Math.max(0.0, Math.min(1.0, (p - 0.08) / 0.38))
                                              : Math.max(0.0, Math.min(1.0, p / 0.55))

        tier: "popover"
        backdrop: root.backdrop
        interactive: true
        pressScaleTarget: 1.0
        clipContent: true
        clipCorners: false
        focus: prv.openTarget

        x: prv.startX + (prv.targetX - prv.startX) * p
        y: prv.startY + (prv.targetY - prv.startY) * p
        width: Math.max(24, prv.startW + (prv.targetW - prv.startW) * p)
        height: Math.max(24, prv.startH + (prv.targetH - prv.startH) * p)
        radius: Math.max(8, prv.anchorRadius + (AtStyle.popoverRadius - prv.anchorRadius) * pClamped)
        materialize: Math.max(0.0, Math.min(1.0, p / 0.34))

        Keys.onEscapePressed: {
            if (prv.subOpenTarget) {
                prv.closeSub()
            } else {
                root.close()
            }
        }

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

        // Fixed-width inner viewport: prevents frame-by-frame text re-eliding during spring morph
        Item {
            id: menuViewport

            readonly property real fixedW: Math.max(16, prv.targetW - 10)
            readonly property real fixedH: Math.max(16, prv.targetH - 10)

            width: fixedW
            height: fixedH
            x: prv.align === "right"
               ? (popoverSurface.width - width - 5)
               : (prv.align === "center" ? (popoverSurface.width - width) * 0.5 : 5)
            y: prv.openingAbove
               ? (popoverSurface.height - height - 5)
               : 5

            opacity: popoverSurface.contentReveal

            transform: Scale {
                origin.x: prv.align === "right" ? menuViewport.width : (prv.align === "center" ? menuViewport.width * 0.5 : 0)
                origin.y: prv.openingAbove ? menuViewport.height : 0
                xScale: AtStyle.reduceMotion ? 1.0 : (0.92 + 0.08 * popoverSurface.pClamped)
                yScale: xScale
            }

            Flickable {
                id: menuFlick

                anchors.fill: parent
                contentWidth: width
                contentHeight: menuColumn.implicitHeight
                interactive: contentHeight > height
                boundsBehavior: Flickable.StopAtBounds
                clip: true

                Column {
                    id: menuColumn

                    width: menuFlick.width
                    spacing: 0

                    Repeater {
                        id: menuRepeater
                        model: prv.items

                        delegate: Item {
                            id: rowHost

                            readonly property bool isSep: Boolean(modelData.isSeparator)
                            readonly property bool isEnabled: Boolean(modelData.enabled)
                            readonly property bool isChecked: Boolean(modelData.checked)
                            readonly property bool hasSub: Boolean(modelData.subitems && modelData.subitems.length > 0)
                            readonly property bool hasCtx: Boolean(modelData.contextItems && modelData.contextItems.length > 0)
                            readonly property bool isSubActive: prv.subOpenTarget && prv.subParentIndex === index
                            readonly property bool rowActive: rowNav.active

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

                                readonly property bool highlighted: rowMouse.containsMouse || rowNav.highlight || rowHost.isSubActive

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
                                    if (!prv.openTarget || !rowHost.isEnabled) {
                                        return
                                    }
                                    if (rowHost.hasSub) {
                                        prv.openSubMenu(index, rowHost, modelData.subitems, prv.callback, false, modelData.id)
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

                                    color: rowBtn.highlighted ? AtStyle.soft : "transparent"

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
                                        id: leadingIcon

                                        anchors.left: parent.left
                                        anchors.leftMargin: 8
                                        anchors.verticalCenter: parent.verticalCenter

                                        width: 13
                                        height: 13
                                        name: modelData.iconName ? modelData.iconName : "check"
                                        visible: prv.hasCheckColumn && (Boolean(modelData.iconName) || rowHost.isChecked)
                                        color: rowBtn.highlighted ? AtStyle.ink : AtStyle.text
                                    }

                                    StyledTextLabel {
                                        anchors.left: parent.left
                                        anchors.leftMargin: prv.hasCheckColumn ? 28 : 10
                                        anchors.right: trailingZone.visible ? trailingZone.left : parent.right
                                        anchors.rightMargin: trailingZone.visible ? 8 : 10
                                        anchors.verticalCenter: parent.verticalCenter

                                        horizontalAlignment: Text.AlignLeft
                                        elide: Text.ElideRight

                                        text: modelData.title
                                        font: AtStyle.font(13, rowHost.isChecked ? Font.DemiBold : Font.Normal)
                                        color: rowBtn.highlighted ? AtStyle.ink : AtStyle.text
                                    }

                                    Row {
                                        id: trailingZone

                                        anchors.right: parent.right
                                        anchors.rightMargin: 8
                                        anchors.verticalCenter: parent.verticalCenter
                                        spacing: 4
                                        visible: Boolean(modelData.shortcut) || rowHost.hasSub

                                        StyledTextLabel {
                                            anchors.verticalCenter: parent.verticalCenter
                                            visible: Boolean(modelData.shortcut)
                                            text: modelData.shortcut
                                            font: AtStyle.font(11.5, Font.Normal)
                                            color: rowBtn.highlighted ? AtStyle.ink : AtStyle.text3
                                        }

                                        AtIcon {
                                            anchors.verticalCenter: parent.verticalCenter
                                            visible: rowHost.hasSub
                                            width: 11
                                            height: 11
                                            name: "chevron-right"
                                            color: rowBtn.highlighted ? AtStyle.ink : AtStyle.text3
                                        }
                                    }
                                }

                                MouseArea {
                                    id: rowMouse

                                    anchors.fill: parent
                                    hoverEnabled: true
                                    enabled: rowHost.isEnabled
                                    acceptedButtons: Qt.LeftButton | Qt.RightButton

                                    onEntered: {
                                        if (prv.subIsContext) {
                                            return
                                        }
                                        if (rowHost.hasSub) {
                                            closeSubTimer.stop()
                                            prv.pendingSubIndex = index
                                            prv.pendingSubRow = rowHost
                                            hoverSubTimer.restart()
                                        } else {
                                            hoverSubTimer.stop()
                                            if (prv.subOpenTarget) {
                                                closeSubTimer.restart()
                                            }
                                        }
                                    }

                                    onClicked: function(mouse) {
                                        rowNav.requestActiveByInteraction()
                                        var isContextClick = (mouse.button === Qt.RightButton)
                                                             || (mouse.button === Qt.LeftButton && (mouse.modifiers & Qt.ControlModifier))
                                        if (isContextClick) {
                                            if (rowHost.hasCtx) {
                                                prv.openSubMenu(index, rowHost, modelData.contextItems,
                                                                prv.contextCallback, true, modelData.id)
                                            }
                                            return
                                        }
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

    // ---------- Secondary Liquid Glass cascading submenu / context menu surface ----------

    AtGlassSurface {
        id: subSurface

        readonly property real p: subSpring.value
        readonly property real pClamped: Math.max(0.0, Math.min(1.0, p))
        readonly property real contentReveal: prv.subOpenTarget
                                              ? Math.max(0.0, Math.min(1.0, (p - 0.08) / 0.38))
                                              : Math.max(0.0, Math.min(1.0, p / 0.55))

        visible: prv.subOpenTarget || p > 0.004
        enabled: prv.subOpenTarget
        z: 2

        tier: "popover"
        backdrop: root.backdrop
        interactive: true
        pressScaleTarget: 1.0
        clipContent: true
        clipCorners: false

        x: prv.subStartX + (prv.subTargetX - prv.subStartX) * p
        y: prv.subStartY + (prv.subTargetY - prv.subStartY) * p
        width: Math.max(24, prv.subStartW + (prv.subTargetW - prv.subStartW) * p)
        height: Math.max(24, prv.subStartH + (prv.subTargetH - prv.subStartH) * p)
        radius: AtStyle.popoverRadius
        materialize: Math.max(0.0, Math.min(1.0, p / 0.34))

        HoverHandler {
            id: subHoverHandler
            onHoveredChanged: {
                if (hovered) {
                    closeSubTimer.stop()
                }
            }
        }

        MouseArea {
            id: subHoverArea
            anchors.fill: parent
            hoverEnabled: true
            acceptedButtons: Qt.AllButtons

            onEntered: {
                closeSubTimer.stop()
            }

            onWheel: function(wheel) {
                if (subFlick.contentHeight > subFlick.height) {
                    var maxY = Math.max(0, subFlick.contentHeight - subFlick.height)
                    subFlick.contentY = Math.max(0, Math.min(maxY, subFlick.contentY - wheel.angleDelta.y * 0.5))
                }
                wheel.accepted = true
            }
        }

        Item {
            id: subViewport

            width: Math.max(16, prv.subTargetW - 10)
            height: Math.max(16, prv.subTargetH - 10)
            x: prv.subOpeningLeft ? (subSurface.width - width - 5) : 5
            y: 5
            opacity: subSurface.contentReveal

            transform: Scale {
                origin.x: prv.subOpeningLeft ? subViewport.width : 0
                origin.y: 0
                xScale: AtStyle.reduceMotion ? 1.0 : (0.92 + 0.08 * subSurface.pClamped)
                yScale: xScale
            }

            Flickable {
                id: subFlick

                anchors.fill: parent
                contentWidth: width
                contentHeight: subColumn.implicitHeight
                interactive: contentHeight > height
                boundsBehavior: Flickable.StopAtBounds
                clip: true

                Column {
                    id: subColumn

                    width: subFlick.width
                    spacing: 0

                    Repeater {
                        model: prv.subItems

                        delegate: Item {
                            id: subRowHost

                            readonly property bool isSep: Boolean(modelData.isSeparator)
                            readonly property bool isEnabled: Boolean(modelData.enabled)
                            readonly property bool isChecked: Boolean(modelData.checked)

                            width: subColumn.width
                            height: isSep ? 9 : 28

                            Rectangle {
                                visible: subRowHost.isSep
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.leftMargin: 10
                                anchors.rightMargin: 10
                                anchors.verticalCenter: parent.verticalCenter
                                height: 1
                                color: AtStyle.dividerHairline
                            }

                            Item {
                                id: subRowBtn

                                visible: !subRowHost.isSep
                                anchors.fill: parent
                                enabled: subRowHost.isEnabled
                                opacity: subRowHost.isEnabled ? 1.0 : ui.theme.itemOpacityDisabled

                                readonly property bool highlighted: subRowMouse.containsMouse || subRowNav.highlight

                                AtSpring {
                                    id: subRowPressSpring
                                    target: (subRowMouse.pressed && subRowHost.isEnabled && !AtStyle.reduceMotion) ? 1.022 : 1.0
                                    preset: subRowMouse.pressed ? AtStyle.springPress : AtStyle.springBouncy
                                }

                                NavigationControl {
                                    id: subRowNav

                                    name: "AtGlassSubItem_" + index
                                    panel: subNavPanel
                                    row: index
                                    enabled: !subRowHost.isSep && subRowHost.isEnabled && prv.subOpenTarget

                                    accessible.role: MUAccessible.MenuItem
                                    accessible.name: modelData.title
                                    accessible.checked: subRowHost.isChecked

                                    onTriggered: subRowBtn.activate()
                                }

                                function activate() {
                                    if (!prv.openTarget || !prv.subOpenTarget || !subRowHost.isEnabled) {
                                        return
                                    }
                                    var cb = prv.subCallback
                                    var itemId = modelData.id
                                    var parentId = prv.subParentId
                                    var isCtx = prv.subIsContext
                                    root.close()
                                    if (typeof cb === "function") {
                                        if (isCtx) {
                                            Qt.callLater(cb, parentId, itemId)
                                        } else {
                                            Qt.callLater(cb, itemId)
                                        }
                                    }
                                }

                                Rectangle {
                                    anchors.fill: parent
                                    radius: AtStyle.concentric(AtStyle.popoverRadius, 5)
                                    scale: subRowPressSpring.value
                                    color: subRowBtn.highlighted ? AtStyle.soft : "transparent"

                                    Behavior on color {
                                        enabled: !AtStyle.reduceMotion
                                        ColorAnimation { duration: AtStyle.motionFast }
                                    }

                                    NavigationFocusBorder {
                                        navigationCtrl: subRowNav
                                        border.color: AtStyle.focusRing
                                    }
                                }

                                Item {
                                    anchors.fill: parent
                                    scale: subRowPressSpring.value

                                    AtIcon {
                                        anchors.left: parent.left
                                        anchors.leftMargin: 8
                                        anchors.verticalCenter: parent.verticalCenter

                                        width: 13
                                        height: 13
                                        name: modelData.iconName ? modelData.iconName : "check"
                                        visible: prv.subHasCheckColumn && (Boolean(modelData.iconName) || subRowHost.isChecked)
                                        color: subRowBtn.highlighted ? AtStyle.ink : AtStyle.text
                                    }

                                    StyledTextLabel {
                                        anchors.left: parent.left
                                        anchors.leftMargin: prv.subHasCheckColumn ? 28 : 10
                                        anchors.right: subShortcutLabel.visible ? subShortcutLabel.left : parent.right
                                        anchors.rightMargin: subShortcutLabel.visible ? 8 : 10
                                        anchors.verticalCenter: parent.verticalCenter

                                        horizontalAlignment: Text.AlignLeft
                                        elide: Text.ElideRight

                                        text: modelData.title
                                        font: AtStyle.font(13, subRowHost.isChecked ? Font.DemiBold : Font.Normal)
                                        color: subRowBtn.highlighted ? AtStyle.ink : AtStyle.text
                                    }

                                    StyledTextLabel {
                                        id: subShortcutLabel

                                        anchors.right: parent.right
                                        anchors.rightMargin: 10
                                        anchors.verticalCenter: parent.verticalCenter
                                        visible: Boolean(modelData.shortcut)
                                        text: modelData.shortcut
                                        font: AtStyle.font(11.5, Font.Normal)
                                        color: subRowBtn.highlighted ? AtStyle.ink : AtStyle.text3
                                    }
                                }

                                MouseArea {
                                    id: subRowMouse

                                    anchors.fill: parent
                                    hoverEnabled: true
                                    enabled: subRowHost.isEnabled

                                    onEntered: {
                                        closeSubTimer.stop()
                                    }

                                    onClicked: {
                                        subRowNav.requestActiveByInteraction()
                                        subRowBtn.activate()
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
