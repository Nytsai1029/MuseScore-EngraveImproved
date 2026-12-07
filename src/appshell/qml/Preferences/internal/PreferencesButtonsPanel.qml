/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited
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
import MuseScore.Atelier 1.0

Rectangle {
    id: root

    readonly property bool atelierStyle: ui.theme.skin === "atelier"

    color: atelierStyle ? "transparent" : ui.theme.backgroundPrimaryColor

    property NavigationPanel navigation: NavigationPanel {
        name: "PreferencesButtonsPanel"
        enabled: root.enabled && root.visible
        direction: NavigationPanel.Horizontal

        onNavigationEvent: function(event) {
            if (event.type === NavigationEvent.AboutActive) {
                if (root.atelierStyle) {
                    event.setData("controlIndex", [0, prv.okFirst ? 1 : 2])
                } else if (legacyButtonBoxLoader.item && Boolean(legacyButtonBoxLoader.item.firstFocusBtn)
                           && legacyButtonBoxLoader.item.firstFocusBtn.enabled) {
                    var btn = legacyButtonBoxLoader.item.firstFocusBtn
                    event.setData("controlIndex", [btn.navigation.row, btn.navigation.column])
                }
            }
        }
    }

    signal revertFactorySettingsRequested()
    signal applyRequested()
    signal rejectRequested()

    QtObject {
        id: prv

        readonly property bool okFirst: Qt.platform.os === "windows"
    }

    // ---------- Legacy ButtonBox (default / dorico skins) ----------

    Loader {
        id: legacyButtonBoxLoader

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        anchors.margins: 20

        active: !root.atelierStyle

        sourceComponent: ButtonBox {
            navigationPanel: root.navigation

            buttons: [ ButtonBoxModel.Cancel, ButtonBoxModel.Ok ]

            FlatButton {
                text: qsTrc("appshell/preferences", "Reset preferences")
                buttonRole: ButtonBoxModel.CustomRole
                buttonId: ButtonBoxModel.CustomButton + 1
                isLeftSide: true

                onClicked: {
                    root.revertFactorySettingsRequested()
                }
            }

            onStandardButtonClicked: function(buttonId) {
                if (buttonId === ButtonBoxModel.Cancel) {
                    root.rejectRequested()
                } else if (buttonId === ButtonBoxModel.Ok) {
                    root.applyRequested()
                }
            }
        }
    }

    // ---------- Atelier floating glass capsule action buttons ----------

    Loader {
        id: atelierButtonsLoader

        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 8

        active: root.atelierStyle

        sourceComponent: Item {
            anchors.fill: parent

            component ActionPillButton: Item {
                id: pillBtn

                property string text: ""
                property string shape: ""
                property bool primary: false
                property bool subtle: false
                property int minWidth: 78
                property int navigationColumn: 0
                property string navigationName: ""

                signal clicked()

                readonly property real contentWidth: (btnIcon.visible ? btnIcon.width + 6 : 0) + btnLabel.implicitWidth
                implicitWidth: Math.max(minWidth, contentWidth + 28)
                width: implicitWidth
                height: 32

                NavigationControl {
                    id: btnNav

                    name: pillBtn.navigationName !== "" ? pillBtn.navigationName : pillBtn.text
                    panel: root.navigation
                    row: 0
                    column: pillBtn.navigationColumn
                    enabled: pillBtn.enabled && pillBtn.visible

                    accessible.role: MUAccessible.Button
                    accessible.name: pillBtn.text

                    onTriggered: pillBtn.clicked()
                }

                Rectangle {
                    anchors.fill: parent
                    radius: height / 2

                    scale: btnMouse.pressed && !AtStyle.reduceMotion ? 0.97 : 1.0

                    Behavior on scale {
                        enabled: !AtStyle.reduceMotion
                        NumberAnimation {
                            duration: AtStyle.motionFast
                            easing.type: Easing.OutCubic
                        }
                    }

                    visible: !pillBtn.primary
                    color: {
                        if (btnMouse.pressed) {
                            return AtStyle.controlPressed
                        }
                        if (btnMouse.containsMouse) {
                            return AtStyle.controlHover
                        }
                        return pillBtn.subtle ? "transparent" : AtStyle.controlNormal
                    }

                    Behavior on color {
                        enabled: !AtStyle.reduceMotion
                        ColorAnimation { duration: AtStyle.motionFast }
                    }

                    border.width: {
                        if (AtStyle.highContrastEffective) {
                            return 1.5
                        }
                        return pillBtn.subtle ? (btnMouse.containsMouse ? 1 : 0) : 1
                    }
                    border.color: {
                        if (AtStyle.highContrastEffective) {
                            return AtStyle.text
                        }
                        return btnMouse.containsMouse ? AtStyle.segmentedThumbBorder : AtStyle.dividerHairline
                    }

                    Behavior on border.color {
                        enabled: !AtStyle.reduceMotion
                        ColorAnimation { duration: AtStyle.motionFast }
                    }

                    Rectangle {
                        anchors.top: parent.top
                        anchors.topMargin: 1
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.leftMargin: 10
                        anchors.rightMargin: 10

                        height: 1
                        visible: !AtStyle.highContrastEffective && (!pillBtn.subtle || btnMouse.containsMouse) && !btnMouse.pressed
                        color: AtStyle.specularTop
                        opacity: AtStyle.dark ? 0.45 : 0.72
                    }

                    NavigationFocusBorder {
                        navigationCtrl: btnNav
                        border.color: AtStyle.focusRing
                        border.width: AtStyle.highContrastEffective ? 2.5 : 2
                    }
                }

                Rectangle {
                    anchors.fill: parent
                    radius: height / 2

                    scale: btnMouse.pressed && !AtStyle.reduceMotion ? 0.97 : 1.0

                    Behavior on scale {
                        enabled: !AtStyle.reduceMotion
                        NumberAnimation {
                            duration: AtStyle.motionFast
                            easing.type: Easing.OutCubic
                        }
                    }

                    visible: pillBtn.primary
                    gradient: Gradient {
                        GradientStop {
                            position: 0.0
                            color: AtStyle.highContrastEffective
                                   ? AtStyle.accent
                                   : (btnMouse.pressed
                                      ? Qt.darker(AtStyle.accentGlassTop, 1.08)
                                      : (btnMouse.containsMouse ? Qt.lighter(AtStyle.accentGlassTop, 1.06) : AtStyle.accentGlassTop))
                        }
                        GradientStop {
                            position: 1.0
                            color: AtStyle.highContrastEffective
                                   ? AtStyle.accent
                                   : (btnMouse.pressed
                                      ? Qt.darker(AtStyle.accentGlassBottom, 1.08)
                                      : (btnMouse.containsMouse ? Qt.lighter(AtStyle.accentGlassBottom, 1.06) : AtStyle.accentGlassBottom))
                        }
                    }

                    border.width: AtStyle.highContrastEffective ? 1.5 : 1
                    border.color: AtStyle.highContrastEffective
                                  ? AtStyle.text
                                  : Qt.rgba(0, 0, 0, AtStyle.dark ? 0.28 : 0.10)

                    Rectangle {
                        anchors.top: parent.top
                        anchors.topMargin: 1
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.leftMargin: 10
                        anchors.rightMargin: 10

                        height: 1
                        visible: !AtStyle.highContrastEffective
                        color: Qt.rgba(1, 1, 1, 0.36)
                    }

                    NavigationFocusBorder {
                        navigationCtrl: btnNav
                        border.color: AtStyle.focusRing
                        border.width: AtStyle.highContrastEffective ? 2.5 : 2
                    }
                }

                Row {
                    anchors.centerIn: parent
                    spacing: 6

                    scale: btnMouse.pressed && !AtStyle.reduceMotion ? 0.97 : 1.0

                    Behavior on scale {
                        enabled: !AtStyle.reduceMotion
                        NumberAnimation {
                            duration: AtStyle.motionFast
                            easing.type: Easing.OutCubic
                        }
                    }

                    AtIcon {
                        id: btnIcon

                        anchors.verticalCenter: parent.verticalCenter
                        size: 13
                        name: pillBtn.shape
                        visible: !isEmpty
                        color: pillBtn.primary
                               ? "#FFFFFF"
                               : (pillBtn.subtle && !btnMouse.containsMouse ? AtStyle.text2 : AtStyle.text)

                        Behavior on color {
                            enabled: !AtStyle.reduceMotion
                            ColorAnimation { duration: AtStyle.motionFast }
                        }
                    }

                    StyledTextLabel {
                        id: btnLabel

                        anchors.verticalCenter: parent.verticalCenter
                        text: pillBtn.text
                        font: AtStyle.font(13, pillBtn.primary ? Font.DemiBold : Font.Medium)
                        color: pillBtn.primary
                               ? "#FFFFFF"
                               : (pillBtn.subtle && !btnMouse.containsMouse ? AtStyle.text2 : AtStyle.text)

                        Behavior on color {
                            enabled: !AtStyle.reduceMotion
                            ColorAnimation { duration: AtStyle.motionFast }
                        }
                    }
                }

                MouseArea {
                    id: btnMouse

                    anchors.fill: parent
                    hoverEnabled: true

                    onClicked: {
                        btnNav.requestActiveByInteraction()
                        pillBtn.clicked()
                    }
                }
            }

            ActionPillButton {
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter

                subtle: true
                minWidth: 0
                shape: "reset"
                text: qsTrc("appshell/preferences", "Reset preferences")
                navigationName: "ResetPreferencesButton"
                navigationColumn: 0

                onClicked: root.revertFactorySettingsRequested()
            }

            Row {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                spacing: 8

                ActionPillButton {
                    visible: prv.okFirst
                    primary: true
                    text: qsTrc("global", "OK")
                    navigationName: "OkButton"
                    navigationColumn: 1

                    onClicked: root.applyRequested()
                }

                ActionPillButton {
                    text: qsTrc("global", "Cancel")
                    navigationName: "CancelButton"
                    navigationColumn: prv.okFirst ? 2 : 1

                    onClicked: root.rejectRequested()
                }

                ActionPillButton {
                    visible: !prv.okFirst
                    primary: true
                    text: qsTrc("global", "OK")
                    navigationName: "OkButton"
                    navigationColumn: 2

                    onClicked: root.applyRequested()
                }
            }
        }
    }
}
