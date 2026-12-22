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

//! NOTE: a transparent zone inside a floating AtGlassSurface which shows one of several panels.
//! When more than one panel is open (or alwaysShowTabs is true), an inner sliding-thumb pill bar
//! switches between them. Entries are { "name", "title", "component", "size" }.
Item {
    id: root

    required property AtelierShellView shell
    property string pageUri: ""

    property var entries: []

    //! NOTE: whether the page is shown: nothing is kept for a page which is not
    property bool pageVisible: true

    //! NOTE: the panels which have been opened are kept, so that a pane which is opened again is there at once.
    //! Off for panels which would go on working while they can not be seen (the meters of the mixer):
    //! they are kept until the pane has closed
    property bool keepPanels: true

    //! NOTE: tabs are always shown (with the close button), even for a single panel
    property bool alwaysShowTabs: false

    property NavigationPanel tabsNavigationPanel: null
    property int tabsNavigationRow: -1
    property int tabsNavigationOrderStart: 0

    readonly property var openEntries: {
        var result = []
        for (var i = 0; i < entries.length; ++i) {
            if (root.shell.isPanelOpen(root.pageUri, entries[i].name, root.shell.panelsRevision)) {
                result.push(entries[i])
            }
        }
        return result
    }

    readonly property bool hasOpenPanels: openEntries.length > 0

    property string currentName: ""

    readonly property var currentEntry: {
        for (var i = 0; i < openEntries.length; ++i) {
            if (openEntries[i].name === root.currentName) {
                return openEntries[i]
            }
        }
        return openEntries.length > 0 ? openEntries[0] : null
    }

    //! NOTE: the panel which can be seen. It stays while the pane closes, so the pane does not go away empty
    property string shownName: ""
    readonly property string openName: Boolean(currentEntry) ? currentEntry.name : ""
    onOpenNameChanged: {
        if (root.openName !== "") {
            root.shownName = root.openName
        }
    }

    readonly property real preferredSize: Boolean(currentEntry) && Boolean(currentEntry.size) ? currentEntry.size : 200

    //! NOTE: like the panel, the tabs stay while the pane closes
    property var shownEntries: []
    readonly property bool hasTabs: root.shownEntries.length > 0
                                    && (root.alwaysShowTabs || root.shownEntries.length > 1)
    readonly property real contentY: root.hasTabs ? tabs.implicitHeight : 0

    //! NOTE: the panel which has just been opened comes to the front
    property var prevOpenNames: []
    onOpenEntriesChanged: {
        var names = []
        for (var i = 0; i < openEntries.length; ++i) {
            names.push(openEntries[i].name)
            if (prevOpenNames.indexOf(openEntries[i].name) === -1) {
                root.currentName = openEntries[i].name
            }
        }
        prevOpenNames = names

        if (openEntries.length > 0) {
            root.shownEntries = openEntries
        }
    }

    AtTabs {
        id: tabs

        width: parent.width
        visible: root.hasTabs
        enabled: root.hasOpenPanels

        model: root.shownEntries
        currentName: root.shownName

        navigationPanel: root.tabsNavigationPanel
        navigationRow: root.tabsNavigationRow
        navigationOrderStart: root.tabsNavigationOrderStart

        onActivated: function(name) {
            root.currentName = name
        }

        onCloseRequested: function(name) {
            root.shell.setPanelOpen(root.pageUri, name, false)
        }
    }

    //! NOTE: the number of the entries is the model, as the list itself is made again when a panel changes its size
    Repeater {
        model: root.entries.length

        delegate: Loader {
            id: panelLoader

            readonly property var entry: root.entries[index]
            readonly property bool isShown: Boolean(entry) && entry.name === root.shownName

            property bool wasShown: false
            onIsShownChanged: panelLoader.wasShown = panelLoader.wasShown || panelLoader.isShown
            Component.onCompleted: panelLoader.wasShown = panelLoader.isShown

            anchors.fill: parent
            anchors.topMargin: root.contentY
            clip: true

            active: root.pageVisible && (root.keepPanels ? panelLoader.wasShown : (panelLoader.isShown && root.visible))
            visible: panelLoader.isShown
            enabled: panelLoader.isShown && root.hasOpenPanels

            //! NOTE: the pane moves on while a panel is made for the first time
            asynchronous: true
            sourceComponent: Boolean(entry) ? entry.component : null

            opacity: status === Loader.Ready ? 1.0 : 0.0
            Behavior on opacity {
                enabled: !AtStyle.reduceMotion
                NumberAnimation { duration: AtStyle.motionFast }
            }
        }
    }
}
