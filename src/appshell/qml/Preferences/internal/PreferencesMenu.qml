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
import QtQuick.Controls 2.15

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0

import "PreferencesSearchIndex.js" as SearchIndex

Item {
    id: root

    readonly property bool atelierStyle: ui.theme.skin === "atelier"

    property var model: null
    property var availablePages: []
    property string searchText: ""
    property var pageMatchCounts: ({})
    property bool titleBarMerged: false

    signal pageChosen(string pageId)

    function focusSearch() {
        if (atelierMenuLoader.item) {
            atelierMenuLoader.item.focusSearchField()
        }
    }

    function clearSearch() {
        root.searchText = ""
        if (atelierMenuLoader.item) {
            atelierMenuLoader.item.clearSearchField()
        }
    }

    property NavigationPanel navigation: NavigationPanel {
        name: "PreferencesMenuPanel"
        enabled: root.enabled && root.visible
        direction: NavigationPanel.Both
        onActiveChanged: function(active) {
            if (active) {
                root.forceActiveFocus()
            }
        }

        onNavigationEvent: function(event) {
            if (event.type === NavigationEvent.AboutActive) {
                event.setData("controlIndex", prv.currentItemNavigationIndex)
            }
        }
    }

    QtObject {
        id: prv

        property var currentItemNavigationIndex: []
    }

    // ---------- Legacy sidebar (default / dorico skins) ----------

    Loader {
        id: legacyMenuLoader

        anchors.fill: parent
        active: !root.atelierStyle

        sourceComponent: Item {
            anchors.fill: parent

            Rectangle {
                id: background
                anchors.fill: parent
                color: ui.theme.backgroundPrimaryColor
            }

            LegacyTreeView {
                id: treeView

                anchors.fill: parent
                anchors.topMargin: 12

                model: root.model

                alternatingRowColors: false
                headerVisible: false

                TableViewColumn {
                    role: "itemRole"
                }

                style: LegacyTreeViewStyle {
                    indentation: 0
                    branchDelegate: null
                    backgroundColor: background.color

                    rowDelegate: Item {
                        id: rowTreeDelegate

                        height: 36
                        width: parent.width
                    }
                }

                itemDelegate: PageTabButton {
                    property bool expanded: Boolean(model) ? model.itemRole.expanded : false
                    property int navigationRow: styleData.index.row
                    property int navigationColumn: styleData.depth

                    orientation: Qt.Horizontal

                    spacing: 16
                    leftPadding: spacing * (styleData.depth + 1)

                    normalStateFont: ui.theme.bodyFont
                    selectedStateFont: ui.theme.bodyBoldFont

                    title: Boolean(model) ? model.itemRole.title : ""
                    checked: Boolean(model) && Boolean(model.itemRole) && Boolean(treeView.model)
                             ? model.itemRole.id === treeView.model.currentPageId
                             : false
                    enabled: visible

                    navigation.name: "PreferencesMenuItem"
                    navigation.panel: root.navigation
                    navigation.row: navigationRow
                    navigation.column: navigationColumn
                    navigation.accessible.name: title
                    navigation.accessible.role: MUAccessible.ListItem
                    navigation.onActiveChanged: {
                        if (navigation.active) {
                            treeView.model.selectRow(styleData.index)
                        }
                    }

                    Component.onCompleted: {
                        updateExpandedState()
                    }

                    onExpandedChanged: {
                        updateExpandedState()
                    }

                    function updateExpandedState() {
                        if (expanded) {
                            treeView.expand(styleData.index)
                        } else {
                            treeView.collapse(styleData.index)
                        }
                    }

                    iconComponent: StyledIconLabel {
                        width: 24
                        height: width
                        iconCode: Boolean(model) ? model.itemRole.icon : IconCode.NONE
                    }

                    onCheckedChanged: {
                        if (checked) {
                            prv.currentItemNavigationIndex = [navigationRow, navigationColumn]
                        }
                    }

                    onClicked: {
                        treeView.model.selectRow(styleData.index)
                    }
                }
            }
        }
    }

    // ---------- Atelier macOS Tahoe 26 Liquid Glass floating sidebar content ----------

    Loader {
        id: atelierMenuLoader

        anchors.fill: parent
        active: root.atelierStyle

        sourceComponent: Item {
            id: atelierSidebar

            anchors.fill: parent

            readonly property string searchQuery: root.searchText.trim().toLowerCase()
            readonly property var sidebarEntries: SearchIndex.buildSidebarModel(root.availablePages, AtStyle.dark)

            function focusSearchField() {
                searchNavCtrl.requestActiveByInteraction()
                searchInput.forceActiveFocus()
                searchInput.selectAll()
            }

            function clearSearchField() {
                if (searchInput.text !== "") {
                    searchInput.text = ""
                }
            }

            function pageMatchesQuery(pageId, pageTitle) {
                if (!Boolean(searchQuery)) {
                    return true
                }
                if (Boolean(root.pageMatchCounts) && (root.pageMatchCounts[pageId] || 0) > 0) {
                    return true
                }
                return String(pageTitle || "").toLowerCase().indexOf(searchQuery) !== -1
                       || String(pageId || "").toLowerCase().indexOf(searchQuery) !== -1
            }

            function groupHasVisiblePages(pageIds) {
                if (!Boolean(searchQuery)) {
                    return true
                }
                var pages = root.availablePages || []
                for (var i = 0; i < pageIds.length; ++i) {
                    var pid = pageIds[i]
                    var pTitle = ""
                    for (var j = 0; j < pages.length; ++j) {
                        if (pages[j].id === pid) {
                            pTitle = pages[j].title || ""
                            break
                        }
                    }
                    if (pageMatchesQuery(pid, pTitle)) {
                        return true
                    }
                }
                return false
            }

            // Compact top macOS capsule search filter (reserves traffic-light drag strip when titleBarMerged)
            Item {
                id: sidebarHeader

                readonly property int searchTopY: root.titleBarMerged ? 36 : 14

                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right
                height: searchTopY + 30 + 10

                Rectangle {
                    id: searchBox

                    x: 10
                    y: sidebarHeader.searchTopY
                    width: parent.width - 20
                    height: 30
                    radius: height / 2

                    color: AtStyle.field
                    border.width: searchInput.activeFocus ? (AtStyle.highContrastEffective ? 2 : 1.5) : 1
                    border.color: searchInput.activeFocus
                                  ? AtStyle.focusRing
                                  : (searchBoxHover.containsMouse ? AtStyle.segmentedThumbBorder : AtStyle.dividerHairline)

                    Behavior on border.color {
                        enabled: !AtStyle.reduceMotion
                        ColorAnimation { duration: AtStyle.motionFast }
                    }

                    NavigationControl {
                        id: searchNavCtrl

                        name: "PreferencesSearchField"
                        panel: root.navigation
                        row: 0
                        column: 0
                        enabled: atelierSidebar.enabled && atelierSidebar.visible

                        accessible.role: MUAccessible.EditableText
                        accessible.name: qsTrc("appshell/preferences", "Search settings…")

                        onActiveChanged: function(active) {
                            if (active) {
                                searchInput.forceActiveFocus()
                            }
                        }

                        onTriggered: {
                            searchInput.forceActiveFocus()
                        }
                    }

                    NavigationFocusBorder {
                        navigationCtrl: searchNavCtrl
                        border.color: AtStyle.focusRing
                        border.width: AtStyle.highContrastEffective ? 2.5 : 2
                    }

                    MouseArea {
                        id: searchBoxHover

                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.IBeamCursor

                        onClicked: {
                            searchNavCtrl.requestActiveByInteraction()
                            searchInput.forceActiveFocus()
                        }
                    }

                    AtIcon {
                        id: searchIcon

                        anchors.left: parent.left
                        anchors.leftMargin: 10
                        anchors.verticalCenter: parent.verticalCenter

                        size: 13
                        name: "search"
                        color: searchInput.activeFocus ? AtStyle.ink : AtStyle.text3

                        Behavior on color {
                            enabled: !AtStyle.reduceMotion
                            ColorAnimation { duration: AtStyle.motionFast }
                        }
                    }

                    StyledTextLabel {
                        anchors.left: searchIcon.right
                        anchors.leftMargin: 6
                        anchors.right: clearButton.visible ? clearButton.left : parent.right
                        anchors.rightMargin: 8
                        anchors.verticalCenter: parent.verticalCenter

                        visible: searchInput.text.length === 0 && !searchInput.inputMethodComposing
                        horizontalAlignment: Text.AlignLeft
                        elide: Text.ElideRight

                        text: qsTrc("appshell/preferences", "Search settings…")
                        font: AtStyle.font(13, Font.Normal)
                        color: AtStyle.text3
                    }

                    TextInput {
                        id: searchInput

                        anchors.left: searchIcon.right
                        anchors.leftMargin: 6
                        anchors.right: clearButton.visible ? clearButton.left : parent.right
                        anchors.rightMargin: 8
                        anchors.verticalCenter: parent.verticalCenter

                        clip: true
                        selectByMouse: true

                        font: AtStyle.font(13, Font.Normal)
                        color: AtStyle.text
                        selectionColor: AtStyle.soft
                        selectedTextColor: AtStyle.text

                        onTextChanged: {
                            if (root.searchText !== text) {
                                root.searchText = text
                            }
                        }

                        onActiveFocusChanged: {
                            if (activeFocus) {
                                searchNavCtrl.requestActiveByInteraction()
                            }
                        }

                        Keys.onEscapePressed: function(event) {
                            if (searchInput.text.length > 0) {
                                searchInput.text = ""
                                event.accepted = true
                            } else {
                                event.accepted = false
                            }
                        }
                    }

                    Item {
                        id: clearButton

                        anchors.right: parent.right
                        anchors.rightMargin: 4
                        anchors.verticalCenter: parent.verticalCenter

                        width: 22
                        height: 22
                        visible: searchInput.text.length > 0

                        Rectangle {
                            anchors.centerIn: parent
                            width: 16
                            height: 16
                            radius: 8
                            color: clearMouse.pressed ? AtStyle.controlPressed
                                                      : (clearMouse.containsMouse ? AtStyle.controlHover : AtStyle.controlNormal)

                            Behavior on color {
                                enabled: !AtStyle.reduceMotion
                                ColorAnimation { duration: AtStyle.motionFast }
                            }
                        }

                        AtIcon {
                            anchors.centerIn: parent
                            size: 10
                            name: "close"
                            color: AtStyle.text2
                        }

                        MouseArea {
                            id: clearMouse

                            anchors.fill: parent
                            hoverEnabled: true

                            onClicked: {
                                searchInput.text = ""
                                searchInput.forceActiveFocus()
                            }
                        }
                    }
                }

                Rectangle {
                    anchors.left: parent.left
                    anchors.leftMargin: 12
                    anchors.right: parent.right
                    anchors.rightMargin: 12
                    anchors.bottom: parent.bottom

                    height: 1
                    color: AtStyle.dividerHairline
                    opacity: sidebarList.contentY > 2 ? 1.0 : 0.0

                    Behavior on opacity {
                        enabled: !AtStyle.reduceMotion
                        NumberAnimation { duration: AtStyle.motionFast }
                    }
                }
            }

            StyledListView {
                id: sidebarList

                anchors.top: sidebarHeader.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 8

                topMargin: 2
                bottomMargin: 4
                spacing: 0
                clip: true

                footer: Item {
                    width: sidebarList.width
                    height: 4
                }

                model: atelierSidebar.sidebarEntries

                ScrollBar.vertical: StyledScrollBar {
                    thickness: 6
                    topPadding: 4
                    bottomPadding: 8
                }

                delegate: Item {
                    id: rowWrapper

                    readonly property var entry: modelData
                    readonly property bool isHeader: Boolean(entry.isHeader)
                    readonly property string itemId: isHeader ? "" : (entry.id || "")
                    readonly property string itemTitle: entry.title || ""
                    readonly property int itemIcon: isHeader ? IconCode.NONE : entry.icon
                    readonly property color badgeColor: isHeader ? "transparent" : entry.badgeColor
                    readonly property int matchCount: (!isHeader && Boolean(atelierSidebar.searchQuery) && Boolean(root.pageMatchCounts))
                                                      ? (root.pageMatchCounts[itemId] || 0)
                                                      : 0
                    readonly property bool isCurrent: !isHeader
                                                      && !Boolean(atelierSidebar.searchQuery)
                                                      && Boolean(root.model)
                                                      && itemId === root.model.currentPageId
                    readonly property bool isVisibleEntry: isHeader
                                                           ? atelierSidebar.groupHasVisiblePages(entry.pageIds)
                                                           : atelierSidebar.pageMatchesQuery(itemId, itemTitle)
                    readonly property int headerHeight: entry.groupIndex === 0 ? 24 : 30

                    width: ListView.view ? ListView.view.width : 0
                    height: isVisibleEntry ? (isHeader ? headerHeight : 32) : 0
                    visible: isVisibleEntry

                    onIsCurrentChanged: {
                        if (isCurrent) {
                            prv.currentItemNavigationIndex = [entry.navRow, 0]
                        }
                    }

                    Component.onCompleted: {
                        if (isCurrent) {
                            prv.currentItemNavigationIndex = [entry.navRow, 0]
                        }
                    }

                    // Labeled semantic group header
                    Item {
                        anchors.fill: parent
                        visible: rowWrapper.isHeader

                        Rectangle {
                            visible: rowWrapper.entry.groupIndex > 0
                            anchors.top: parent.top
                            anchors.topMargin: 5
                            anchors.left: parent.left
                            anchors.leftMargin: 14
                            anchors.right: parent.right
                            anchors.rightMargin: 14
                            height: 1
                            color: AtStyle.dividerHairline
                        }

                        StyledTextLabel {
                            anchors.left: parent.left
                            anchors.leftMargin: 16
                            anchors.right: parent.right
                            anchors.rightMargin: 14
                            anchors.bottom: parent.bottom
                            anchors.bottomMargin: 4

                            horizontalAlignment: Text.AlignLeft
                            elide: Text.ElideRight

                            text: rowWrapper.itemTitle
                            font: AtStyle.font(11, Font.DemiBold)
                            color: AtStyle.text3
                        }
                    }

                    // Page navigation row with colored Apple System Settings squircle icon badge
                    Item {
                        id: navRow

                        visible: !rowWrapper.isHeader
                        anchors.top: parent.top
                        anchors.left: parent.left
                        anchors.leftMargin: 8
                        anchors.right: parent.right
                        anchors.rightMargin: 8
                        height: 30

                        NavigationControl {
                            id: navCtrl

                            name: "PreferencesMenuItem_" + rowWrapper.itemId
                            panel: root.navigation
                            row: rowWrapper.isHeader ? -1 : rowWrapper.entry.navRow
                            column: 0
                            enabled: !rowWrapper.isHeader && rowWrapper.visible && root.enabled && root.visible

                            accessible.role: MUAccessible.ListItem
                            accessible.name: rowWrapper.itemTitle
                            accessible.selected: rowWrapper.isCurrent

                            onActiveChanged: function(active) {
                                if (active && !rowWrapper.isHeader && Boolean(root.model) && Boolean(rowWrapper.itemId)) {
                                    root.model.currentPageId = rowWrapper.itemId
                                }
                            }

                            onTriggered: {
                                if (!rowWrapper.isHeader && Boolean(root.model) && Boolean(rowWrapper.itemId)) {
                                    root.model.currentPageId = rowWrapper.itemId
                                    root.pageChosen(rowWrapper.itemId)
                                }
                            }
                        }

                        // Non-blurred concentric vibrancy highlight (zero Glass-on-Glass)
                        Rectangle {
                            anchors.fill: parent

                            radius: AtStyle.controlRadius
                            scale: rowMouseArea.pressed && !AtStyle.reduceMotion ? 0.98 : 1.0

                            Behavior on scale {
                                enabled: !AtStyle.reduceMotion
                                NumberAnimation {
                                    duration: AtStyle.motionFast
                                    easing.type: Easing.OutCubic
                                }
                            }

                            color: {
                                if (rowWrapper.isCurrent) {
                                    return AtStyle.soft
                                }
                                if (rowMouseArea.pressed) {
                                    return AtStyle.controlPressed
                                }
                                return rowMouseArea.containsMouse ? AtStyle.controlHover : "transparent"
                            }

                            Behavior on color {
                                enabled: !AtStyle.reduceMotion
                                ColorAnimation {
                                    duration: AtStyle.motionFast
                                    easing.type: Easing.OutCubic
                                }
                            }

                            border.width: rowWrapper.isCurrent ? (AtStyle.highContrastEffective ? 1.5 : 1) : 0
                            border.color: rowWrapper.isCurrent
                                          ? (AtStyle.highContrastEffective
                                             ? AtStyle.accent
                                             : Utils.colorWithAlpha(AtStyle.accent, AtStyle.dark ? 0.30 : 0.22))
                                          : "transparent"

                            // 3px leading accent pill harmonizing with EoSidebar and PaletteLibrary
                            Rectangle {
                                anchors.left: parent.left
                                anchors.leftMargin: 3
                                anchors.verticalCenter: parent.verticalCenter
                                width: 3
                                height: 14
                                radius: 1.5
                                visible: rowWrapper.isCurrent
                                color: AtStyle.accent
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
                                opacity: (rowMouseArea.containsMouse || rowWrapper.isCurrent) && !rowMouseArea.pressed
                                         ? (AtStyle.dark ? 0.42 : 0.68)
                                         : 0.0

                                Behavior on opacity {
                                    enabled: !AtStyle.reduceMotion
                                    NumberAnimation { duration: AtStyle.motionFast }
                                }
                            }

                            NavigationFocusBorder {
                                navigationCtrl: navCtrl
                                border.color: AtStyle.focusRing
                                border.width: AtStyle.highContrastEffective ? 2.5 : 2
                            }
                        }

                        Item {
                            anchors.fill: parent
                            anchors.leftMargin: 11
                            anchors.rightMargin: 8

                            scale: rowMouseArea.pressed && !AtStyle.reduceMotion ? 0.98 : 1.0

                            Behavior on scale {
                                enabled: !AtStyle.reduceMotion
                                NumberAnimation {
                                    duration: AtStyle.motionFast
                                    easing.type: Easing.OutCubic
                                }
                            }

                            // 20x20 Apple System Settings Squircle Icon Badge
                            Rectangle {
                                id: squircleBadge

                                anchors.left: parent.left
                                anchors.verticalCenter: parent.verticalCenter

                                width: 20
                                height: 20
                                radius: 5
                                color: rowWrapper.badgeColor
                                border.width: AtStyle.highContrastEffective ? 1 : 0
                                border.color: AtStyle.text

                                Rectangle {
                                    anchors.top: parent.top
                                    anchors.topMargin: 1
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.leftMargin: 3
                                    anchors.rightMargin: 3
                                    height: 1
                                    visible: !AtStyle.highContrastEffective
                                    color: Qt.rgba(1, 1, 1, 0.28)
                                }

                                StyledIconLabel {
                                    anchors.centerIn: parent
                                    font.pixelSize: 12
                                    iconCode: rowWrapper.itemIcon
                                    color: "#FFFFFF"
                                }
                            }

                            StyledTextLabel {
                                anchors.left: squircleBadge.right
                                anchors.leftMargin: 9
                                anchors.right: matchBadge.visible ? matchBadge.left : parent.right
                                anchors.rightMargin: matchBadge.visible ? 6 : 0
                                anchors.verticalCenter: parent.verticalCenter

                                horizontalAlignment: Text.AlignLeft
                                elide: Text.ElideRight

                                text: rowWrapper.itemTitle
                                font: AtStyle.font(13, rowWrapper.isCurrent ? Font.DemiBold : Font.Medium)
                                color: rowWrapper.isCurrent ? AtStyle.ink : AtStyle.text

                                Behavior on color {
                                    enabled: !AtStyle.reduceMotion
                                    ColorAnimation { duration: AtStyle.motionFast }
                                }
                            }

                            // Search match count pill
                            Rectangle {
                                id: matchBadge

                                anchors.right: parent.right
                                anchors.verticalCenter: parent.verticalCenter
                                visible: rowWrapper.matchCount > 0

                                width: Math.max(18, matchCountText.implicitWidth + 10)
                                height: 17
                                radius: 8.5
                                color: AtStyle.soft

                                StyledTextLabel {
                                    id: matchCountText

                                    anchors.centerIn: parent
                                    text: String(rowWrapper.matchCount)
                                    font: AtStyle.tabularFont(11, Font.DemiBold)
                                    color: AtStyle.ink
                                }
                            }
                        }

                        MouseArea {
                            id: rowMouseArea

                            anchors.fill: parent
                            hoverEnabled: true

                            onClicked: {
                                navCtrl.requestActiveByInteraction()
                                if (!rowWrapper.isHeader && Boolean(root.model) && Boolean(rowWrapper.itemId)) {
                                    root.model.currentPageId = rowWrapper.itemId
                                    root.pageChosen(rowWrapper.itemId)
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
