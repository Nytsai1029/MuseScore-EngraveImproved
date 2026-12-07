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
import QtQuick 2.15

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
    }

    AtGlassSurface {
        id: glassShell

        anchors.fill: parent

        tier: "strip"
        radius: AtStyle.stripRadius
        backdrop: root.glassBackdrop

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

                    Rectangle {
                        id: pill

                        readonly property bool isOn: Boolean(methodButton.checkedItem)
                        readonly property color contentColor: isOn ? "#FFFFFF" : AtStyle.text

                        width: pillRow.implicitWidth + 22
                        height: 32

                        radius: height / 2
                        color: isOn ? AtStyle.accent
                                    : (pillMouseArea.pressed ? AtStyle.controlPressed
                                                             : (pillMouseArea.containsMouse ? AtStyle.controlHover : AtStyle.controlNormal))

                        border.width: isOn || AtStyle.highContrastEffective ? 1 : 0
                        border.color: isOn
                                      ? (AtStyle.highContrastEffective ? AtStyle.accent : Qt.rgba(1, 1, 1, AtStyle.dark ? 0.24 : 0.30))
                                      : AtStyle.outerHairline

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

                        Rectangle {
                            anchors.fill: parent
                            radius: parent.radius
                            opacity: pill.isOn ? 1.0 : 0.0
                            visible: opacity > 0.001

                            Behavior on opacity {
                                enabled: !AtStyle.reduceMotion
                                NumberAnimation {
                                    duration: AtStyle.motionFast
                                    easing.type: Easing.OutCubic
                                }
                            }

                            gradient: Gradient {
                                GradientStop { position: 0.0; color: AtStyle.accentGlassTop }
                                GradientStop { position: 1.0; color: AtStyle.accentGlassBottom }
                            }
                        }

                        Rectangle {
                            anchors.top: parent.top
                            anchors.topMargin: 1
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.leftMargin: 8
                            anchors.rightMargin: 8

                            height: 1
                            visible: !AtStyle.highContrastEffective
                            color: AtStyle.specularTop
                            opacity: pill.isOn
                                     ? (pillMouseArea.containsMouse ? 0.72 : 0.48)
                                     : (pillMouseArea.containsMouse && !pillMouseArea.pressed
                                        ? (AtStyle.dark ? 0.48 : 0.70)
                                        : 0.0)

                            Behavior on opacity {
                                enabled: !AtStyle.reduceMotion
                                NumberAnimation { duration: AtStyle.motionFast }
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
