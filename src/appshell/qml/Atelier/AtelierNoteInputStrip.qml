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
import QtQuick.Shapes
import QtQuick.Window

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.AppShell 1.0
import MuseScore.NotationScene 1.0
import MuseScore.Atelier 1.0

//! NOTE: floating contextual Liquid Glass island for the Input mode.
//! Outer non-scrolling AtGlassSurface preserves crisp specular rims while the inner Flickable
//! scrolls gracefully on narrow windows without overflowing.
Item {
    id: root

    property var glassBackdrop: null
    property real maxWidth: 960

    property NavigationSection navigationSection: null
    property bool keyHintsVisible: true

    implicitWidth: Math.min(root.maxWidth, contentRow.implicitWidth + 16)
    implicitHeight: contentRow.implicitHeight + 10

    width: implicitWidth
    height: implicitHeight

    property NavigationPanel navigationPanel: NavigationPanel {
        name: "NoteInputBar"
        section: root.navigationSection
        order: 1
        enabled: root.enabled && root.visible
        accessible.name: qsTrc("notation", "Note input toolbar")
    }

    NoteInputBarModel {
        id: noteInputModel
    }

    AtelierContextModel {
        id: contextModel
    }

    Component.onCompleted: {
        noteInputModel.load()
        contextModel.load()
    }

    QtObject {
        id: prv

        //! NOTE: the method which the button toggles while note input is off
        property string lastMethodId: ""

        function isMethod(item) {
            return Boolean(item) && String(item.code).indexOf("note-input") === 0
        }

        readonly property bool isGpuBackend: ui.isEffectsAllowed && root.GraphicsInfo.api !== GraphicsInfo.Software
        readonly property bool useSculptedGlass: !AtStyle.highContrastEffective && !AtStyle.reduceTransparency

        function roundedRectSubpath(x, y, rw, rh, rr) {
            if (rw <= 0.1 || rh <= 0.1) {
                return ""
            }
            var cr = Math.max(0, Math.min(rr, rw * 0.5, rh * 0.5))
            var x1 = x + rw
            var y1 = y + rh
            if (cr <= 0.05) {
                return "M " + x + " " + y
                       + " H " + x1 + " V " + y1 + " H " + x + " Z"
            }
            var hasH = (rw - 2 * cr) > 0.05
            var hasV = (rh - 2 * cr) > 0.05
            var d = "M " + (x + cr) + " " + y
            if (hasH) {
                d += " H " + (x1 - cr)
            }
            d += " A " + cr + " " + cr + " 0 0 1 " + x1 + " " + (y + cr)
            if (hasV) {
                d += " V " + (y1 - cr)
            }
            d += " A " + cr + " " + cr + " 0 0 1 " + (x1 - cr) + " " + y1
            if (hasH) {
                d += " H " + (x + cr)
            }
            d += " A " + cr + " " + cr + " 0 0 1 " + x + " " + (y1 - cr)
            if (hasV) {
                d += " V " + (y + cr)
            }
            d += " A " + cr + " " + cr + " 0 0 1 " + (x + cr) + " " + y + " Z"
            return d
        }

        function capsuleRingPath(w, h, r, thickness) {
            if (w <= thickness * 2 + 0.5 || h <= thickness * 2 + 0.5) {
                return ""
            }
            var outer = roundedRectSubpath(0, 0, w, h, r)
            var inner = roundedRectSubpath(thickness, thickness,
                                           w - 2 * thickness, h - 2 * thickness,
                                           Math.max(0, r - thickness))
            return outer + " " + inner
        }
    }

    AtGlassSurface {
        id: glassShell

        anchors.fill: parent

        tier: "strip"
        radius: AtStyle.stripRadius
        backdrop: root.glassBackdrop
        interactive: true

        //! NOTE: absorbs clicks/wheels over padding and offers the toolbar customize menu on right-click
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons

            onClicked: function(mouse) {
                if (mouse.button === Qt.RightButton) {
                    stripMenu.show(Qt.point(mouse.x, mouse.y))
                }
            }

            onWheel: function(wheel) {
                if (flickable.contentWidth > flickable.width) {
                    var delta = Math.abs(wheel.angleDelta.x) > Math.abs(wheel.angleDelta.y)
                                ? wheel.angleDelta.x
                                : wheel.angleDelta.y
                    var maxScroll = Math.max(0, flickable.contentWidth - flickable.width)
                    flickable.contentX = Math.max(0, Math.min(maxScroll, flickable.contentX - delta * 0.5))
                }
                wheel.accepted = true
            }

            ContextMenuLoader {
                id: stripMenu

                items: [
                    { id: "customize", title: qsTrc("notation", "Customize toolbar") }
                ]

                onHandleMenuItem: function(itemId) {
                    if (itemId === "customize") {
                        customizePopup.toggleOpened()
                    }
                }
            }
        }

        readonly property bool isOverflowing: contentRow.implicitWidth + 16 > width + 1

        Flickable {
            id: flickable

            anchors.fill: parent
            anchors.leftMargin: glassShell.isOverflowing ? 28 : 8
            anchors.rightMargin: glassShell.isOverflowing ? 28 : 8
            anchors.topMargin: 5
            anchors.bottomMargin: 5

            contentWidth: contentRow.implicitWidth
            contentHeight: contentRow.implicitHeight
            interactive: glassShell.isOverflowing
            flickableDirection: Flickable.HorizontalFlick
            boundsBehavior: Flickable.StopAtBounds
            clip: true

            Row {
                id: contentRow

                spacing: 2
                enabled: noteInputModel.isInputAllowed

                // ----- the note input method (Accent Liquid Glass toggle capsule) -----

                Item {
                    id: methodButton

                    readonly property var methodItems: {
                        var result = []
                        for (var i = 0; i < methodsRepeater.count; ++i) {
                            var obj = methodsRepeater.itemAt(i)
                            if (Boolean(obj) && prv.isMethod(obj.item)) {
                                result.push(obj.item)
                            }
                        }
                        return result
                    }

                    readonly property var checkedItem: {
                        for (var i = 0; i < methodItems.length; ++i) {
                            if (methodItems[i].checked) {
                                return methodItems[i]
                            }
                        }
                        return null
                    }

                    readonly property var currentItem: {
                        if (Boolean(checkedItem)) {
                            return checkedItem
                        }

                        for (var i = 0; i < methodItems.length; ++i) {
                            if (methodItems[i].id === prv.lastMethodId) {
                                return methodItems[i]
                            }
                        }

                        return methodItems.length > 0 ? methodItems[0] : null
                    }

                    onCheckedItemChanged: {
                        if (Boolean(checkedItem)) {
                            prv.lastMethodId = checkedItem.id
                        }
                    }

                    visible: methodItems.length > 0

                    width: visible ? pill.width + methodDivider.implicitWidth + 2 : 0
                    height: 32 + (root.keyHintsVisible ? 13 : 0)

                    //! NOTE: only to read the items of the model
                    Repeater {
                        id: methodsRepeater

                        model: noteInputModel

                        delegate: Item {
                            readonly property var item: model.itemRole
                            readonly property string section: model.section
                            visible: false
                        }
                    }

                    // Subtle contact shadow underneath active sculpted glass capsule
                    Loader {
                        anchors.fill: pill
                        active: pill.isOn && prv.isGpuBackend && !AtStyle.highContrastEffective
                        visible: active

                        sourceComponent: StyledRectangularShadow {
                            anchors.fill: parent
                            radius: pill.radius
                            offset.x: 0
                            offset.y: 1.25
                            blur: AtStyle.dark ? 3.5 : 4.0
                            color: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.36)
                                                : Utils.colorWithAlpha(Qt.darker(AtStyle.accent, 1.3), 0.24)
                        }
                    }

                    Rectangle {
                        id: pill

                        readonly property bool isOn: Boolean(methodButton.checkedItem)
                        readonly property color contentColor: isOn ? "#FFFFFF" : AtStyle.text

                        width: pillRow.implicitWidth + 22
                        height: 32

                        radius: height / 2
                        color: {
                            if (isOn) {
                                return prv.useSculptedGlass ? "transparent" : AtStyle.accent
                            }
                            if (pillMouseArea.pressed) {
                                return AtStyle.controlPressed
                            }
                            return pillMouseArea.containsMouse ? AtStyle.controlHover : AtStyle.controlNormal
                        }

                        border.width: isOn || AtStyle.highContrastEffective ? 1 : (pillMouseArea.containsMouse ? 1 : 0)
                        border.color: {
                            if (AtStyle.highContrastEffective) {
                                return isOn ? AtStyle.accent : AtStyle.outerHairline
                            }
                            if (isOn) {
                                return AtStyle.dark ? Qt.rgba(0, 0, 0, 0.28)
                                                    : Utils.colorWithAlpha(Qt.darker(AtStyle.accent, 1.35), 0.28)
                            }
                            return AtStyle.dark ? Qt.rgba(0, 0, 0, 0.22)
                                                : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.08)
                        }

                        scale: pillMouseArea.pressed && contentRow.enabled && !AtStyle.reduceMotion ? 0.965 : 1.0

                        Behavior on scale {
                            enabled: !AtStyle.reduceMotion
                            NumberAnimation {
                                duration: AtStyle.motionFast
                                easing.type: Easing.OutCubic
                            }
                        }

                        Behavior on color {
                            enabled: !AtStyle.reduceMotion
                            ColorAnimation {
                                duration: AtStyle.motionFast
                                easing.type: Easing.OutCubic
                            }
                        }

                        // Sculpted multi-stop translucent accent glass body when active
                        Rectangle {
                            anchors.fill: parent
                            anchors.margins: 0.5
                            radius: Math.max(0, parent.radius - 0.5)
                            opacity: (pill.isOn && prv.useSculptedGlass) ? 1.0 : 0.0
                            visible: opacity > 0.001

                            Behavior on opacity {
                                enabled: !AtStyle.reduceMotion
                                NumberAnimation {
                                    duration: AtStyle.motionFast
                                    easing.type: Easing.OutCubic
                                }
                            }

                            gradient: Gradient {
                                GradientStop {
                                    position: 0.0
                                    color: Utils.colorWithAlpha(
                                               Qt.lighter(AtStyle.accent, AtStyle.dark ? 1.18 : 1.08),
                                               AtStyle.dark ? (AtStyle.isTinted ? 0.90 : 0.84)
                                                            : (AtStyle.isTinted ? 0.92 : 0.88))
                                }
                                GradientStop {
                                    position: 0.30
                                    color: Utils.colorWithAlpha(
                                               AtStyle.accent,
                                               AtStyle.dark ? (AtStyle.isTinted ? 0.84 : 0.76)
                                                            : (AtStyle.isTinted ? 0.88 : 0.82))
                                }
                                GradientStop {
                                    position: 0.74
                                    color: Utils.colorWithAlpha(
                                               Qt.darker(AtStyle.accent, AtStyle.dark ? 1.18 : 1.14),
                                               AtStyle.dark ? (AtStyle.isTinted ? 0.82 : 0.74)
                                                            : (AtStyle.isTinted ? 0.86 : 0.80))
                                }
                                GradientStop {
                                    position: 1.0
                                    color: Utils.colorWithAlpha(
                                               Qt.darker(AtStyle.accent, AtStyle.dark ? 1.06 : 1.04),
                                               AtStyle.dark ? (AtStyle.isTinted ? 0.86 : 0.80)
                                                            : (AtStyle.isTinted ? 0.90 : 0.85))
                                }
                            }
                        }

                        // Subtle luminous hover wash over inactive capsule
                        Rectangle {
                            anchors.fill: parent
                            anchors.margins: 0.5
                            radius: Math.max(0, parent.radius - 0.5)
                            visible: !pill.isOn && prv.useSculptedGlass && pillMouseArea.containsMouse && !pillMouseArea.pressed

                            gradient: Gradient {
                                GradientStop {
                                    position: 0.0
                                    color: AtStyle.dark ? Qt.rgba(1, 1, 1, 0.14) : Qt.rgba(1, 1, 1, 0.55)
                                }
                                GradientStop {
                                    position: 0.65
                                    color: "transparent"
                                }
                                GradientStop {
                                    position: 1.0
                                    color: AtStyle.dark ? Qt.rgba(215 / 255, 230 / 255, 1, 0.06) : Qt.rgba(1, 1, 1, 0.24)
                                }
                            }
                        }

                        // Continuous 360-degree opposing dual-angle specular rim harmonizing with AtSegmented
                        Shape {
                            id: pillSpecularRim

                            anchors.fill: parent
                            anchors.margins: 0.75

                            visible: !AtStyle.highContrastEffective && width > 4 && height > 4 && opacity > 0.001
                            smooth: true
                            antialiasing: true
                            preferredRendererType: prv.isGpuBackend ? Shape.CurveRenderer : Shape.GeometryRenderer

                            readonly property real diagSpan: (width + height) * 0.5

                            opacity: pill.isOn
                                     ? (pillMouseArea.containsMouse ? 1.0 : 0.86)
                                     : (pillMouseArea.containsMouse && !pillMouseArea.pressed ? 0.84 : 0.32)

                            Behavior on opacity {
                                enabled: !AtStyle.reduceMotion
                                NumberAnimation { duration: AtStyle.motionFast }
                            }

                            ShapePath {
                                fillRule: ShapePath.OddEvenFill
                                strokeColor: "transparent"
                                strokeWidth: -1

                                fillGradient: LinearGradient {
                                    x1: pillSpecularRim.width * 0.5 - pillSpecularRim.diagSpan * 0.5
                                    y1: pillSpecularRim.height * 0.5 - pillSpecularRim.diagSpan * 0.5
                                    x2: pillSpecularRim.width * 0.5 + pillSpecularRim.diagSpan * 0.5
                                    y2: pillSpecularRim.height * 0.5 + pillSpecularRim.diagSpan * 0.5

                                    GradientStop {
                                        position: 0.0
                                        color: pill.isOn
                                               ? Qt.rgba(1, 1, 1, AtStyle.dark ? 0.58 : 0.68)
                                               : (AtStyle.dark ? Qt.rgba(1, 1, 1, 0.42) : Qt.rgba(1, 1, 1, 0.92))
                                    }
                                    GradientStop {
                                        position: 0.22
                                        color: pill.isOn
                                               ? Qt.rgba(1, 1, 1, AtStyle.dark ? 0.24 : 0.30)
                                               : (AtStyle.dark ? Qt.rgba(1, 1, 1, 0.16) : Qt.rgba(1, 1, 1, 0.48))
                                    }
                                    GradientStop {
                                        position: 0.50
                                        color: pill.isOn
                                               ? Qt.rgba(1, 1, 1, 0.06)
                                               : (AtStyle.dark ? Qt.rgba(1, 1, 1, 0.04)
                                                               : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.04))
                                    }
                                    GradientStop {
                                        position: 0.78
                                        color: pill.isOn
                                               ? Qt.rgba(220 / 255, 236 / 255, 1, 0.18)
                                               : (AtStyle.dark ? Qt.rgba(1, 1, 1, 0.12) : Qt.rgba(1, 1, 1, 0.38))
                                    }
                                    GradientStop {
                                        position: 1.0
                                        color: pill.isOn
                                               ? Qt.rgba(220 / 255, 236 / 255, 1, AtStyle.dark ? 0.38 : 0.46)
                                               : (AtStyle.dark ? Qt.rgba(220 / 255, 234 / 255, 1, 0.28)
                                                               : Qt.rgba(1, 1, 1, 0.80))
                                    }
                                }

                                PathSvg {
                                    path: pillSpecularRim.visible
                                          ? prv.capsuleRingPath(pillSpecularRim.width,
                                                                pillSpecularRim.height,
                                                                Math.max(0, pill.radius - 0.75),
                                                                1.15)
                                          : ""
                                }
                            }
                        }

                        NavigationControl {
                            id: pillNavCtrl

                            name: "NoteInputMethod"
                            panel: root.navigationPanel
                            order: 0
                            enabled: contentRow.enabled && root.visible

                            accessible.role: MUAccessible.Button
                            accessible.name: Boolean(methodButton.currentItem) ? methodButton.currentItem.title : ""

                            onTriggered: {
                                pill.toggle()
                            }
                        }

                        NavigationFocusBorder {
                            navigationCtrl: pillNavCtrl
                            border.color: AtStyle.focusRing
                            border.width: AtStyle.highContrastEffective ? 2.5 : 2
                        }

                        function toggle() {
                            if (Boolean(methodButton.currentItem)) {
                                Qt.callLater(noteInputModel.handleMenuItem, methodButton.currentItem.id)
                            }
                        }

                        //! NOTE: not in the handler of the click itself, otherwise the same click closes the menu
                        function openMethodsMenu() {
                            Qt.callLater(methodsMenu.toggleOpened, methodButton.methodItems)
                        }

                        Row {
                            id: pillRow

                            anchors.centerIn: parent
                            spacing: 6

                            AtIcon {
                                anchors.verticalCenter: parent.verticalCenter
                                width: 15
                                height: 15
                                name: "pencil"
                                color: pill.contentColor
                            }

                            StyledTextLabel {
                                anchors.verticalCenter: parent.verticalCenter
                                text: Boolean(methodButton.currentItem) ? methodButton.currentItem.title : ""
                                font: AtStyle.font(12.5, Font.DemiBold)
                                color: pill.contentColor
                            }

                            AtIcon {
                                anchors.verticalCenter: parent.verticalCenter
                                width: 12
                                height: 12
                                name: "chevron-down"
                                color: pill.contentColor
                                visible: methodButton.methodItems.length > 1
                            }
                        }

                        MouseArea {
                            id: pillMouseArea

                            anchors.fill: parent
                            hoverEnabled: true

                            onClicked: function(mouse) {
                                pillNavCtrl.requestActiveByInteraction()

                                //! NOTE: the arrow at the end opens the list of the methods
                                if (methodButton.methodItems.length > 1 && mouse.x > pill.width - 28) {
                                    pill.openMethodsMenu()
                                    return
                                }

                                pill.toggle()
                            }

                            onPressAndHold: {
                                if (methodButton.methodItems.length > 1) {
                                    pill.openMethodsMenu()
                                }
                            }

                            onPressed: {
                                ui.tooltip.hide(pill, true)
                            }

                            onContainsMouseChanged: {
                                if (!Boolean(methodButton.currentItem)) {
                                    return
                                }

                                if (containsMouse) {
                                    ui.tooltip.show(pill, methodButton.currentItem.title, methodButton.currentItem.description,
                                                    methodButton.currentItem.shortcuts)
                                } else {
                                    ui.tooltip.hide(pill)
                                }
                            }
                        }

                        StyledMenuLoader {
                            id: methodsMenu

                            onHandleMenuItem: function(itemId) {
                                prv.lastMethodId = itemId
                                noteInputModel.handleMenuItem(itemId)
                            }
                        }
                    }

                    StyledTextLabel {
                        x: 0
                        y: 33
                        width: pill.width
                        height: 12

                        visible: root.keyHintsVisible
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        text: Boolean(methodButton.currentItem) ? AtStyle.keyHint(methodButton.currentItem.shortcuts) : ""
                        font: AtStyle.font(9.5, Font.Medium)
                        color: AtStyle.text3
                    }

                    AtDivider {
                        id: methodDivider

                        x: pill.width + 2
                        y: 5
                        lineHeight: 22
                        sideMargin: 6
                    }
                }

                // ----- the tools, in the groups of the toolbar -----

                Repeater {
                    model: noteInputModel

                    delegate: Row {
                        id: cell

                        readonly property var item: model.itemRole
                        readonly property bool isMethod: prv.isMethod(item)
                        readonly property bool startsGroup: model.index > 0 && !isMethod && model.section !== cell.previousSection
                        readonly property string previousSection: {
                            //! NOTE: the methods are not shown here, so the group after them does not start with a divider
                            for (var i = model.index - 1; i >= 0; --i) {
                                var prev = methodsRepeater.itemAt(i)
                                if (Boolean(prev) && !prv.isMethod(prev.item)) {
                                    return prev.section
                                }
                            }
                            return model.section
                        }

                        visible: !isMethod
                        spacing: 0

                        AtDivider {
                            y: 5
                            lineHeight: 22
                            sideMargin: 6
                            visible: cell.startsGroup
                        }

                        AtStripButton {
                            id: btn

                            readonly property bool hasMenu: Boolean(cell.item) && cell.item.subitems.length !== 0
                            readonly property string actionCode: Boolean(cell.item) ? cell.item.code : ""
                            readonly property var glyphMetrics: contextModel.musicFontFamily.length > 0
                                                                ? contextModel.musicGlyphMetrics(btn.actionCode, btn.buttonWidth, btn.buttonHeight)
                                                                : ({ valid: false })
                            readonly property bool hasMusicGlyph: Boolean(btn.glyphMetrics && btn.glyphMetrics.valid)

                            radius: 12
                            checkedStyle: "soft"

                            keyHintsVisible: root.keyHintsVisible
                            keyHint: Boolean(cell.item) ? AtStyle.keyHint(cell.item.shortcuts) : ""

                            icon: btn.hasMusicGlyph ? IconCode.NONE : (Boolean(cell.item) ? cell.item.icon : IconCode.NONE)
                            hasMenuArrow: btn.hasMenu && Boolean(cell.item) && cell.item.code === "add"

                            checked: (Boolean(cell.item) && cell.item.checked) || menuLoader.isMenuOpened

                            toolTipTitle: Boolean(cell.item) ? cell.item.title : ""
                            toolTipDescription: Boolean(cell.item) ? cell.item.description : ""
                            toolTipShortcut: Boolean(cell.item) ? cell.item.shortcuts : ""

                            navigation.panel: root.navigationPanel
                            navigation.name: Boolean(cell.item) ? cell.item.id : ""
                            navigation.order: model.index + 1

                            onClicked: {
                                if (btn.hasMenu) {
                                    menuLoader.toggleOpened(cell.item.subitems)
                                } else {
                                    Qt.callLater(noteInputModel.handleMenuItem, cell.item.id)
                                }
                            }

                            Item {
                                x: btn.button.x
                                y: btn.button.y
                                width: btn.button.width
                                height: btn.button.height
                                visible: btn.hasMusicGlyph
                                z: 1

                                scale: btn.button.mouseArea.pressed && btn.enabled && !AtStyle.reduceMotion ? 0.965 : 1.0

                                Behavior on scale {
                                    enabled: !AtStyle.reduceMotion
                                    NumberAnimation {
                                        duration: AtStyle.motionFast
                                        easing.type: Easing.OutCubic
                                    }
                                }

                                Text {
                                    text: btn.hasMusicGlyph ? btn.glyphMetrics.glyph : ""
                                    font.family: contextModel.musicFontFamily
                                    font.pixelSize: btn.hasMusicGlyph ? btn.glyphMetrics.pixelSize : 16
                                    font.letterSpacing: btn.hasMusicGlyph ? btn.glyphMetrics.letterSpacing : 0
                                    color: btn.button.effectiveContentColor
                                    horizontalAlignment: Text.AlignLeft
                                    verticalAlignment: Text.AlignTop
                                    elide: Text.ElideNone
                                    textFormat: Text.PlainText

                                    x: btn.hasMusicGlyph ? Math.round(parent.width / 2 - btn.glyphMetrics.inkCenterX) : 0
                                    y: btn.hasMusicGlyph ? Math.round(parent.height / 2 - baselineOffset - btn.glyphMetrics.inkCenterY) : 0

                                    Behavior on color {
                                        enabled: !AtStyle.reduceMotion
                                        ColorAnimation { duration: AtStyle.motionFast }
                                    }
                                }
                            }

                            StyledMenuLoader {
                                id: menuLoader

                                onHandleMenuItem: function(itemId) {
                                    noteInputModel.handleMenuItem(itemId)
                                }
                            }
                        }
                    }
                }
            }
        }

        // Dedicated overflow scroll cues in reserved gutters when constrained on narrow windows
        AtToolButton {
            anchors.left: parent.left
            anchors.leftMargin: 4
            y: 10

            pill: true
            width: 22
            height: 22
            shape: "chevron-left"
            visible: glassShell.isOverflowing
            enabled: flickable.contentX > 1

            onClicked: {
                flickable.contentX = Math.max(0, flickable.contentX - 160)
            }
        }

        AtToolButton {
            anchors.right: parent.right
            anchors.rightMargin: 4
            y: 10

            pill: true
            width: 22
            height: 22
            shape: "chevron-right"
            visible: glassShell.isOverflowing
            enabled: flickable.contentX < flickable.contentWidth - flickable.width - 1

            onClicked: {
                var maxScroll = Math.max(0, flickable.contentWidth - flickable.width)
                flickable.contentX = Math.min(maxScroll, flickable.contentX + 160)
            }
        }
    }

    Item {
        id: customizeAnchor
        anchors.right: parent.right
        anchors.rightMargin: 24
        anchors.bottom: parent.bottom
        width: 1
        height: 1

        NoteInputBarCustomisePopup {
            id: customizePopup
            anchorItem: ui.rootItem
        }
    }
}
