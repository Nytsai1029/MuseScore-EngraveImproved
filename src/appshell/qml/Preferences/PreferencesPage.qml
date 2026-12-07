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

Rectangle {
    id: root

    readonly property bool atelierStyle: ui.theme.skin === "atelier"

    height: parent ? parent.height : 0
    color: atelierStyle ? AtStyle.homeSurface : ui.theme.backgroundSecondaryColor

    default property alias contentData: content.data

    // If false, the contentHeight of the Flickable is determined by the height of the content items.
    // When necessary, the page becomes scrollable automatically.
    // If true, the contentHeight of the Flickable is determined by the available height for the page.
    property bool contentFillsAvailableHeight: false
    property string pageTitle: ""

    readonly property bool isScrolled: flickable.contentY > -flickable.topMargin + 2
    readonly property bool isScrolling: flickable.moving || scrollAnim.running
    readonly property real scrollContentY: flickable.contentY
    readonly property real scrollContentHeight: flickable.contentHeight

    readonly property int sectionsSpacing: atelierStyle ? 18 : 24
    readonly property int sideMargin: atelierStyle ? 24 : 30

    property NavigationSection navigationSection: null
    property int navigationOrderStart: 0

    signal hideRequested()

    //! NOTE: asks to apply the preferences, close the dialog and restart the app
    signal restartRequested()

    function apply() {
        return true
    }

    function reset() {
    }

    function findSectionItem(parentItem, targetKey) {
        if (!Boolean(parentItem) || !Boolean(parentItem.children)) {
            return null
        }

        var kids = parentItem.children
        for (var i = 0; i < kids.length; ++i) {
            var child = kids[i]
            if (!Boolean(child)) {
                continue
            }
            if (typeof child.matchesSectionKey === "function" && child.matchesSectionKey(targetKey)) {
                return child
            }
            if (child.sectionKey !== undefined && child.sectionKey === targetKey) {
                return child
            }
            var nested = findSectionItem(child, targetKey)
            if (Boolean(nested)) {
                return nested
            }
        }

        return null
    }

    function scrollToSetting(sectionKey) {
        if (!Boolean(sectionKey)) {
            return false
        }

        var target = findSectionItem(content, sectionKey)
        if (!Boolean(target) || !target.visible) {
            return false
        }

        var pos = target.mapToItem(content, 0, 0)
        var minY = -flickable.topMargin
        var maxY = Math.max(minY, flickable.contentHeight - flickable.height + flickable.bottomMargin)
        var desiredY = Math.max(minY, Math.min(maxY, pos.y - flickable.topMargin - 12))

        if (AtStyle.reduceMotion || Math.abs(flickable.contentY - desiredY) < 2) {
            scrollAnim.stop()
            flickable.contentY = desiredY
        } else {
            scrollAnim.stop()
            scrollAnim.from = flickable.contentY
            scrollAnim.to = desiredY
            scrollAnim.start()
        }

        if (typeof target.pulseHighlight === "function") {
            target.pulseHighlight()
        }

        return true
    }

    NumberAnimation {
        id: scrollAnim

        target: flickable
        property: "contentY"
        duration: 260
        easing.type: Easing.OutCubic
    }

    function ensureContentVisibleRequested(contentRect) {
        var visibleTop = flickable.contentY + flickable.topMargin
        var visibleBottom = flickable.contentY + flickable.height - flickable.bottomMargin

        if (visibleBottom < contentRect.y + contentRect.height) {
            flickable.contentY += (contentRect.y + contentRect.height) - visibleBottom
        } else if (visibleTop > contentRect.y) {
            flickable.contentY -= visibleTop - contentRect.y
        }
    }

    StyledFlickable {
        id: flickable
        anchors.fill: parent

        readonly property real availableWidth: Math.max(0, width - leftMargin - rightMargin)
        readonly property real availableHeight: Math.max(0, height - topMargin - bottomMargin)

        readonly property bool isScrollable: contentHeight > availableHeight

        contentWidth: availableWidth
        contentHeight: root.contentFillsAvailableHeight ? availableHeight : content.childrenRect.height

        topMargin: root.atelierStyle ? 68 : root.sideMargin
        leftMargin: root.sideMargin
        rightMargin: root.sideMargin
        bottomMargin: root.atelierStyle ? 82 : root.sideMargin

        ScrollBar.vertical: StyledScrollBar {
            id: scrollBar
            topPadding: root.atelierStyle ? 64 : 4
            bottomPadding: root.atelierStyle ? 78 : 4
        }

        Item {
            id: content
            anchors.fill: parent
        }
    }

    GradientRectangle {
        id: topGradient
        visible: !root.atelierStyle && flickable.isScrollable

        anchors.top: flickable.top
        anchors.left: flickable.left
        anchors.right: flickable.right
        anchors.rightMargin: scrollBar.width

        height: root.sideMargin

        startColor: root.color
        endColor: "transparent"
    }

    GradientRectangle {
        id: bottomGradient
        visible: !root.atelierStyle && flickable.isScrollable

        anchors.left: flickable.left
        anchors.right: flickable.right
        anchors.rightMargin: scrollBar.width
        anchors.bottom: flickable.bottom

        height: root.sideMargin

        startColor: "transparent"
        endColor: root.color
    }
}
