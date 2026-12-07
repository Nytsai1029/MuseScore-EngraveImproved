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
import QtQuick.Window

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.NotationScene 1.0
import MuseScore.Atelier 1.0

//! NOTE: Interactive split-stage blueprint and live score spread preview for Atelier Page Settings.
//! Supports direct dragging of margin edges, bidirectional hover/focus highlighting, book-spine
//! two-sided visualization, and a live PageThumbnailView toggle with vermilion margin overlays.
Item {
    id: root

    required property var model
    property string activeEdge: ""
    property string previewMode: "blueprint" // "blueprint" | "live"
    property NavigationPanel navigationPanel: null

    signal edgeHovered(string edge)

    readonly property bool isTwoSided: Boolean(model) && model.twoSided
    readonly property bool isLiveMode: previewMode === "live"
    readonly property real pageWIn: Boolean(model) && model.pageWidthIn > 0 ? model.pageWidthIn : (210.0 / 25.4)
    readonly property real pageHIn: Boolean(model) && model.pageHeightIn > 0 ? model.pageHeightIn : (297.0 / 25.4)
    readonly property real spreadGapPx: isTwoSided ? 2 : 0
    readonly property int spreadCount: isTwoSided ? 2 : 1

    readonly property real availW: Math.max(120, stageArea.width - 56)
    readonly property real availH: Math.max(120, stageArea.height - 64)
    readonly property real pxPerInch: Math.min((availW - spreadGapPx) / (pageWIn * spreadCount), availH / pageHIn)
    readonly property real sheetW: Math.max(48, Math.round(pageWIn * pxPerInch))
    readonly property real sheetH: Math.max(48, Math.round(pageHIn * pxPerInch))

    property string draggingEdge: ""
    readonly property string effectiveEdge: draggingEdge !== "" ? draggingEdge : activeEdge

    function isEdgeHighlighted(edge) {
        if (effectiveEdge === "") {
            return false
        }
        if (Boolean(model) && model.linkAllMargins) {
            return true
        }
        if (effectiveEdge === edge) {
            return true
        }
        if (isTwoSided) {
            if ((effectiveEdge === "oddLeft" || effectiveEdge === "evenRight")
                    && (edge === "oddLeft" || edge === "evenRight")) {
                return true
            }
            if ((effectiveEdge === "oddRight" || effectiveEdge === "evenLeft")
                    && (edge === "oddRight" || edge === "evenLeft")) {
                return true
            }
            if (Boolean(model) && model.linkEvenVertical) {
                if ((effectiveEdge === "oddTop" || effectiveEdge === "evenTop")
                        && (edge === "oddTop" || edge === "evenTop")) {
                    return true
                }
                if ((effectiveEdge === "oddBottom" || effectiveEdge === "evenBottom")
                        && (edge === "oddBottom" || edge === "evenBottom")) {
                    return true
                }
            }
        }
        return false
    }

    function formatInches(inches) {
        if (!Boolean(model)) {
            return ""
        }
        var val = model.metricUnit ? inches * 25.4 : inches
        var dec = model.sizeDecimals
        return val.toFixed(dec) + " " + model.unitSuffix
    }

    function snapInches(rawInches, fine) {
        if (!Boolean(model)) {
            return rawInches
        }
        if (model.metricUnit) {
            var stepMm = fine ? 0.1 : 0.5
            var mm = Math.round((rawInches * 25.4) / stepMm) * stepMm
            return Math.max(0.0, mm / 25.4)
        }
        var stepIn = fine ? 0.01 : 0.05
        return Math.max(0.0, Math.round(rawInches / stepIn) * stepIn)
    }

    function edgeLabel(edge) {
        switch (edge) {
        case "oddTop":
            return isTwoSided && Boolean(model) && !model.linkEvenVertical
                   ? qsTrc("notation/pagesettings", "Odd top")
                   : qsTrc("notation/pagesettings", "Top")
        case "oddBottom":
            return isTwoSided && Boolean(model) && !model.linkEvenVertical
                   ? qsTrc("notation/pagesettings", "Odd bottom")
                   : qsTrc("notation/pagesettings", "Bottom")
        case "evenTop":
            return qsTrc("notation/pagesettings", "Even top")
        case "evenBottom":
            return qsTrc("notation/pagesettings", "Even bottom")
        case "oddLeft":
        case "evenRight":
            return isTwoSided
                   ? qsTrc("notation/pagesettings", "Inner")
                   : qsTrc("notation/pagesettings", "Left")
        case "oddRight":
        case "evenLeft":
            return isTwoSided
                   ? qsTrc("notation/pagesettings", "Outer")
                   : qsTrc("notation/pagesettings", "Right")
        default:
            return ""
        }
    }

    function edgeInches(edge) {
        if (!Boolean(model)) {
            return 0.0
        }
        switch (edge) {
        case "oddTop": return model.oddTopMarginIn
        case "oddBottom": return model.oddBottomMarginIn
        case "oddLeft": return model.oddLeftMarginIn
        case "oddRight": return model.oddRightMarginIn
        case "evenTop": return model.evenTopMarginIn
        case "evenBottom": return model.evenBottomMarginIn
        case "evenLeft": return model.evenLeftMarginIn
        case "evenRight": return model.evenRightMarginIn
        default: return 0.0
        }
    }

    // Main stage backdrop card (Z0 opaque studio drafting mat)
    Rectangle {
        id: mat

        anchors.fill: parent
        radius: 14
        color: AtStyle.canvas
        border.width: AtStyle.highContrastEffective ? 1.5 : 1
        border.color: AtStyle.cardBorder
        clip: true

        // Top floating stage bar: mode switcher + paper summary pill
        Item {
            id: stageTopBar

            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 12
            height: 30
            z: 5

            AtSegmented {
                id: modeSegmented

                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter

                pill: true
                segmentWidth: 0
                minSegmentWidth: 74
                segmentHeight: 24
                fontSize: 12

                currentValue: root.previewMode
                model: [
                    { value: "blueprint", title: qsTrc("notation/pagesettings", "Blueprint") },
                    { value: "live", title: qsTrc("notation/pagesettings", "Live score") }
                ]

                navigationPanel: root.navigationPanel
                navigationRow: 0
                navigationOrderStart: 0
                navigationNamePrefix: "PreviewMode"

                onActivated: function(val) {
                    root.previewMode = String(val)
                }
            }

            // Active drag / hover dimension callout badge
            Rectangle {
                id: edgeReadoutPill

                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter

                visible: root.effectiveEdge !== ""
                height: 24
                width: edgeReadoutLabel.implicitWidth + 18
                radius: 12
                color: root.draggingEdge !== "" ? AtStyle.accent : AtStyle.cardSurface
                border.width: 1
                border.color: root.draggingEdge !== "" ? AtStyle.accent : AtStyle.dividerHairline

                StyledTextLabel {
                    id: edgeReadoutLabel

                    anchors.centerIn: parent
                    text: root.effectiveEdge !== ""
                          ? root.edgeLabel(root.effectiveEdge) + " · " + root.formatInches(root.edgeInches(root.effectiveEdge))
                          : ""
                    font: AtStyle.tabularFont(11, Font.DemiBold)
                    color: root.draggingEdge !== "" ? "#FFFFFF" : AtStyle.ink
                }
            }

            // Default printable summary pill when not hovering/dragging an edge
            Rectangle {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter

                visible: root.effectiveEdge === "" && Boolean(root.model)
                height: 24
                width: summaryLabel.implicitWidth + 18
                radius: 12
                color: AtStyle.controlNormal
                border.width: 1
                border.color: AtStyle.dividerHairline

                StyledTextLabel {
                    id: summaryLabel

                    anchors.centerIn: parent
                    text: Boolean(root.model)
                          ? root.model.pageSizeName + " · "
                            + root.model.pageWidth.toFixed(root.model.sizeDecimals) + " × "
                            + root.model.pageHeight.toFixed(root.model.sizeDecimals) + " " + root.model.unitSuffix
                          : ""
                    font: AtStyle.tabularFont(11, Font.Medium)
                    color: AtStyle.text2
                }
            }
        }

        // Center interactive sheet(s) stage
        Item {
            id: stageArea

            anchors.top: stageTopBar.bottom
            anchors.bottom: stageBottomBar.top
            anchors.left: parent.left
            anchors.right: parent.right

            // Spread container centered cleanly on stage
            Row {
                id: spreadRow

                anchors.centerIn: parent
                spacing: root.spreadGapPx

                // Even page (left sheet in two-sided book spread)
                SheetPreview {
                    visible: root.isTwoSided
                    width: root.isTwoSided ? root.sheetW : 0
                    height: root.sheetH

                    isEvenPage: true
                    pageCaption: qsTrc("notation/pagesettings", "Even page")
                    thumbnailPageIndex: Boolean(root.model) && root.model.pageCount > 1 ? 1 : -1

                    topMarginIn: Boolean(root.model) ? root.model.evenTopMarginIn : 0
                    bottomMarginIn: Boolean(root.model) ? root.model.evenBottomMarginIn : 0
                    leftMarginIn: Boolean(root.model) ? root.model.evenLeftMarginIn : 0
                    rightMarginIn: Boolean(root.model) ? root.model.evenRightMarginIn : 0

                    topEdgeKey: "evenTop"
                    bottomEdgeKey: "evenBottom"
                    leftEdgeKey: "evenLeft"
                    rightEdgeKey: "evenRight"
                }

                // Odd page (right sheet in two-sided spread, or sole sheet in single-sided mode)
                SheetPreview {
                    width: root.sheetW
                    height: root.sheetH

                    isEvenPage: false
                    pageCaption: root.isTwoSided
                                 ? qsTrc("notation/pagesettings", "Odd page")
                                 : qsTrc("notation/pagesettings", "Page")
                    thumbnailPageIndex: 0

                    topMarginIn: Boolean(root.model) ? root.model.oddTopMarginIn : 0
                    bottomMarginIn: Boolean(root.model) ? root.model.oddBottomMarginIn : 0
                    leftMarginIn: Boolean(root.model) ? root.model.oddLeftMarginIn : 0
                    rightMarginIn: Boolean(root.model) ? root.model.oddRightMarginIn : 0

                    topEdgeKey: "oddTop"
                    bottomEdgeKey: "oddBottom"
                    leftEdgeKey: "oddLeft"
                    rightEdgeKey: "oddRight"
                }
            }

            // Book spine crease shadow between Even & Odd pages in two-sided mode
            Rectangle {
                visible: root.isTwoSided
                x: spreadRow.x + root.sheetW - 8
                y: spreadRow.y
                width: 18
                height: root.sheetH
                z: 4

                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0.0; color: "transparent" }
                    GradientStop { position: 0.45; color: Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.16) }
                    GradientStop { position: 0.50; color: Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.28) }
                    GradientStop { position: 0.55; color: Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.14) }
                    GradientStop { position: 1.0; color: "transparent" }
                }
            }
        }

        // Bottom info strip: printable area + page count + drag hint
        Item {
            id: stageBottomBar

            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 14
            anchors.rightMargin: 14
            anchors.bottomMargin: 8
            height: 22

            StyledTextLabel {
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter

                text: Boolean(root.model)
                      ? qsTrc("notation/pagesettings", "Printable area: %1 × %2 %3 (%4%)")
                            .arg(root.model.printableWidth.toFixed(root.model.sizeDecimals))
                            .arg(root.model.printableHeight.toFixed(root.model.sizeDecimals))
                            .arg(root.model.unitSuffix)
                            .arg(Math.round(root.model.printableAreaPercent))
                      : ""
                font: AtStyle.tabularFont(11, Font.Normal)
                color: AtStyle.text3
            }

            StyledTextLabel {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter

                text: root.draggingEdge !== ""
                      ? qsTrc("notation/pagesettings", "Hold Shift for fine adjustment")
                      : (Boolean(root.model) && root.model.pageCount > 0
                         ? qsTrc("notation/pagesettings", "Drag margin lines · %n page(s)", "", root.model.pageCount)
                         : qsTrc("notation/pagesettings", "Drag margin lines to adjust"))
                font: AtStyle.font(11, Font.Normal)
                color: AtStyle.text3
            }
        }
    }

    // Reusable single sheet component (Blueprint architectural view OR live PageThumbnailView + draggable handles)
    component SheetPreview: Item {
        id: sheet

        property bool isEvenPage: false
        property string pageCaption: ""
        property int thumbnailPageIndex: 0

        property real topMarginIn: 0
        property real bottomMarginIn: 0
        property real leftMarginIn: 0
        property real rightMarginIn: 0

        property string topEdgeKey: ""
        property string bottomEdgeKey: ""
        property string leftEdgeKey: ""
        property string rightEdgeKey: ""

        readonly property real topPx: Math.max(0, Math.min(height - 16, topMarginIn * root.pxPerInch))
        readonly property real bottomPx: Math.max(0, Math.min(height - topPx - 16, bottomMarginIn * root.pxPerInch))
        readonly property real leftPx: Math.max(0, Math.min(width - 16, leftMarginIn * root.pxPerInch))
        readonly property real rightPx: Math.max(0, Math.min(width - leftPx - 16, rightMarginIn * root.pxPerInch))

        readonly property real contentX: leftPx
        readonly property real contentY: topPx
        readonly property real contentW: Math.max(12, width - leftPx - rightPx)
        readonly property real contentH: Math.max(12, height - topPx - bottomPx)

        // Subtle paper elevation shadow (GPU only)
        Loader {
            anchors.fill: paperRect
            active: ui.isEffectsAllowed && GraphicsInfo.api !== GraphicsInfo.Software && !AtStyle.highContrastEffective
            visible: active

            sourceComponent: StyledRectangularShadow {
                radius: paperRect.radius
                offset.x: 0
                offset.y: 5
                blur: AtStyle.dark ? 18 : 14
                color: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.50) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.16)
            }
        }

        // Paper sheet surface (always crisp paper white, matching engraving output)
        Rectangle {
            id: paperRect

            anchors.fill: parent
            radius: 3
            color: "#FFFFFF"
            border.width: 1
            border.color: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.55) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.18)
            clip: true

            // Live score thumbnail layer when in Live mode
            Loader {
                anchors.fill: parent
                active: root.isLiveMode && sheet.thumbnailPageIndex >= 0
                visible: active

                sourceComponent: PageThumbnailView {
                    anchors.fill: parent
                    pageIndex: sheet.thumbnailPageIndex
                }
            }

            // Placeholder when two-sided Live mode has only 1 page in the score
            Item {
                anchors.fill: parent
                visible: root.isLiveMode && sheet.thumbnailPageIndex < 0

                Rectangle {
                    anchors.fill: parent
                    color: "#F7F8FA"
                }

                StyledTextLabel {
                    anchors.centerIn: parent
                    width: parent.width - 20
                    wrapMode: Text.WordWrap
                    horizontalAlignment: Text.AlignHCenter
                    text: qsTrc("notation/pagesettings", "Page 2 preview appears once the score has 2 or more pages")
                    font: AtStyle.font(11, Font.Normal)
                    color: "#6E7485"
                }
            }

            // Architectural blueprint miniature staves layer (pure GPU rectangles, scales with spatium!)
            Item {
                id: blueprintMusicLayer

                x: sheet.contentX
                y: sheet.contentY
                width: sheet.contentW
                height: sheet.contentH
                visible: !root.isLiveMode
                clip: true

                readonly property real spPx: Math.max(1.2, (Boolean(root.model) ? root.model.spatiumMm : 1.75) / 25.4 * root.pxPerInch)
                readonly property real staffH: spPx * 4.0
                readonly property real systemGap: Math.max(8, spPx * 7.2)
                readonly property real systemPitch: staffH + systemGap
                readonly property real titleBlockH: !sheet.isEvenPage ? Math.min(height * 0.18, Math.max(14, spPx * 6.5)) : 0
                readonly property int systemCount: Math.max(1, Math.min(14, Math.floor((height - titleBlockH - 6) / Math.max(8, systemPitch))))

                // Subtle title placeholder lines on Odd (first) page
                Column {
                    visible: !sheet.isEvenPage && blueprintMusicLayer.titleBlockH >= 14
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 4
                    spacing: 3

                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: Math.min(blueprintMusicLayer.width * 0.44, 66)
                        height: Math.max(3, Math.round(blueprintMusicLayer.spPx * 1.4))
                        radius: height / 2
                        color: Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.22)
                    }
                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: Math.min(blueprintMusicLayer.width * 0.24, 36)
                        height: Math.max(2, Math.round(blueprintMusicLayer.spPx * 0.8))
                        radius: height / 2
                        color: Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.12)
                    }
                }

                // Miniature 5-line staves reflecting live spatium density
                Repeater {
                    model: blueprintMusicLayer.systemCount

                    delegate: Item {
                        id: miniSystem

                        readonly property real indentPx: (!sheet.isEvenPage && index === 0) ? Math.min(18, blueprintMusicLayer.width * 0.08) : 0
                        x: indentPx
                        y: blueprintMusicLayer.titleBlockH + 4 + index * blueprintMusicLayer.systemPitch
                        width: Math.max(8, blueprintMusicLayer.width - indentPx)
                        height: blueprintMusicLayer.staffH

                        Repeater {
                            model: 5
                            delegate: Rectangle {
                                x: 0
                                y: Math.round(index * blueprintMusicLayer.spPx)
                                width: miniSystem.width
                                height: 1
                                color: Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.20)
                            }
                        }

                        // Start & end barlines + inner barlines
                        Rectangle { x: 0; y: 0; width: 1; height: Math.max(1, Math.round(blueprintMusicLayer.spPx * 4)); color: Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.26) }
                        Rectangle { x: Math.round(miniSystem.width * 0.34); y: 0; width: 1; height: Math.max(1, Math.round(blueprintMusicLayer.spPx * 4)); color: Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.16) }
                        Rectangle { x: Math.round(miniSystem.width * 0.67); y: 0; width: 1; height: Math.max(1, Math.round(blueprintMusicLayer.spPx * 4)); color: Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.16) }
                        Rectangle { x: Math.max(0, miniSystem.width - 1); y: 0; width: 1; height: Math.max(1, Math.round(blueprintMusicLayer.spPx * 4)); color: Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.26) }
                    }
                }
            }

            // Shaded margin bands (translucent cool slate normally; accent tint when hovered/focused/dragged)
            Rectangle {
                // Top margin band
                x: 0; y: 0; width: parent.width; height: sheet.topPx
                color: root.isEdgeHighlighted(sheet.topEdgeKey)
                       ? Utils.colorWithAlpha(AtStyle.accent, 0.22)
                       : (root.isLiveMode ? Qt.rgba(217 / 255, 56 / 255, 30 / 255, 0.06)
                                          : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.055))
            }
            Rectangle {
                // Bottom margin band
                x: 0; y: parent.height - sheet.bottomPx; width: parent.width; height: sheet.bottomPx
                color: root.isEdgeHighlighted(sheet.bottomEdgeKey)
                       ? Utils.colorWithAlpha(AtStyle.accent, 0.22)
                       : (root.isLiveMode ? Qt.rgba(217 / 255, 56 / 255, 30 / 255, 0.06)
                                          : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.055))
            }
            Rectangle {
                // Left margin band (excluding top/bottom overlap)
                x: 0; y: sheet.topPx; width: sheet.leftPx; height: sheet.contentH
                color: root.isEdgeHighlighted(sheet.leftEdgeKey)
                       ? Utils.colorWithAlpha(AtStyle.accent, 0.22)
                       : (root.isLiveMode ? Qt.rgba(217 / 255, 56 / 255, 30 / 255, 0.06)
                                          : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.055))
            }
            Rectangle {
                // Right margin band (excluding top/bottom overlap)
                x: parent.width - sheet.rightPx; y: sheet.topPx; width: sheet.rightPx; height: sheet.contentH
                color: root.isEdgeHighlighted(sheet.rightEdgeKey)
                       ? Utils.colorWithAlpha(AtStyle.accent, 0.22)
                       : (root.isLiveMode ? Qt.rgba(217 / 255, 56 / 255, 30 / 255, 0.06)
                                          : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.055))
            }

            // Crisp printable area border (vermilion in Live mode, architectural blue/slate in Blueprint mode)
            Rectangle {
                x: sheet.contentX
                y: sheet.contentY
                width: sheet.contentW
                height: sheet.contentH
                color: "transparent"
                border.width: 1
                border.color: root.isLiveMode
                              ? Utils.colorWithAlpha(AtStyle.guide, 0.55)
                              : Utils.colorWithAlpha(AtStyle.accent, 0.42)
            }

            // Active margin edge bold guide hairlines + interactive drag handles
            MarginDragHandle {
                edgeKey: sheet.topEdgeKey
                isHorizontalLine: true
                x: 0
                y: sheet.topPx - 5
                width: paperRect.width
                height: 10
                startMarginIn: sheet.topMarginIn
                dragSign: 1
            }

            MarginDragHandle {
                edgeKey: sheet.bottomEdgeKey
                isHorizontalLine: true
                x: 0
                y: paperRect.height - sheet.bottomPx - 5
                width: paperRect.width
                height: 10
                startMarginIn: sheet.bottomMarginIn
                dragSign: -1
            }

            MarginDragHandle {
                edgeKey: sheet.leftEdgeKey
                isHorizontalLine: false
                x: sheet.leftPx - 5
                y: 0
                width: 10
                height: paperRect.height
                startMarginIn: sheet.leftMarginIn
                dragSign: 1
            }

            MarginDragHandle {
                edgeKey: sheet.rightEdgeKey
                isHorizontalLine: false
                x: paperRect.width - sheet.rightPx - 5
                y: 0
                width: 10
                height: paperRect.height
                startMarginIn: sheet.rightMarginIn
                dragSign: -1
            }

            // Corner page number badge (reflecting firstPageNumber!)
            StyledTextLabel {
                visible: !root.isLiveMode && Boolean(root.model)
                anchors.top: parent.top
                anchors.topMargin: Math.max(3, Math.min(sheet.topPx * 0.35, 10))
                anchors.left: sheet.isEvenPage ? parent.left : undefined
                anchors.right: sheet.isEvenPage ? undefined : parent.right
                anchors.leftMargin: Math.max(5, sheet.leftPx)
                anchors.rightMargin: Math.max(5, sheet.rightPx)

                text: Boolean(root.model)
                      ? String(sheet.isEvenPage ? (root.model.firstPageNumber + 1) : root.model.firstPageNumber)
                      : ""
                font: AtStyle.tabularFont(9, Font.Medium)
                color: "#767C8C"
            }
        }

        // Caption below sheet
        StyledTextLabel {
            anchors.top: paperRect.bottom
            anchors.topMargin: 6
            anchors.horizontalCenter: parent.horizontalCenter

            text: sheet.pageCaption
            font: AtStyle.font(11, Font.Medium)
            color: AtStyle.text3
        }
    }

    component MarginDragHandle: Item {
        id: handle

        property string edgeKey: ""
        property bool isHorizontalLine: true
        property real startMarginIn: 0
        property int dragSign: 1

        readonly property bool highlighted: root.isEdgeHighlighted(edgeKey)
        readonly property bool isDragging: root.draggingEdge === edgeKey

        z: 3

        // Visual guide line + center grip pill when highlighted
        Rectangle {
            visible: handle.highlighted
            anchors.centerIn: parent
            width: handle.isHorizontalLine ? parent.width : (handle.isDragging ? 2 : 1.5)
            height: handle.isHorizontalLine ? (handle.isDragging ? 2 : 1.5) : parent.height
            color: root.isLiveMode ? AtStyle.guide : AtStyle.accent
        }

        Rectangle {
            visible: handle.highlighted
            anchors.centerIn: parent
            width: handle.isHorizontalLine ? 22 : 5
            height: handle.isHorizontalLine ? 5 : 22
            radius: 2.5
            color: root.isLiveMode ? AtStyle.guide : AtStyle.accent
            border.width: 1
            border.color: "#FFFFFF"
        }

        MouseArea {
            id: dragArea

            anchors.fill: parent
            hoverEnabled: true
            preventStealing: true
            cursorShape: handle.isHorizontalLine ? Qt.SizeVerCursor : Qt.SizeHorCursor

            property real pressSceneCoord: 0
            property real pressStartInches: 0

            onEntered: {
                if (root.draggingEdge === "") {
                    root.edgeHovered(handle.edgeKey)
                }
            }

            onExited: {
                if (root.draggingEdge === "") {
                    root.edgeHovered("")
                }
            }

            onPressed: function(mouse) {
                var globalPt = dragArea.mapToItem(root, mouse.x, mouse.y)
                pressSceneCoord = handle.isHorizontalLine ? globalPt.y : globalPt.x
                pressStartInches = handle.startMarginIn
                root.draggingEdge = handle.edgeKey
                root.edgeHovered(handle.edgeKey)
            }

            onPositionChanged: function(mouse) {
                if (!pressed || root.pxPerInch <= 0 || !Boolean(root.model)) {
                    return
                }
                var globalPt = dragArea.mapToItem(root, mouse.x, mouse.y)
                var curCoord = handle.isHorizontalLine ? globalPt.y : globalPt.x
                var deltaPx = (curCoord - pressSceneCoord) * handle.dragSign
                var fine = (mouse.modifiers & Qt.ShiftModifier) !== 0
                var targetIn = root.snapInches(pressStartInches + deltaPx / root.pxPerInch, fine)
                root.model.setMarginIn(handle.edgeKey, targetIn)
            }

            onReleased: {
                root.draggingEdge = ""
                if (!containsMouse) {
                    root.edgeHovered("")
                }
            }

            onCanceled: {
                root.draggingEdge = ""
                root.edgeHovered("")
            }
        }
    }
}
