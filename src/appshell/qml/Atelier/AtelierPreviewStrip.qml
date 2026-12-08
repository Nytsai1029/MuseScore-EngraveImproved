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
import MuseScore.Atelier 1.0

//! NOTE: floating contextual tool island of the Preview mode: print, export, and separate window preview
AtGlassSurface {
    id: root

    property NavigationSection navigationSection: null
    property var glassBackdrop: null

    property bool keyHintsVisible: true
    property real maxWidth: 640

    //! NOTE: the export goes through the Export pane (its settings are there)
    signal exportRequested()
    signal separateWindowRequested()

    tier: "strip"
    backdrop: root.glassBackdrop
    radius: AtStyle.stripRadius
    interactive: true

    implicitWidth: Math.min(root.maxWidth, strip.implicitWidth + 16)
    implicitHeight: strip.height + 10

    width: implicitWidth
    height: implicitHeight

    property NavigationPanel navigationPanel: NavigationPanel {
        name: "PublishToolBar"
        section: root.navigationSection
        order: 1
        enabled: root.enabled && root.visible
        accessible.name: qsTrc("publish", "Publish toolbar")
    }

    AtelierActionsModel {
        id: actions

        actionCodes: ["print", "file-export"]

        Component.onCompleted: {
            load()
        }
    }

    //! NOTE: the actions by their codes
    readonly property var items: {
        var result = {}
        var list = actions.items

        for (var i = 0; i < list.length; ++i) {
            result[list[i].code] = list[i]
        }

        return result
    }

    component ActionButton: AtStripButton {
        property string code: ""
        readonly property var item: root.items[code]

        enabled: Boolean(item) && item.enabled

        radius: 12
        text: Boolean(item) ? AtStyle.plainTitle(item.title) : ""
        textFont: AtStyle.font(12.5, Font.Medium)
        contentColor: AtStyle.text

        keyHint: Boolean(item) ? AtStyle.keyHint(item.shortcuts) : ""
        keyHintsVisible: root.keyHintsVisible

        navigation.panel: root.navigationPanel
        navigation.name: code
    }

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons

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
    }

    Flickable {
        id: flickable

        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 8

        contentWidth: strip.implicitWidth
        contentHeight: height
        flickableDirection: Flickable.HorizontalFlick
        clip: true
        interactive: contentWidth > width
        boundsBehavior: Flickable.StopAtBounds

        Row {
            id: strip

            y: 5
            spacing: 2

            ActionButton {
                code: "print"
                shape: "print"
                navigation.order: 1

                onClicked: {
                    actions.trigger(code)
                }
            }

            ActionButton {
                code: "file-export"
                shape: "export"
                navigation.order: 2

                onClicked: {
                    root.exportRequested()
                }
            }

            AtDivider {
                y: 5
                lineHeight: 22
                sideMargin: 8
            }

            AtStripButton {
                shape: "popout"
                radius: 12

                text: qsTrc("appshell", "Separate window")
                textFont: AtStyle.font(12.5, Font.Medium)
                contentColor: AtStyle.text

                toolTipTitle: qsTrc("appshell", "Show the preview as a separate window")

                keyHintsVisible: root.keyHintsVisible

                navigation.panel: root.navigationPanel
                navigation.name: "SeparateWindow"
                navigation.order: 3

                onClicked: {
                    root.separateWindowRequested()
                }
            }
        }
    }
}
