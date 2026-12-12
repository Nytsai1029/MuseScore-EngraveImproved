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
import QtQuick.Window 2.15

import Muse.Ui 1.0
import MuseScore.AppShell 1.0
import MuseScore.Atelier 1.0
import MuseScore.NotationScene 1.0

Window {
    id: root

    property string partKey: ""
    property string partTitle: ""
    property var pinnedNotation: null

    readonly property bool isAtelier: ui.theme.skin === "atelier"
    readonly property bool unifiedMacTitleBar: isAtelier && Qt.platform.os === "osx"

    objectName: "AtelierPartWindow"

    signal closed(string partKey)

    flags: unifiedMacTitleBar
           ? (Qt.Window | Qt.ExpandedClientAreaHint | Qt.NoTitleBarBackgroundHint)
           : Qt.Window

    title: contextModel.projectTitle.length > 0
           ? root.partTitle + " - " + contextModel.projectTitle
           : root.partTitle

    width: 960
    height: 720

    minimumWidth: 640
    minimumHeight: 420

    color: isAtelier ? AtStyle.canvas : ui.theme.backgroundPrimaryColor

    AtelierContextModel {
        id: contextModel

        Component.onCompleted: {
            load()
        }
    }

    // Unified transparent macOS titlebar backing strip (click-free so native title & dragging work cleanly)
    Rectangle {
        id: unifiedTitleStrip

        visible: root.unifiedMacTitleBar
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: 32
        z: 2

        color: AtStyle.highContrastEffective
               ? AtStyle.homeSurface
               : (AtStyle.dark ? Qt.rgba(24 / 255, 25 / 255, 31 / 255, 0.88)
                               : Qt.rgba(245 / 255, 246 / 255, 249 / 255, 0.90))

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 1
            color: AtStyle.dividerHairline
        }
    }

    NotationView {
        id: notationView

        anchors.top: unifiedTitleStrip.visible ? unifiedTitleStrip.bottom : parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom

        name: "DetachedPartNotationView"
        pinnedNotation: root.pinnedNotation
        tabPanelAllowed: false
        syncViewState: false
        isMainView: false
    }

    Connections {
        target: notationView.paintView

        function onPinnedNotationInvalidated() {
            root.close()
        }
    }

    onClosing: {
        root.closed(root.partKey)
        Qt.callLater(root.destroy)
    }
}
