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
import QtQml.Models 2.15

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.AppShell 1.0
import MuseScore.NotationScene 1.0
import MuseScore.Playback 1.0
import MuseScore.Project 1.0

import MuseScore.Atelier 1.0

//! NOTE: macOS Tahoe-style transparent floating capsule cluster toolbar:
//! left navigation + document identity capsules, centered liquid mode switcher capsule,
//! right playback + utility glass capsules. Empty regions trigger native window dragging.
Item {
    id: root

    required property AtelierShellView shell
    required property AtelierContextModel context
    property var glassBackdrop: null

    //! NOTE: the current page. It can give the toolbar its own title and content
    //! (toolBarTitle, toolBarModified, toolBarSubtitle, toolBarCenter, toolBarRight)
    property var pageItem: null

    readonly property bool hasPageTitle: Boolean(root.pageItem) && root.pageItem.toolBarTitle !== undefined

    //! NOTE: what the title names (the score, or the file of the page) has changes which are not saved
    readonly property bool isTitleModified: root.hasPageTitle
                                            ? root.pageItem.toolBarModified === true
                                            : root.isScorePage && root.context.hasProject && root.context.isProjectModified
    readonly property Component pageCenter: Boolean(root.pageItem) && Boolean(root.pageItem.toolBarCenter)
                                            ? root.pageItem.toolBarCenter : null
    readonly property Component pageRight: Boolean(root.pageItem) && Boolean(root.pageItem.toolBarRight)
                                           ? root.pageItem.toolBarRight : null

    //! NOTE: the names of the panes of the current page, which the buttons at the ends of the toolbar toggle
    property string leftPaneName: ""
    property string leftPaneTitle: ""
    property string rightPaneName: ""
    property string rightPaneTitle: ""

    //! NOTE: when the title bar of the window is merged with the toolbar: the room which the buttons
    //! of the window take at the ends, and a press on an empty place of the toolbar
    property bool titleBarMerged: false
    property int leadingInset: 0
    property int trailingInset: 0

    signal titleBarPressed()

    readonly property int leftEdgeMargin: root.titleBarMerged ? root.leadingInset + 14 : AtStyle.windowMargin
    readonly property int rightEdgeMargin: root.titleBarMerged && root.trailingInset > 0
                                           ? root.trailingInset + 14
                                           : AtStyle.windowMargin

    //! NOTE: what is in the middle of the toolbar stays centered unless the right zone needs space
    readonly property real rightZoneLeft: Math.min(pageZone.visible ? pageZone.x : root.width,
                                                   homeZone.visible ? homeZone.x : root.width,
                                                   scoreZone.visible ? scoreZone.x : root.width)

    function centerOffset(itemWidth) {
        return Math.min(0, root.rightZoneLeft - AtStyle.chromeGap - (root.width + itemWidth) / 2)
    }

    readonly property real activeCenterLeft: {
        if (modeCapsule.visible) {
            return modeCapsule.x
        }
        if (pageCenterCapsule.visible) {
            return pageCenterCapsule.x
        }
        return root.rightZoneLeft
    }

    readonly property string uri: shell.currentPageUri
    readonly property bool isHome: uri === "musescore://home"
    readonly property bool isScorePage: uri === "musescore://notation" || uri === "musescore://engrave"
                                        || uri === "musescore://publish"

    readonly property string resolvedTitle: {
        if (root.isHome) {
            return qsTrc("appshell", "Home")
        }

        if (root.hasPageTitle) {
            return root.pageItem.toolBarTitle
        }

        if (root.uri === "musescore://fontdesign") {
            return qsTrc("appshell", "Font design")
        }

        if (root.uri === "musescore://devtools") {
            return "DevTools"
        }

        return root.context.projectTitle
    }

    readonly property string resolvedSubtitle: root.hasPageTitle && Boolean(root.pageItem.toolBarSubtitle)
                                               ? root.pageItem.toolBarSubtitle : ""

    property NavigationSection navigationSection: NavigationSection {
        name: "TopTool"
        order: 1
    }

    signal pageRequested(string uri)

    height: AtStyle.toolBarHeight

    function paneToggleTitle(paneName, paneTitle) {
        var isOpen = root.shell.isPanelOpen(root.uri, paneName, root.shell.panelsRevision)
        return (isOpen ? qsTrc("appshell", "Hide %1") : qsTrc("appshell", "Show %1")).arg(paneTitle)
    }

    NavigationPanel {
        id: navPanel
        name: "MainToolBar"
        section: root.navigationSection
        order: 1
        enabled: root.enabled && root.visible
        accessible.name: qsTrc("appshell", "Main toolbar")
    }

    AtelierActionsModel {
        id: paneActions
        actionCodes: ["toggle-mixer", "file-new", "file-open", "parts"]
        Component.onCompleted: load()
    }

    NotationSwitchListModel {
        id: notationsModel

        property int currentIndex: 0

        onCurrentNotationIndexChanged: function(index) {
            notationsModel.currentIndex = index
        }

        Component.onCompleted: load()
    }

    //! NOTE: without an open score, the modes open the score which was opened last
    RecentScoresModel {
        id: recentScoresModel

        Component.onCompleted: load()
    }

    Instantiator {
        id: recentScores

        model: recentScoresModel

        delegate: QtObject {
            readonly property var score: model.score
        }
    }

    readonly property var lastScore: {
        for (var i = 0; i < recentScores.count; ++i) {
            var item = recentScores.objectAt(i)
            if (Boolean(item) && Boolean(item.score) && Boolean(item.score.path)) {
                return item.score
            }
        }

        return null
    }

    readonly property bool canOpenModes: root.context.hasProject || Boolean(root.lastScore)

    Instantiator {
        id: notations

        model: notationsModel

        delegate: QtObject {
            readonly property string title: model.title
        }
    }

    //! NOTE: absorbs all mouse/wheel input across the toolbar span so nothing leaks to full-bleed
    //! NotationView underneath; left-click in empty space triggers native macOS window dragging.
    MouseArea {
        anchors.fill: parent

        acceptedButtons: Qt.AllButtons

        onPressed: function(mouse) {
            mouse.accepted = true
            if (root.titleBarMerged && mouse.button === Qt.LeftButton) {
                root.titleBarPressed()
            }
        }

        onDoubleClicked: function(mouse) {
            mouse.accepted = true
        }

        onWheel: function(wheel) {
            wheel.accepted = true
        }
    }

    // ---------- left zone: navigation capsule + document identity capsule ----------

    Row {
        id: leftZone

        anchors.left: parent.left
        anchors.leftMargin: root.leftEdgeMargin
        anchors.verticalCenter: parent.verticalCenter

        spacing: AtStyle.chromeGap

        // Capsule A: [ Left Pane Toggle | Home ]
        AtGlassSurface {
            id: navCapsule

            anchors.verticalCenter: parent.verticalCenter

            tier: "pill"
            backdrop: root.glassBackdrop
            height: AtStyle.toolbarCapsuleHeight
            width: navRow.implicitWidth + 6

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons
                onWheel: function(wheel) { wheel.accepted = true }
            }

            Row {
                id: navRow

                anchors.centerIn: parent
                spacing: 2

                AtToolButton {
                    readonly property bool paneOpen: Boolean(root.leftPaneName)
                                                     && root.shell.isPanelOpen(root.uri, root.leftPaneName,
                                                                               root.shell.panelsRevision)

                    pill: true
                    width: AtStyle.toolbarButtonSize
                    height: AtStyle.toolbarButtonSize

                    shape: "sidebar-left"
                    contentColor: paneOpen ? AtStyle.text : AtStyle.text2
                    visible: Boolean(root.leftPaneName)
                    toolTipTitle: root.paneToggleTitle(root.leftPaneName, root.leftPaneTitle)

                    navigation.name: "ToggleLeftPane"
                    navigation.panel: navPanel
                    navigation.order: 1

                    onClicked: {
                        root.shell.togglePanel(root.uri, root.leftPaneName)
                    }
                }

                AtToolButton {
                    pill: true
                    width: AtStyle.toolbarButtonSize
                    height: AtStyle.toolbarButtonSize

                    shape: "home"
                    checked: root.isHome
                    checkedStyle: "soft"
                    toolTipTitle: qsTrc("appshell", "Home")

                    navigation.name: "Home"
                    navigation.panel: navPanel
                    navigation.order: 2

                    onClicked: {
                        root.pageRequested("musescore://home")
                    }
                }
            }
        }

        // Capsule B: Document Identity Capsule (title + semantic modified dot + concentric parts selector)
        AtGlassSurface {
            id: docCapsule

            readonly property bool hasParts: root.isScorePage && root.context.hasProject
            readonly property real rightPad: hasParts ? 3 : 12
            readonly property real leftPad: 12
            readonly property real maxAllowedWidth: Math.max(72, root.activeCenterLeft - AtStyle.chromeGap
                                                             - (leftZone.x + navCapsule.width + leftZone.spacing))
            readonly property real nonTitleWidth: leftPad + rightPad
                                                  + (modifiedDot.visible ? modifiedDot.width + 6 : 0)
                                                  + (subtitleLabel.visible ? subtitleLabel.implicitWidth + 6 : 0)
                                                  + (partsDivider.visible ? partsDivider.implicitWidth : 0)
                                                  + (partsButton.visible ? partsButton.implicitWidth : 0)

            anchors.verticalCenter: parent.verticalCenter

            visible: Boolean(root.resolvedTitle) || hasParts

            tier: "pill"
            backdrop: root.glassBackdrop
            interactive: true
            hovered: docHover.hovered
            hoverPos: docHover.hovered && width > 0 && height > 0
                      ? Qt.vector2d(docHover.point.position.x / width, docHover.point.position.y / height)
                      : Qt.vector2d(-1, -1)

            height: AtStyle.toolbarCapsuleHeight
            width: Math.min(maxAllowedWidth, docContentRow.implicitWidth + leftPad + rightPad)

            HoverHandler {
                id: docHover
            }

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons
                onWheel: function(wheel) { wheel.accepted = true }
            }

            Row {
                id: docContentRow

                anchors.left: parent.left
                anchors.leftMargin: docCapsule.leftPad
                anchors.verticalCenter: parent.verticalCenter

                spacing: 0

                Item {
                    anchors.verticalCenter: parent.verticalCenter
                    width: titleLabel.width
                    height: titleLabel.implicitHeight

                    StyledTextLabel {
                        id: titleLabel

                        width: Math.min(implicitWidth, Math.max(36, docCapsule.maxAllowedWidth - docCapsule.nonTitleWidth))
                        horizontalAlignment: Text.AlignLeft
                        elide: Text.ElideRight

                        font: AtStyle.font(13.5, Font.DemiBold)
                        color: AtStyle.text
                        text: root.resolvedTitle
                    }

                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        acceptedButtons: Qt.NoButton

                        onContainsMouseChanged: {
                            if (titleLabel.truncated && containsMouse) {
                                ui.tooltip.show(titleLabel, root.resolvedTitle, "", "")
                            } else {
                                ui.tooltip.hide(titleLabel)
                            }
                        }
                    }
                }

                Item {
                    visible: modifiedDot.visible
                    width: 6
                    height: 1
                }

                //! NOTE: 5px semantic dot replaces raw "*" for unsaved changes
                Rectangle {
                    id: modifiedDot

                    anchors.verticalCenter: parent.verticalCenter
                    visible: root.isTitleModified

                    width: 5
                    height: 5
                    radius: 2.5
                    color: AtStyle.warning
                }

                Item {
                    visible: subtitleLabel.visible
                    width: 6
                    height: 1
                }

                StyledTextLabel {
                    id: subtitleLabel

                    anchors.verticalCenter: parent.verticalCenter

                    visible: Boolean(root.resolvedSubtitle)
                    text: root.resolvedSubtitle
                    font: AtStyle.font(12, Font.Normal)
                    color: AtStyle.text2
                }

                AtDivider {
                    id: partsDivider

                    anchors.verticalCenter: parent.verticalCenter
                    visible: partsButton.visible
                    lineHeight: 14
                    sideMargin: 6
                }

                AtToolButton {
                    id: partsButton

                    anchors.verticalCenter: parent.verticalCenter

                    pill: true
                    height: AtStyle.toolbarButtonSize

                    visible: docCapsule.hasParts

                    text: Boolean(root.context.partName) ? root.context.partName : qsTrc("engraving", "Full score")
                    textFont: AtStyle.font(12, Font.Medium)
                    contentColor: AtStyle.text2
                    hasMenuArrow: true

                    checked: partsMenu.isMenuOpened
                    checkedStyle: "soft"

                    toolTipTitle: qsTrc("notation", "Parts")

                    navigation.name: "Parts"
                    navigation.panel: navPanel
                    navigation.order: 3

                    onClicked: {
                        var items = []
                        for (var i = 0; i < notations.count; ++i) {
                            items.push({ id: "notation_" + i, title: notations.objectAt(i).title,
                                         checkable: true, checked: i === notationsModel.currentIndex })
                        }

                        items.push({ id: "", title: "" })
                        items.push({ id: "parts", title: qsTrc("appshell", "Manage parts…") })

                        partsMenu.toggleOpened(items)
                    }

                    StyledMenuLoader {
                        id: partsMenu

                        onHandleMenuItem: function(itemId) {
                            if (itemId === "parts") {
                                paneActions.trigger("parts")
                            } else if (itemId.indexOf("notation_") === 0) {
                                notationsModel.setCurrentNotation(parseInt(itemId.substring(9)))
                            }
                        }
                    }
                }
            }
        }
    }

    // ---------- center zone: liquid pill mode switcher or custom page center ----------

    AtGlassSurface {
        id: modeCapsule

        anchors.centerIn: parent
        anchors.horizontalCenterOffset: root.centerOffset(modeCapsule.width)

        visible: root.uri !== "musescore://fontdesign" && root.uri !== "musescore://devtools"

        tier: "pill"
        backdrop: root.glassBackdrop
        width: modeSwitcher.implicitWidth
        height: AtStyle.toolbarCapsuleHeight

        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
            onWheel: function(wheel) { wheel.accepted = true }
        }

        AtSegmented {
            id: modeSwitcher

            anchors.centerIn: parent

            glassTrack: true
            pill: true
            trackPadding: 3
            segmentHeight: AtStyle.toolbarButtonSize
            segmentWidth: 74
            segmentSpacing: 2

            navigationPanel: navPanel
            navigationOrderStart: 10

            currentValue: root.uri

            model: [
                { title: qsTrc("appshell", "Input"), value: "musescore://notation", enabled: root.canOpenModes },
                { title: qsTrc("appshell", "Engrave"), value: "musescore://engrave", enabled: root.canOpenModes },
                { title: qsTrc("appshell", "Preview"), value: "musescore://publish", enabled: root.canOpenModes }
            ]

            onActivated: function(value) {
                if (root.context.hasProject) {
                    root.pageRequested(value)
                } else if (Boolean(root.lastScore)) {
                    root.shell.openScoreInPage(root.lastScore.path, root.lastScore.name, value)
                }
            }
        }
    }

    AtGlassSurface {
        id: pageCenterCapsule

        anchors.centerIn: parent
        anchors.horizontalCenterOffset: root.centerOffset(pageCenterCapsule.width)

        visible: Boolean(root.pageCenter) && pageCenterLoader.width > 0

        tier: "pill"
        backdrop: root.glassBackdrop
        width: pageCenterLoader.width + 6
        height: AtStyle.toolbarCapsuleHeight

        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
            onWheel: function(wheel) { wheel.accepted = true }
        }

        Loader {
            id: pageCenterLoader

            anchors.centerIn: parent
            active: Boolean(root.pageCenter)
            sourceComponent: root.pageCenter
        }
    }

    // ---------- right zone: page-specific actions (FontDesign / DevTools) ----------

    Row {
        id: pageZone

        anchors.right: parent.right
        anchors.rightMargin: root.rightEdgeMargin
        anchors.verticalCenter: parent.verticalCenter

        visible: Boolean(root.pageRight) || (!root.isHome && !root.isScorePage && Boolean(root.rightPaneName))
        spacing: AtStyle.chromeGap

        AtGlassSurface {
            anchors.verticalCenter: parent.verticalCenter
            visible: Boolean(root.pageRight) || pageRightPaneButton.visible

            tier: "pill"
            backdrop: root.glassBackdrop
            height: AtStyle.toolbarCapsuleHeight
            width: pageRightRow.implicitWidth + 6

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons
                onWheel: function(wheel) { wheel.accepted = true }
            }

            Row {
                id: pageRightRow

                anchors.centerIn: parent
                spacing: 2

                Loader {
                    anchors.verticalCenter: parent.verticalCenter
                    active: Boolean(root.pageRight)
                    sourceComponent: root.pageRight
                }

                AtDivider {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: Boolean(root.pageRight) && pageRightPaneButton.visible
                    lineHeight: 16
                    sideMargin: 4
                }

                AtToolButton {
                    id: pageRightPaneButton

                    readonly property bool paneOpen: Boolean(root.rightPaneName)
                                                     && root.shell.isPanelOpen(root.uri, root.rightPaneName,
                                                                               root.shell.panelsRevision)

                    anchors.verticalCenter: parent.verticalCenter

                    pill: true
                    width: AtStyle.toolbarButtonSize
                    height: AtStyle.toolbarButtonSize

                    shape: "sidebar-right"
                    contentColor: paneOpen ? AtStyle.text : AtStyle.text2
                    visible: Boolean(root.rightPaneName)
                    toolTipTitle: root.paneToggleTitle(root.rightPaneName, root.rightPaneTitle)

                    navigation.name: "ToggleRightPane"
                    navigation.panel: navPanel
                    navigation.order: 70

                    onClicked: {
                        root.shell.togglePanel(root.uri, root.rightPaneName)
                    }
                }
            }
        }
    }

    // ---------- right zone: Home actions (Open other glass pill + Accent Glass New capsule) ----------

    Row {
        id: homeZone

        anchors.right: parent.right
        anchors.rightMargin: root.rightEdgeMargin
        anchors.verticalCenter: parent.verticalCenter

        visible: root.isHome
        spacing: AtStyle.chromeGap

        AtGlassSurface {
            id: openOtherCapsule

            anchors.verticalCenter: parent.verticalCenter

            tier: "pill"
            backdrop: root.glassBackdrop
            interactive: true
            hovered: openOtherButton.mouseArea.containsMouse
            height: AtStyle.toolbarCapsuleHeight
            width: openOtherButton.implicitWidth + 6

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons
                onWheel: function(wheel) { wheel.accepted = true }
            }

            AtToolButton {
                id: openOtherButton

                anchors.centerIn: parent

                pill: true
                height: AtStyle.toolbarButtonSize

                text: qsTrc("project", "Open other…")
                textFont: AtStyle.font(13, Font.Medium)
                contentColor: AtStyle.text

                navigation.name: "OpenOther"
                navigation.panel: navPanel
                navigation.order: 20

                onClicked: {
                    paneActions.trigger("file-open")
                }
            }
        }

        AtGlassSurface {
            id: newScoreCapsule

            anchors.verticalCenter: parent.verticalCenter

            tier: "pill"
            backdrop: root.glassBackdrop
            accentTint: AtStyle.accentGlassTop
            interactive: true
            hovered: newScoreButton.mouseArea.containsMouse
            pressed: newScoreButton.mouseArea.pressed
            height: AtStyle.toolbarCapsuleHeight
            width: newScoreContent.implicitWidth + 28

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons
                onWheel: function(wheel) { wheel.accepted = true }
            }

            FlatButton {
                id: newScoreButton

                anchors.fill: parent
                minWidth: 0
                margins: 0
                transparent: true
                isClickOnKeyNavTriggered: true

                navigation.name: "NewScore"
                navigation.panel: navPanel
                navigation.order: 21
                navigation.accessible.name: qsTrc("project", "New")

                backgroundItem: Item {
                    NavigationFocusBorder {
                        navigationCtrl: newScoreButton.navigation
                        border.color: AtStyle.focusRing
                        border.width: AtStyle.highContrastEffective ? 2.5 : 2
                    }
                }

                contentItem: Item {
                    implicitWidth: newScoreContent.implicitWidth
                    implicitHeight: newScoreContent.implicitHeight
                }

                Row {
                    id: newScoreContent

                    anchors.centerIn: parent
                    spacing: 5

                    AtIcon {
                        anchors.verticalCenter: parent.verticalCenter
                        width: 13
                        height: 13
                        name: "plus"
                        color: "#FFFFFF"
                    }

                    StyledTextLabel {
                        anchors.verticalCenter: parent.verticalCenter
                        text: qsTrc("project", "New")
                        font: AtStyle.font(13, Font.DemiBold)
                        color: "#FFFFFF"
                    }
                }

                onClicked: {
                    paneActions.trigger("file-new")
                }
            }
        }
    }

    // ---------- right zone: Score & Preview (Capsule C playback + Capsule D utility) ----------

    Row {
        id: scoreZone

        anchors.right: parent.right
        anchors.rightMargin: root.rightEdgeMargin
        anchors.verticalCenter: parent.verticalCenter

        visible: root.isScorePage
        spacing: AtStyle.chromeGap

        // Capsule C: Playback transport + tabular readout
        AtGlassSurface {
            id: playbackCapsule

            anchors.verticalCenter: parent.verticalCenter

            //! NOTE: View > Toolbars > Playback controls
            visible: root.shell.isPanelOpen(root.uri, "playbackToolBar", root.shell.panelsRevision)

            tier: "pill"
            backdrop: root.glassBackdrop
            height: AtStyle.toolbarCapsuleHeight
            width: playbackControls.implicitWidth + 6

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons
                onWheel: function(wheel) { wheel.accepted = true }
            }

            AtelierPlaybackControls {
                id: playbackControls

                anchors.centerIn: parent

                navigationPanel: navPanel
                navigationOrderStart: 30
            }
        }

        // Capsule D: [ Mixer | Undo | Redo | Right Pane Toggle ]
        AtGlassSurface {
            id: utilityCapsule

            anchors.verticalCenter: parent.verticalCenter

            tier: "pill"
            backdrop: root.glassBackdrop
            height: AtStyle.toolbarCapsuleHeight
            width: utilityRow.implicitWidth + 6

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons
                onWheel: function(wheel) { wheel.accepted = true }
            }

            Row {
                id: utilityRow

                anchors.centerIn: parent
                spacing: 2

                AtToolButton {
                    anchors.verticalCenter: parent.verticalCenter

                    pill: true
                    width: AtStyle.toolbarButtonSize
                    height: AtStyle.toolbarButtonSize

                    shape: "mixer"
                    checked: root.shell.isPanelOpen(root.uri, "mixerPanel", root.shell.panelsRevision)
                    checkedStyle: "soft"

                    toolTipTitle: qsTrc("appshell", "Mixer")
                    toolTipShortcut: "F10"

                    navigation.name: "Mixer"
                    navigation.panel: navPanel
                    navigation.order: 50

                    //! NOTE: the action of the mixer is for the pages where the score is edited; the drawer is on each page
                    onClicked: {
                        root.shell.togglePanel(root.uri, "mixerPanel")
                    }
                }

                //! NOTE: nothing is edited in the Preview mode
                AtDivider {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: undoRedo.visible
                    lineHeight: 16
                    sideMargin: 3
                }

                AtelierUndoRedo {
                    id: undoRedo

                    anchors.verticalCenter: parent.verticalCenter

                    visible: root.uri !== "musescore://publish"

                    navigationPanel: navPanel
                    navigationOrderStart: 60
                }

                AtDivider {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: rightPaneButton.visible
                    lineHeight: 16
                    sideMargin: 3
                }

                AtToolButton {
                    id: rightPaneButton

                    readonly property bool paneOpen: Boolean(root.rightPaneName)
                                                     && root.shell.isPanelOpen(root.uri, root.rightPaneName,
                                                                               root.shell.panelsRevision)

                    anchors.verticalCenter: parent.verticalCenter

                    pill: true
                    width: AtStyle.toolbarButtonSize
                    height: AtStyle.toolbarButtonSize

                    shape: "sidebar-right"
                    contentColor: paneOpen ? AtStyle.text : AtStyle.text2
                    visible: Boolean(root.rightPaneName)
                    toolTipTitle: root.paneToggleTitle(root.rightPaneName, root.rightPaneTitle)

                    navigation.name: "ToggleRightPane"
                    navigation.panel: navPanel
                    navigation.order: 70

                    onClicked: {
                        root.shell.togglePanel(root.uri, root.rightPaneName)
                    }
                }
            }
        }
    }
}
