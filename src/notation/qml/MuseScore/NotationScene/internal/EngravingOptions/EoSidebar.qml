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
import QtQuick.Window 2.15

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0

//! NOTE: the floating Liquid Glass sidebar of the Engraving Options studio:
//! bilingual search, compact All / Changed-only pill filter, 6 collapsible engraving domains
//! with live per-domain modified-count badges, and a quick link to Page Settings.
//! Transparent root: rendered inside an AtGlassSurface(tier: "pane") in EngravingOptionsDialog.
Item {
    id: root

    required property var pages
    required property int currentPageIndex
    required property int currentSectionIndex
    required property var pageShownCounts
    required property var pageModifiedCounts
    required property int modifiedCount
    required property bool modifiedOnly
    required property bool isFiltered
    required property var navigationPanel

    //! NOTE: extra top inset for macOS unified dialog titlebar traffic-light clearance
    property int topSafeInset: 0

    readonly property string searchText: searchField.searchText

    function clearSearch() {
        searchField.clear()
        searchField.searchText = ""
    }

    function focusSearch() {
        searchField.ensureActiveFocus()
        searchField.selectAll()
    }

    signal pageActivated(int pageIndex)
    signal sectionActivated(int sectionIndex)
    signal modifiedOnlyToggled()
    signal pageSettingsRequested()

    //! NOTE: the 6 engraving domains derived in canonical order from pages[].group
    readonly property var domains: {
        var icons = ["layout-frame", "scores", "barlines", "engraving-lines", "font", "code"]
        var tints = ["#4F8BFF", "#34C759", "#FF9F0A", "#AF52DE", "#0A84FF", "#8E8E93"]
        var result = []
        var byKey = {}

        for (var i = 0; i < root.pages.length; ++i) {
            var p = root.pages[i]
            var key = Boolean(p.group) ? String(p.group) : "other"
            if (byKey[key] === undefined) {
                var idx = result.length
                byKey[key] = idx
                result.push({
                    key: key,
                    title: key,
                    domainIndex: idx,
                    icon: idx < icons.length ? icons[idx] : "sliders",
                    tint: idx < tints.length ? tints[idx] : "#8E8E93",
                    pageIndices: []
                })
            }
            result[byKey[key]].pageIndices.push(i)
        }

        return result
    }

    //! NOTE: map of domainIndex -> true when expanded; starts with the active page's domain open
    property var expandedDomains: ({})

    function domainIndexOfPage(pageIndex) {
        if (pageIndex < 0 || pageIndex >= root.pages.length) {
            return 0
        }
        var targetGroup = String(root.pages[pageIndex].group || "")
        for (var i = 0; i < root.domains.length; ++i) {
            if (root.domains[i].key === targetGroup) {
                return i
            }
        }
        return 0
    }

    function ensureDomainExpanded(domainIdx) {
        if (expandedDomains[domainIdx]) {
            return
        }
        var next = {}
        for (var k in expandedDomains) {
            next[k] = expandedDomains[k]
        }
        next[domainIdx] = true
        expandedDomains = next
    }

    function toggleDomain(domainIdx) {
        var next = {}
        for (var k in expandedDomains) {
            next[k] = expandedDomains[k]
        }
        next[domainIdx] = !Boolean(next[domainIdx])
        expandedDomains = next
    }

    function domainModifiedCount(domain) {
        var sum = 0
        for (var i = 0; i < domain.pageIndices.length; ++i) {
            var c = root.pageModifiedCounts[domain.pageIndices[i]]
            if (c > 0) {
                sum += c
            }
        }
        return sum
    }

    function domainShownCount(domain) {
        var sum = 0
        for (var i = 0; i < domain.pageIndices.length; ++i) {
            var c = root.pageShownCounts[domain.pageIndices[i]]
            if (c > 0) {
                sum += c
            }
        }
        return sum
    }

    onCurrentPageIndexChanged: {
        ensureDomainExpanded(domainIndexOfPage(currentPageIndex))
    }

    Component.onCompleted: {
        ensureDomainExpanded(domainIndexOfPage(currentPageIndex))
    }

    //! NOTE: the line of a page is brought into view when it becomes the current one
    property Item pendingRevealItem: null

    Timer {
        id: revealTimer
        interval: AtStyle.reduceMotion ? 0 : 175
        repeat: false
        onTriggered: {
            if (Boolean(root.pendingRevealItem)) {
                root.scrollToPageItem(root.pendingRevealItem)
                root.pendingRevealItem = null
            }
        }
    }

    function scrollToPageItem(pageItem) {
        if (!Boolean(pageItem) || !pageItem.visible) {
            return
        }
        var pt = pageItem.mapToItem(listColumn, 0, 0)
        var top = listColumn.y + pt.y
        var bottom = top + pageItem.height
        var y = listFlickable.contentY

        if (bottom + 12 > y + listFlickable.height) {
            y = bottom + 12 - listFlickable.height
        }

        if (top - 12 < y) {
            y = top - 12
        }

        listFlickable.contentY = Math.max(0, Math.min(y, Math.max(0, listFlickable.contentHeight - listFlickable.height)))
    }

    function revealInList(pageItem) {
        Qt.callLater(function() {
            if (!Boolean(pageItem) || !pageItem.visible) {
                return
            }
            root.scrollToPageItem(pageItem)
            var pt = pageItem.mapToItem(listColumn, 0, 0)
            if (listColumn.y + pt.y + pageItem.height + 12 > listFlickable.contentHeight) {
                root.pendingRevealItem = pageItem
                revealTimer.restart()
            }
        })
    }

    component ListLine: FlatButton {
        id: line

        property bool isCurrent: false
        property bool isSection: false

        //! NOTE: a number at the right end; `isBadgeAccented`: it counts changed values
        property string badge: ""
        property bool isBadgeAccented: false

        height: isSection ? 24 : 28

        transparent: true
        isClickOnKeyNavTriggered: true

        backgroundItem: Rectangle {
            radius: 7

            color: {
                if (line.isCurrent && !line.isSection) {
                    return AtStyle.soft
                }

                if (line.mouseArea.pressed) {
                    return AtStyle.controlPressed
                }

                return line.mouseArea.containsMouse ? AtStyle.controlHover : "transparent"
            }

            border.width: (line.isCurrent && !line.isSection) ? 1 : 0
            border.color: AtStyle.highContrastEffective
                          ? AtStyle.accent
                          : Utils.colorWithAlpha(AtStyle.accent, AtStyle.dark ? 0.34 : 0.24)

            Behavior on color {
                enabled: !AtStyle.reduceMotion
                ColorAnimation { duration: AtStyle.motionFast }
            }

            NavigationFocusBorder {
                navigationCtrl: line.navigation
                border.color: AtStyle.focusRing
            }
        }

        contentItem: Item {
            implicitWidth: 0
            implicitHeight: 0
        }

        //! NOTE: leading accent indicator pill on the active L2 category row
        Rectangle {
            anchors.left: parent.left
            anchors.leftMargin: 3
            anchors.verticalCenter: parent.verticalCenter

            width: 3
            height: 14
            radius: 1.5

            visible: line.isCurrent && !line.isSection
            color: AtStyle.accent
        }

        //! NOTE: the mark of the section which is at the top of the page
        Rectangle {
            anchors.left: parent.left
            anchors.leftMargin: 10
            anchors.verticalCenter: parent.verticalCenter

            width: 2
            height: 12
            radius: 1

            visible: line.isSection
            color: line.isCurrent ? AtStyle.accent : AtStyle.dividerHairline
        }

        StyledTextLabel {
            anchors.left: parent.left
            anchors.leftMargin: line.isSection ? 20 : 10
            anchors.right: badgeItem.visible ? badgeItem.left : parent.right
            anchors.rightMargin: 6
            anchors.verticalCenter: parent.verticalCenter

            horizontalAlignment: Text.AlignLeft
            elide: Text.ElideRight

            text: line.text
            font: line.isSection ? AtStyle.font(11.5, line.isCurrent ? Font.Medium : Font.Normal)
                                 : AtStyle.font(12.5, line.isCurrent ? Font.DemiBold : Font.Normal)
            color: {
                if (line.isSection) {
                    return line.isCurrent ? AtStyle.text : AtStyle.text3
                }

                return line.isCurrent ? AtStyle.ink : AtStyle.text2
            }
        }

        Rectangle {
            id: badgeItem

            anchors.right: parent.right
            anchors.rightMargin: 6
            anchors.verticalCenter: parent.verticalCenter

            width: Math.max(18, badgeLabel.implicitWidth + 8)
            height: 17
            radius: 8.5

            visible: Boolean(line.badge)
            color: line.isBadgeAccented ? AtStyle.soft : AtStyle.controlNormal

            StyledTextLabel {
                id: badgeLabel

                anchors.centerIn: parent

                text: line.badge
                font: AtStyle.tabularFont(10.5, Font.DemiBold)
                color: line.isBadgeAccented ? AtStyle.ink : AtStyle.text3
            }
        }
    }

    // ----- top search & compact filter pill -----

    SearchField {
        id: searchField

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.leftMargin: 10
        anchors.rightMargin: 10
        anchors.topMargin: 10 + root.topSafeInset

        height: 30
        background.radius: height / 2
        background.color: AtStyle.field
        background.border.color: AtStyle.dividerHairline

        hint: qsTrc("notation/engravingoptions", "Search options")

        navigation.panel: root.navigationPanel
        navigation.row: 1
        navigation.name: "Search"
    }

    Rectangle {
        id: filterTrack

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: searchField.bottom
        anchors.leftMargin: 10
        anchors.rightMargin: 10
        anchors.topMargin: 8

        height: 28
        radius: 9
        color: AtStyle.controlNormal
        border.width: 1
        border.color: AtStyle.dividerHairline

        //! NOTE: smooth sliding active pill thumb (vibrancy fill, never Glass-on-Glass)
        Rectangle {
            x: root.modifiedOnly ? (parent.width / 2 + 1) : 2
            y: 2
            width: Math.max(0, parent.width / 2 - 3)
            height: parent.height - 4
            radius: 7

            color: AtStyle.segmentedThumb
            border.width: 1
            border.color: AtStyle.segmentedThumbBorder

            Behavior on x {
                enabled: !AtStyle.reduceMotion
                NumberAnimation {
                    duration: AtStyle.motionMorph
                    easing.type: Easing.OutCubic
                }
            }
        }

        Row {
            anchors.fill: parent
            anchors.margins: 2

            FlatButton {
                id: allFilterBtn

                width: parent.width / 2
                height: parent.height
                transparent: true
                isClickOnKeyNavTriggered: true

                backgroundItem: Item {
                    NavigationFocusBorder {
                        navigationCtrl: allFilterBtn.navigation
                        border.color: AtStyle.focusRing
                    }
                }

                contentItem: StyledTextLabel {
                    text: qsTrc("notation/engravingoptions", "All")
                    font: AtStyle.font(12, !root.modifiedOnly ? Font.DemiBold : Font.Medium)
                    color: !root.modifiedOnly ? AtStyle.text : AtStyle.text2
                }

                navigation.panel: root.navigationPanel
                navigation.row: 2
                navigation.column: 1
                navigation.name: "ShowAllOptions"

                onClicked: {
                    if (root.modifiedOnly) {
                        root.modifiedOnlyToggled()
                    }
                }
            }

            FlatButton {
                id: changedFilterBtn

                width: parent.width / 2
                height: parent.height
                transparent: true
                isClickOnKeyNavTriggered: true

                backgroundItem: Item {
                    NavigationFocusBorder {
                        navigationCtrl: changedFilterBtn.navigation
                        border.color: AtStyle.focusRing
                    }
                }

                contentItem: Row {
                    spacing: 4

                    StyledTextLabel {
                        anchors.verticalCenter: parent.verticalCenter
                        text: qsTrc("notation/engravingoptions", "Changed")
                        font: AtStyle.font(12, root.modifiedOnly ? Font.DemiBold : Font.Medium)
                        color: root.modifiedOnly ? AtStyle.ink : AtStyle.text2
                    }

                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        visible: root.modifiedCount > 0
                        width: Math.max(16, modBadgeText.implicitWidth + 8)
                        height: 16
                        radius: 8
                        color: root.modifiedOnly ? AtStyle.accent : AtStyle.soft

                        StyledTextLabel {
                            id: modBadgeText
                            anchors.centerIn: parent
                            text: String(root.modifiedCount)
                            font: AtStyle.tabularFont(11, Font.DemiBold)
                            color: root.modifiedOnly ? "#FFFFFF" : AtStyle.ink
                        }
                    }
                }

                navigation.panel: root.navigationPanel
                navigation.row: 2
                navigation.column: 2
                navigation.name: "ChangedOnly"
                navigation.accessible.name: root.modifiedCount > 0
                                            ? qsTrc("notation/engravingoptions", "Changed only (%1)").arg(root.modifiedCount)
                                            : qsTrc("notation/engravingoptions", "Changed only")

                onClicked: {
                    if (!root.modifiedOnly) {
                        root.modifiedOnlyToggled()
                    }
                }
            }
        }
    }

    AtDivider {
        id: listTopLine

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: filterTrack.bottom
        anchors.topMargin: 8

        orientation: Qt.Horizontal
        sideMargin: 0
    }

    // ----- 6 collapsible engraving domains -----

    StyledFlickable {
        id: listFlickable

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: listTopLine.bottom
        anchors.bottom: bottomActionsDivider.top
        anchors.bottomMargin: 4

        clip: true
        contentWidth: width
        contentHeight: listColumn.y + listColumn.height + 12

        Column {
            id: listColumn

            x: 8
            y: 8
            width: parent.width - 16
            spacing: 6

            Repeater {
                model: root.domains

                delegate: Rectangle {
                    id: domainGroup

                    readonly property var domain: modelData
                    readonly property int domainIdx: domain.domainIndex
                    readonly property int modCount: root.domainModifiedCount(domain)
                    readonly property int matchCount: root.domainShownCount(domain)
                    readonly property bool hasCurrentPage: !root.isFiltered
                                                           && domain.pageIndices.indexOf(root.currentPageIndex) >= 0
                    readonly property bool isDomainVisible: !root.isFiltered || matchCount > 0
                    readonly property bool isExpanded: root.isFiltered || Boolean(root.expandedDomains[domainIdx])
                    //! NOTE: QSGSoftwareRenderer's Shape GeometryRenderer does not honor ancestor Flickable clip,
                    //! so hide domain header AtIcons once scrolled past the flickable viewport bounds.
                    readonly property real topInViewport: listColumn.y + y - listFlickable.contentY
                    readonly property bool isHeaderInViewport: (topInViewport + domainHeader.height) > 0
                                                               && topInViewport < listFlickable.height
                    readonly property bool isHeaderIconInViewport: GraphicsInfo.api === GraphicsInfo.Software
                                                                   ? ((topInViewport + 10) >= 0
                                                                      && (topInViewport + 24) <= listFlickable.height)
                                                                   : isHeaderInViewport

                    width: listColumn.width
                    height: domainInnerColumn.height
                    visible: isDomainVisible
                    radius: 10
                    clip: true

                    //! NOTE: concentric vibrancy tray card for expanded domain (never Glass-on-Glass)
                    color: {
                        if (!domainGroup.isExpanded || AtStyle.highContrastEffective) {
                            return "transparent"
                        }
                        return AtStyle.dark ? Qt.rgba(1, 1, 1, 0.04) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.032)
                    }

                    border.width: domainGroup.isExpanded ? 1 : 0
                    border.color: {
                        if (AtStyle.highContrastEffective) {
                            return AtStyle.dividerHairline
                        }
                        if (domainGroup.hasCurrentPage) {
                            return Utils.colorWithAlpha(domainGroup.domain.tint, AtStyle.dark ? 0.34 : 0.24)
                        }
                        return AtStyle.dividerHairline
                    }

                    Behavior on color {
                        enabled: !AtStyle.reduceMotion
                        ColorAnimation { duration: AtStyle.motionFast }
                    }

                    Behavior on border.color {
                        enabled: !AtStyle.reduceMotion
                        ColorAnimation { duration: AtStyle.motionFast }
                    }

                    Column {
                        id: domainInnerColumn

                        width: parent.width
                        spacing: 0

                        FlatButton {
                            id: domainHeader

                            width: parent.width
                            height: 34
                            transparent: true
                            isClickOnKeyNavTriggered: true

                            backgroundItem: Rectangle {
                                radius: domainGroup.isExpanded ? 0 : 9
                                color: {
                                    if (domainHeader.mouseArea.pressed) {
                                        return AtStyle.controlPressed
                                    }
                                    return domainHeader.mouseArea.containsMouse ? AtStyle.controlHover : "transparent"
                                }

                                Behavior on color {
                                    enabled: !AtStyle.reduceMotion
                                    ColorAnimation { duration: AtStyle.motionFast }
                                }

                                NavigationFocusBorder {
                                    navigationCtrl: domainHeader.navigation
                                    border.color: AtStyle.focusRing
                                }
                            }

                            contentItem: Item {
                                implicitWidth: 0
                                implicitHeight: 0
                            }

                            Rectangle {
                                id: domainIconBox

                                anchors.left: parent.left
                                anchors.leftMargin: 8
                                anchors.verticalCenter: parent.verticalCenter

                                width: 22
                                height: 22
                                radius: 6
                                color: AtStyle.highContrastEffective
                                       ? "transparent"
                                       : Utils.colorWithAlpha(
                                             domainGroup.domain.tint,
                                             AtStyle.dark ? (domainGroup.isExpanded ? 0.28 : 0.20)
                                                          : (domainGroup.isExpanded ? 0.18 : 0.12))
                                border.width: AtStyle.highContrastEffective ? 1 : 0
                                border.color: AtStyle.text

                                AtIcon {
                                    anchors.centerIn: parent
                                    size: 13
                                    name: domainGroup.domain.icon
                                    color: AtStyle.highContrastEffective ? AtStyle.text : domainGroup.domain.tint
                                    visible: domainGroup.isHeaderIconInViewport
                                }
                            }

                            StyledTextLabel {
                                anchors.left: domainIconBox.right
                                anchors.leftMargin: 8
                                anchors.right: domainRight.left
                                anchors.rightMargin: 6
                                anchors.verticalCenter: parent.verticalCenter

                                horizontalAlignment: Text.AlignLeft
                                elide: Text.ElideRight

                                text: domainGroup.domain.title
                                font: AtStyle.font(13, Font.DemiBold)
                                color: (domainGroup.hasCurrentPage || domainGroup.isExpanded) ? AtStyle.text : AtStyle.text2
                            }

                            Row {
                                id: domainRight

                                anchors.right: parent.right
                                anchors.rightMargin: 8
                                anchors.verticalCenter: parent.verticalCenter
                                spacing: 5

                                //! NOTE: active-ancestor dot when domain is collapsed and holds current page
                                Rectangle {
                                    anchors.verticalCenter: parent.verticalCenter
                                    visible: !domainGroup.isExpanded && domainGroup.hasCurrentPage
                                    width: 6
                                    height: 6
                                    radius: 3
                                    color: AtStyle.accent
                                }

                                //! NOTE: quiet accent dot when expanded & modified (numeric pills live on L2 rows)
                                Rectangle {
                                    anchors.verticalCenter: parent.verticalCenter
                                    visible: !root.isFiltered && domainGroup.isExpanded && domainGroup.modCount > 0
                                    width: 6
                                    height: 6
                                    radius: 3
                                    color: AtStyle.accent
                                }

                                Rectangle {
                                    anchors.verticalCenter: parent.verticalCenter
                                    visible: root.isFiltered
                                             ? domainGroup.matchCount > 0
                                             : (!domainGroup.isExpanded && domainGroup.modCount > 0)
                                    width: Math.max(18, domainBadgeLabel.implicitWidth + 8)
                                    height: 17
                                    radius: 8.5
                                    color: root.isFiltered ? AtStyle.controlNormal : AtStyle.soft

                                    StyledTextLabel {
                                        id: domainBadgeLabel
                                        anchors.centerIn: parent
                                        text: String(root.isFiltered ? domainGroup.matchCount : domainGroup.modCount)
                                        font: AtStyle.tabularFont(10.5, Font.DemiBold)
                                        color: root.isFiltered ? AtStyle.text3 : AtStyle.ink
                                    }
                                }

                                AtIcon {
                                    anchors.verticalCenter: parent.verticalCenter
                                    size: 12
                                    name: "chevron-right"
                                    color: domainGroup.isExpanded ? AtStyle.text2 : AtStyle.text3
                                    visible: !root.isFiltered && domainGroup.isHeaderIconInViewport
                                    rotation: domainGroup.isExpanded ? 90 : 0

                                    Behavior on rotation {
                                        enabled: !AtStyle.reduceMotion
                                        NumberAnimation {
                                            duration: 150
                                            easing.type: Easing.OutCubic
                                        }
                                    }
                                }
                            }

                            navigation.panel: root.navigationPanel
                            navigation.row: 5 + domainGroup.domainIdx * 10000
                            navigation.name: "Domain_" + domainGroup.domainIdx
                            navigation.accessible.name: domainGroup.domain.title

                            onClicked: {
                                if (!root.isFiltered) {
                                    root.toggleDomain(domainGroup.domainIdx)
                                }
                            }
                        }

                        //! NOTE: subtle header separator inside expanded domain tray
                        Rectangle {
                            x: 8
                            width: Math.max(0, parent.width - 16)
                            height: domainGroup.isExpanded ? 1 : 0
                            visible: height > 0
                            color: AtStyle.dividerHairline
                            opacity: 0.55
                        }

                        Item {
                            id: childrenTray

                            width: parent.width
                            height: domainGroup.isExpanded ? (childrenColumn.implicitHeight + 8) : 0
                            clip: true
                            visible: height > 0.5
                            enabled: domainGroup.isExpanded

                            Behavior on height {
                                enabled: !AtStyle.reduceMotion
                                NumberAnimation {
                                    duration: 160
                                    easing.type: Easing.OutCubic
                                }
                            }

                            //! NOTE: continuous vertical tree guide rail centered directly under L1 icon (x=19)
                            Rectangle {
                                x: 18.25
                                y: 4
                                width: 1.5
                                height: Math.max(0, childrenColumn.implicitHeight - 4)
                                radius: 0.75
                                color: {
                                    if (AtStyle.highContrastEffective) {
                                        return AtStyle.dividerHairline
                                    }
                                    if (domainGroup.hasCurrentPage) {
                                        return Utils.colorWithAlpha(domainGroup.domain.tint, AtStyle.dark ? 0.45 : 0.35)
                                    }
                                    return AtStyle.dividerHairline
                                }

                                Behavior on color {
                                    enabled: !AtStyle.reduceMotion
                                    ColorAnimation { duration: AtStyle.motionFast }
                                }
                            }

                            Column {
                                id: childrenColumn

                                x: 28
                                y: 3
                                width: Math.max(0, parent.width - 33)
                                spacing: 1

                                Repeater {
                                    model: domainGroup.domain.pageIndices

                                    delegate: Column {
                                        id: pageLines

                                        readonly property int pageIndex: modelData
                                        readonly property var page: root.pages[pageIndex]
                                        readonly property bool isCurrent: !root.isFiltered && root.currentPageIndex === pageIndex
                                        readonly property int shownCount: root.pageShownCounts[pageIndex]
                                        readonly property int changedCount: root.pageModifiedCounts[pageIndex]
                                        readonly property bool isShown: !root.isFiltered || shownCount > 0

                                        width: childrenColumn.width
                                        visible: isShown

                                        onIsCurrentChanged: {
                                            if (isCurrent) {
                                                root.revealInList(pageLines)
                                            }
                                        }

                                        ListLine {
                                            width: parent.width

                                            text: pageLines.page.title
                                            isCurrent: pageLines.isCurrent

                                            badge: {
                                                if (root.isFiltered) {
                                                    return String(pageLines.shownCount)
                                                }

                                                return pageLines.changedCount > 0 ? String(pageLines.changedCount) : ""
                                            }
                                            isBadgeAccented: !root.isFiltered

                                            navigation.panel: root.navigationPanel
                                            navigation.row: 10 + pageLines.pageIndex * 100
                                            navigation.name: "Page_" + pageLines.page.code
                                            navigation.accessible.name: pageLines.page.title

                                            onClicked: {
                                                root.pageActivated(pageLines.pageIndex)
                                            }
                                        }

                                        //! NOTE: the sections of the chosen page, to jump directly to any section
                                        Repeater {
                                            model: pageLines.isCurrent && !Boolean(pageLines.page.view) && pageLines.page.sections.length > 1
                                                   ? pageLines.page.sections : []

                                            delegate: ListLine {
                                                width: pageLines.width

                                                visible: modelData.visible && Boolean(modelData.title)

                                                isSection: true
                                                text: modelData.title
                                                isCurrent: root.currentSectionIndex === index

                                                navigation.panel: root.navigationPanel
                                                navigation.row: 10 + pageLines.pageIndex * 100 + 1 + index
                                                navigation.name: "Section_" + pageLines.page.code + "_" + index
                                                navigation.accessible.name: modelData.title

                                                onClicked: {
                                                    root.sectionActivated(index)
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // ----- bottom quick link to Page Settings -----

    AtDivider {
        id: bottomActionsDivider

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: pageSettingsLink.top
        anchors.bottomMargin: 6

        orientation: Qt.Horizontal
        sideMargin: 0
    }

    FlatButton {
        id: pageSettingsLink

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        anchors.bottomMargin: 8

        height: 34
        transparent: true
        isClickOnKeyNavTriggered: true

        backgroundItem: Rectangle {
            radius: AtStyle.controlRadius
            color: {
                if (pageSettingsLink.mouseArea.pressed) {
                    return AtStyle.controlPressed
                }
                return pageSettingsLink.mouseArea.containsMouse ? AtStyle.controlHover : AtStyle.controlNormal
            }
            border.width: 1
            border.color: AtStyle.dividerHairline

            Behavior on color {
                enabled: !AtStyle.reduceMotion
                ColorAnimation { duration: AtStyle.motionFast }
            }

            NavigationFocusBorder {
                navigationCtrl: pageSettingsLink.navigation
                border.color: AtStyle.focusRing
            }
        }

        contentItem: Item {
            implicitWidth: 0
            implicitHeight: 0
        }

        AtIcon {
            id: pageSetupIcon

            anchors.left: parent.left
            anchors.leftMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            size: 14
            name: "page-setup"
            color: AtStyle.ink
        }

        StyledTextLabel {
            anchors.left: pageSetupIcon.right
            anchors.leftMargin: 8
            anchors.right: pageSetupArrow.left
            anchors.rightMargin: 6
            anchors.verticalCenter: parent.verticalCenter

            horizontalAlignment: Text.AlignLeft
            elide: Text.ElideRight

            text: qsTrc("notation/engravingoptions", "Page settings…")
            font: AtStyle.font(12, Font.Medium)
            color: AtStyle.text
        }

        AtIcon {
            id: pageSetupArrow

            anchors.right: parent.right
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            size: 12
            name: "popout"
            color: AtStyle.text3
        }

        toolTipTitle: qsTrc("notation/engravingoptions", "Open Page settings for paper size, margins and staff scale")

        navigation.panel: root.navigationPanel
        navigation.row: 999999
        navigation.name: "OpenPageSettings"
        navigation.accessible.name: qsTrc("notation/engravingoptions", "Page settings…")

        onClicked: {
            root.pageSettingsRequested()
        }
    }
}
