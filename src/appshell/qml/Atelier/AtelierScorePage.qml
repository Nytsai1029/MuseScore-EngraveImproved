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

import MuseScore.NotationScene 1.0
import MuseScore.Palette 1.0
import MuseScore.Inspector 1.0
import MuseScore.InstrumentsScene 1.0
import MuseScore.Playback 1.0
import MuseScore.Symbols 1.0

//! NOTE: full-bleed Liquid Glass score studio page.
//! Strictly separates Z0 (z0Backdrop: neutral canvas + full-bleed NotationView with safe viewport insets)
//! from Z1 (z1Chrome: floating contextual strip, detached left/right glass panes, floating bottom drawer,
//! detached dual status pills, and hover-pill pane resizers).
Item {
    id: root

    required property AtelierShellView shell

    readonly property Item backdropSourceItem: z0Backdrop
    readonly property var glassBackdrop: Boolean(root.shell) ? root.shell.glassBackdrop : null

    //! NOTE: "input" (the notes and what is added to them) or "engrave" (where everything sits).
    //! The score stays where it is, the tools around it change
    property string mode: "input"
    readonly property bool isEngrave: root.mode === "engrave"

    property bool modeHintDismissed: false

    function markBackdropDirty(burstMs) {
        if (root.glassBackdrop) {
            root.glassBackdrop.markDirty(burstMs)
        }
    }

    onIsEngraveChanged: {
        //! NOTE: the preview of the selected systems is a tool of the Engrave mode
        if (!root.isEngrave && Boolean(root.notationView)) {
            root.notationView.hideLinePreview()
        }
        markBackdropDirty(220)
    }

    Connections {
        target: root.notationView
        ignoreUnknownSignals: true

        function onContentRevisionChanged() { root.markBackdropDirty(320) }
    }

    readonly property string inputUri: "musescore://notation"
    readonly property string engraveUri: "musescore://engrave"
    readonly property string pageUri: root.isEngrave ? root.engraveUri : root.inputUri

    //! NOTE: the tools of the Engrave mode are created when the mode is opened for the first time,
    //! or little by little while nothing else happens, so that the mode is there at once
    property bool engraveNeeded: false

    Timer {
        interval: 2500
        running: root.visible && !root.engraveNeeded && Boolean(root.notationView)
        onTriggered: root.engraveNeeded = true
    }

    function updateMode() {
        if (root.shell.currentPageUri === root.engraveUri) {
            root.engraveNeeded = true
            root.mode = "engrave"
        } else if (root.shell.currentPageUri === root.inputUri) {
            root.mode = "input"
        }
    }

    Connections {
        target: root.shell

        function onCurrentPageUriChanged() {
            root.updateMode()
        }
    }

    //! NOTE: what is around the panes moves together with them. Not on the software renderer, which leaves traces
    //! of the icons that move, and not while the page opens: the first place of the score is found from the place
    //! where the panes will be
    readonly property bool layoutGlides: root.isLayoutReady && GraphicsInfo.api !== GraphicsInfo.Software
    readonly property bool panesMove: leftPaneSpring.running || rightPaneSpring.running || drawerSpring.running
    property bool isLayoutReady: false

    Timer {
        interval: 600
        repeat: true
        running: root.visible && !root.isLayoutReady
        onTriggered: root.isLayoutReady = !root.panesMove
    }

    //! NOTE: the paint view of the score (for the popups of the properties)
    property var notationView: null

    //! NOTE: the left pane has the name of the palettes in both modes, so the same action and key toggle it
    readonly property string leftPaneName: "palettesPanel"
    readonly property string leftPaneTitle: root.isEngrave ? qsTrc("appshell", "Layout") : qsTrc("appshell", "Library")
    readonly property string rightPaneName: "inspectorPanel"
    readonly property string rightPaneTitle: qsTrc("appshell", "Properties")

    function isOpen(name) {
        return root.shell.isPanelOpen(root.pageUri, name, root.shell.panelsRevision)
    }

    NotationPageModel {
        id: pageModel
    }

    property NavigationSection noteInputKeyNavSec: NavigationSection {
        name: "NoteInputSection"
        order: 2
    }

    property NavigationSection keynavLeftPanelSec: NavigationSection {
        name: "NavigationLeftPanel"
        enabled: root.visible
        order: 4
    }

    property NavigationSection keynavRightPanelSec: NavigationSection {
        name: "NavigationRightPanel"
        enabled: root.visible
        order: 6
    }

    property NavigationSection keynavBottomPanelSec: NavigationSection {
        name: "NavigationBottomPanel"
        enabled: root.visible
        order: 7
    }

    Component.onCompleted: {
        //! NOTE: the names are the ones which the actions of the app toggle (see ApplicationUiActions)
        var panels = {
            "playbackToolBar": true,
            "noteInputBar": true,
            "palettesPanel": true,
            "inspectorPanel": true,
            "instrumentsPanel": false,
            "selectionFiltersPanel": false,
            "undoHistoryPanel": false,
            "mixerPanel": false,
            "pianoKeyboardPanel": false,
            "timelinePanel": false,
            "drumsetPanel": false,
            "percussionPanel": false,
            "notationStatusBar": true
        }

        for (var name in panels) {
            root.shell.declarePanel(root.inputUri, name, panels[name])
            root.shell.declarePanel(root.engraveUri, name, panels[name])
        }

        root.updateMode()

        Qt.callLater(pageModel.init)
        markBackdropDirty(280)
    }

    // ---------- Z0 Content Layer (100% opaque, full-bleed y = 0, never contains glass) ----------

    Item {
        id: z0Backdrop

        anchors.fill: parent

        Rectangle {
            anchors.fill: parent
            color: AtStyle.canvas
        }

        Loader {
            id: notationViewLoader

            anchors.fill: parent

            //! NOTE: there is one view of the score at a time
            active: root.visible

            sourceComponent: NotationView {
                id: notationView

                name: "MainNotationView"

                isNavigatorVisible: pageModel.isNavigatorVisible
                isBraillePanelVisible: pageModel.isBraillePanelVisible
                isMainView: true
                mipmapEnabled: Boolean(root.glassBackdrop) && root.glassBackdrop.active

                //! NOTE: the open parts are chosen in the toolbar
                tabPanelAllowed: false

                //! NOTE: it would be behind the status pills and the drawer
                searchPopupAllowed: false

                //! NOTE: the score moves together with the panes, and ends at the same place as without the motion
                insetsGliding: root.layoutGlides && root.panesMove

                leftViewportInset: leftPane.layoutProgress
                                   * (leftResizer.paneWidth + AtStyle.windowMargin + AtStyle.chromeGap)
                rightViewportInset: rightPane.layoutProgress
                                    * (rightResizer.paneWidth + AtStyle.windowMargin + AtStyle.chromeGap)
                topViewportInset: AtStyle.toolBarHeight
                                  + (strip.visible ? strip.height + AtStyle.chromeGap : AtStyle.chromeGap)
                bottomViewportInset: drawer.layoutProgress * (drawer.height + AtStyle.chromeGap)
                                     + (statusBar.visible
                                        ? AtStyle.statusBarHeight + AtStyle.windowMargin + AtStyle.chromeGap
                                        : AtStyle.windowMargin)
                                     + searchPopupLoader.occupiedHeight
                deferInsetZoomUpdate: leftResizer.dragging || rightResizer.dragging
                glideZoomSteps: !AtStyle.reduceMotion

                Component.onCompleted: {
                    root.notationView = notationView.paintView
                    root.shell.setDefaultNavigationControl(notationView.defaultNavigationControl)
                }

                Component.onDestruction: {
                    root.notationView = null
                    root.shell.setDefaultNavigationControl(null)
                }
            }
        }
    }

    // ---------- Z1 Floating Glass Chrome Layer (strict sibling of z0Backdrop) ----------

    Item {
        id: z1Chrome

        anchors.fill: parent
        z: 10

        readonly property real minCenterWidth: root.width >= 1050 ? 460 : Math.max(300, root.width - 520)
        readonly property real bothOpenMaxPaneWidth: Math.max(268,
                                                              Math.min(520,
                                                                       Math.floor((root.width - minCenterWidth
                                                                                   - 2 * (AtStyle.windowMargin + AtStyle.chromeGap)) / 2)))
        readonly property real singleOpenMaxPaneWidth: Math.max(268,
                                                                Math.min(520,
                                                                         Math.floor(root.width - minCenterWidth
                                                                                    - 2 * AtStyle.windowMargin - AtStyle.chromeGap)))

        readonly property real leftOccupied: AtStyle.windowMargin
                                             + leftPane.layoutProgress * (leftResizer.paneWidth + AtStyle.chromeGap)
        readonly property real rightOccupied: AtStyle.windowMargin
                                              + rightPane.layoutProgress * (rightResizer.paneWidth + AtStyle.chromeGap)
        readonly property real centerSpanX: leftOccupied
        readonly property real centerSpanWidth: Math.max(200, root.width - leftOccupied - rightOccupied)

        // ----- Top floating contextual strip (centered between left & right panes) -----

        Item {
            id: strip

            readonly property real maxStripWidth: Math.max(160, z1Chrome.centerSpanWidth - 16)

            x: Math.round(z1Chrome.centerSpanX + (z1Chrome.centerSpanWidth - width) / 2)
            y: AtStyle.toolBarHeight
            z: 5

            width: Math.min(maxStripWidth,
                            root.isEngrave
                            ? (Boolean(engraveStripLoader.item) ? engraveStripLoader.item.implicitWidth : 0)
                            : inputStrip.implicitWidth)
            height: !visible ? 0 : (root.isEngrave ? engraveStripLoader.height : inputStrip.height)

            //! NOTE: View > Toolbars > Note input shows and hides the strip of the mode
            visible: root.isOpen("noteInputBar")

            AtelierNoteInputStrip {
                id: inputStrip

                anchors.centerIn: parent
                maxWidth: strip.maxStripWidth
                glassBackdrop: root.glassBackdrop
                glassPopover: root.shell ? root.shell.glassPopover : null

                visible: !root.isEngrave
                navigationSection: root.noteInputKeyNavSec
            }

            Loader {
                id: engraveStripLoader

                anchors.centerIn: parent
                width: Boolean(item) ? item.implicitWidth : 0
                height: Boolean(item) ? item.implicitHeight : 0

                active: root.engraveNeeded
                asynchronous: !root.isEngrave
                visible: root.isEngrave

                sourceComponent: AtelierEngraveStrip {
                    maxWidth: strip.maxStripWidth
                    glassBackdrop: root.glassBackdrop
                    navigationSection: root.noteInputKeyNavSec
                }
            }
        }

        // ----- Left floating glass pane (PaletteLibrary in Input, AtelierLayoutPane in Engrave) -----

        AtGlassSurface {
            id: leftPane

            readonly property bool isOpenState: root.isOpen("palettesPanel")

            AtSpring {
                id: leftPaneSpring
                target: leftPane.isOpenState ? 1.0 : 0.0
                preset: leftPane.isOpenState ? AtStyle.springSmooth : AtStyle.springRetract
            }

            readonly property real openProgress: Math.max(0.0, Math.min(1.0, leftPaneSpring.value))
            readonly property real layoutProgress: root.layoutGlides ? openProgress : (isOpenState ? 1.0 : 0.0)
            readonly property real slideOffset: AtStyle.reduceMotion ? 0 : -(1.0 - leftPaneSpring.value) * 12

            tier: "pane"
            radius: AtStyle.paneRadius
            backdrop: root.glassBackdrop
            clipContent: true
            materialize: openProgress

            x: AtStyle.windowMargin + slideOffset
            y: AtStyle.toolBarHeight
            width: leftResizer.paneWidth
            height: Math.max(0, parent.height - AtStyle.toolBarHeight - AtStyle.windowMargin)

            visible: openProgress > 0.001
            enabled: isOpenState

            transform: Scale {
                origin.x: 0
                origin.y: leftPane.height * 0.5
                xScale: AtStyle.reduceMotion ? 1.0 : (0.955 + 0.045 * leftPaneSpring.value)
                yScale: xScale
            }

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons
                onWheel: function(wheel) { wheel.accepted = true }
            }

            Item {
                id: libraryPane

                property string shown: "palettes"

                anchors.fill: parent

                visible: !root.isEngrave

                NavigationPanel {
                    id: librarySwitchPanel
                    name: "LibrarySwitch"
                    section: root.keynavLeftPanelSec
                    order: 1
                    enabled: libraryPane.visible
                    direction: NavigationPanel.Horizontal
                }

                AtSegmented {
                    id: librarySwitch

                    anchors.top: parent.top
                    anchors.topMargin: 10
                    anchors.horizontalCenter: parent.horizontalCenter

                    pill: true
                    segmentWidth: (leftPane.width - 20 - 2 * trackPadding - segmentSpacing) / 2
                    segmentHeight: 24

                    model: [
                        { title: qsTrc("palette", "Palettes"), value: "palettes" },
                        { title: qsTrc("symbols", "Symbols"), value: "symbols" }
                    ]
                    currentValue: libraryPane.shown

                    navigationPanel: librarySwitchPanel
                    navigationNamePrefix: "Library"

                    onActivated: function(value) {
                        libraryPane.shown = value
                    }
                }

                PaletteLibrary {
                    anchors.top: librarySwitch.bottom
                    anchors.bottom: parent.bottom
                    width: parent.width

                    visible: libraryPane.shown === "palettes"

                    navigationSection: root.keynavLeftPanelSec
                    navigationOrderStart: 2

                    onSearchRequested: {
                        libraryPane.shown = "palettes"
                    }
                }

                SymbolLibrary {
                    anchors.top: librarySwitch.bottom
                    anchors.bottom: parent.bottom
                    width: parent.width

                    visible: libraryPane.shown === "symbols"

                    navigationSection: root.keynavLeftPanelSec
                    navigationOrderStart: 6
                }
            }

            Loader {
                anchors.fill: parent

                active: root.engraveNeeded
                asynchronous: !root.isEngrave
                visible: root.isEngrave

                sourceComponent: AtelierLayoutPane {
                    notationView: root.notationView

                    navigationSection: root.keynavLeftPanelSec
                    navigationOrderStart: 1
                }
            }
        }

        // ----- Right floating glass pane (Inspector / Instruments / Selection filter / History) -----

        AtGlassSurface {
            id: rightPane

            readonly property bool isOpenState: rightStack.hasOpenPanels

            AtSpring {
                id: rightPaneSpring
                target: rightPane.isOpenState ? 1.0 : 0.0
                preset: rightPane.isOpenState ? AtStyle.springSmooth : AtStyle.springRetract
            }

            readonly property real openProgress: Math.max(0.0, Math.min(1.0, rightPaneSpring.value))
            readonly property real layoutProgress: root.layoutGlides ? openProgress : (isOpenState ? 1.0 : 0.0)
            readonly property real slideOffset: AtStyle.reduceMotion ? 0 : (1.0 - rightPaneSpring.value) * 12

            tier: "pane"
            radius: AtStyle.paneRadius
            backdrop: root.glassBackdrop
            clipContent: true
            materialize: openProgress

            x: parent.width - AtStyle.windowMargin - width + slideOffset
            y: AtStyle.toolBarHeight
            width: rightResizer.paneWidth
            height: Math.max(0, parent.height - AtStyle.toolBarHeight - AtStyle.windowMargin)

            visible: openProgress > 0.001
            enabled: isOpenState

            transform: Scale {
                origin.x: rightPane.width
                origin.y: rightPane.height * 0.5
                xScale: AtStyle.reduceMotion ? 1.0 : (0.955 + 0.045 * rightPaneSpring.value)
                yScale: xScale
            }

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons
                onWheel: function(wheel) { wheel.accepted = true }
            }

            AtelierPaneStack {
                id: rightStack

                anchors.fill: parent

                shell: root.shell
                pageUri: root.pageUri
                pageVisible: root.visible

                entries: [
                    { name: "inspectorPanel", title: qsTrc("appshell", "Properties"), component: propertiesComp },
                    { name: "instrumentsPanel", title: qsTrc("instruments", "Instruments"), component: instrumentsComp },
                    { name: "selectionFiltersPanel", title: qsTrc("appshell", "Selection filter"), component: selectionFilterComp },
                    { name: "undoHistoryPanel", title: qsTrc("notation", "History"), component: historyComp }
                ]
            }
        }

        // ----- Bottom floating glass drawer (Mixer / Piano keyboard / Timeline / Percussion / Drumset) -----

        AtGlassSurface {
            id: drawer

            readonly property bool isOpenState: drawerStack.hasOpenPanels
            readonly property real bottomOffset: statusBar.visible
                                                 ? (AtStyle.statusBarHeight + AtStyle.windowMargin + AtStyle.chromeGap)
                                                 : AtStyle.windowMargin
            readonly property real maxDrawerHeight: Math.max(120,
                                                             (parent.height - AtStyle.toolBarHeight - bottomOffset
                                                              - (strip.visible ? strip.height + AtStyle.chromeGap : 0)
                                                              - 2 * AtStyle.chromeGap) * 0.58)
            readonly property real targetHeight: isOpenState
                                                 ? Math.min(drawerStack.contentY + drawerStack.preferredSize + 12,
                                                            maxDrawerHeight)
                                                 : 0
            property real latchedHeight: 220
            onTargetHeightChanged: {
                if (targetHeight > 0) {
                    latchedHeight = targetHeight
                }
            }

            AtSpring {
                id: drawerSpring
                target: drawer.isOpenState ? 1.0 : 0.0
                preset: drawer.isOpenState ? AtStyle.springSmooth : AtStyle.springRetract
            }

            readonly property real openProgress: Math.max(0.0, Math.min(1.0, drawerSpring.value))
            readonly property real layoutProgress: root.layoutGlides ? openProgress : (isOpenState ? 1.0 : 0.0)
            readonly property real slideOffset: AtStyle.reduceMotion ? 0 : (1.0 - drawerSpring.value) * 16

            tier: "pane"
            radius: AtStyle.paneRadius
            backdrop: root.glassBackdrop
            clipContent: true
            materialize: openProgress

            x: z1Chrome.centerSpanX
            width: z1Chrome.centerSpanWidth
            height: isOpenState ? targetHeight : latchedHeight
            y: parent.height - bottomOffset - height + slideOffset

            visible: openProgress > 0.001 && height > 0
            enabled: isOpenState

            transform: Scale {
                origin.x: drawer.width * 0.5
                origin.y: drawer.height
                xScale: AtStyle.reduceMotion ? 1.0 : (0.96 + 0.04 * drawerSpring.value)
                yScale: xScale
            }

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons
                onWheel: function(wheel) { wheel.accepted = true }
            }

            // Centered 36x4px pill handle
            Rectangle {
                anchors.top: parent.top
                anchors.topMargin: 5
                anchors.horizontalCenter: parent.horizontalCenter

                width: 36
                height: 4
                radius: 2
                color: AtStyle.dark ? Qt.rgba(1, 1, 1, 0.24) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.18)
            }

            AtelierPaneStack {
                id: drawerStack

                anchors.fill: parent
                anchors.topMargin: 10

                shell: root.shell
                pageUri: root.pageUri
                pageVisible: root.visible
                keepPanels: false
                alwaysShowTabs: true

                property real mixerHeight: 368
                property real percussionHeight: 200

                entries: [
                    { name: "mixerPanel", title: qsTrc("appshell", "Mixer"), component: mixerComp, size: drawerStack.mixerHeight },
                    { name: "pianoKeyboardPanel", title: qsTrc("appshell", "Piano keyboard"), component: pianoKeyboardComp, size: 200 },
                    { name: "timelinePanel", title: qsTrc("appshell", "Timeline"), component: timelineComp, size: 200 },
                    { name: "percussionPanel", title: qsTrc("appshell", "Percussion"), component: percussionComp, size: drawerStack.percussionHeight },
                    { name: "drumsetPanel", title: qsTrc("appshell", "Drumset tools"), component: drumsetComp, size: 64 }
                ]
            }
        }

        // ----- Bottom floating dual status pills (positioned between left & right panes) -----

        AtelierStatusBar {
            id: statusBar

            x: z1Chrome.centerSpanX
            width: z1Chrome.centerSpanWidth
            anchors.bottom: parent.bottom
            anchors.bottomMargin: AtStyle.windowMargin
            height: visible ? AtStyle.statusBarHeight : 0

            glassBackdrop: root.glassBackdrop
            glassPopover: root.shell ? root.shell.glassPopover : null
            isEngrave: root.isEngrave

            visible: root.isOpen("notationStatusBar")
        }

        // ----- Search popup, above the status pills and the drawer -----

        Loader {
            id: searchPopupLoader

            readonly property var view: notationViewLoader.item
            readonly property real occupiedHeight: Boolean(item) && item.visible ? item.height + AtStyle.chromeGap : 0

            x: z1Chrome.centerSpanX
            y: parent.height - drawer.bottomOffset - drawer.layoutProgress * (drawer.height + AtStyle.chromeGap) - height
            width: z1Chrome.centerSpanWidth

            active: Boolean(view)

            sourceComponent: SearchPopup {
                height: 44

                backdrop: root.glassBackdrop

                navigationPanel.section: Boolean(searchPopupLoader.view) ? searchPopupLoader.view.navigationSection : null
                navigationOrderStart: Boolean(searchPopupLoader.view) ? searchPopupLoader.view.searchPopupNavigationOrder : 0

                onClosed: {
                    searchPopupLoader.view.defaultNavigationControl.requestActive()
                }
            }
        }

        // ----- The box to type a symbol in, at the selection -----

        SymbolEntryBox {
            anchors.fill: parent
            z: 15

            backdrop: root.glassBackdrop
            notationView: root.notationView
            freeArea: Qt.rect(z1Chrome.centerSpanX, AtStyle.toolBarHeight, z1Chrome.centerSpanWidth,
                              parent.height - AtStyle.toolBarHeight - AtStyle.windowMargin)

            navigationSection: root.noteInputKeyNavSec
            navigationOrder: 100

            onClosed: {
                if (Boolean(notationViewLoader.item)) {
                    notationViewLoader.item.defaultNavigationControl.requestActive()
                }
            }
        }

        // ----- Hover-pill pane resizers in the 8px outer gutters -----

        AtelierPaneResizer {
            id: leftResizer

            z: 20
            shell: root.shell
            pane: leftPane
            edge: Qt.RightEdge

            //! NOTE: the panes keep their widths from one mode to the other
            pageUri: root.inputUri
            name: "leftPane"

            defaultWidth: Math.max(296, AtStyle.libraryWidth)
            minimumWidth: 252
            maximumWidth: Math.max(minimumWidth,
                                   rightPane.isOpenState ? z1Chrome.bothOpenMaxPaneWidth : z1Chrome.singleOpenMaxPaneWidth)
        }

        AtelierPaneResizer {
            id: rightResizer

            z: 20
            shell: root.shell
            pane: rightPane
            edge: Qt.LeftEdge

            pageUri: root.inputUri
            name: "rightPane"

            defaultWidth: Math.max(296, AtStyle.propertiesWidth)
            minimumWidth: 268
            maximumWidth: Math.max(minimumWidth,
                                   leftPane.isOpenState ? z1Chrome.bothOpenMaxPaneWidth : z1Chrome.singleOpenMaxPaneWidth)
        }
    }

    // ---------- Right pane tab components ----------

    Component {
        id: propertiesComp

        Item {
            //! NOTE: the first part of the status line is what is selected, the rest describes it
            readonly property var infoParts: Boolean(statusBar.selectionInfo) ? statusBar.selectionInfo.split("; ") : []

            AtPaneHeader {
                id: propertiesHeader

                width: parent.width

                visible: rightStack.shownEntries.length === 1 || parent.infoParts.length > 0
                height: visible ? implicitHeight : 0

                title: parent.infoParts.length > 0 ? parent.infoParts[0] : qsTrc("appshell", "Properties")
                subtitle: parent.infoParts.length > 1 ? parent.infoParts.slice(1).join(" · ") : ""
                separatorVisible: false
                scrolled: inspectorForm.isScrolled
            }

            InspectorForm {
                id: inspectorForm

                anchors.top: propertiesHeader.bottom
                anchors.bottom: propertiesFooter.top
                width: parent.width

                clip: true

                mode: root.mode

                navigationSection: root.keynavRightPanelSec
                navigationOrderStart: 1
                notationView: root.notationView
            }

            //! NOTE: sleek compact single-line dismissible mode-jump pill row
            Item {
                id: propertiesFooter

                anchors.bottom: parent.bottom
                width: parent.width
                visible: !root.modeHintDismissed
                height: visible ? 34 : 0

                Rectangle {
                    width: parent.width
                    height: 1
                    color: AtStyle.dividerHairline
                }

                StyledTextLabel {
                    id: otherModeNote

                    anchors.left: parent.left
                    anchors.leftMargin: 12
                    anchors.right: footerActions.left
                    anchors.rightMargin: 6
                    anchors.verticalCenter: parent.verticalCenter

                    horizontalAlignment: Text.AlignLeft
                    elide: Text.ElideRight

                    text: root.isEngrave ? qsTrc("appshell", "Notes, dynamics and text are entered in Input.")
                                         : qsTrc("appshell", "Offsets and ledger lines are in Engrave.")
                    font: AtStyle.font(11)
                    color: AtStyle.text3
                }

                MouseArea {
                    anchors.fill: otherModeNote
                    hoverEnabled: true
                    acceptedButtons: Qt.NoButton

                    onContainsMouseChanged: {
                        if (otherModeNote.truncated && containsMouse) {
                            ui.tooltip.show(otherModeNote, otherModeNote.text, "", "")
                        } else {
                            ui.tooltip.hide(otherModeNote)
                        }
                    }
                }

                Row {
                    id: footerActions

                    anchors.right: parent.right
                    anchors.rightMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 4

                    AtOutlineButton {
                        id: otherModeButton

                        anchors.verticalCenter: parent.verticalCenter
                        pill: true
                        height: 22

                        text: root.isEngrave ? qsTrc("appshell", "Input") : qsTrc("appshell", "Engrave")
                        textFont: AtStyle.font(11.5, Font.DemiBold)

                        navigation.name: "OtherMode"
                        navigation.panel: propertiesFooterNavPanel
                        navigation.order: 1

                        onClicked: {
                            root.shell.openPage(root.isEngrave ? root.inputUri : root.engraveUri)
                        }
                    }

                    AtToolButton {
                        anchors.verticalCenter: parent.verticalCenter
                        pill: true
                        width: 20
                        height: 20

                        shape: "close"
                        contentColor: AtStyle.text3
                        toolTipTitle: qsTrc("global", "Close")

                        navigation.name: "DismissModeHint"
                        navigation.panel: propertiesFooterNavPanel
                        navigation.order: 2

                        onClicked: {
                            root.modeHintDismissed = true
                        }
                    }
                }

                NavigationPanel {
                    id: propertiesFooterNavPanel
                    name: "PropertiesFooter"
                    section: root.keynavRightPanelSec
                    order: 1000
                    enabled: propertiesFooter.enabled && propertiesFooter.visible
                }
            }
        }
    }

    Component {
        id: instrumentsComp

        Item {
            AtPaneHeader {
                id: instrumentsHeader
                width: parent.width
                title: qsTrc("instruments", "Instruments")
                visible: rightStack.shownEntries.length === 1
                height: visible ? implicitHeight : 0
                scrolled: layoutPanel.isScrolled
            }

            LayoutPanel {
                id: layoutPanel

                anchors.top: instrumentsHeader.bottom
                anchors.bottom: parent.bottom
                width: parent.width

                navigationSection: root.keynavRightPanelSec
                navigationOrderStart: 1
            }
        }
    }

    Component {
        id: selectionFilterComp

        Item {
            AtPaneHeader {
                id: selectionFilterHeader
                width: parent.width
                title: qsTrc("appshell", "Selection filter")
                visible: rightStack.shownEntries.length === 1
                height: visible ? implicitHeight : 0
            }

            SelectionFilterPanel {
                anchors.top: selectionFilterHeader.bottom
                anchors.bottom: parent.bottom
                width: parent.width

                navigationSection: root.keynavRightPanelSec
                navigationOrderStart: 1
            }
        }
    }

    Component {
        id: historyComp

        Item {
            AtPaneHeader {
                id: historyHeader
                width: parent.width
                title: qsTrc("notation", "History")
                visible: rightStack.shownEntries.length === 1
                height: visible ? implicitHeight : 0
            }

            UndoHistoryPanel {
                anchors.top: historyHeader.bottom
                anchors.bottom: parent.bottom
                width: parent.width

                navigationSection: root.keynavRightPanelSec
                navigationOrderStart: 1
            }
        }
    }

    // ---------- Drawer tab components ----------

    Component {
        id: mixerComp

        MixerPanel {
            navigationSection: root.keynavBottomPanelSec
            contentNavigationPanelOrderStart: 1

            onResizeRequested: function(newWidth, newHeight) {
                drawerStack.mixerHeight = newHeight
            }

            Component.onCompleted: {
                Qt.callLater(resizePanelToContentHeight)
            }
        }
    }

    Component {
        id: pianoKeyboardComp

        PianoKeyboardPanel {
            navigationSection: root.keynavBottomPanelSec
            contentNavigationPanelOrderStart: 1
        }
    }

    Component {
        id: timelineComp

        Timeline {
            navigationSection: root.keynavBottomPanelSec
            contentNavigationPanelOrderStart: 1
        }
    }

    Component {
        id: percussionComp

        PercussionPanel {
            navigationSection: root.keynavBottomPanelSec
            contentNavigationPanelOrderStart: 1

            onResizeRequested: function(newWidth, newHeight) {
                drawerStack.percussionHeight = newHeight
            }

            Component.onCompleted: {
                Qt.callLater(resizePanelToContentHeight)
            }
        }
    }

    Component {
        id: drumsetComp

        DrumsetPanel {
            navigationSection: root.keynavBottomPanelSec
            contentNavigationPanelOrderStart: 1
        }
    }
}
