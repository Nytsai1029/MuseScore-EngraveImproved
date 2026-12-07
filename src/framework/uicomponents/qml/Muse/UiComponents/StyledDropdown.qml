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

import Muse.Ui 1.0
import Muse.UiComponents 1.0

import "internal"

Item {
    id: root

    property var model: null
    property int count: Boolean(model) ? model.length : 0
    property string textRole: "text"
    property string valueRole: "value"

    property int currentIndex: -1

    property alias background: backgroundItem
    property alias itemColor: dropdownLoader.itemColor

    property string currentText: Utils.getItemValue(model, currentIndex, textRole, indeterminateText)
    property var currentValue: Utils.getItemValue(model, currentIndex, valueRole, undefined)

    property string displayText : root.currentText
    property string indeterminateText: "--"

    property int popupItemsCount: 18

    property alias dropIcon: mainItem.dropIcon
    property alias label: mainItem.label

    property alias navigation: mainItem.navigation

    property alias isOpened: dropdownLoader.isOpened

    signal activated(int index, var value)

    height: ui.theme.controlHeight
    width: 126

    function indexOfValue(value) {
        if (!root.model) {
            return -1
        }

        for (var i = 0; i < root.count; ++i) {
            var rootValue = Utils.getItemValue(root.model, i, root.valueRole)
            if (Utils.areEqual(rootValue, value)) {
                return i
            }
        }

        return -1
    }

    function indexOfText(text) {
        if (!root.model) {
            return -1
        }

        for (var i = 0; i < root.count; ++i) {
            var rootValue = Utils.getItemValue(root.model, i, root.textRole)
            if (Utils.areEqual(rootValue, text)) {
                return i
            }
        }

        return -1
    }

    function textOfValue(value) {
        if (!root.model) {
            return ""
        }

        for (var i = 0; i < root.count; ++i) {
            var rootValue = Utils.getItemValue(root.model, i, root.valueRole)
            if (Utils.areEqual(rootValue, value)) {
                return Utils.getItemValue(model, i, textRole, indeterminateText)
            }
        }

        return ""
    }

    function ensureActiveFocus() {
        if (mainItem.navigation) {
            mainItem.navigation.requestActive()
        }
    }

    Item {
        id: mainItem

        anchors.fill: parent

        property bool selected: false
        property bool insideDropdownList: false

        property alias label: labelItem
        property alias dropIcon: dropIconItem

        property color hoveredColor: backgroundItem.color

        //! NOTE: if the theme defines the border of the controls, the dropdown looks like the input fields
        readonly property bool isFieldStyle: ui.theme.controlBorderColor.valid
        readonly property bool isAtelier: ui.theme.skin === "atelier"
        readonly property bool isAtelierDark: isAtelier && ui.theme.isDark
        readonly property bool isAtelierHighContrast: isAtelier && (ui.theme.isHighContrast || ui.theme.increaseContrast)
        readonly property bool isAtelierReduceTransparency: isAtelier && ui.theme.reduceTransparency
        readonly property int atelierMotionFast: isAtelier && !ui.theme.reduceMotion ? 110 : 0

        property alias navigation: navCtrl

        NavigationControl {
            id: navCtrl

            name: mainItem.objectName != "" ? mainItem.objectName : "Dropdown"
            enabled: mainItem.enabled && mainItem.visible
            accessible.role: MUAccessible.ComboBox
            accessible.name: labelItem.text

            onActiveChanged: {
                if (!mainItem.activeFocus) {
                    mainItem.forceActiveFocus()
                }
            }

            onTriggered: mainItem.clicked()
        }

        Rectangle {
            id: backgroundItem
            anchors.fill: parent
            border.width: mainItem.isAtelier
                          ? 1
                          : (mainItem.isFieldStyle ? Math.max(ui.theme.borderWidth, 1) : ui.theme.borderWidth)
            border.color: {
                if (!mainItem.isAtelier) {
                    return mainItem.isFieldStyle ? ui.theme.controlBorderColor : ui.theme.strokeColor
                }
                if (mouseAreaItem.pressed || root.isOpened) {
                    return ui.theme.accentColor
                }
                if (mainItem.isAtelierHighContrast) {
                    return mainItem.isAtelierDark ? "#FFFFFF" : "#000000"
                }
                if (mouseAreaItem.containsMouse && mainItem.enabled) {
                    return mainItem.isAtelierDark ? Qt.rgba(1, 1, 1, 0.22) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.22)
                }
                return mainItem.isAtelierDark ? Qt.rgba(1, 1, 1, 0.12) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.12)
            }

            Behavior on border.color {
                enabled: mainItem.isAtelier && !ui.theme.reduceMotion
                ColorAnimation { duration: mainItem.atelierMotionFast }
            }

            color: {
                if (!mainItem.isAtelier) {
                    return mainItem.isFieldStyle ? ui.theme.textFieldColor : ui.theme.buttonColor
                }
                if (mainItem.isAtelierHighContrast || mainItem.isAtelierReduceTransparency) {
                    return ui.theme.textFieldColor
                }
                if (mouseAreaItem.pressed || root.isOpened) {
                    return mainItem.isAtelierDark ? Qt.rgba(1, 1, 1, 0.14) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.06)
                }
                if (mouseAreaItem.containsMouse && mainItem.enabled) {
                    return mainItem.isAtelierDark ? Qt.rgba(1, 1, 1, 0.10) : Qt.rgba(1, 1, 1, 0.92)
                }
                return mainItem.isAtelierDark ? Qt.rgba(12 / 255, 13 / 255, 17 / 255, 0.46) : Qt.rgba(1, 1, 1, 0.78)
            }

            Behavior on color {
                enabled: mainItem.isAtelier && !ui.theme.reduceMotion
                ColorAnimation {
                    duration: mainItem.atelierMotionFast
                    easing.type: Easing.OutCubic
                }
            }

            radius: ui.theme.controlRadius
            opacity: mainItem.isAtelier || mainItem.isFieldStyle ? 1.0 : 0.7

            Rectangle {
                anchors.fill: parent
                radius: parent.radius
                color: "transparent"
                border.width: mainItem.isAtelierHighContrast ? 2.5 : 2
                border.color: ui.theme.accentColor
                opacity: mainItem.isAtelier && root.isOpened ? 1.0 : 0.0
                visible: opacity > 0.001

                Behavior on opacity {
                    enabled: mainItem.isAtelier && !ui.theme.reduceMotion
                    NumberAnimation { duration: mainItem.atelierMotionFast }
                }
            }

            NavigationFocusBorder { navigationCtrl: navCtrl }
        }

        StyledTextLabel {
            id: labelItem
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: dropIconItem.left
            anchors.leftMargin: mainItem.isAtelier ? 10 : 12
            anchors.rightMargin: 6
            horizontalAlignment: Text.AlignLeft
            text: root.displayText
        }

        StyledIconLabel {
            id: dropIconItem
            anchors.verticalCenter: parent.verticalCenter
            anchors.right: parent.right
            anchors.rightMargin: 8

            iconCode: IconCode.SMALL_ARROW_DOWN
            opacity: mainItem.isAtelier
                     ? (mouseAreaItem.containsMouse || root.isOpened ? 1.0 : 0.72)
                     : 1.0

            Behavior on opacity {
                enabled: mainItem.isAtelier && !ui.theme.reduceMotion
                NumberAnimation { duration: mainItem.atelierMotionFast }
            }
        }

        MouseArea {
            id: mouseAreaItem
            anchors.fill: parent

            enabled: mainItem.enabled
            hoverEnabled: true

            onClicked: mainItem.clicked()

            onContainsMouseChanged: {
                if (!labelItem.truncated) {
                    return
                }

                if (mouseAreaItem.containsMouse) {
                    ui.tooltip.show(mainItem, labelItem.text)
                } else {
                    ui.tooltip.hide(mainItem)
                }
            }
        }

        function clicked() {
            dropdownLoader.toggleOpened(root.model)
        }

        StyledDropdownLoader {
            id: dropdownLoader

            textRole: root.textRole
            valueRole: root.valueRole

            currentIndex: root.currentIndex

            itemWidth: mainItem.width
            itemHeight: mainItem.height

            visibleItemsCount: root.popupItemsCount

            onHandleItem: function(index, value) {
                root.activated(index, value)
            }
        }

        states: [
            State {
                name: "FOCUSED_INSIDE_DROPDOWN"
                when: mainItem.insideDropdownList && navCtrl.active

                PropertyChanges {
                    target: backgroundItem
                    anchors.margins: ui.theme.navCtrlBorderWidth //this effectively cancels its child's margins and draws everything inside
                }
            },

            State {
                name: "HOVERED"
                when: !mainItem.isAtelier && mouseAreaItem.containsMouse && !mouseAreaItem.pressed

                PropertyChanges {
                    target: backgroundItem
                    opacity: mainItem.isFieldStyle ? 1.0 : ui.theme.buttonOpacityHover
                    color: mainItem.hoveredColor
                    border.color: mainItem.isFieldStyle ? Utils.colorWithAlpha(ui.theme.accentColor, 0.6)
                                                        : ui.theme.strokeColor
                }
            },

            State {
                name: "PRESSED"
                when: !mainItem.isAtelier && mouseAreaItem.pressed

                PropertyChanges {
                    target: backgroundItem
                    opacity: mainItem.isFieldStyle ? 1.0 : ui.theme.buttonOpacityHit
                    border.color: mainItem.isFieldStyle ? ui.theme.accentColor : ui.theme.strokeColor
                }
            },

            State {
                name: "SELECTED"
                when: mainItem.selected

                PropertyChanges {
                    target: backgroundItem
                    opacity: ui.theme.accentOpacityHit
                    color: ui.theme.accentColor
                }
            }
        ]
    }
}
