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
import QtQuick.Layouts 1.15

import Muse.Ui 1.0
import Muse.UiComponents 1.0

Row {
    id: root

    property string type: "INFO" // "QUESTION", "INFO", "WARNING", "ERROR"

    property alias title: titleLabel.text
    property alias text: textLabel.text
    property alias textFormat: textLabel.textFormat

    property bool withIcon: false
    property alias iconCode: icon.iconCode

    property alias withDontShowAgainCheckBox: dontShowAgainCheckBox.visible

    property var buttons: []
    property var customButtons: []
    property int defaultButtonId: 0

    property alias navigation: navPanel

    signal clicked(int buttonId, bool showAgain)

    QtObject {
        id: atelierPrv

        readonly property bool isAtelier: ui.theme.skin === "atelier"
        readonly property bool isAtelierDark: isAtelier && ui.theme.isDark
        readonly property bool isAtelierHighContrast: isAtelier && (ui.theme.isHighContrast || ui.theme.increaseContrast)

        readonly property font titleFont: Qt.font({
            family: ui.theme.bodyFont.family,
            pixelSize: 15,
            weight: Font.DemiBold
        })
        readonly property font bodyFont: Qt.font({
            family: ui.theme.bodyFont.family,
            pixelSize: 13,
            weight: Font.Normal
        })

        readonly property color primaryTextColor: isAtelierHighContrast
                                                  ? (isAtelierDark ? "#FFFFFF" : "#000000")
                                                  : (isAtelierDark
                                                     ? Qt.rgba(248 / 255, 249 / 255, 252 / 255, 0.94)
                                                     : Qt.rgba(18 / 255, 20 / 255, 26 / 255, 0.90))
        readonly property color secondaryTextColor: isAtelierHighContrast
                                                    ? (isAtelierDark ? "#E8EAF2" : "#1D1F26")
                                                    : (isAtelierDark
                                                       ? Qt.rgba(235 / 255, 237 / 255, 245 / 255, 0.78)
                                                       : Qt.rgba(18 / 255, 20 / 255, 26 / 255, 0.68))

        readonly property color iconAccentColor: {
            switch (root.type) {
            case "ERROR":
                return isAtelierDark ? "#FF5B4F" : "#D9381E"
            case "WARNING":
                return isAtelierDark ? "#FF9F0A" : "#B25000"
            default:
                return ui.theme.accentColor
            }
        }

        readonly property color iconBadgeBg: {
            if (isAtelierHighContrast) {
                return isAtelierDark ? "#111318" : "#FFFFFF"
            }
            return ui.colorWithAlphaF(iconAccentColor, isAtelierDark ? 0.18 : 0.12)
        }

        readonly property color iconBadgeBorder: {
            if (isAtelierHighContrast) {
                return isAtelierDark ? "#FFFFFF" : "#000000"
            }
            return ui.colorWithAlphaF(iconAccentColor, isAtelierDark ? 0.34 : 0.22)
        }

        function applyAtelierPillButtons() {
            if (!isAtelier) {
                return
            }
            for (var i = 0; i < buttons.count; ++i) {
                var item = buttons.itemAt(i)
                if (item && !Boolean(item.isSeparator) && item.backgroundRadius !== undefined) {
                    item.backgroundRadius = Qt.binding((function(btn) {
                        return function() { return btn.height / 2 }
                    })(item))
                }
            }
        }
    }

    onCustomButtonsChanged: {
        if (!root.customButtons) {
            return
        }

        var result = []
        for (var i = 0; i < root.customButtons.length; i++) {
            var customButton = root.customButtons[i]

            var button = buttons.addButton(customButton.text, customButton.buttonId, customButton.role, customButton.isAccent, customButton.isLeftSide)

            const buttonId = customButton.buttonId
            button.clicked.connect(function() {
                root.clicked(buttonId, !dontShowAgainCheckBox.checked)
            })
        }

        atelierPrv.applyAtelierPillButtons()
    }

    function focusOnFirst() {
        var btn = buttons.firstFocusBtn
        if (btn) {
            btn.navigation.requestActive()
        }
    }

    function readInfo() {
        accessibleInfo.readInfo()
    }

    function standardIcon(type) {
        switch (type) {
        case "QUESTION": return IconCode.QUESTION
        case "INFO": return IconCode.INFO
        case "WARNING": return IconCode.WARNING
        case "ERROR": return IconCode.ERROR
        }

        return IconCode.NONE
    }

    function standardName(type) {
        switch (type) {
        case "QUESTION": return qsTrc("global", "Question")
        case "INFO": return qsTrc("global", "Information")
        case "WARNING": return qsTrc("global", "Warning")
        case "ERROR": return qsTrc("global", "Error")
        }

        return qsTrc("global", "Information")
    }

    NavigationPanel {
        id: navPanel
        name: "StandardDialog"
        order: 1
        enabled: root.enabled && root.visible
        direction: NavigationPanel.Horizontal
        accessible.role: MUAccessible.Dialog
        accessible.name: root.standardName(root.type)

        onNavigationEvent: function(event) {
            if (event.type === NavigationEvent.AboutActive) {
                var btn = buttons.firstFocusBtn
                if (Boolean(btn) && btn.enabled) {
                    event.setData("controlIndex", [ btn.navigation.row, btn.navigation.column ])
                }
            } else {
                buttons.restoreAccessibility()
                accessibleInfo.resetFocus()
            }
        }
    }

    //! NOTE By default accessibility for buttons ignored.
    // On dialog open, set focus on accessibleInfo item, so Screen Reader reads completed info for dialog.
    // On button navigation active turned on accessibility for button.
    AccessibleItem {
        id: accessibleInfo
        accessibleParent: navPanel.accessible
        visualItem: root
        role: MUAccessible.Button
        name: root.title + " " + root.text + " " + buttons.firstFocusBtn.text

        function readInfo() {
            accessibleInfo.ignored = false
            accessibleInfo.focused = true
        }

        function resetFocus() {
            accessibleInfo.ignored = true
            accessibleInfo.focused = false
        }
    }

    spacing: atelierPrv.isAtelier ? 20 : 27

    Rectangle {
        id: iconBadge

        anchors.top: parent.top
        width: 48
        height: 48
        radius: atelierPrv.isAtelier ? 14 : 0
        color: atelierPrv.isAtelier ? atelierPrv.iconBadgeBg : "transparent"
        border.width: atelierPrv.isAtelier ? (atelierPrv.isAtelierHighContrast ? 1.5 : 1) : 0
        border.color: atelierPrv.isAtelier ? atelierPrv.iconBadgeBorder : "transparent"

        visible: root.withIcon && !icon.isEmpty

        StyledIconLabel {
            id: icon

            anchors.centerIn: parent
            width: atelierPrv.isAtelier ? 28 : 48
            height: atelierPrv.isAtelier ? 28 : 48

            font.pixelSize: atelierPrv.isAtelier ? 26 : 48
            color: atelierPrv.isAtelier ? atelierPrv.iconAccentColor : ui.theme.fontPrimaryColor
            iconCode: root.standardIcon(root.type)
        }
    }

    Column {
        // Unclear why "+ 1" is needed; apparently implicitWidth is incorrect
        readonly property real textsImplicitWidth: Math.max(titleLabel.implicitWidth,
                                                            textLabel.implicitWidth,
                                                            dontShowAgainCheckBox.implicitWidth) + 1

        // Allow the text to make the dialog wider, but not too much wider
        readonly property real textsImplicitWidthBounded: Math.min(420, textsImplicitWidth)

        // But if the buttons need more space, then the dialog becomes as wide as necessary
        width: Math.max(buttons.implicitWidth, textsImplicitWidthBounded)

        spacing: atelierPrv.isAtelier ? 20 : 18

        Column {
            width: parent.width
            height: Math.max(implicitHeight, 32)
            spacing: atelierPrv.isAtelier ? 10 : 18

            StyledTextLabel {
                id: titleLabel
                width: parent.width

                font: atelierPrv.isAtelier ? atelierPrv.titleFont : ui.theme.largeBodyBoldFont
                color: atelierPrv.isAtelier ? atelierPrv.primaryTextColor : ui.theme.fontPrimaryColor
                horizontalAlignment: Text.AlignLeft
                wrapMode: Text.Wrap

                visible: !isEmpty
            }

            StyledTextLabel {
                id: textLabel
                width: parent.width

                font: atelierPrv.isAtelier ? atelierPrv.bodyFont : ui.theme.bodyFont
                color: atelierPrv.isAtelier
                       ? (titleLabel.visible ? atelierPrv.secondaryTextColor : atelierPrv.primaryTextColor)
                       : ui.theme.fontPrimaryColor
                lineHeight: atelierPrv.isAtelier ? 1.35 : 1.0
                horizontalAlignment: Text.AlignLeft
                wrapMode: Text.Wrap

                visible: !isEmpty
            }

            CheckBox {
                id: dontShowAgainCheckBox
                width: parent.width
                visible: false

                text: qsTrc("global", "Don’t show this message again")
                checked: false

                navigation.panel: navPanel
                navigation.column: buttons.count + 1

                onClicked: {
                    checked = !checked
                }
            }
        }

        ButtonBox {
            id: buttons

            width: parent.width

            buttons: root.buttons
            clip: false

            navigationPanel: navPanel
            isAccessibilityDisabledWhenInit: true

            onCountChanged: atelierPrv.applyAtelierPillButtons()
            Component.onCompleted: atelierPrv.applyAtelierPillButtons()

            onStandardButtonClicked: function(buttonId) {
                root.clicked(buttonId, !dontShowAgainCheckBox.checked)
            }
        }
    }
}
