/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited and others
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
import MuseScore.NotationScene 1.0
import MuseScore.Atelier 1.0

import "internal/EngravingOptions"
import "internal/EngravingOptions/EoFilter.js" as EoFilter

//! NOTE: Style Studio v2 — Apple Liquid Glass Engraving Options dialog for Atelier:
//! Strict Z0/Z1 sibling separation (full-bleed Z0 AtStyle.homeSurface workspace + single shared
//! AtGlassBackdrop + floating Z1 16px-radius AtGlassSurface sidebar + floating bottom glass pill footer).
//! Preserves 100% of the 45 declarative pages, C++ live EngravingPreview, draggable PreviewHandles,
//! and atomic single-undo-step session semantics.
StyledDialogView {
    id: root

    //! NOTE: the page to open, by its code or by the code of a page of the style dialog; the last one if empty
    property string currentPageCode: ""
    property string currentSubPageCode: ""

    objectName: "EngravingOptionsDialog"

    readonly property bool atelierStyle: ui.theme.skin === "atelier"
    readonly property bool useNativeSidebarGlass: atelierStyle
                                                  && root.nativeGlassActive
                                                  && !AtStyle.highContrastEffective
                                                  && !AtStyle.reduceTransparency

    title: qsTrc("notation/engravingoptions", "Engraving options")

    chromeMode: atelierStyle ? StyledDialogView.Custom : StyledDialogView.Standard
    chromeTitleBarHeight: 48

    contentWidth: 1340
    contentHeight: 780
    resizable: true
    modal: true

    background.color: root.useNativeSidebarGlass ? "transparent" : AtStyle.homeSurface

    readonly property var pages: pagesList.pages

    readonly property int headerHeight: 76
    readonly property int footerHeight: 50
    readonly property int footerBottomMargin: 12
    readonly property int footerClearance: footerHeight + footerBottomMargin + 14

    //! NOTE: the widths of the side columns while the dialog is open: from the state at first,
    //! moved live by the handles and written back to the state when a drag ends;
    //! a stored width which does not fit the window is clamped where it is used
    readonly property int defaultSidebarWidth: Math.max(280, dialogState.defaultSidebarWidth)
    property int sidebarWidth: dialogState.sidebarWidth === dialogState.defaultSidebarWidth
                               ? defaultSidebarWidth
                               : dialogState.sidebarWidth
    property int previewWidth: dialogState.previewWidth
    readonly property bool hasPreviewPane: eoModel.isLoaded && (root.isFiltered || root.currentPage.hasPreview)
    readonly property real sidebarWidthShown: {
        const maxSidebar = Math.min(360, root.width - (hasPreviewPane ? 300 : 0) - 440)
        return Math.max(236, Math.min(Math.max(236, maxSidebar), sidebarWidth))
    }
    readonly property real contentLeft: AtStyle.windowMargin + sidebarWidthShown + AtStyle.chromeGap
    readonly property real previewWidthShown: {
        const maxPreview = Math.min(760, root.width - contentLeft - 420)
        return Math.max(300, Math.min(Math.max(300, maxPreview), previewWidth))
    }

    property int currentPageIndex: 0
    readonly property var currentPage: pages[currentPageIndex]
    readonly property var activePageItem: Boolean(root.currentPage.view)
                                          ? customPageLoader.item
                                          : sectionsPageLoader.item

    property string toastMessage: ""

    readonly property bool isWorkspaceScrolled: {
        if (root.isFiltered) {
            return Boolean(resultsLoader.item) && Boolean(resultsLoader.item.isScrolled)
        }
        return Boolean(activePageItem) && Boolean(activePageItem.isScrolled)
    }

    readonly property bool isBackdropScrolling: sidebarSplitHandle.isDragging
                                                || previewSplitHandle.isDragging
                                                || (Boolean(previewPaneLoader.item) && previewPaneLoader.item.isActivelyScrolling)
                                                || (root.isFiltered
                                                    ? (Boolean(resultsLoader.item) && Boolean(resultsLoader.item.isActivelyScrolling))
                                                    : (Boolean(activePageItem) && Boolean(activePageItem.isActivelyScrolling)))

    readonly property real workspaceScrollPosition: (Boolean(previewPaneLoader.item) && previewPaneLoader.visible
                                                     ? previewPaneLoader.item.scrollPosition : 0)
                                                    + (root.isFiltered
                                                       ? (Boolean(resultsLoader.item) ? resultsLoader.item.scrollPosition : 0)
                                                       : (Boolean(activePageItem) ? activePageItem.scrollPosition : 0))

    function markBackdropDirty(burstMs) {
        glassBackdrop.markDirty(burstMs !== undefined ? burstMs : 180)
    }

    function showToast(msg) {
        if (!Boolean(msg)) {
            return
        }
        toastMessage = msg
        toastTimer.restart()
    }

    onSidebarWidthShownChanged: markBackdropDirty(240)
    onPreviewWidthShownChanged: markBackdropDirty(240)
    onWorkspaceScrollPositionChanged: markBackdropDirty(180)

    //! NOTE: each page begins with its first option in the preview pane
    onCurrentPageChanged: {
        eoSession.begin(currentPage)
        Qt.callLater(markBackdropDirty)
    }

    readonly property var searchWords: EoFilter.words(sidebar.searchText)
    property bool modifiedOnly: false
    readonly property bool isFiltered: searchWords.length > 0 || modifiedOnly

    //! NOTE: the names of the style values of each page, in the order of the pages
    readonly property var pageSids: {
        var result = []
        for (var i = 0; i < pages.length; ++i) {
            if (pages[i].code === "text-styles") {
                result.push(eoModel.textStyleSids())
            } else {
                result.push(EoFilter.pageSids(pages[i]))
            }
        }
        return result
    }

    //! NOTE: map of pageCode -> sid list, computed once so C++ modifiedCountsByPage() runs in 1 batched call
    readonly property var pageSidsByCode: {
        var map = {}
        for (var i = 0; i < pages.length; ++i) {
            map[pages[i].code] = pageSids[i]
        }
        return map
    }

    //! NOTE: how many values of each page differ from their defaults (1 batched C++ call instead of 45)
    readonly property var pageModifiedCounts: {
        eoModel.revision

        var countsByCode = eoModel.isLoaded ? eoModel.modifiedCountsByPage(pageSidsByCode) : ({})
        var result = []
        for (var i = 0; i < pages.length; ++i) {
            result.push(countsByCode[pages[i].code] || 0)
        }
        return result
    }

    //! NOTE: flat { sid: true } map of modified values for O(1) JS filtering without per-option C++ round-trips
    readonly property var modifiedSids: {
        eoModel.revision
        return eoModel.isLoaded ? eoModel.modifiedSidsMap() : ({})
    }

    //! NOTE: matching text styles for the active search / changed-only filter (bilingual + camelCase)
    readonly property var matchedTextStyles: {
        eoModel.revision
        if (!isFiltered || !eoModel.isLoaded) {
            return []
        }

        var styles = eoModel.textStyles()
        var result = []
        var textStylesPageTitle = ""
        for (var p = 0; p < pages.length; ++p) {
            if (pages[p].code === "text-styles") {
                textStylesPageTitle = pages[p].title
                break
            }
        }
        for (var i = 0; i < styles.length; ++i) {
            var style = styles[i]
            if (modifiedOnly && style.modifiedCount === 0) {
                continue
            }
            if (searchWords.length > 0) {
                var haystack = EoFilter.expandSearchText(
                    style.name + " " + style.defaultName + " " + style.code + " " + textStylesPageTitle)
                if (!EoFilter.hasAllWords(haystack, searchWords)) {
                    continue
                }
            }
            result.push(style)
        }
        return result
    }

    //! NOTE: changed options across all filterable pages (including modified text styles, matching "Changed only")
    readonly property int modifiedCount: {
        var count = 0
        for (var i = 0; i < pageModifiedCounts.length; ++i) {
            if (pages[i].sections.length > 0 || pages[i].code === "text-styles") {
                count += pageModifiedCounts[i]
            }
        }
        return count
    }

    //! NOTE: changed values that "Reset all to default" actually resets (includes text styles and all-values edits)
    readonly property int resettableModifiedCount: {
        eoModel.revision
        return eoModel.isLoaded ? eoModel.resettableModifiedCount() : 0
    }

    //! NOTE: how many options of each page the search finds; all of them are found when nothing is searched
    readonly property var pageShownCounts: {
        eoModel.revision

        var result = []
        for (var i = 0; i < pages.length; ++i) {
            if (!isFiltered || !eoModel.isLoaded) {
                result.push(-1)
            } else if (pages[i].code === "text-styles") {
                result.push(matchedTextStyles.length)
            } else if (modifiedOnly && pageModifiedCounts[i] === 0) {
                result.push(0)
            } else {
                result.push(EoFilter.shownOptionCountOfPage(pages[i], searchWords, modifiedOnly, modifiedSids))
            }
        }
        return result
    }

    readonly property int shownCount: {
        var count = 0
        for (var i = 0; i < pageShownCounts.length; ++i) {
            count += Math.max(0, pageShownCounts[i])
        }
        return count
    }

    onIsFilteredChanged: {
        if (!isFiltered) {
            eoSession.begin(currentPage)
        } else if (shownCount === 0) {
            eoSession.activeOption = null
        }
        Qt.callLater(markBackdropDirty)
    }

    onShownCountChanged: {
        if (isFiltered && shownCount === 0) {
            eoSession.activeOption = null
        }
        markBackdropDirty(180)
    }

    function accept() {
        //! NOTE: ensure any focused text/number field flushes its pending edit before committing the session
        root.forceActiveFocus()
        eoModel.accept()
        root.hide()
    }

    function cancel() {
        eoModel.reject()
        root.hide()
    }

    function switchToPageSettings() {
        root.forceActiveFocus()
        eoModel.accept()
        root.hide()
        eoModel.openPageSettings()
    }

    function switchToClassicStyleDialog() {
        root.forceActiveFocus()
        eoModel.accept()
        root.hide()
        eoModel.openClassicStyleDialog()
    }

    //! NOTE: scrolls the list of the pages so that the lines of the chosen page, with its sections, are seen
    function openPage(pageIndex) {
        if (pageIndex < 0 || pageIndex >= pages.length) {
            return
        }

        if (root.isFiltered) {
            resultsLoader.item.scrollToPage(pageIndex)
            return
        }

        root.currentPageIndex = pageIndex
        root.currentSubPageCode = ""
        dialogState.lastPageCode = pages[pageIndex].code
    }

    //! NOTE: a page which a link of another page asks for, with what it is to show
    Connections {
        target: eoSession

        function onPageRequested(pageCode, subPageCode) {
            var idx = pagesList.indexOfCode(pageCode)
            if (idx < 0) {
                return
            }
            if (root.isFiltered) {
                root.modifiedOnly = false
                sidebar.clearSearch()
            }
            root.currentPageIndex = idx
            root.currentSubPageCode = subPageCode
            dialogState.lastPageCode = pages[idx].code
        }
    }

    Shortcut {
        sequences: [StandardKey.Find]
        onActivated: sidebar.focusSearch()
    }

    Timer {
        id: toastTimer
        interval: 2600
        onTriggered: root.toastMessage = ""
    }

    Component.onCompleted: {
        eoModel.load()

        var pageIndex = pagesList.indexOfCode(root.currentPageCode)
        if (pageIndex < 0) {
            pageIndex = pagesList.indexOfCode(dialogState.lastPageCode)
        }

        root.currentPageIndex = Math.max(0, pageIndex)
        dialogState.lastPageCode = pages[root.currentPageIndex].code
        Qt.callLater(markBackdropDirty)
    }

    //! NOTE: closed in any other way than by "OK" (the close button of the window, Esc): as by "Cancel"
    onClosed: {
        eoModel.reject()
    }

    //! NOTE: the enclosing option row or grid cell which owns a focused control, so the preview pane follows
    //! keyboard focus across every editor type
    function optionHostOf(item) {
        for (var current = item; Boolean(current); current = current.parent) {
            if (current.isEoOptionHost) {
                return current
            }
        }
        return null
    }

    //! NOTE: the enclosing row to bring into view when the focused control is not inside an option host
    //! (e.g. a line of AllValuesView)
    function revealItemOf(item) {
        for (var current = item; Boolean(current); current = current.parent) {
            if (current.isEoRevealItem) {
                return current
            }
        }
        return item
    }

    EngravingOptionsModel {
        id: eoModel

        onRevisionChanged: root.markBackdropDirty(180)
        onPendingChangesChanged: root.markBackdropDirty(180)
        onLiveScoreSyncChanged: root.markBackdropDirty(180)
        onStatusNotice: function(message) {
            root.showToast(message)
        }
    }

    EoSession {
        id: eoSession

        onActiveOptionChanged: root.markBackdropDirty(200)
    }

    //! NOTE: how the dialog was left — its page, its handle switch and the widths of its side columns
    EngravingOptionsDialogState {
        id: dialogState
    }

    EngravingOptionsNavigation {
        id: dialogNav

        section: root.navigationSection

        onControlActivated: function(item, highlighted) {
            var host = root.optionHostOf(item)
            if (Boolean(host)) {
                host.activate()
            }
            dialogNav.ensureVisible(item, host || root.revealItemOf(item), highlighted)
        }
    }

    EoPages {
        id: pagesList

        model: eoModel
    }

    // ----- keyboard navigation panels -----

    NavigationPanel {
        id: listNavPanel
        name: "EngravingOptionsPages"
        section: root.navigationSection
        order: 1
        direction: NavigationPanel.Vertical
        accessible.name: qsTrc("notation/engravingoptions", "Pages")
    }

    NavigationPanel {
        id: pageNavPanel
        name: "EngravingOptionsPage"
        section: root.navigationSection
        order: 3
        direction: NavigationPanel.Both
        accessible.name: root.isFiltered ? resultsTitle.text : root.currentPage.title
    }

    NavigationPanel {
        id: buttonsNavPanel
        name: "EngravingOptionsButtons"
        section: root.navigationSection
        order: 4
        direction: NavigationPanel.Horizontal
        accessible.name: qsTrc("notation/engravingoptions", "Dialog buttons")
    }

    // ---------- Z0: Opaque content workspace & live C++ engraving preview ----------

    Item {
        id: z0Backdrop

        anchors.fill: parent

        // Keep right Z0 workspace strictly opaque; clip left sidebar well when native behind-window glass is active.
        Rectangle {
            x: root.useNativeSidebarGlass ? root.contentLeft : 0
            y: 0
            width: Math.max(0, parent.width - x)
            height: parent.height
            color: AtStyle.homeSurface
        }

        // Subtle luminous ambient wash behind sidebar on platforms without native behind-window glass
        Rectangle {
            visible: !root.useNativeSidebarGlass
                     && !AtStyle.highContrastEffective
                     && !AtStyle.reduceTransparency
            x: 0
            y: 0
            width: root.contentLeft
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

        // Subtle boundary hairline where native behind-window glass meets the opaque Z0 workspace
        Rectangle {
            visible: root.useNativeSidebarGlass
            x: root.contentLeft
            y: 0
            width: 1
            height: parent.height
            color: AtStyle.dividerHairline
        }

        Item {
            id: body

            x: root.contentLeft
            y: 0
            width: Math.max(0, parent.width - x)
            height: parent.height

            clip: true

            // Lazy preview pane loader: avoids constructing C++ EngravingPreview when opening non-preview pages
            Loader {
                id: previewPaneLoader

                anchors.right: parent.right
                anchors.top: parent.top
                anchors.bottom: parent.bottom

                width: root.previewWidthShown
                active: root.hasPreviewPane
                visible: active

                sourceComponent: EoPreviewPane {
                    anchors.fill: parent

                    topInset: root.headerHeight
                    bottomInset: root.footerClearance

                    isResizing: previewSplitHandle.isDragging

                    session: eoSession
                    optionsModel: eoModel
                    dialogState: dialogState

                    navigationPanel: pageNavPanel
                }
            }

            // Lazy sections category page loader
            Loader {
                id: sectionsPageLoader

                anchors.left: parent.left
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.right: previewPaneLoader.visible ? previewPaneLoader.left : parent.right

                active: eoModel.isLoaded && !root.isFiltered && !Boolean(root.currentPage.view)
                visible: active

                sourceComponent: sectionsPageComp
            }

            // Lazy custom-view category page loader (TextStylesPage / AllValuesPage)
            Loader {
                id: customPageLoader

                anchors.left: parent.left
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.right: previewPaneLoader.visible ? previewPaneLoader.left : parent.right

                active: eoModel.isLoaded && !root.isFiltered && Boolean(root.currentPage.view)
                visible: active

                sourceComponent: customPageComp
            }

            Loader {
                id: resultsLoader

                anchors.left: parent.left
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.right: previewPaneLoader.visible ? previewPaneLoader.left : parent.right

                active: eoModel.isLoaded && root.isFiltered
                visible: active

                sourceComponent: EoResultsView {
                    pages: root.pages
                    shownCounts: root.pageShownCounts
                    matchedTextStyles: root.matchedTextStyles
                    optionsModel: eoModel
                    session: eoSession

                    topInset: root.headerHeight
                    bottomInset: root.footerClearance

                    searchWords: root.searchWords
                    modifiedOnly: root.modifiedOnly

                    navigationPanel: pageNavPanel
                }
            }

            //! NOTE: the width of the preview pane is dragged like the sidebar's;
            //! the options always keep 420 px of room
            EoSplitHandle {
                id: previewSplitHandle

                anchors.top: parent.top
                anchors.topMargin: root.headerHeight
                anchors.bottom: parent.bottom
                anchors.bottomMargin: root.footerClearance
                x: previewPaneLoader.x - width / 2
                z: 4

                inverted: true

                value: root.previewWidthShown
                minimum: 300
                maximum: Math.max(300, Math.min(760, root.width - root.contentLeft - 420))
                defaultValue: dialogState.defaultPreviewWidth

                visible: previewPaneLoader.visible

                onMoved: function(width) {
                    root.previewWidth = Math.round(width)
                }
                onDropped: {
                    dialogState.previewWidth = root.previewWidth
                }
            }

            StyledTextLabel {
                anchors.horizontalCenter: parent.horizontalCenter
                y: root.headerHeight + 72

                visible: root.isFiltered && root.shownCount === 0

                text: root.searchWords.length > 0 ? qsTrc("notation/engravingoptions", "No option matches the search")
                                                  : qsTrc("notation/engravingoptions", "No option is changed")
                font: AtStyle.font(13)
                color: AtStyle.text3
            }
        }
    }

    // ---------- Shared 0.5x Liquid Glass backdrop pipeline (strict sibling of z0Backdrop) ----------

    AtGlassBackdrop {
        id: glassBackdrop

        anchors.fill: parent
        sourceItem: z0Backdrop
        continuousLive: root.isBackdropScrolling
    }

    // ---------- Z1: Floating Liquid Glass sidebar, top page header, and floating bottom action pill ----------

    Item {
        id: z1Chrome

        anchors.fill: parent
        z: 10

        // Floating detached 16px-radius Liquid Glass sidebar pane
        Item {
            id: sidebarHost

            x: AtStyle.windowMargin
            y: AtStyle.windowMargin
            width: root.sidebarWidthShown
            height: Math.max(0, parent.height - 2 * AtStyle.windowMargin)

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

                        Rectangle {
                            anchors.fill: parent
                            anchors.margins: 1
                            radius: Math.max(0, AtStyle.paneRadius - 1)
                            color: "transparent"
                            border.width: 1
                            border.color: AtStyle.specularTop
                            opacity: AtStyle.dark ? 0.85 : 0.90
                        }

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
                active: !root.useNativeSidebarGlass

                sourceComponent: AtGlassSurface {
                    anchors.fill: parent
                    tier: "pane"
                    backdrop: glassBackdrop
                    radius: AtStyle.paneRadius

                    MouseArea {
                        anchors.fill: parent
                        acceptedButtons: Qt.NoButton
                        onWheel: function(wheel) { wheel.accepted = true }
                    }
                }
            }

            EoSidebar {
                id: sidebar

                anchors.fill: parent

                topSafeInset: root.titleBarMerged ? 40 : 0
                pages: root.pages
                currentPageIndex: root.currentPageIndex
                currentSectionIndex: Boolean(root.activePageItem) ? root.activePageItem.currentSectionIndex : -1
                pageShownCounts: root.pageShownCounts
                pageModifiedCounts: root.pageModifiedCounts
                modifiedCount: root.modifiedCount
                modifiedOnly: root.modifiedOnly
                isFiltered: root.isFiltered
                navigationPanel: listNavPanel

                onPageActivated: function(pageIndex) {
                    root.openPage(pageIndex)
                }
                onSectionActivated: function(sectionIndex) {
                    if (Boolean(root.activePageItem) && root.activePageItem.scrollToSection) {
                        root.activePageItem.scrollToSection(sectionIndex)
                    }
                }
                onModifiedOnlyToggled: {
                    root.modifiedOnly = !root.modifiedOnly
                }
                onPageSettingsRequested: {
                    root.switchToPageSettings()
                }
            }
        }

        //! NOTE: sidebar resize handle in the floating gutter; invisible at rest, lights up with accent on hover/drag
        EoSplitHandle {
            id: sidebarSplitHandle

            anchors.top: sidebarHost.top
            anchors.bottom: sidebarHost.bottom
            x: sidebarHost.x + sidebarHost.width + AtStyle.chromeGap / 2 - width / 2
            z: 12

            showRestingHairline: false

            value: root.sidebarWidthShown
            minimum: 236
            maximum: Math.max(236, Math.min(360, root.width - (root.hasPreviewPane ? 300 : 0) - 440))
            defaultValue: root.defaultSidebarWidth

            onMoved: function(width) {
                root.sidebarWidth = Math.round(width)
            }
            onDropped: {
                dialogState.sidebarWidth = root.sidebarWidth
            }
        }

        // Top page header with floating AtGlassSurface strip, 14px ScrollEdge scrim, and pure native drag zone (y=0..34)
        Item {
            id: header

            x: root.contentLeft
            y: 0
            width: Math.max(0, parent.width - x)
            height: root.headerHeight

            // Soft 14px ScrollEdge scrim beneath the floating header strip
            Rectangle {
                x: 0
                y: 70
                width: parent.width
                height: 14
                visible: !AtStyle.highContrastEffective && opacity > 0.01
                opacity: root.isWorkspaceScrolled ? 1.0 : 0.0

                gradient: Gradient {
                    GradientStop { position: 0.0; color: AtStyle.scrollEdgeTop }
                    GradientStop { position: 1.0; color: "transparent" }
                }

                Behavior on opacity {
                    enabled: !AtStyle.reduceMotion
                    NumberAnimation { duration: AtStyle.motionFast }
                }
            }

            // Detached floating Liquid Glass strip fading in smoothly on scroll (click-free in y=0..34)
            AtGlassSurface {
                id: headerGlass

                x: 10
                y: 10
                width: Math.max(0, parent.width - 20)
                height: 60
                tier: "strip"
                backdrop: glassBackdrop
                radius: 14
                shadowEnabled: root.isWorkspaceScrolled
                opacity: root.isWorkspaceScrolled ? 1.0 : 0.0
                visible: opacity > 0.01

                Behavior on opacity {
                    enabled: !AtStyle.reduceMotion
                    NumberAnimation {
                        duration: AtStyle.motionFast
                        easing.type: Easing.OutCubic
                    }
                }
            }

            Column {
                anchors.left: parent.left
                anchors.leftMargin: 24
                anchors.right: headerButtons.left
                anchors.rightMargin: 16
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 12

                spacing: 2

                StyledTextLabel {
                    width: parent.width
                    horizontalAlignment: Text.AlignLeft
                    elide: Text.ElideRight

                    text: {
                        if (!root.isFiltered) {
                            return root.currentPage.group
                        }

                        //: %n is the number of options which a search has found
                        return qsTrc("notation/engravingoptions", "%n option(s)", "", root.shownCount)
                    }
                    font: AtStyle.font(12, Font.Medium)
                    color: AtStyle.text3
                }

                StyledTextLabel {
                    id: resultsTitle

                    width: parent.width
                    horizontalAlignment: Text.AlignLeft
                    elide: Text.ElideRight

                    text: {
                        if (!root.isFiltered) {
                            return root.currentPage.title
                        }

                        return root.searchWords.length > 0 ? qsTrc("notation/engravingoptions", "Search results")
                                                           : qsTrc("notation/engravingoptions", "Changed options")
                    }
                    font: AtStyle.font(20, Font.DemiBold)
                    color: AtStyle.text
                }
            }

            // Anchored cleanly at y=36..64 so y=0..34 remains 100% pure native window drag space
            Row {
                id: headerButtons

                anchors.right: parent.right
                anchors.rightMargin: 20
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 12
                height: 28
                spacing: 8

                Rectangle {
                    id: statusToast

                    anchors.verticalCenter: parent.verticalCenter
                    visible: Boolean(root.toastMessage)
                    width: toastLabel.implicitWidth + 20
                    height: 26
                    radius: 13
                    color: AtStyle.soft
                    border.width: 1
                    border.color: AtStyle.highContrastEffective
                                  ? AtStyle.accent
                                  : Utils.colorWithAlpha(AtStyle.accent, AtStyle.dark ? 0.40 : 0.28)

                    StyledTextLabel {
                        id: toastLabel
                        anchors.centerIn: parent
                        text: root.toastMessage
                        font: AtStyle.font(12, Font.Medium)
                        color: AtStyle.ink
                    }
                }

                AtToolButton {
                    id: styleFileButton

                    anchors.verticalCenter: parent.verticalCenter
                    height: 28
                    pill: true
                    hasMenuArrow: true
                    checked: styleFileMenu.isMenuOpened
                    checkedStyle: "soft"

                    text: qsTrc("notation/engravingoptions", "Style file")
                    textFont: AtStyle.font(12, Font.Medium)
                    contentColor: AtStyle.text

                    navigation.panel: pageNavPanel
                    navigation.row: 0
                    navigation.column: 1
                    navigation.name: "StyleFileMenu"

                    onClicked: {
                        var items = [
                            { id: "load-style", title: qsTrc("notation/engravingoptions", "Load style (.mss)…") },
                            { id: "save-style", title: qsTrc("notation/engravingoptions", "Save style (.mss)…") },
                            { id: "save-default", title: qsTrc("notation/engravingoptions", "Set as default style…") },
                            { id: "", title: "" },
                            { id: "page-settings", title: qsTrc("notation/engravingoptions", "Page settings…") },
                            { id: "classic-style", title: qsTrc("notation/engravingoptions", "Classic style dialog…") }
                        ]
                        styleFileMenu.toggleOpened(items)
                    }

                    StyledMenuLoader {
                        id: styleFileMenu

                        onHandleMenuItem: function(itemId) {
                            switch (itemId) {
                            case "load-style":
                                eoModel.loadStyleFile()
                                break
                            case "save-style":
                                eoModel.saveStyleFile()
                                break
                            case "save-default":
                                eoModel.saveAsDefaultStyle()
                                break
                            case "page-settings":
                                root.switchToPageSettings()
                                break
                            case "classic-style":
                                root.switchToClassicStyleDialog()
                                break
                            }
                        }
                    }
                }

                AtOutlineButton {
                    anchors.verticalCenter: parent.verticalCenter
                    height: 28
                    pill: true
                    visible: !root.isFiltered && root.pageModifiedCounts[root.currentPageIndex] > 0

                    shape: "reset"
                    text: qsTrc("notation/engravingoptions", "Reset page")
                    textFont: AtStyle.font(12, Font.Medium)

                    navigation.panel: pageNavPanel
                    navigation.row: 0
                    navigation.column: 2
                    navigation.name: "ResetPage"

                    onClicked: {
                        eoModel.resetValues(root.pageSids[root.currentPageIndex])
                    }
                }
            }
        }

        // Floating Liquid Glass pill footer capsule
        Item {
            id: footerHost

            x: root.contentLeft + 20
            y: Math.max(0, parent.height - root.footerHeight - root.footerBottomMargin)
            width: Math.max(0, parent.width - root.contentLeft - 40)
            height: root.footerHeight

            AtGlassSurface {
                anchors.fill: parent
                tier: "pill"
                backdrop: glassBackdrop
                radius: height / 2

                MouseArea {
                    anchors.fill: parent
                    acceptedButtons: Qt.AllButtons
                    onWheel: function(wheel) { wheel.accepted = true }
                }
            }

            EoFooter {
                id: footer

                anchors.fill: parent

                optionsModel: eoModel
                modifiedCount: root.resettableModifiedCount
                navigationPanel: buttonsNavPanel

                onAcceptClicked: {
                    root.accept()
                }
                onCancelClicked: {
                    root.cancel()
                }
            }
        }
    }

    Component {
        id: sectionsPageComp

        EoPageView {
            page: root.currentPage
            optionsModel: eoModel
            session: eoSession

            topInset: root.headerHeight
            bottomInset: root.footerClearance

            navigationPanel: pageNavPanel
        }
    }

    Component {
        id: customPageComp

        //! NOTE: a page with a view of its own
        Loader {
            readonly property int currentSectionIndex: 0
            readonly property bool isScrolled: Boolean(item) && Boolean(item.isScrolled)
            readonly property bool isActivelyScrolling: Boolean(item) && Boolean(item.isActivelyScrolling)
            readonly property real scrollPosition: Boolean(item) && item.scrollPosition !== undefined
                                                   ? item.scrollPosition : 0

            function scrollToSection(sectionIndex) {
            }

            sourceComponent: root.currentPage.view

            onLoaded: {
                if (item.hasOwnProperty("page")) {
                    item.page = Qt.binding(function() { return root.currentPage })
                }

                if (item.hasOwnProperty("optionsModel")) {
                    item.optionsModel = eoModel
                }

                if (item.hasOwnProperty("navigationPanel")) {
                    item.navigationPanel = pageNavPanel
                }

                if (item.hasOwnProperty("session")) {
                    item.session = eoSession
                }

                if (item.hasOwnProperty("subPageCode")) {
                    item.subPageCode = Qt.binding(function() { return root.currentSubPageCode })
                }

                if (item.hasOwnProperty("topInset")) {
                    item.topInset = Qt.binding(function() { return root.headerHeight })
                }

                if (item.hasOwnProperty("bottomInset")) {
                    item.bottomInset = Qt.binding(function() { return root.footerClearance })
                }
            }
        }
    }
}
