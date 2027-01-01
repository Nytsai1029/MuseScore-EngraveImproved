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
import MuseScore.Playback 1.0
import MuseScore.Project 1.0

import "../PublishPage"

//! NOTE: Preview mode with full-bleed Z0 score canvas and detached Z1 Liquid Glass chrome
Item {
    id: root

    required property AtelierShellView shell
    required property AtelierContextModel context

    readonly property Item backdropSourceItem: z0Backdrop
    readonly property var glassBackdrop: Boolean(root.shell) ? root.shell.glassBackdrop : null

    readonly property string pageUri: "musescore://publish"

    //! NOTE: the panes have the names of the panes of the other modes, so the same actions and keys toggle them
    readonly property string leftPaneName: "palettesPanel"
    readonly property string leftPaneTitle: qsTrc("appshell", "Pages")
    readonly property string rightPaneName: "inspectorPanel"
    readonly property string rightPaneTitle: qsTrc("project/export", "Export")

    readonly property bool leftPaneOpen: root.isOpen(root.leftPaneName)
    readonly property bool rightPaneOpen: root.isOpen(root.rightPaneName)
    readonly property bool isResizingPane: Boolean(leftResizer.isResizing || leftResizer.dragging)
                                           || Boolean(rightResizer.isResizing || rightResizer.dragging)

    readonly property real centerLeft: AtStyle.windowMargin
                                        + leftPane.layoutProgress * (leftPane.width + AtStyle.chromeGap)
    readonly property real centerRight: AtStyle.windowMargin
                                        + rightPane.layoutProgress * (rightPane.width + AtStyle.chromeGap)
    readonly property real centerWidth: Math.max(0, root.width - centerLeft - centerRight)

    //! NOTE: what is around the panes moves together with them. Not on the software renderer, which leaves traces
    //! of the icons that move, and not while the page opens: the first place of the score is found from the place
    //! where the panes will be
    readonly property bool layoutGlides: root.isLayoutReady && GraphicsInfo.api !== GraphicsInfo.Software
    readonly property bool panesMove: previewLeftSpring.running || previewRightSpring.running || previewDrawerSpring.running
    property bool isLayoutReady: false

    Timer {
        interval: 600
        repeat: true
        running: root.visible && !root.isLayoutReady
        onTriggered: root.isLayoutReady = !root.panesMove
    }

    property var previewPaintView: null

    function isOpen(name) {
        return root.shell.isPanelOpen(root.pageUri, name, root.shell.panelsRevision)
    }

    function markBackdropDirty(burstMs) {
        if (root.glassBackdrop) {
            root.glassBackdrop.markDirty(burstMs)
        }
    }

    Connections {
        target: root.previewPaintView
        ignoreUnknownSignals: true

        function onContentRevisionChanged() { root.markBackdropDirty(320) }
    }

    property NavigationSection publishToolBarKeyNavSec: NavigationSection {
        name: "PublishToolBarSection"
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
        var panels = {
            "playbackToolBar": true,
            "noteInputBar": true,
            "palettesPanel": true,
            "inspectorPanel": true,
            "mixerPanel": false,
            "notationStatusBar": true
        }

        for (var name in panels) {
            root.shell.declarePanel(root.pageUri, name, panels[name])
        }
    }

    PreviewPagesModel {
        id: pagesModel

        Component.onCompleted: {
            load()
        }
    }

    AtelierActionsModel {
        id: actions

        actionCodes: ["print"]

        Component.onCompleted: {
            load()
        }
    }

    // ---------- the preview as a window of its own ----------

    property var previewWindow: null

    function openSeparateWindow() {
        if (Boolean(root.previewWindow)) {
            root.previewWindow.show()
            root.previewWindow.raise()
            root.previewWindow.requestActivate()
            return
        }

        root.previewWindow = previewWindowComp.createObject(root)
        if (!Boolean(root.previewWindow)) {
            return
        }

        root.previewWindow.closed.connect(function() {
            root.previewWindow = null
        })

        root.previewWindow.show()
        root.previewWindow.requestActivate()
    }

    Component {
        id: previewWindowComp

        PublishPreviewWindow {}
    }

    // ---------- Z0: full-bleed non-glass score backdrop ----------

    Item {
        id: z0Backdrop

        anchors.fill: parent

        Rectangle {
            anchors.fill: parent
            color: AtStyle.canvas
        }

        Loader {
            id: previewViewLoader

            anchors.fill: parent

            //! NOTE: there is one view of the score at a time
            active: root.visible

            sourceComponent: NotationView {
                id: previewView

                name: "PublishNotationView"
                publishMode: true
                mipmapEnabled: Boolean(root.glassBackdrop) && root.glassBackdrop.active

                //! NOTE: the preview has its own zoom and place, and it starts with the whole page
                syncViewState: false
                startWithWholePage: true

                //! NOTE: the open parts are chosen in the toolbar
                tabPanelAllowed: false

                //! NOTE: it would be behind the status pills and the drawer
                searchPopupAllowed: false

                //! NOTE: the pages move together with the panes, and end at the same place as without the motion
                insetsGliding: root.layoutGlides && root.panesMove

                leftViewportInset: leftPane.layoutProgress * (leftPane.width + AtStyle.windowMargin + AtStyle.chromeGap)
                rightViewportInset: rightPane.layoutProgress * (rightPane.width + AtStyle.windowMargin + AtStyle.chromeGap)
                topViewportInset: AtStyle.toolBarHeight + (strip.visible ? strip.height + AtStyle.chromeGap : AtStyle.chromeGap)
                bottomViewportInset: drawer.layoutProgress * (drawer.height + AtStyle.chromeGap)
                                     + (statusBar.visible ? AtStyle.statusBarHeight + AtStyle.windowMargin + AtStyle.chromeGap : 0)
                                     + searchPopupLoader.occupiedHeight
                deferInsetZoomUpdate: root.isResizingPane
                glideZoomSteps: !AtStyle.reduceMotion

                Component.onCompleted: {
                    root.previewPaintView = previewView.paintView
                    pagesModel.view = previewView.paintView
                    root.markBackdropDirty(280)
                }

                Component.onDestruction: {
                    root.previewPaintView = null
                    pagesModel.view = null
                }
            }
        }
    }

    // ---------- Z1: detached floating Liquid Glass chrome ----------

    Item {
        id: z1Chrome

        anchors.fill: parent
        z: 10

        // ----- top centered floating preview strip -----

        AtelierPreviewStrip {
            id: strip

            x: Math.round(root.centerLeft + (root.centerWidth - width) / 2)
            y: AtStyle.toolBarHeight
            z: 5

            maxWidth: Math.max(120, root.centerWidth - 16)
            glassBackdrop: root.glassBackdrop

            visible: root.isOpen("noteInputBar")
            navigationSection: root.publishToolBarKeyNavSec

            onExportRequested: {
                //! NOTE: the settings of the export are in the pane, so it is shown
                root.shell.setPanelOpen(root.pageUri, root.rightPaneName, true)
                exportPanel.exportScores()
            }

            onSeparateWindowRequested: {
                root.openSeparateWindow()
            }
        }

        // ----- left floating glass pages pane -----

        AtGlassSurface {
            id: leftPane

            AtSpring {
                id: previewLeftSpring
                target: root.leftPaneOpen ? 1.0 : 0.0
                preset: AtStyle.springSmooth
            }

            readonly property real openProgress: Math.max(0.0, Math.min(1.0, previewLeftSpring.value))
            readonly property real layoutProgress: root.layoutGlides ? openProgress : (root.leftPaneOpen ? 1.0 : 0.0)
            readonly property real slideOffset: AtStyle.reduceMotion ? 0 : -(1.0 - previewLeftSpring.value) * 12

            tier: "pane"
            backdrop: root.glassBackdrop
            radius: AtStyle.paneRadius
            clipContent: true
            materialize: openProgress

            x: AtStyle.windowMargin + slideOffset
            y: AtStyle.toolBarHeight
            width: leftResizer.paneWidth
            height: Math.max(0, parent.height - AtStyle.toolBarHeight - AtStyle.windowMargin)

            visible: openProgress > 0.001
            enabled: root.leftPaneOpen

            transform: Scale {
                origin.x: 0
                origin.y: leftPane.height * 0.5
                xScale: AtStyle.reduceMotion ? 1.0 : (0.955 + 0.045 * previewLeftSpring.value)
                yScale: xScale
            }

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons
                onWheel: function(wheel) { wheel.accepted = true }
            }

            AtelierPagesPane {
                anchors.fill: parent

                pagesModel: pagesModel

                navigationSection: root.keynavLeftPanelSec
                navigationOrderStart: 1
            }
        }

        // ----- right floating glass export pane -----

        AtGlassSurface {
            id: rightPane

            AtSpring {
                id: previewRightSpring
                target: root.rightPaneOpen ? 1.0 : 0.0
                preset: AtStyle.springSmooth
            }

            readonly property real openProgress: Math.max(0.0, Math.min(1.0, previewRightSpring.value))
            readonly property real layoutProgress: root.layoutGlides ? openProgress : (root.rightPaneOpen ? 1.0 : 0.0)
            readonly property real slideOffset: AtStyle.reduceMotion ? 0 : (1.0 - previewRightSpring.value) * 12

            tier: "pane"
            backdrop: root.glassBackdrop
            radius: AtStyle.paneRadius
            clipContent: true
            materialize: openProgress

            x: parent.width - width - AtStyle.windowMargin + slideOffset
            y: AtStyle.toolBarHeight
            width: rightResizer.paneWidth
            height: Math.max(0, parent.height - AtStyle.toolBarHeight - AtStyle.windowMargin)

            visible: openProgress > 0.001
            enabled: root.rightPaneOpen

            transform: Scale {
                origin.x: rightPane.width
                origin.y: rightPane.height * 0.5
                xScale: AtStyle.reduceMotion ? 1.0 : (0.955 + 0.045 * previewRightSpring.value)
                yScale: xScale
            }

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons
                onWheel: function(wheel) { wheel.accepted = true }
            }

            ExportPanel {
                id: exportPanel

                anchors.fill: parent

                //: The name of the score and the number of its pages, e.g. "Träumerei · 2 pages"
                subtitle: root.context.hasProject ? root.context.projectTitle + " · "
                                                    + qsTrc("appshell", "%n page(s)", "", pagesModel.pageCount)
                                                  : ""

                navigationSection: root.keynavRightPanelSec
                navigationOrderStart: 1

                onPrintRequested: {
                    actions.trigger("print")
                }
            }
        }

        // ----- bottom floating glass drawer (mixer) -----

        AtGlassSurface {
            id: drawer

            readonly property real bottomOffset: statusBar.visible
                                                 ? (AtStyle.statusBarHeight + AtStyle.windowMargin + AtStyle.chromeGap)
                                                 : AtStyle.windowMargin
            readonly property real maxDrawerHeight: Math.max(0, (parent.height - AtStyle.toolBarHeight - AtStyle.windowMargin) * 0.55)
            readonly property real targetHeight: drawerStack.hasOpenPanels
                                                 ? Math.min(drawerStack.contentY + drawerStack.preferredSize + 10, maxDrawerHeight)
                                                 : 0
            property real latchedHeight: 220
            onTargetHeightChanged: {
                if (targetHeight > 0) {
                    latchedHeight = targetHeight
                }
            }

            AtSpring {
                id: previewDrawerSpring
                target: drawerStack.hasOpenPanels ? 1.0 : 0.0
                preset: AtStyle.springSmooth
            }

            readonly property real openProgress: Math.max(0.0, Math.min(1.0, previewDrawerSpring.value))
            readonly property real layoutProgress: root.layoutGlides ? openProgress : (drawerStack.hasOpenPanels ? 1.0 : 0.0)

            tier: "pane"
            backdrop: root.glassBackdrop
            radius: AtStyle.paneRadius
            clipContent: true
            materialize: openProgress

            x: root.centerLeft
            width: root.centerWidth
            height: drawerStack.hasOpenPanels ? targetHeight : latchedHeight
            anchors.bottom: parent.bottom
            anchors.bottomMargin: bottomOffset - (AtStyle.reduceMotion ? 0 : (1.0 - previewDrawerSpring.value) * 16)

            visible: openProgress > 0.001 && height > 0
            enabled: drawerStack.hasOpenPanels

            transform: Scale {
                origin.x: drawer.width * 0.5
                origin.y: drawer.height
                xScale: AtStyle.reduceMotion ? 1.0 : (0.96 + 0.04 * previewDrawerSpring.value)
                yScale: xScale
            }

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons
                onWheel: function(wheel) { wheel.accepted = true }
            }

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

                entries: [
                    { name: "mixerPanel", title: qsTrc("appshell", "Mixer"), component: mixerComp, size: drawerStack.mixerHeight }
                ]
            }
        }

        // ----- bottom floating status pills -----

        AtelierPreviewStatusBar {
            id: statusBar

            x: root.centerLeft
            width: root.centerWidth
            anchors.bottom: parent.bottom
            anchors.bottomMargin: AtStyle.windowMargin

            visible: root.isOpen("notationStatusBar")
            glassBackdrop: root.glassBackdrop
            glassPopover: root.shell ? root.shell.glassPopover : null

            pagesModel: pagesModel
            view: pagesModel.view
        }

        // ----- search popup, above the status pills and the drawer -----

        Loader {
            id: searchPopupLoader

            readonly property var view: previewViewLoader.item
            readonly property real occupiedHeight: Boolean(item) && item.visible ? item.height + AtStyle.chromeGap : 0

            x: root.centerLeft
            y: parent.height - drawer.bottomOffset - drawer.layoutProgress * (drawer.height + AtStyle.chromeGap) - height
            width: root.centerWidth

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

        // ----- pane edge resizers -----

        AtelierPaneResizer {
            id: leftResizer

            z: 20
            shell: root.shell
            pane: leftPane
            edge: Qt.RightEdge

            pageUri: root.pageUri
            name: "leftPane"

            defaultWidth: AtStyle.libraryWidth
            minimumWidth: 200
            maximumWidth: Math.max(minimumWidth, Math.min(480, Math.floor((root.width - 420) / 2)))
        }

        AtelierPaneResizer {
            id: rightResizer

            z: 20
            shell: root.shell
            pane: rightPane
            edge: Qt.LeftEdge

            pageUri: root.pageUri
            name: "rightPane"

            defaultWidth: AtStyle.propertiesWidth
            minimumWidth: 260
            maximumWidth: Math.max(minimumWidth, Math.min(480, Math.floor((root.width - 420) / 2)))
        }
    }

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
}
