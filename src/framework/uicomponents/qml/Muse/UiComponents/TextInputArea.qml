/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2024 MuseScore BVBA and others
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
import QtQuick.Window

import Muse.Ui 1.0
import Muse.UiComponents 1.0

FocusScope {
    id: root

    property var currentText: ""

    property alias hint: valueInput.placeholderText

    property bool hasText: valueInput.text.length > 0

    property bool resizeVerticallyWithText: false

    property real textSidePadding: 12

    readonly property alias inputField: valueInput
    readonly property alias background: background

    readonly property alias mouseArea: clickableArea
    property bool containsMouse: clickableArea.containsMouse

    readonly property alias navigation: navCtrl
    readonly property alias accessible: navCtrl.accessible

    signal textChanged(var newTextValue)
    signal textEditingFinished(var newTextValue)
    signal accepted()
    signal escaped()

    function selectAll() {
        valueInput.selectAll()
    }

    function ensureActiveFocus() {
        if (Window.window && Window.window.objectName.includes("PopupWindow_QQuickView")) {
            // See also PopupWindow_QQuickView::eventFilter
            Window.window.flags &= ~Qt.WindowDoesNotAcceptFocus
            Window.window.requestActivate()
        }

        if (!root.activeFocus) {
            root.forceActiveFocus()
        }
    }

    onActiveFocusChanged: {
        if (activeFocus) {
            valueInput.forceActiveFocus()
        }
    }

    implicitHeight: root.resizeVerticallyWithText ? Math.max(valueInput.height, 90) : 90
    implicitWidth: parent.width

    height: implicitHeight

    opacity: root.enabled ? 1.0 : ui.theme.itemOpacityDisabled

    FocusListener {
        item: root
    }

    NavigationControl {
        id: navCtrl
        name: root.objectName !== "" ? root.objectName : "TextInputArea"
        enabled: root.enabled && root.visible

        accessible.role: MUAccessible.EditableText
        accessible.name: valueInput.text
        accessible.visualItem: root
        accessible.text: valueInput.text
        accessible.selectedText: valueInput.selectedText
        accessible.selectionStart: valueInput.selectionStart
        accessible.selectionEnd: valueInput.selectionEnd
        accessible.cursorPosition: valueInput.cursorPosition

        onActiveChanged: {
            if (navCtrl.active) {
                root.ensureActiveFocus()
            }
        }
    }

    QtObject {
        id: atelierPrv

        readonly property bool isAtelier: ui.theme.skin === "atelier"
        readonly property bool isAtelierDark: isAtelier && ui.theme.isDark
        readonly property bool isAtelierHighContrast: isAtelier && (ui.theme.isHighContrast || ui.theme.increaseContrast)
        readonly property bool isAtelierReduceTransparency: isAtelier && ui.theme.reduceTransparency
        readonly property int motionFast: isAtelier && !ui.theme.reduceMotion ? 110 : 0
    }

    Rectangle {
        id: background
        anchors.fill: parent

        NavigationFocusBorder { navigationCtrl: navCtrl }

        color: {
            if (!atelierPrv.isAtelier) {
                return ui.theme.textFieldColor
            }
            if (atelierPrv.isAtelierHighContrast || atelierPrv.isAtelierReduceTransparency) {
                return ui.theme.textFieldColor
            }
            if (valueInput.activeFocus) {
                return atelierPrv.isAtelierDark ? Qt.rgba(12 / 255, 13 / 255, 17 / 255, 0.62) : Qt.rgba(1, 1, 1, 0.94)
            }
            if (root.containsMouse && root.enabled) {
                return atelierPrv.isAtelierDark ? Qt.rgba(12 / 255, 13 / 255, 17 / 255, 0.54) : Qt.rgba(1, 1, 1, 0.88)
            }
            return atelierPrv.isAtelierDark ? Qt.rgba(12 / 255, 13 / 255, 17 / 255, 0.46) : Qt.rgba(1, 1, 1, 0.78)
        }

        Behavior on color {
            enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
            ColorAnimation {
                duration: atelierPrv.motionFast
                easing.type: Easing.OutCubic
            }
        }

        border.color: {
            if (!atelierPrv.isAtelier) {
                return ui.theme.controlBorderColor.valid ? ui.theme.controlBorderColor : ui.theme.strokeColor
            }
            if (valueInput.activeFocus) {
                return ui.theme.accentColor
            }
            if (atelierPrv.isAtelierHighContrast) {
                return atelierPrv.isAtelierDark ? "#FFFFFF" : "#000000"
            }
            if (root.containsMouse && root.enabled) {
                return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.22) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.22)
            }
            return atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.12) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.12)
        }

        Behavior on border.color {
            enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
            ColorAnimation { duration: atelierPrv.motionFast }
        }

        border.width: Math.max(ui.theme.borderWidth, 1)
        radius: ui.theme.controlRadius

        Rectangle {
            anchors.fill: parent
            anchors.margins: -2
            radius: parent.radius + 2
            color: "transparent"
            border.width: 2
            border.color: ui.colorWithAlphaF(ui.theme.accentColor, atelierPrv.isAtelierDark ? 0.30 : 0.22)
            opacity: atelierPrv.isAtelier && !atelierPrv.isAtelierHighContrast && valueInput.activeFocus ? 1.0 : 0.0
            visible: opacity > 0.001

            Behavior on opacity {
                enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
                NumberAnimation { duration: atelierPrv.motionFast }
            }
        }

        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: "transparent"
            border.width: atelierPrv.isAtelierHighContrast ? 2.5 : 2
            border.color: ui.theme.accentColor
            opacity: atelierPrv.isAtelier && valueInput.activeFocus ? 1.0 : 0.0
            visible: opacity > 0.001
            z: 2

            Behavior on opacity {
                enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
                NumberAnimation { duration: atelierPrv.motionFast }
            }
        }
    }

    ScrollView {
        anchors.fill: parent

        ScrollBar.vertical: StyledScrollBar {
            anchors.margins: 8
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.right: parent.right
        }

        ScrollBar.horizontal: StyledScrollBar {
            anchors.margins: 8
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right
        }

        contentWidth: valueInput.width
        contentHeight: root.resizeVerticallyWithText ? -1 : valueInput.height

        // When a TextArea component is set as a direct child of a ScrollView, the result will always be scrollable in both directions. To override this,
        // we need to place the TextArea inside an Item and manually define contentWidth/Height
        Item {
            TextArea {
                id: valueInput

                objectName: "TextArea"

                padding: root.textSidePadding

                color: ui.theme.fontPrimaryColor
                font: ui.theme.bodyFont

                background: Item {}

                focus: false
                activeFocusOnPress: false
                selectByMouse: true
                selectionColor: Utils.colorWithAlpha(ui.theme.accentColor, ui.theme.accentOpacityNormal)
                selectedTextColor: ui.theme.fontPrimaryColor
                placeholderTextColor: atelierPrv.isAtelier
                                      ? (atelierPrv.isAtelierDark ? Qt.rgba(235 / 255, 237 / 255, 245 / 255, 0.42)
                                                                  : Qt.rgba(18 / 255, 20 / 255, 26 / 255, 0.40))
                                      : Utils.colorWithAlpha(ui.theme.fontPrimaryColor, 0.3)
                visible: true

                text: root.currentText === undefined ? "" : root.currentText

                TextInputModel {
                    id: textInputModel
                }

                Component.onCompleted: {
                    textInputModel.init()
                }

                Keys.onShortcutOverride: function(event) {
                    if (readOnly) {
                        return
                    }

                    switch (event.key) {
                    case Qt.Key_Escape:
                    case Qt.Key_Space:
                    case Qt.Key_Return:
                    case Qt.Key_Enter: {
                        event.accepted = true
                        return
                    }
                    default:
                        break
                    }

                    if (textInputModel.isShortcutAllowedOverride(event.key, event.modifiers)) {
                        event.accepted = true
                    } else {
                        event.accepted = false

                        root.focus = false
                        root.textEditingFinished(valueInput.text)
                    }
                }

                Keys.onPressed: function(event) {
                    if (event.key === Qt.Key_Escape) {
                        root.focus = false
                        root.textEditingFinished(valueInput.text)
                        root.escaped()
                    }
                }

                onActiveFocusChanged: {
                    if (activeFocus) {
                        navCtrl.requestActive()
                        selectAll()
                    } else {
                        deselect()
                        root.textEditingFinished(valueInput.text)
                    }
                }

                onTextChanged: {
                    root.textChanged(text)
                }
            }
        }
    }

    states: [
        State {
            name: "HOVERED"
            when: !atelierPrv.isAtelier && root.containsMouse && !valueInput.activeFocus
            PropertyChanges { target: background; border.color: Utils.colorWithAlpha(ui.theme.accentColor, 0.6) }
        },

        State {
            name: "FOCUSED"
            when: !atelierPrv.isAtelier && valueInput.activeFocus
            PropertyChanges { target: background; border.color: ui.theme.accentColor }
        }
    ]

    MouseArea {
        id: clickableArea
        anchors.fill: parent

        enabled: root.enabled
        propagateComposedEvents: true
        hoverEnabled: true
        cursorShape: Qt.IBeamCursor

        onPressed: function(mouse) {
            root.ensureActiveFocus()
            navCtrl.requestActiveByInteraction()
            mouse.accepted = false
        }
    }
}
