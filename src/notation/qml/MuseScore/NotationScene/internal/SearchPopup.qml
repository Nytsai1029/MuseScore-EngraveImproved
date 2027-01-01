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

import MuseScore.NotationScene 1.0
import MuseScore.Atelier 1.0
import Muse.UiComponents 1.0
import Muse.Ui 1.0

Rectangle {
    id: root

    readonly property bool isAtelier: ui.theme.skin === "atelier"

    //! NOTE: false for a view of the score whose page has a search popup of its own
    property bool allowed: true

    //! NOTE: what is behind the glass in the Atelier skin
    property var backdrop: null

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
        if (root.allowed) {
            model.load()
        }
    }

    //! NOTE: a floating glass capsule in the Atelier skin
    Item {
        id: searchPill

        anchors.horizontalCenter: parent.horizontalCenter
        anchors.verticalCenter: parent.verticalCenter
        width: root.isAtelier ? Math.max(280, Math.min(parent.width - 32, 620)) : parent.width
        height: root.isAtelier ? 44 : parent.height

        Loader {
            anchors.fill: parent
            active: root.isAtelier

            sourceComponent: AtGlassSurface {
                tier: "pill"
                backdrop: root.backdrop

                MouseArea {
                    anchors.fill: parent
                    acceptedButtons: Qt.AllButtons
                    onWheel: function(wheel) { wheel.accepted = true }
                }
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

                background.radius: root.isAtelier ? height / 2 : ui.theme.controlRadius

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
