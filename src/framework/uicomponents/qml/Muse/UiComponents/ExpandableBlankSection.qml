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
import QtQuick
import QtQuick.Layouts

import Muse.Ui 1.0
import Muse.UiComponents 1.0

FocusScope {
    id: root

    property alias title: titleLabel.text
    property alias titleFont: titleLabel.font
    property alias titleColor: titleLabel.color

    //! NOTE: a flat section is always expanded: it has no arrow, and its title is not a control
    property bool flat: false

    property alias accessory: accessoryLoader.sourceComponent

    property bool isExpanded: true

    property alias navigation: navCtrl

    anchors.left: parent.left
    anchors.leftMargin: root.flat ? 0 : -expandButtonIcon.width / 3
    anchors.right: parent.right

    implicitWidth: expandSectionRow.implicitWidth
    implicitHeight: expandSectionRow.implicitHeight

    QtObject {
        id: atelierPrv

        readonly property bool isAtelier: ui.theme.skin === "atelier"
        readonly property bool isAtelierDark: isAtelier && ui.theme.isDark
        readonly property bool isAtelierHighContrast: isAtelier && (ui.theme.isHighContrast || ui.theme.increaseContrast)
        readonly property int motionFast: isAtelier && !ui.theme.reduceMotion ? 110 : 0
    }

    Rectangle {
        anchors.fill: parent
        anchors.leftMargin: -4
        anchors.rightMargin: -4
        anchors.topMargin: -2
        anchors.bottomMargin: -2
        visible: atelierPrv.isAtelier && !root.flat
        radius: 6
        color: {
            if (mouseArea.pressed && root.enabled) {
                return atelierPrv.isAtelierHighContrast
                       ? (atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.30) : Qt.rgba(0, 0, 0, 0.20))
                       : (atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.15) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.11))
            }
            if (mouseArea.containsMouse && root.enabled) {
                return atelierPrv.isAtelierHighContrast
                       ? (atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.20) : Qt.rgba(0, 0, 0, 0.14))
                       : (atelierPrv.isAtelierDark ? Qt.rgba(1, 1, 1, 0.09) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.065))
            }
            return "transparent"
        }

        Behavior on color {
            enabled: atelierPrv.isAtelier && !ui.theme.reduceMotion
            ColorAnimation { duration: atelierPrv.motionFast }
        }
    }

    NavigationControl {
        id: navCtrl
        name: root.title
        enabled: root.enabled && root.visible && !root.flat
        accessible.role: MUAccessible.ListItem
        accessible.name: root.title

        onTriggered: {
            root.isExpanded = !root.isExpanded
        }
    }

    NavigationFocusBorder {
        navigationCtrl: navCtrl
        drawOutsideParent: false
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent

        enabled: root.enabled && !root.flat
        hoverEnabled: true

        onClicked: {
            navigation.requestActiveByInteraction()

            root.isExpanded = !root.isExpanded
        }
    }

    RowLayout {
        id: expandSectionRow
        anchors.fill: parent

        spacing: 4

        Item {
            id: expandButton

            visible: !root.flat

            Layout.preferredWidth: expandButtonIcon.font.pixelSize
            Layout.preferredHeight: expandButtonIcon.font.pixelSize

            StyledIconLabel {
                id: expandButtonIcon

                anchors.centerIn: parent

                rotation: root.isExpanded ? 0 : -90
                opacity: atelierPrv.isAtelier ? (mouseArea.containsMouse ? 1.0 : 0.65) : 1.0

                iconCode: IconCode.SMALL_ARROW_DOWN

                Behavior on rotation {
                    NumberAnimation {
                        easing.type: atelierPrv.isAtelier ? Easing.OutCubic : Easing.OutQuad
                        duration: atelierPrv.isAtelier ? atelierPrv.motionFast : 50
                    }
                }
            }
        }

        StyledTextLabel {
            id: titleLabel
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignLeft
            font: ui.theme.bodyBoldFont
            wrapMode: Text.Wrap
        }

        Loader {
            id: accessoryLoader
            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
            visible: root.isExpanded
        }
    }

    states: [
        State {
            name: "DISABLED"
            when: !root.enabled && !root.flat

            PropertyChanges { target: root; isExpanded: false; opacity: ui.theme.itemOpacityDisabled }
        }
    ]
}
