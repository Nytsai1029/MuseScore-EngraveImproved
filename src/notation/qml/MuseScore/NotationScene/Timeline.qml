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

import Muse.Ui 1.0
import MuseScore.NotationScene 1.0
import MuseScore.Atelier 1.0

Item {
    id: root

    property alias navigationSection: navPanel.section
    property alias contentNavigationPanelOrderStart: navPanel.order
    readonly property bool atelierStyle: ui.theme.skin === "atelier"

    NavigationPanel {
        id: navPanel
        name: "TimelineSection"
        direction: NavigationPanel.Vertical
        enabled: root.enabled && root.visible
    }

    Rectangle {
        anchors.fill: parent
        anchors.leftMargin: root.atelierStyle ? 8 : 0
        anchors.rightMargin: root.atelierStyle ? 8 : 0
        anchors.topMargin: root.atelierStyle ? 4 : 0
        anchors.bottomMargin: root.atelierStyle ? 8 : 0

        radius: root.atelierStyle ? AtStyle.controlRadius : 0
        color: "transparent"
        border.width: root.atelierStyle ? 1 : 0
        border.color: root.atelierStyle ? AtStyle.dividerHairline : "transparent"
        clip: root.atelierStyle

        TimelineView {
            anchors.fill: parent
            anchors.margins: root.atelierStyle ? 1 : 0
        }
    }
}
