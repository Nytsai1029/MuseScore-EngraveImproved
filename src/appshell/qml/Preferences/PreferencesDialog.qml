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

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Preferences 1.0
import MuseScore.Atelier 1.0

import "internal"
import "internal/PreferencesSearchIndex.js" as SearchIndex

StyledDialogView {
    id: root

    readonly property bool atelierStyle: ui.theme.skin === "atelier"
    readonly property bool useNativeSidebarGlass: atelierStyle
                                                  && root.nativeGlassActive
                                                  && !AtStyle.highContrastEffective
                                                  && !AtStyle.reduceTransparency

    title: qsTrc("appshell/preferences", "Preferences")

    chromeMode: atelierStyle ? StyledDialogView.Custom : StyledDialogView.Standard
    chromeTitleBarHeight: 48

    contentWidth: atelierStyle ? 940 : 880
    contentHeight: atelierStyle ? 692 : 640
    resizable: true

    background.color: root.useNativeSidebarGlass
                      ? "transparent"
                      : (atelierStyle ? AtStyle.homeSurface : ui.theme.backgroundPrimaryColor)

    property string currentPageId: ""
    property var params: null

    property QtObject prv: QtObject {
        readonly property int sidebarWidth: root.width > 0
                                            ? Math.max(196, Math.min(236, Math.floor(root.width * 0.28)))
                                            : 236
        readonly property int headerHeight: 60
        readonly property int footerHeight: 48
        readonly property int footerBottomMargin: 14
        readonly property int contentLeft: root.atelierStyle
                                           ? (sidebarWidth + AtStyle.windowMargin + AtStyle.chromeGap)
                                           : 221

        property var availablePages: []
        property var pagesObjects: ({})
        property var pageTitles: ({})
        property string currentPageTitle: ""
        property var currentPageObj: null
        property int backdropDirtyRevision: 0

        property string pendingJumpPageId: ""
        property string pendingSectionKey: ""
        property string pendingDeepSearchQuery: ""

        readonly property bool isSearchActive: root.atelierStyle && menu.searchText.trim().length > 0
        readonly property var searchResult: isSearchActive
                                            ? SearchIndex.search(menu.searchText, availablePages, AtStyle.dark)
                                            : ({ query: "", totalMatches: 0, pageMatchCounts: {}, groups: [] })

        readonly property bool currentPageScrolled: isSearchActive
                                                    ? Boolean(searchResultsLoader.item && searchResultsLoader.item.isScrolled)
                                                    : Boolean(currentPageObj && currentPageObj.isScrolled)

        readonly property bool isBackdropScrolling: isSearchActive
                                                    ? Boolean(searchResultsLoader.item && searchResultsLoader.item.isScrolling)
                                                    : Boolean(currentPageObj && currentPageObj.isScrolling)

        readonly property string activeHeaderTitle: isSearchActive
                                                    ? qsTrc("appshell/preferences", "Search results")
                                                    : currentPageTitle

        onIsSearchActiveChanged: Qt.callLater(bumpBackdrop)
        onSearchResultChanged: Qt.callLater(bumpBackdrop)

        function syncCurrentPage() {
            currentPageTitle = pageTitles[preferencesModel.currentPageId] || ""
            currentPageObj = pagesObjects[preferencesModel.currentPageId] || null
            Qt.callLater(bumpBackdrop)
        }

        function bumpBackdrop(burstMs) {
            backdropDirtyRevision++
            if (backdropLoader.item && typeof backdropLoader.item.markDirty === "function") {
                backdropLoader.item.markDirty(burstMs !== undefined ? burstMs : 180)
            }
        }

        function handleRestart() {
            if (root.applyPreferences()) {
                preferencesModel.restartApp()
                root.hide()
            }
        }

        function applyPendingJump(pageObj) {
            if (!Boolean(pageObj) || !Boolean(pendingJumpPageId)) {
                return
            }

            var targetSection = pendingSectionKey
            var targetDeepQuery = pendingDeepSearchQuery

            pendingJumpPageId = ""
            pendingSectionKey = ""
            pendingDeepSearchQuery = ""

            if (Boolean(targetDeepQuery) && typeof pageObj.setSearchQuery === "function") {
                pageObj.setSearchQuery(targetDeepQuery)
                Qt.callLater(function() { bumpBackdrop(240) })
            } else if (Boolean(targetSection) && typeof pageObj.scrollToSetting === "function") {
                pageObj.scrollToSetting(targetSection)
                Qt.callLater(function() { bumpBackdrop(1250) })
            } else {
                Qt.callLater(bumpBackdrop)
            }
        }

        function jumpToSetting(pageId, sectionKey) {
            pendingJumpPageId = pageId
            pendingSectionKey = sectionKey
            pendingDeepSearchQuery = ""

            menu.clearSearch()

            if (preferencesModel.currentPageId !== pageId) {
                preferencesModel.currentPageId = pageId
            }

            var existingObj = pagesObjects[pageId]
            if (Boolean(existingObj)) {
                Qt.callLater(function() {
                    applyPendingJump(existingObj)
                })
            }
        }

        function jumpToDeepSearch(pageId, query) {
            pendingJumpPageId = pageId
            pendingSectionKey = ""
            pendingDeepSearchQuery = query

            menu.clearSearch()

            if (preferencesModel.currentPageId !== pageId) {
                preferencesModel.currentPageId = pageId
            }

            var existingObj = pagesObjects[pageId]
            if (Boolean(existingObj)) {
                Qt.callLater(function() {
                    applyPendingJump(existingObj)
                })
            }
        }
    }

    onWidthChanged: prv.bumpBackdrop()
    onHeightChanged: prv.bumpBackdrop()

    Shortcut {
        enabled: root.atelierStyle
        sequences: [StandardKey.Find]
        onActivated: menu.focusSearch()
    }

    Component.onCompleted: {
        preferencesModel.load(root.currentPageId)

        var pages = preferencesModel.availablePages()
        var titles = {}
        for (var i = 0; i < pages.length; ++i) {
            titles[pages[i].id] = pages[i].title || ""
        }

        prv.pageTitles = titles
        prv.availablePages = pages
        prv.syncCurrentPage()
    }

    function applyPreferences() {
        preferencesModel.apply()

        var ok = true
        var pages = root.prv.availablePages

        for (var i = 0; i < pages.length; ++i) {
            var page = pages[i]
            var obj = root.prv.pagesObjects[page.id]
            if (Boolean(obj)) {
                ok &= obj.apply()
            }
        }

        return ok
    }

    PreferencesModel {
        id: preferencesModel

        onCurrentPageIdChanged: function(currentPageId) {
            root.prv.syncCurrentPage()
        }
    }

    // Keep dirty-driven AtGlassBackdrop synchronized with active page scrolling
    Connections {
        target: root.prv.currentPageObj
        ignoreUnknownSignals: true

        function onScrollContentYChanged() {
            root.prv.bumpBackdrop()
        }

        function onScrollContentHeightChanged() {
            root.prv.bumpBackdrop()
        }
    }

    Connections {
        target: searchResultsLoader.item
        ignoreUnknownSignals: true

        function onScrollContentYChanged() {
            root.prv.bumpBackdrop()
        }
    }

    // ---------- Z0: Pure opaque content surface & lazy per-page preferences host ----------

    Item {
        id: z0Backdrop

        anchors.fill: parent

        // Keep right Z0 workspace strictly opaque; clip left sidebar well when native behind-window glass is active.
        Rectangle {
            x: root.useNativeSidebarGlass ? root.prv.contentLeft : 0
            y: 0
            width: Math.max(0, parent.width - x)
            height: parent.height
            color: root.atelierStyle ? AtStyle.homeSurface : ui.theme.backgroundPrimaryColor
        }

        // Subtle luminous ambient wash under sidebar when native behind-window glass is unavailable (Win/Linux/Software).
        Rectangle {
            visible: root.atelierStyle
                     && !root.useNativeSidebarGlass
                     && !AtStyle.highContrastEffective
                     && !AtStyle.reduceTransparency
            x: 0
            y: 0
            width: root.prv.contentLeft
            height: parent.height
            gradient: Gradient {
                GradientStop {
                    position: 0.0
                    color: Utils.colorWithAlpha(AtStyle.accent, AtStyle.dark ? 0.10 : 0.07)
                }
                GradientStop {
                    position: 0.52
                    color: AtStyle.dark ? Qt.rgba(1, 1, 1, 0.02) : Qt.rgba(1, 1, 1, 0.30)
                }
                GradientStop {
                    position: 1.0
                    color: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.14) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.04)
                }
            }
        }

        // Subtle boundary hairline where native behind-window glass meets the opaque Z0 content workspace.
        Rectangle {
            visible: root.useNativeSidebarGlass
            x: root.prv.contentLeft
            y: 0
            width: 1
            height: parent.height
            color: AtStyle.dividerHairline
        }

        Item {
            id: pagesHost

            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.bottomMargin: root.atelierStyle ? 0 : 71
            anchors.left: parent.left
            anchors.leftMargin: root.prv.contentLeft
            anchors.right: parent.right

            // Lazy visited-latched page loaders: untouched heavy tabs are never instantiated until visited.
            Repeater {
                id: pageLoaders

                model: root.prv.availablePages

                delegate: Item {
                    id: pageSlot

                    anchors.fill: parent

                    readonly property var pageInfo: modelData
                    readonly property string pageId: pageInfo.id || ""
                    readonly property bool isCurrent: preferencesModel.currentPageId === pageId
                    property bool hasBeenLoaded: false

                    visible: isCurrent && !root.prv.isSearchActive

                    function ensureLoaded() {
                        if (hasBeenLoaded || !Boolean(pageInfo.path)) {
                            return
                        }
                        hasBeenLoaded = true

                        var props = {
                            navigationSection: root.navigationSection,
                            navigationOrderStart: (index + 1) * 100,
                            pageTitle: pageInfo.title || ""
                        }

                        if (root.currentPageId === pageId && Boolean(root.params)) {
                            for (var key in root.params) {
                                props[key] = root.params[key]
                            }
                        }

                        if (pageId === "shortcuts"
                                && root.prv.pendingJumpPageId === "shortcuts"
                                && Boolean(root.prv.pendingDeepSearchQuery)) {
                            props["shortcutCodeKey"] = root.prv.pendingDeepSearchQuery
                        }

                        pageLoader.setSource("../" + pageInfo.path, props)
                    }

                    onIsCurrentChanged: {
                        if (isCurrent) {
                            ensureLoaded()
                            root.prv.syncCurrentPage()
                        }
                    }

                    Component.onCompleted: {
                        if (isCurrent) {
                            ensureLoaded()
                        }
                    }

                    Loader {
                        id: pageLoader

                        anchors.fill: parent

                        onLoaded: {
                            if (!Boolean(item)) {
                                return
                            }

                            item.hideRequested.connect(root.hide)
                            item.restartRequested.connect(root.prv.handleRestart)

                            var map = root.prv.pagesObjects
                            map[pageSlot.pageId] = item
                            root.prv.pagesObjects = map

                            if (pageSlot.isCurrent) {
                                root.prv.syncCurrentPage()
                            }

                            if (root.prv.pendingJumpPageId === pageSlot.pageId) {
                                Qt.callLater(function() {
                                    root.prv.applyPendingJump(item)
                                })
                            }
                        }
                    }
                }
            }

            // Instant grouped bilingual search results overlay (Atelier only)
            Loader {
                id: searchResultsLoader

                anchors.fill: parent
                active: root.atelierStyle && root.prv.isSearchActive
                visible: active

                sourceComponent: PreferencesSearchResults {
                    query: menu.searchText.trim()
                    searchResult: root.prv.searchResult

                    onResultSelected: function(pageId, sectionKey) {
                        root.prv.jumpToSetting(pageId, sectionKey)
                    }

                    onDeepSearchRequested: function(pageId, query) {
                        root.prv.jumpToDeepSearch(pageId, query)
                    }
                }
            }
        }
    }

    // ---------- Shared 0.5x Liquid Glass backdrop pipeline (sibling of z0Backdrop) ----------

    Loader {
        id: backdropLoader

        anchors.fill: parent
        active: root.atelierStyle

        sourceComponent: AtGlassBackdrop {
            anchors.fill: parent
            sourceItem: z0Backdrop
            dirtyRevision: root.prv.backdropDirtyRevision
            continuousLive: root.prv.isBackdropScrolling
        }
    }

    // ---------- Z1: Floating Liquid Glass sidebar, top page header, and floating bottom action pill ----------

    Item {
        id: z1Chrome

        anchors.fill: parent
        z: 10

        // Left sidebar host (floating glass pane in Atelier, flush docked in legacy skins)
        Item {
            id: sidebarHost

            x: root.atelierStyle ? AtStyle.windowMargin : 0
            y: root.atelierStyle ? AtStyle.windowMargin : 0
            width: root.atelierStyle ? root.prv.sidebarWidth : 220
            height: Math.max(0, parent.height - (root.atelierStyle ? 2 * AtStyle.windowMargin : 71))

            // Native macOS behind-window Liquid Glass floating sidebar card
            Loader {
                id: nativeSidebarGlassLoader

                anchors.fill: parent
                active: root.useNativeSidebarGlass

                sourceComponent: Item {
                    anchors.fill: parent

                    StyledRectangularShadow {
                        anchors.fill: parent
                        visible: ui.isEffectsAllowed
                                 && GraphicsInfo.api !== GraphicsInfo.Software
                                 && !AtStyle.highContrastEffective
                        radius: AtStyle.paneRadius
                        blur: AtStyle.dark ? 26 : 22
                        offset.y: AtStyle.dark ? 8 : 6
                        color: AtStyle.dark
                               ? Qt.rgba(0, 0, 0, 0.44)
                               : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.12)
                    }

                    Rectangle {
                        anchors.fill: parent
                        radius: AtStyle.paneRadius
                        gradient: Gradient {
                            GradientStop {
                                position: 0.0
                                color: AtStyle.dark
                                       ? Qt.rgba(36 / 255, 38 / 255, 46 / 255, AtStyle.isTinted ? 0.64 : 0.46)
                                       : Qt.rgba(1, 1, 1, AtStyle.isTinted ? 0.68 : 0.48)
                            }
                            GradientStop {
                                position: 1.0
                                color: AtStyle.dark
                                       ? Qt.rgba(24 / 255, 26 / 255, 33 / 255, AtStyle.isTinted ? 0.72 : 0.56)
                                       : Qt.rgba(244 / 255, 246 / 255, 251 / 255, AtStyle.isTinted ? 0.62 : 0.42)
                            }
                        }

                        // Concentric 1px inner specular highlight
                        Rectangle {
                            anchors.fill: parent
                            anchors.margins: 1
                            radius: Math.max(0, AtStyle.paneRadius - 1)
                            color: "transparent"
                            border.width: 1
                            border.color: AtStyle.specularTop
                            opacity: AtStyle.dark ? 0.85 : 0.90
                        }

                        // Outer 1px lock hairline
                        Rectangle {
                            anchors.fill: parent
                            radius: AtStyle.paneRadius
                            color: "transparent"
                            border.width: 1
                            border.color: AtStyle.outerHairline
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        acceptedButtons: Qt.NoButton
                        onWheel: function(wheel) { wheel.accepted = true }
                    }
                }
            }

            // In-window GPU/vector Liquid Glass sidebar fallback (Win/Linux/Software/Reduce Transparency)
            Loader {
                id: sidebarGlassLoader

                anchors.fill: parent
                active: root.atelierStyle && !root.useNativeSidebarGlass

                sourceComponent: AtGlassSurface {
                    anchors.fill: parent
                    tier: "pane"
                    backdrop: backdropLoader.item
                    radius: AtStyle.paneRadius

                    MouseArea {
                        anchors.fill: parent
                        acceptedButtons: Qt.NoButton
                        onWheel: function(wheel) { wheel.accepted = true }
                    }
                }
            }

            PreferencesMenu {
                id: menu

                anchors.fill: parent

                navigation.section: root.navigationSection
                navigation.order: 1

                model: preferencesModel
                availablePages: root.prv.availablePages
                pageMatchCounts: root.prv.searchResult.pageMatchCounts
                titleBarMerged: root.titleBarMerged

                onPageChosen: function(pageId) {
                    if (root.prv.isSearchActive) {
                        menu.clearSearch()
                    }
                }
            }
        }

        // Legacy vertical divider between sidebar and content
        SeparatorLine {
            visible: !root.atelierStyle
            orientation: Qt.Vertical
            x: 220
            y: 0
            height: Math.max(0, parent.height - 71)
        }

        // Atelier macOS Tahoe 26 detached floating Liquid Glass page header (y=0..36 kept click-free for window drag)
        Item {
            id: pageHeader

            visible: root.atelierStyle

            x: root.prv.contentLeft
            y: 0
            width: Math.max(0, parent.width - root.prv.contentLeft)
            height: root.prv.headerHeight

            // Soft 14px ScrollEdge feather fading scrolled preference cards beneath the header
            Rectangle {
                x: 0
                y: 54
                width: parent.width
                height: 14
                visible: !AtStyle.highContrastEffective && opacity > 0.01
                opacity: root.prv.currentPageScrolled ? 1.0 : 0.0

                gradient: Gradient {
                    GradientStop { position: 0.0; color: AtStyle.scrollEdgeTop }
                    GradientStop { position: 1.0; color: "transparent" }
                }

                Behavior on opacity {
                    enabled: !AtStyle.reduceMotion
                    NumberAnimation { duration: AtStyle.motionFast }
                }
            }

            // Detached floating Liquid Glass strip backing fading in smoothly on scroll
            Loader {
                id: pageHeaderGlassLoader

                x: 10
                y: 10
                width: Math.max(0, parent.width - 20)
                height: 44
                active: root.atelierStyle
                opacity: root.prv.currentPageScrolled ? 1.0 : 0.0
                visible: opacity > 0.01

                Behavior on opacity {
                    enabled: !AtStyle.reduceMotion
                    NumberAnimation {
                        duration: AtStyle.motionFast
                        easing.type: Easing.OutCubic
                    }
                }

                sourceComponent: AtGlassSurface {
                    anchors.fill: parent
                    tier: "strip"
                    backdrop: backdropLoader.item
                    radius: 14
                    shadowEnabled: root.prv.currentPageScrolled
                }
            }

            StyledTextLabel {
                x: 24
                y: 10
                width: Math.max(0, parent.width - 48)
                height: 44

                horizontalAlignment: Text.AlignLeft
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight

                text: root.prv.activeHeaderTitle
                font: AtStyle.font(20, Font.DemiBold)
                color: AtStyle.text
            }
        }

        // Legacy horizontal divider above buttons panel
        SeparatorLine {
            visible: !root.atelierStyle
            x: 0
            y: parent.height - 71
            width: parent.width
        }

        // Bottom action bar host (floating Liquid Glass capsule in Atelier, docked bar in legacy skins)
        Item {
            id: buttonsHost

            x: root.atelierStyle ? (root.prv.contentLeft + 24) : 0
            y: root.atelierStyle
               ? Math.max(0, parent.height - root.prv.footerHeight - root.prv.footerBottomMargin)
               : Math.max(0, parent.height - 70)
            width: root.atelierStyle
                   ? Math.max(0, parent.width - root.prv.contentLeft - 48)
                   : parent.width
            height: root.atelierStyle ? root.prv.footerHeight : 70

            Loader {
                id: footerGlassLoader

                anchors.fill: parent
                active: root.atelierStyle

                sourceComponent: AtGlassSurface {
                    anchors.fill: parent
                    tier: "pill"
                    backdrop: backdropLoader.item
                    radius: height / 2

                    MouseArea {
                        anchors.fill: parent
                        acceptedButtons: Qt.AllButtons
                        onWheel: function(wheel) { wheel.accepted = true }
                    }
                }
            }

            PreferencesButtonsPanel {
                id: buttonsPanel

                anchors.fill: parent

                navigation.section: root.navigationSection
                navigation.order: 100000

                onRevertFactorySettingsRequested: {
                    if (!preferencesModel.askForConfirmationOfPreferencesReset()) {
                        return
                    }

                    var pages = root.prv.availablePages

                    for (var i = 0; i < pages.length; ++i) {
                        var page = pages[i]
                        if (page.id === "shortcuts" || page.id === "midi-device-mapping") {
                            continue
                        }
                        var obj = root.prv.pagesObjects[page.id]
                        if (Boolean(obj)) {
                            obj.reset()
                        }
                    }

                    preferencesModel.resetFactorySettings()
                }

                onRejectRequested: {
                    preferencesModel.cancel()
                    root.reject()
                }

                onApplyRequested: {
                    if (root.applyPreferences()) {
                        root.hide()
                    }
                }
            }
        }
    }
}
