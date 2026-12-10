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

import MuseScore.Project 1.0
import MuseScore.FontDesign 1.0

import "../HomePage"

//! NOTE: Home page with pure Z0 opaque content surface and detached Z1 Liquid Glass left sidebar
Item {
    id: root

    required property AtelierShellView shell
    required property AtelierContextModel context

    readonly property Item backdropSourceItem: z0Backdrop
    readonly property var glassBackdrop: Boolean(root.shell) ? root.shell.glassBackdrop : null

    readonly property string pageUri: "musescore://home"

    readonly property string leftPaneName: "homeMenu"
    readonly property string leftPaneTitle: qsTrc("appshell", "Sidebar")
    readonly property string rightPaneName: ""
    readonly property string rightPaneTitle: ""

    property string section: "scores"
    property string subSection: ""

    readonly property bool isSidebarOpen: root.shell.isPanelOpen(root.pageUri, "homeMenu", root.shell.panelsRevision)
    readonly property real sidebarInset: root.isSidebarOpen
                                         ? (sidebarResizer.paneWidth + AtStyle.windowMargin + AtStyle.chromeGap)
                                         : 0

    property Item activeFlickable: null
    readonly property bool backdropContinuousLive: Boolean(activeFlickable) && Boolean(activeFlickable.moving)

    signal pageRequested(string uri)

    function markBackdropDirty(burstMs) {
        if (root.glassBackdrop) {
            root.glassBackdrop.markDirty(burstMs)
        }
    }

    function findFlickable(item, depth) {
        if (!item || depth > 3) {
            return null
        }
        if (item.contentY !== undefined && item.moving !== undefined && item.flicking !== undefined) {
            return item
        }
        var kids = item.children
        if (!kids) {
            return null
        }
        for (var i = 0; i < kids.length; ++i) {
            var found = findFlickable(kids[i], depth + 1)
            if (found) {
                return found
            }
        }
        return null
    }

    function syncActiveFlickable() {
        root.activeFlickable = findFlickable(sectionLoader.item, 0)
    }

    onSectionChanged: markBackdropDirty(260)
    onSubSectionChanged: markBackdropDirty(240)
    onSidebarInsetChanged: markBackdropDirty(180)

    Connections {
        target: root.activeFlickable
        ignoreUnknownSignals: true

        function onContentYChanged() { root.markBackdropDirty(160) }
        function onContentXChanged() { root.markBackdropDirty(160) }
        function onContentHeightChanged() { root.markBackdropDirty(200) }
        function onMovingChanged() { root.markBackdropDirty(160) }
    }

    Connections {
        target: sectionLoader.item
        ignoreUnknownSignals: true

        function onSearchTextChanged() { root.markBackdropDirty(200) }
        function onIsListViewChanged() { root.markBackdropDirty(220) }
        function onScoresChanged() { root.markBackdropDirty(240) }
    }

    function applyParams(params) {
        if (!Boolean(params) || !Boolean(params["section"])) {
            return
        }

        var name = params["section"]
        root.section = name === "plugins" ? "extensions" : name // backward compatibility

        root.subSection = Boolean(params["subSection"]) ? params["subSection"] : ""
    }

    Component.onCompleted: {
        root.shell.declarePanel(root.pageUri, "homeMenu", true)
        root.applyParams(root.shell.currentPageParams)
    }

    Connections {
        target: root.shell

        function onCurrentPageParamsChanged() {
            if (root.shell.currentPageUri === root.pageUri) {
                root.applyParams(root.shell.currentPageParams)
            }
        }
    }

    AtelierActionsModel {
        id: actions
        actionCodes: ["preference-dialog"]
        Component.onCompleted: load()
    }

    NavigationSection {
        id: navSec
        name: "HomeMenuSection"
        enabled: root.enabled && root.visible
        order: 2
    }

    NavigationPanel {
        id: navPanel
        name: "HomeMenuPanel"
        section: navSec
        order: 1
        direction: NavigationPanel.Vertical
        enabled: root.enabled && root.visible && root.isSidebarOpen
        accessible.name: qsTrc("appshell", "Home menu")
    }

    // ---------- Z0: pure opaque content workspace ----------

    Item {
        id: z0Backdrop

        anchors.fill: parent

        Rectangle {
            anchors.fill: parent
            color: AtStyle.homeSurface
        }

        Loader {
            id: sectionLoader
            anchors.fill: parent

            active: root.visible

            sourceComponent: {
                switch (root.section) {
                case "scores": return scoresComp
                case "extensions": return extensionsComp
                case "fontdesign": return fontDesignComp
                }

                return scoresComp
            }

            onLoaded: {
                root.syncActiveFlickable()
                root.markBackdropDirty(260)
            }

            onItemChanged: {
                if (!item) {
                    root.activeFlickable = null
                }
            }
        }
    }

    // ---------- Z1: floating macOS Tahoe Finder-style Liquid Glass sidebar ----------

    Item {
        id: z1Chrome

        anchors.fill: parent
        z: 10

        AtGlassSurface {
            id: sidebar

            AtSpring {
                id: sidebarSpring
                target: root.isSidebarOpen ? 1.0 : 0.0
                preset: AtStyle.springSmooth
            }

            readonly property real openProgress: Math.max(0.0, Math.min(1.0, sidebarSpring.value))
            readonly property real slideOffset: AtStyle.reduceMotion ? 0 : -(1.0 - sidebarSpring.value) * 12

            tier: "pane"
            backdrop: root.glassBackdrop
            radius: AtStyle.paneRadius
            clipContent: true
            materialize: openProgress

            x: AtStyle.windowMargin + slideOffset
            y: AtStyle.toolBarHeight
            width: sidebarResizer.paneWidth
            height: Math.max(0, parent.height - AtStyle.toolBarHeight - AtStyle.windowMargin)

            visible: openProgress > 0.001
            enabled: root.isSidebarOpen

            transform: Scale {
                origin.x: 0
                origin.y: sidebar.height * 0.5
                xScale: AtStyle.reduceMotion ? 1.0 : (0.955 + 0.045 * sidebarSpring.value)
                yScale: xScale
            }

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons
                onWheel: function(wheel) { wheel.accepted = true }
            }

            component SidebarItem: Item {
                id: sidebarItem

                property string name: ""
                property string title: ""
                property string shape: ""
                property int navigationRow: 0

                readonly property bool isCurrent: Boolean(name) && root.section === name

                signal clicked()

                width: parent.width
                height: 34

                NavigationControl {
                    id: itemNavCtrl

                    name: "HomeMenu_" + (Boolean(sidebarItem.name) ? sidebarItem.name : sidebarItem.title)
                    panel: navPanel
                    row: sidebarItem.navigationRow
                    enabled: sidebarItem.enabled && sidebarItem.visible

                    accessible.role: MUAccessible.ListItem
                    accessible.name: sidebarItem.title
                    accessible.selected: sidebarItem.isCurrent

                    onTriggered: {
                        sidebarItem.clicked()
                    }
                }

                Rectangle {
                    anchors.fill: parent

                    radius: 10
                    scale: itemMouseArea.pressed && !AtStyle.reduceMotion ? 0.975 : 1.0

                    Behavior on scale {
                        enabled: !AtStyle.reduceMotion
                        NumberAnimation {
                            duration: AtStyle.motionFast
                            easing.type: Easing.OutCubic
                        }
                    }

                    color: sidebarItem.isCurrent ? AtStyle.soft
                                                 : (itemMouseArea.pressed ? AtStyle.controlPressed
                                                                          : (itemMouseArea.containsMouse ? AtStyle.controlHover : "transparent"))

                    Behavior on color {
                        enabled: !AtStyle.reduceMotion
                        ColorAnimation {
                            duration: AtStyle.motionFast
                            easing.type: Easing.OutCubic
                        }
                    }

                    Rectangle {
                        anchors.top: parent.top
                        anchors.topMargin: 1
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.leftMargin: 6
                        anchors.rightMargin: 6

                        height: 1
                        visible: !AtStyle.highContrastEffective
                        color: AtStyle.specularTop
                        opacity: (itemMouseArea.containsMouse || sidebarItem.isCurrent) && !itemMouseArea.pressed
                                 ? (AtStyle.dark ? 0.45 : 0.70)
                                 : 0.0

                        Behavior on opacity {
                            enabled: !AtStyle.reduceMotion
                            NumberAnimation { duration: AtStyle.motionFast }
                        }
                    }

                    NavigationFocusBorder {
                        navigationCtrl: itemNavCtrl
                        border.color: AtStyle.focusRing
                        border.width: AtStyle.highContrastEffective ? 2.5 : 2
                    }
                }

                Row {
                    x: 10
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 10

                    scale: itemMouseArea.pressed && !AtStyle.reduceMotion ? 0.975 : 1.0

                    Behavior on scale {
                        enabled: !AtStyle.reduceMotion
                        NumberAnimation {
                            duration: AtStyle.motionFast
                            easing.type: Easing.OutCubic
                        }
                    }

                    AtIcon {
                        anchors.verticalCenter: parent.verticalCenter
                        width: 16
                        height: 16
                        name: sidebarItem.shape
                        color: sidebarItem.isCurrent ? AtStyle.ink : AtStyle.text2

                        Behavior on color {
                            enabled: !AtStyle.reduceMotion
                            ColorAnimation { duration: AtStyle.motionFast }
                        }
                    }

                    StyledTextLabel {
                        anchors.verticalCenter: parent.verticalCenter
                        width: Math.max(0, sidebarItem.width - 42)
                        horizontalAlignment: Text.AlignLeft
                        elide: Text.ElideRight

                        text: sidebarItem.title
                        font: AtStyle.font(13, sidebarItem.isCurrent ? Font.DemiBold : Font.Medium)
                        color: sidebarItem.isCurrent ? AtStyle.ink : AtStyle.text

                        Behavior on color {
                            enabled: !AtStyle.reduceMotion
                            ColorAnimation { duration: AtStyle.motionFast }
                        }
                    }
                }

                MouseArea {
                    id: itemMouseArea

                    anchors.fill: parent
                    hoverEnabled: true

                    onClicked: {
                        itemNavCtrl.requestActiveByInteraction()
                        sidebarItem.clicked()
                    }
                }
            }

            Column {
                anchors.top: parent.top
                anchors.topMargin: 12
                anchors.left: parent.left
                anchors.leftMargin: 10
                anchors.right: parent.right
                anchors.rightMargin: 10

                spacing: 3

                SidebarItem {
                    name: "scores"
                    title: qsTrc("appshell", "Scores")
                    shape: "scores"
                    navigationRow: 1
                    onClicked: root.section = name
                }

                SidebarItem {
                    name: "fontdesign"
                    title: qsTrc("appshell", "Font design")
                    shape: "font"
                    navigationRow: 2
                    onClicked: root.section = name
                }

                SidebarItem {
                    name: "extensions"
                    title: qsTrc("appshell", "Plugins")
                    shape: "plugins"
                    navigationRow: 3
                    onClicked: root.section = name
                }
            }

            Column {
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 12
                anchors.left: parent.left
                anchors.leftMargin: 10
                anchors.right: parent.right
                anchors.rightMargin: 10

                spacing: 3

                Rectangle {
                    width: parent.width
                    height: 1
                    color: AtStyle.dividerHairline
                }

                Item {
                    width: 1
                    height: 5
                }

                SidebarItem {
                    title: "DevTools"
                    shape: "code"
                    visible: root.context.devModeEnabled
                    navigationRow: 10
                    onClicked: root.pageRequested("musescore://devtools")
                }

                SidebarItem {
                    title: qsTrc("action", "Preferences…")
                    shape: "sliders"
                    navigationRow: 12
                    onClicked: actions.trigger("preference-dialog")
                }
            }
        }

        // ---------- the edge of the sidebar: dragged, it changes the width of the sidebar ----------

        AtelierPaneResizer {
            id: sidebarResizer

            z: 20
            shell: root.shell
            pane: sidebar
            edge: Qt.RightEdge

            pageUri: root.pageUri
            name: "leftPane"

            defaultWidth: 228
            minimumWidth: 180
            maximumWidth: Math.max(minimumWidth, Math.min(340, Math.floor((root.width - 420) / 2)))
        }
    }

    Component {
        id: scoresComp

        AtelierScoresPage {
            leftInset: root.sidebarInset
            topInset: AtStyle.toolBarHeight

            onOpenScoreInPageRequested: function(scorePath, displayName, pageUri) {
                root.shell.openScoreInPage(scorePath, displayName, pageUri)
            }
        }
    }

    Component {
        id: extensionsComp

        Item {
            PluginsPage {
                anchors.fill: parent
                anchors.leftMargin: root.sidebarInset
                anchors.topMargin: AtStyle.toolBarHeight

                color: AtStyle.homeSurface
                section: root.subSection
            }
        }
    }

    Component {
        id: fontDesignComp

        Item {
            FontDesignHomeSection {
                anchors.fill: parent
                anchors.leftMargin: root.sidebarInset
                anchors.topMargin: AtStyle.toolBarHeight

                color: AtStyle.homeSurface
            }
        }
    }
}
