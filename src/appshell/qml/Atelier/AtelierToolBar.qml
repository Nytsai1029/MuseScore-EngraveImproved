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

    //! NOTE: what is in the middle of the toolbar stays centered unless the right zone needs space,
    //! while never colliding with the left navigation capsule on narrow windows
    readonly property real rightZoneLeft: Math.min(pageZone.visible ? pageZone.x : root.width,
                                                   homeZone.visible ? homeZone.x : root.width,
                                                   scoreZone.visible ? scoreZone.x : root.width)
    readonly property real navRightEdge: leftZone.x + navCapsule.width + AtStyle.chromeGap

    function centerOffset(itemWidth) {
        var idealX = (root.width - itemWidth) / 2
        var maxX = root.rightZoneLeft - AtStyle.chromeGap - itemWidth
        var clampedX = Math.max(root.navRightEdge, Math.min(idealX, maxX))
        return clampedX - idealX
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
        actionCodes: ["toggle-mixer", "file-new", "file-open"]
        Component.onCompleted: load()
    }

    NotationSwitchListModel {
        id: notationsModel

        includeAllParts: true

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

    // ---------- left zone: unified Liquid Glass merging cluster (nav + document identity) ----------

    AtGlassGroup {
        id: leftZone

        anchors.left: parent.left
        anchors.leftMargin: root.leftEdgeMargin
        anchors.verticalCenter: parent.verticalCenter

        tier: "pill"
        backdrop: root.glassBackdrop
        mergeK: 16.0
        interactive: true

        width: leftRow.width
        height: AtStyle.toolbarCapsuleHeight
        shapes: [navCapsule, docCapsule]

        Row {
            id: leftRow

            anchors.verticalCenter: parent.verticalCenter
            spacing: 7

            // Capsule A: [ Left Pane Toggle | Home ]
            Item {
                id: navCapsule

                anchors.verticalCenter: parent.verticalCenter
                height: AtStyle.toolbarCapsuleHeight
                width: navRow.implicitWidth + 6

                PointHandler {
                    id: navPress
                    enabled: !AtStyle.highContrastEffective
                    acceptedButtons: Qt.LeftButton
                }

                AtSpring {
                    id: navScaleSpring
                    target: (navPress.active && !AtStyle.reduceMotion) ? 1.055 : 1.0
                    preset: navPress.active ? AtStyle.springPress : AtStyle.springBouncy
                }

                scale: navScaleSpring.value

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
            Item {
                id: docCapsule

                readonly property bool hasParts: root.isScorePage && root.context.hasProject
                readonly property real rightPad: hasParts ? 3 : 12
                readonly property real leftPad: 12
                readonly property real availableDocWidth: root.activeCenterLeft - AtStyle.chromeGap
                                                          - (leftZone.x + navCapsule.width + leftRow.spacing)
                readonly property real maxAllowedWidth: Math.max(0, availableDocWidth)
                readonly property real nonTitleWidth: leftPad + rightPad
                                                      + (modifiedDot.visible ? modifiedDot.width + 6 : 0)
                                                      + (subtitleLabel.visible ? subtitleLabel.implicitWidth + 6 : 0)
                                                      + (partsDivider.visible ? partsDivider.implicitWidth : 0)
                                                      + (partsButton.visible ? partsButton.implicitWidth : 0)

                anchors.verticalCenter: parent.verticalCenter

                visible: (Boolean(root.resolvedTitle) || hasParts) && availableDocWidth >= 68

                height: AtStyle.toolbarCapsuleHeight
                width: visible ? Math.min(maxAllowedWidth, docContentRow.implicitWidth + leftPad + rightPad) : 0

                PointHandler {
                    id: docPress
                    enabled: !AtStyle.highContrastEffective
                    acceptedButtons: Qt.LeftButton
                }

                AtSpring {
                    id: docScaleSpring
                    target: (docPress.active && !AtStyle.reduceMotion) ? 1.04 : 1.0
                    preset: docPress.active ? AtStyle.springPress : AtStyle.springBouncy
                }

                scale: docScaleSpring.value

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

                        checked: (root.shell && root.shell.glassPopover)
                                 ? (root.shell.glassPopover.isOpened && root.shell.glassPopover.anchorItem === partsButton)
                                 : partsMenu.isMenuOpened
                        checkedStyle: "soft"

                        toolTipTitle: qsTrc("notation", "Parts")

                        navigation.name: "Parts"
                        navigation.panel: navPanel
                        navigation.order: 3

                        onClicked: {
                            var items = []
                            var openNewWindowTitle = qsTrc("appshell", "Open in new window")
                            for (var i = 0; i < notations.count; ++i) {
                                var partLabel = (i === 0) ? qsTrc("engraving", "Full score") : notations.objectAt(i).title
                                items.push({
                                    id: "notation_" + i,
                                    title: partLabel,
                                    checkable: true,
                                    checked: i === notationsModel.currentIndex,
                                    contextItems: [
                                        { id: "open-new-window", title: openNewWindowTitle, iconName: "popout" }
                                    ]
                                })
                            }

                            if (root.shell && root.shell.glassPopover) {
                                root.shell.glassPopover.toggleMenu(partsButton, items, function(itemId) {
                                    if (itemId.indexOf("notation_") === 0) {
                                        notationsModel.setCurrentNotation(parseInt(itemId.substring(9)))
                                    }
                                }, {
                                    placement: "below",
                                    align: "right",
                                    minWidth: 168,
                                    onContextAction: function(parentItemId, actionId) {
                                        if (actionId === "open-new-window" && parentItemId.indexOf("notation_") === 0) {
                                            var idx = parseInt(parentItemId.substring(9))
                                            var partData = notationsModel.preparePartWindow(idx)
                                            if (partData && partData.valid) {
                                                root.shell.openPartWindow(partData)
                                            }
                                        }
                                    }
                                })
                            } else {
                                partsMenu.toggleOpened(items)
                            }
                        }

                        StyledMenuLoader {
                            id: partsMenu

                            onHandleMenuItem: function(itemId) {
                                if (itemId.indexOf("notation_") === 0) {
                                    notationsModel.setCurrentNotation(parseInt(itemId.substring(9)))
                                }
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
        interactive: true
        width: modeSwitcher.implicitWidth
        height: AtStyle.toolbarCapsuleHeight

        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
            onWheel: function(wheel) { wheel.accepted = true }
        }

        AtSegmented {
            id: modeSwitcher

            readonly property real availableCenterWidth: Math.max(120, root.rightZoneLeft - AtStyle.chromeGap - root.navRightEdge)

            anchors.centerIn: parent

            glassTrack: true
            pill: true
            trackPadding: 3
            segmentHeight: AtStyle.toolbarButtonSize
            segmentWidth: Math.min(74, Math.max(50, Math.floor((availableCenterWidth - 10) / 3)))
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
        interactive: true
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
            interactive: true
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

    // ---------- right zone: Home unified Liquid Glass merging cluster (Open other + Accent New) ----------

    AtGlassGroup {
        id: homeZone

        anchors.right: parent.right
        anchors.rightMargin: root.rightEdgeMargin
        anchors.verticalCenter: parent.verticalCenter

        visible: root.isHome
        tier: "pill"
        backdrop: root.glassBackdrop
        accentTint: AtStyle.accentGlassTint
        mergeK: 16.0
        interactive: true

        width: homeRow.width
        height: AtStyle.toolbarCapsuleHeight
        shapes: [openOtherCapsule, newScoreCapsule]

        Row {
            id: homeRow

            anchors.verticalCenter: parent.verticalCenter
            spacing: 7

            Item {
                id: openOtherCapsule

                anchors.verticalCenter: parent.verticalCenter
                height: AtStyle.toolbarCapsuleHeight
                width: openOtherButton.implicitWidth + 6

                PointHandler {
                    id: openOtherPress
                    enabled: !AtStyle.highContrastEffective
                    acceptedButtons: Qt.LeftButton
                }

                AtSpring {
                    id: openOtherScale
                    target: (openOtherPress.active && !AtStyle.reduceMotion) ? 1.05 : 1.0
                    preset: openOtherPress.active ? AtStyle.springPress : AtStyle.springBouncy
                }

                scale: openOtherScale.value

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

            Item {
                id: newScoreCapsule

                readonly property real glassAccentWeight: 1.0

                anchors.verticalCenter: parent.verticalCenter
                height: AtStyle.toolbarCapsuleHeight
                width: newScoreContent.implicitWidth + 28

                AtSpring {
                    id: newScoreScale
                    target: (newScoreButton.mouseArea.pressed && !AtStyle.reduceMotion) ? 1.065 : 1.0
                    preset: newScoreButton.mouseArea.pressed ? AtStyle.springPress : AtStyle.springBouncy
                }

                scale: newScoreScale.value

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
    }

    // ---------- right zone: Score & Preview unified Liquid Glass cluster (playback buds from utility) ----------

    AtGlassGroup {
        id: scoreZone

        anchors.right: parent.right
        anchors.rightMargin: root.rightEdgeMargin
        anchors.verticalCenter: parent.verticalCenter

        visible: root.isScorePage
        tier: "pill"
        backdrop: root.glassBackdrop
        mergeK: 16.0
        interactive: true

        readonly property bool playbackOpen: root.shell.isPanelOpen(root.uri, "playbackToolBar", root.shell.panelsRevision)

        AtSpring {
            id: playbackBudSpring
            target: scoreZone.playbackOpen ? 1.0 : 0.0
            preset: scoreZone.playbackOpen ? AtStyle.springMorph : AtStyle.springRetract
        }

        readonly property real playbackBud: Math.max(0.0, Math.min(1.0, playbackBudSpring.value))
        readonly property real playbackFullW: playbackControls.implicitWidth + 6
        readonly property real utilityFullW: utilityRow.implicitWidth + 6
        readonly property real clusterGap: 7

        width: utilityFullW + (playbackBud > 0.005 ? (playbackFullW + clusterGap) * playbackBud : 0)
        height: AtStyle.toolbarCapsuleHeight
        shapes: [playbackCapsule, utilityCapsule]

        // Capsule C: Playback transport + tabular readout (buds organically out of utilityCapsule)
        Item {
            id: playbackCapsule

            visible: scoreZone.playbackBud > 0.008
            enabled: scoreZone.playbackOpen

            // Slides seamlessly out of utilityCapsule's left edge with smooth-min liquid bridge
            x: Math.round((utilityCapsule.x - scoreZone.clusterGap - width) * scoreZone.playbackBud
                          + utilityCapsule.x * (1.0 - scoreZone.playbackBud))
            anchors.verticalCenter: parent.verticalCenter
            height: AtStyle.toolbarCapsuleHeight
            width: Math.max(24, scoreZone.playbackFullW * (0.28 + 0.72 * scoreZone.playbackBud))

            PointHandler {
                id: playbackPress
                enabled: !AtStyle.highContrastEffective
                acceptedButtons: Qt.LeftButton
            }

            AtSpring {
                id: playbackScaleSpring
                target: (playbackPress.active && !AtStyle.reduceMotion) ? 1.038 : 1.0
                preset: playbackPress.active ? AtStyle.springPress : AtStyle.springBouncy
            }

            scale: playbackScaleSpring.value

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons
                onWheel: function(wheel) { wheel.accepted = true }
            }

            AtelierPlaybackControls {
                id: playbackControls

                anchors.centerIn: parent
                opacity: Math.max(0.0, Math.min(1.0, (scoreZone.playbackBud - 0.32) / 0.58))

                glassPopover: root.shell ? root.shell.glassPopover : null
                navigationPanel: navPanel
                navigationOrderStart: 30
            }
        }

        // Capsule D: [ Mixer | Undo | Redo | Right Pane Toggle ]
        Item {
            id: utilityCapsule

            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter

            height: AtStyle.toolbarCapsuleHeight
            width: scoreZone.utilityFullW

            PointHandler {
                id: utilityPress
                enabled: !AtStyle.highContrastEffective
                acceptedButtons: Qt.LeftButton
            }

            AtSpring {
                id: utilityScaleSpring
                target: (utilityPress.active && !AtStyle.reduceMotion) ? 1.05 : 1.0
                preset: utilityPress.active ? AtStyle.springPress : AtStyle.springBouncy
            }

            scale: utilityScaleSpring.value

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
