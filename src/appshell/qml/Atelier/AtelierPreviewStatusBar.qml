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
import MuseScore.NotationScene 1.0
import MuseScore.Atelier 1.0

//! NOTE: floating bottom dual glass pills of the Preview mode: page readout on the left,
//! fit mode and tabular zoom controls on the right
Item {
    id: root

    //! NOTE: a PreviewPagesModel
    required property var pagesModel

    //! NOTE: the paint view of the preview (a NotationPaintView)
    property var view: null
    property var glassBackdrop: null
    property var glassPopover: null

    property NavigationSection navigationSection: NavigationSection {
        name: "NotationStatusBar"
        enabled: root.enabled && root.visible
        order: 8
    }

    readonly property int zoomKind: Boolean(root.view) ? root.view.zoomKind : NotationPaintView.ZoomByPercentage
    readonly property int zoomPercentage: Boolean(root.view) ? root.view.zoomPercentage : 100

    readonly property var zoomKinds: [
        { id: "whole-page", kind: NotationPaintView.ZoomToWholePage, title: qsTrc("notation", "Whole page") },
        { id: "page-width", kind: NotationPaintView.ZoomToPageWidth, title: qsTrc("notation", "Page width") },
        { id: "two-pages", kind: NotationPaintView.ZoomToTwoPages, title: qsTrc("notation", "Two pages") }
    ]

    readonly property string zoomKindTitle: {
        for (var i = 0; i < zoomKinds.length; ++i) {
            if (zoomKinds[i].kind === root.zoomKind) {
                return zoomKinds[i].title
            }
        }

        return qsTrc("notation", "Zoom")
    }

    readonly property string pageSummary: {
        if (root.pagesModel.pageCount <= 0) {
            return ""
        }

        //: The page which is shown, and the number of pages; e.g. "Page 2 of 5"
        var pageText = qsTrc("appshell", "Page %1 of %2")
            .arg(root.pagesModel.currentPageIndex + 1)
            .arg(root.pagesModel.pageCount)

        if (Boolean(root.pagesModel.paperTitle)) {
            return pageText + " · " + root.pagesModel.paperTitle
        }

        return pageText
    }

    height: AtStyle.statusBarHeight

    NavigationPanel {
        id: navPanel
        name: "NotationStatusBar"
        section: root.navigationSection
        order: 0
        direction: NavigationPanel.Horizontal
        enabled: root.enabled && root.visible
    }

    // ---------- left floating page-info pill ----------

    AtGlassSurface {
        id: pagePill

        anchors.left: parent.left
        anchors.verticalCenter: parent.verticalCenter

        readonly property real maxAllowedWidth: Math.max(0, root.width - zoomPill.width - AtStyle.chromeGap)

        width: Math.min(pageLabel.implicitWidth + 24, maxAllowedWidth)
        height: AtStyle.statusBarHeight

        tier: "pill"
        backdrop: root.glassBackdrop
        interactive: true
        visible: Boolean(root.pageSummary) && width >= 64

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            acceptedButtons: Qt.AllButtons

            onWheel: function(wheel) {
                wheel.accepted = true
            }

            onContainsMouseChanged: {
                if (pageLabel.truncated && containsMouse) {
                    ui.tooltip.show(pagePill, root.pageSummary, "", "")
                } else {
                    ui.tooltip.hide(pagePill)
                }
            }
        }

        StyledTextLabel {
            id: pageLabel

            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: 12
            anchors.right: parent.right
            anchors.rightMargin: 12

            horizontalAlignment: Text.AlignLeft
            elide: Text.ElideRight

            text: root.pageSummary
            font: AtStyle.tabularFont(11.5, Font.Medium)
            color: AtStyle.text2
        }
    }

    // ---------- right floating zoom/view pill ----------

    AtGlassSurface {
        id: zoomPill

        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter

        width: Math.min(root.width, controls.implicitWidth + 6)
        height: AtStyle.statusBarHeight

        tier: "pill"
        backdrop: root.glassBackdrop
        interactive: true

        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
            onWheel: function(wheel) { wheel.accepted = true }
        }

        Row {
            id: controls

            anchors.centerIn: parent
            spacing: 2

            enabled: Boolean(root.view)

            AtToolButton {
                id: zoomKindButton

                anchors.verticalCenter: parent.verticalCenter
                height: 24
                pill: true

                text: root.zoomKindTitle
                textFont: AtStyle.font(11.5, Font.Medium)
                hasMenuArrow: true

                checked: root.glassPopover
                         ? (root.glassPopover.isOpened && root.glassPopover.anchorItem === zoomKindButton)
                         : zoomKindMenu.isMenuOpened
                checkedStyle: "soft"

                navigation.name: "ZoomKind"
                navigation.panel: navPanel
                navigation.order: 1

                onClicked: {
                    var items = []
                    for (var i = 0; i < root.zoomKinds.length; ++i) {
                        items.push({ id: root.zoomKinds[i].id, title: root.zoomKinds[i].title,
                                     checkable: true, checked: root.zoomKinds[i].kind === root.zoomKind })
                    }

                    if (root.glassPopover) {
                        root.glassPopover.toggleMenu(zoomKindButton, items, function(itemId) {
                            switch (itemId) {
                            case "whole-page": root.view.zoomToWholePage(); break
                            case "page-width": root.view.zoomToPageWidth(); break
                            case "two-pages": root.view.zoomToTwoPages(); break
                            }
                        }, { placement: "above", align: "center", minWidth: 152 })
                    } else {
                        zoomKindMenu.toggleOpened(items)
                    }
                }

                StyledMenuLoader {
                    id: zoomKindMenu

                    onHandleMenuItem: function(itemId) {
                        switch (itemId) {
                        case "whole-page": root.view.zoomToWholePage(); break
                        case "page-width": root.view.zoomToPageWidth(); break
                        case "two-pages": root.view.zoomToTwoPages(); break
                        }
                    }
                }
            }

            AtDivider {
                anchors.verticalCenter: parent.verticalCenter
                lineHeight: 14
                sideMargin: 4
            }

            AtToolButton {
                anchors.verticalCenter: parent.verticalCenter
                width: 24
                height: 24
                pill: true

                shape: "minus"

                toolTipTitle: qsTrc("notation", "Zoom out")

                navigation.name: "ZoomOut"
                navigation.panel: navPanel
                navigation.order: 2

                onClicked: {
                    root.view.zoomOut()
                }
            }

            StyledTextLabel {
                anchors.verticalCenter: parent.verticalCenter
                width: 44

                horizontalAlignment: Text.AlignHCenter
                text: root.zoomPercentage + "%"
                font: AtStyle.tabularFont(11.5, Font.Medium)
                color: AtStyle.text
            }

            AtToolButton {
                anchors.verticalCenter: parent.verticalCenter
                width: 24
                height: 24
                pill: true

                shape: "plus"

                toolTipTitle: qsTrc("notation", "Zoom in")

                navigation.name: "ZoomIn"
                navigation.panel: navPanel
                navigation.order: 3

                onClicked: {
                    root.view.zoomIn()
                }
            }
        }
    }
}
