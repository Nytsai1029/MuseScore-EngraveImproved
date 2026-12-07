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
import QtQuick.Window

import MuseScore.NotationScene 1.0
import MuseScore.Atelier 1.0
import Muse.UiComponents 1.0
import Muse.Ui 1.0

Rectangle {
    id: root

    readonly property bool isAtelier: ui.theme.skin === "atelier"

    property int navigationOrderStart: 0
    property int navigationOrderEnd: navigationPanel.order

    visible: false
    height: isAtelier ? 60 : 50

    color: isAtelier ? "transparent" : ui.theme.backgroundPrimaryColor

    signal closed()

    property NavigationPanel navigationPanel: NavigationPanel {
        name: "SearchPopup"
        enabled: root.visible
        direction: NavigationPanel.Horizontal
        order: root.navigationOrderStart
        accessible.name: titleLabel.text
    }

    QtObject {
        id: privateProperties

        function show() {
            visible = true
            Qt.callLater(textInputField.navigation.requestActive)
        }

        function hide() {
            visible = false
            root.closed()
        }
    }

    SearchPopupModel {
        id: model

        onShowPopupRequested: {
            privateProperties.show()
        }
    }

    Component.onCompleted: {
        model.load()
    }

    // Floating centered Liquid Glass search pill in Atelier skin
    Item {
        id: searchPill

        anchors.horizontalCenter: parent.horizontalCenter
        anchors.verticalCenter: parent.verticalCenter
        width: root.isAtelier ? Math.max(280, Math.min(parent.width - 32, 620)) : parent.width
        height: root.isAtelier ? 44 : parent.height

        StyledRectangularShadow {
            anchors.fill: pillBackdrop
            visible: root.isAtelier
                     && !AtStyle.highContrastEffective
                     && ui.isEffectsAllowed
                     && GraphicsInfo.api !== GraphicsInfo.Software
            radius: pillBackdrop.radius
            blur: AtStyle.dark ? 22 : 18
            offset.y: AtStyle.dark ? 6 : 4
            color: AtStyle.dark
                   ? Qt.rgba(0, 0, 0, 0.48)
                   : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.14)
        }

        Rectangle {
            id: pillBackdrop

            anchors.fill: parent
            visible: root.isAtelier
            radius: height / 2

            gradient: Gradient {
                GradientStop { position: 0.0; color: AtStyle.popoverTintTop }
                GradientStop { position: 1.0; color: AtStyle.popoverTintBottom }
            }

            // Inner 1px specular rim
            Rectangle {
                anchors.fill: parent
                anchors.margins: 1
                visible: !AtStyle.highContrastEffective
                radius: Math.max(0, parent.radius - 1)
                color: "transparent"
                border.width: 1
                border.color: AtStyle.specularTop
                opacity: AtStyle.dark ? 0.85 : 0.90
            }

            // Outer lock hairline
            Rectangle {
                anchors.fill: parent
                radius: parent.radius
                color: "transparent"
                border.width: AtStyle.highContrastEffective ? 1.5 : 1
                border.color: AtStyle.popoverHairline
            }
        }

        Row {
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: root.isAtelier ? 10 : 8
            anchors.right: parent.right
            anchors.rightMargin: root.isAtelier ? 10 : 8

            spacing: 8

            FlatButton {
                id: closeButton

                anchors.verticalCenter: parent.verticalCenter
                icon: IconCode.CLOSE_X_ROUNDED
                transparent: root.isAtelier

                navigation.panel: root.navigationPanel
                navigation.order: 2
                navigation.accessible.name: qsTrc("notation", "Close search")
                navigation.enabled: root.visible

                onClicked: {
                    privateProperties.hide()
                }
            }

            StyledTextLabel {
                id: titleLabel
                anchors.verticalCenter: parent.verticalCenter
                text: qsTrc("notation", "Find / Go to:")
                color: root.isAtelier ? AtStyle.text2 : ui.theme.fontPrimaryColor
            }

            TextInputField {
                id: textInputField

                anchors.verticalCenter: parent.verticalCenter
                width: root.isAtelier
                       ? Math.max(140, searchPill.width - closeButton.width - titleLabel.implicitWidth - 36)
                       : 500

                navigation.panel: root.navigationPanel
                navigation.order: 1

                onTextChanged: function(newTextValue) {
                    model.search(newTextValue)
                }

                onAccepted: {
                    Qt.callLater(privateProperties.hide)
                }

                onEscaped: {
                    Qt.callLater(privateProperties.hide)
                }
            }
        }
    }
}
