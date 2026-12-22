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
import Muse.UiComponents 1.0
import Muse.GraphicalEffects 1.0
import MuseScore.AppShell 1.0
import MuseScore.Atelier 1.0
import MuseScore.Project 1.0

//! NOTE: the content of the window in the Atelier Liquid Glass skin:
//! full-bleed Z0 content root (starting at y = 0), a single shared dirty-driven Liquid Glass backdrop
//! pipeline, a soft top Scroll Edge scrim, and floating Z1 toolbar capsules at the top.
AtelierShellView {
    id: root

    objectName: "WindowContent"

    readonly property alias glassBackdrop: sharedGlassBackdrop
    readonly property alias glassPopover: sharedGlassPopover

    readonly property string pageKind: {
        switch (root.currentPageUri) {
        case "musescore://home": return "home"
        case "musescore://notation": return "score"
        case "musescore://engrave": return "score"
        case "musescore://publish": return "preview"
        case "musescore://fontdesign": return "fontdesign"
        case "musescore://devtools": return "devtools"
        }

        return ""
    }

    //! NOTE: a page is created when it is opened for the first time, and then it is kept
    property bool homeNeeded: false
    property bool scoreNeeded: false
    property bool previewNeeded: false
    property bool fontDesignNeeded: false
    property bool devToolsNeeded: false

    onPageKindChanged: {
        switch (root.pageKind) {
        case "home": root.homeNeeded = true; break
        case "score": root.scoreNeeded = true; break
        case "preview": root.previewNeeded = true; break
        case "fontdesign": root.fontDesignNeeded = true; break
        case "devtools": root.devToolsNeeded = true; break
        }
    }

    //! NOTE: where the window can do it (macOS), its title bar is merged with the toolbar (see AppWindow)
    readonly property var appWindow: root.Window.window
    readonly property bool titleBarMerged: Boolean(root.appWindow) && root.appWindow.titleBarMerged === true

    readonly property var currentPageItem: {
        switch (root.pageKind) {
        case "home": return homeLoader.item
        case "score": return scoreLoader.item
        case "preview": return previewLoader.item
        case "fontdesign": return fontDesignLoader.item
        case "devtools": return devToolsLoader.item
        }

        return null
    }

    function bumpBackdrop() {
        sharedGlassBackdrop.layoutRevision++
        sharedGlassBackdrop.markDirty(260)
    }

    onCurrentPageUriChanged: {
        sharedGlassPopover.close()
        bumpBackdrop()
        Qt.callLater(bumpBackdrop)
    }
    onCurrentPageItemChanged: {
        bumpBackdrop()
        Qt.callLater(bumpBackdrop)
    }

    onPageLoaded: {
        interactiveProvider.onPageOpened()

        if (Boolean(root.Window.window)) {
            root.Window.window.opacity = 1.0
        }

        Qt.callLater(bumpBackdrop)
    }

    function openPage(uri) {
        api.launcher.open(uri)
    }

    //! NOTE: opens the score in a mode (a page of the score). The request is kept here,
    //! because the page which makes it (the home page) is gone before the score is open
    function openScoreInPage(scorePath, displayName, pageUri) {
        scoresOpener.openScoreInPage(scorePath, displayName, pageUri)
    }

    property var openPartWindows: ({})
    property int partWindowCascade: 0

    Component {
        id: partWindowComponent
        AtelierPartWindow {}
    }

    function openPartWindow(partData) {
        if (!partData || !partData.valid || !partData.key) {
            return
        }

        var existing = openPartWindows[partData.key]
        if (existing) {
            existing.show()
            existing.raise()
            existing.requestActivate()
            return
        }

        var offset = (partWindowCascade % 6) * 28
        partWindowCascade += 1

        var props = {
            partKey: partData.key,
            partTitle: partData.title,
            pinnedNotation: partData.notation
        }

        if (root.appWindow) {
            props.x = root.appWindow.x + 60 + offset
            props.y = root.appWindow.y + 60 + offset
        }

        var win = partWindowComponent.createObject(root, props)
        if (!win) {
            return
        }

        openPartWindows[partData.key] = win
        win.closed.connect(function(key) {
            if (openPartWindows[key] === win) {
                delete openPartWindows[key]
            }
        })
        win.show()
        win.raise()
        win.requestActivate()
    }

    function closeAllPartWindows() {
        var keys = Object.keys(openPartWindows)
        for (var i = 0; i < keys.length; ++i) {
            var win = openPartWindows[keys[i]]
            if (win) {
                win.close()
            }
        }
        openPartWindows = ({})
    }

    Component.onDestruction: closeAllPartWindows()

    ScoresPageModel {
        id: scoresOpener
    }

    InteractiveProvider {
        id: interactiveProvider
        topParent: root

        onRequestedDockPage: function(uri, params) {
            root.loadPage(uri, params)
        }
    }

    AtelierContextModel {
        id: contextModel

        Component.onCompleted: {
            load()
        }
    }

    Binding {
        target: root.appWindow
        property: "titleBarHeight"
        value: toolBar.height
        when: root.titleBarMerged
    }

    // ---------- Z0 fallback neutral canvas ----------

    Rectangle {
        id: fallbackBackdrop

        anchors.fill: parent
        z: 0
        color: AtStyle.canvas
    }

    // ---------- Full-bleed page host (starts at y = 0; each page splits Z0 and Z1 siblings) ----------

    Item {
        id: body

        anchors.fill: parent
        z: 1

        Loader {
            id: homeLoader

            anchors.fill: parent
            active: root.homeNeeded
            visible: root.pageKind === "home"

            sourceComponent: AtelierHomePage {
                shell: root
                context: contextModel

                onPageRequested: function(uri) {
                    root.openPage(uri)
                }
            }
        }

        Loader {
            id: scoreLoader

            anchors.fill: parent
            active: root.scoreNeeded
            visible: root.pageKind === "score"

            sourceComponent: AtelierScorePage {
                shell: root
            }
        }

        Loader {
            id: previewLoader

            anchors.fill: parent
            active: root.previewNeeded
            visible: root.pageKind === "preview"

            sourceComponent: AtelierPreviewPage {
                shell: root
                context: contextModel
            }
        }

        Loader {
            id: fontDesignLoader

            anchors.fill: parent
            active: root.fontDesignNeeded
            visible: root.pageKind === "fontdesign"

            sourceComponent: AtelierFontDesignPage {
                shell: root
            }
        }

        Loader {
            id: devToolsLoader

            anchors.fill: parent
            active: root.devToolsNeeded
            visible: root.pageKind === "devtools"

            sourceComponent: AtelierDevToolsPage {
                shell: root
            }
        }
    }

    // ---------- Single shared dirty-driven Liquid Glass backdrop pipeline (sibling of Z0, zero recursion) ----------

    AtGlassBackdrop {
        id: sharedGlassBackdrop

        anchors.fill: parent
        z: 2

        sourceItem: (root.currentPageItem && root.currentPageItem.backdropSourceItem)
                    ? root.currentPageItem.backdropSourceItem
                    : fallbackBackdrop
        continuousLive: Boolean(root.currentPageItem) && Boolean(root.currentPageItem.backdropContinuousLive)
    }

    // ---------- Soft top Scroll Edge scrim (0-64px, non-interactive) ----------

    Rectangle {
        id: scrollEdgeScrim

        anchors.top: parent.top
        width: parent.width
        height: 64
        z: 15

        enabled: false
        visible: root.pageKind !== "devtools" && !AtStyle.highContrastEffective && !scrollEdgeBlur.active

        gradient: Gradient {
            GradientStop { position: 0.0; color: AtStyle.scrollEdgeTop }
            GradientStop { position: 0.55; color: Utils.colorWithAlpha(AtStyle.scrollEdgeTop, AtStyle.scrollEdgeTop.a * 0.45) }
            GradientStop { position: 0.84; color: Utils.colorWithAlpha(AtStyle.scrollEdgeTop, AtStyle.scrollEdgeTop.a * 0.06) }
            GradientStop { position: 1.0; color: "transparent" }
        }
    }

    //! NOTE: the bold glass: what is scrolled under the toolbar goes out of focus. It ends where the panes start
    Loader {
        id: scrollEdgeBlur

        anchors.top: parent.top
        width: parent.width
        height: AtStyle.toolBarHeight
        z: 15

        enabled: false
        active: root.pageKind !== "devtools" && AtStyle.glassBoldness > 0
                && sharedGlassBackdrop.active && Boolean(sharedGlassBackdrop.textureProvider)

        sourceComponent: ScrollEdgeEffect {
            source: sharedGlassBackdrop.textureProvider
            uvRect: Qt.vector4d(0, 0, 1, scrollEdgeBlur.height / Math.max(1, root.height))
            tint: AtStyle.scrollEdgeTop
        }
    }

    // ---------- Z1 floating top capsule toolbar ----------

    AtelierToolBar {
        id: toolBar

        anchors.top: parent.top
        width: parent.width
        height: AtStyle.toolBarHeight
        z: 20

        shell: root
        context: contextModel
        glassBackdrop: sharedGlassBackdrop

        pageItem: root.currentPageItem

        titleBarMerged: root.titleBarMerged
        leadingInset: root.titleBarMerged ? root.appWindow.titleBarLeftInset : 0
        trailingInset: root.titleBarMerged ? root.appWindow.titleBarRightInset : 0

        onTitleBarPressed: {
            root.appWindow.handleTitleBarPress()
        }

        leftPaneName: Boolean(root.currentPageItem) ? root.currentPageItem.leftPaneName : ""
        leftPaneTitle: Boolean(root.currentPageItem) ? root.currentPageItem.leftPaneTitle : ""
        rightPaneName: Boolean(root.currentPageItem) ? root.currentPageItem.rightPaneName : ""
        rightPaneTitle: Boolean(root.currentPageItem) ? root.currentPageItem.rightPaneTitle : ""

        onPageRequested: function(uri) {
            root.openPage(uri)
        }
    }

    // ---------- Z2 in-window Liquid Glass button-to-popover morphing overlay ----------

    //! NOTE: a menu lies on the panes, so it has its own picture of what is under it: the page with its panes.
    //! It is only made while a menu is shown
    AtGlassBackdrop {
        id: menuBackdrop

        anchors.fill: parent
        z: 3

        sourceItem: AtStyle.glassBoldness > 0 ? body : null
        captureWanted: sharedGlassPopover.visible
        continuousLive: sharedGlassPopover.visible
    }

    AtGlassPopover {
        id: sharedGlassPopover

        anchors.fill: parent
        z: 50
        backdrop: menuBackdrop.active ? menuBackdrop : sharedGlassBackdrop
    }
}
