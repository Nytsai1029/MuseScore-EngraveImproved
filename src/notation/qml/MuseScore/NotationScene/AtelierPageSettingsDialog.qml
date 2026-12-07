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
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import QtQuick.Window

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.NotationScene 1.0
import MuseScore.Atelier 1.0

import "internal/PageSettings"

//! NOTE: Atelier Apple Liquid Glass Page Settings Studio.
//! Left Z0 stage displays an interactive Architectural Blueprint / Live Score Spread and a 1:1
//! 5-line Staff Scale Gauge with Rastral presets; right Z1 floating glass pane houses grouped
//! geometry, scaling, margin, and pagination controls above a floating glass action capsule.
StyledDialogView {
    id: root

    readonly property bool atelierStyle: ui.theme.skin === "atelier"
    readonly property bool useNativeGlass: atelierStyle
                                           && root.nativeGlassActive
                                           && !AtStyle.highContrastEffective
                                           && !AtStyle.reduceTransparency

    objectName: "AtelierPageSettingsDialog"
    title: qsTrc("notation/pagesettings", "Page settings")

    chromeMode: atelierStyle ? StyledDialogView.Custom : StyledDialogView.Standard
    chromeTitleBarHeight: 46

    contentWidth: 1020
    contentHeight: 680
    resizable: true
    modal: true

    background.color: root.useNativeGlass ? "transparent" : AtStyle.homeSurface

    property string hoveredEdge: ""
    property string appliedBannerText: ""
    property int backdropDirtyRev: 0

    readonly property int inspectorWidth: Math.max(380, Math.min(448, Math.round(root.width * 0.43)))
    readonly property int footerHeight: 48
    readonly property int footerBottomMargin: 12

    function markBackdropDirty() {
        backdropDirtyRev++
    }

    function isMarginFieldHighlighted(edgeKey) {
        if (root.hoveredEdge === "") {
            return false
        }
        if (pageSettingsModel.linkAllMargins) {
            return true
        }
        if (root.hoveredEdge === edgeKey) {
            return true
        }
        if (pageSettingsModel.twoSided) {
            if ((root.hoveredEdge === "oddLeft" || root.hoveredEdge === "evenRight")
                    && (edgeKey === "oddLeft" || edgeKey === "evenRight")) {
                return true
            }
            if ((root.hoveredEdge === "oddRight" || root.hoveredEdge === "evenLeft")
                    && (edgeKey === "oddRight" || edgeKey === "evenLeft")) {
                return true
            }
            if (pageSettingsModel.linkEvenVertical) {
                if ((root.hoveredEdge === "oddTop" || root.hoveredEdge === "evenTop")
                        && (edgeKey === "oddTop" || edgeKey === "evenTop")) {
                    return true
                }
                if ((root.hoveredEdge === "oddBottom" || root.hoveredEdge === "evenBottom")
                        && (edgeKey === "oddBottom" || edgeKey === "evenBottom")) {
                    return true
                }
            }
        }
        return false
    }

    function acceptDialog() {
        //! NOTE: flush any focused spinbox edit before committing the undo transaction
        root.forceActiveFocus()
        pageSettingsModel.accept()
        root.hide()
    }

    function cancelDialog() {
        pageSettingsModel.reject()
        root.hide()
    }

    onHoveredEdgeChanged: markBackdropDirty()

    Component.onCompleted: {
        pageSettingsModel.load()
        Qt.callLater(markBackdropDirty)
    }

    onClosed: {
        pageSettingsModel.reject()
    }

    PageSettingsModel {
        id: pageSettingsModel

        onLoadedChanged: root.markBackdropDirty()
        onUnitChanged: root.markBackdropDirty()
        onGeometryChanged: root.markBackdropDirty()
        onSpatiumChanged: root.markBackdropDirty()
        onMarginsChanged: root.markBackdropDirty()
        onPaginationChanged: root.markBackdropDirty()
        onScoreStatsChanged: root.markBackdropDirty()

        onAppliedToAllParts: function(count) {
            root.appliedBannerText = qsTrc("notation/pagesettings", "Applied to %n part(s)", "", count)
            appliedBannerTimer.restart()
        }
    }

    Timer {
        id: appliedBannerTimer
        interval: 2600
        onTriggered: {
            root.appliedBannerText = ""
        }
    }

    NavigationPanel {
        id: stageNavPanel
        name: "PageSettingsStage"
        section: root.navigationSection
        order: 1
        direction: NavigationPanel.Both
        accessible.name: qsTrc("notation/pagesettings", "Page preview")
    }

    NavigationPanel {
        id: inspectorNavPanel
        name: "PageSettingsControls"
        section: root.navigationSection
        order: 2
        direction: NavigationPanel.Both
        accessible.name: qsTrc("notation/pagesettings", "Page settings controls")
    }

    NavigationPanel {
        id: footerNavPanel
        name: "PageSettingsFooter"
        section: root.navigationSection
        order: 3
        direction: NavigationPanel.Horizontal
        accessible.name: qsTrc("notation/pagesettings", "Dialog buttons")
    }

    // ---------- Z0: Full-bleed architectural blueprint stage (flows under floating inspector & footer) ----------

    Item {
        id: z0Backdrop

        anchors.fill: parent

        // Base studio wash: slightly translucent over macOS native behind-window glass, solid fallback otherwise
        Rectangle {
            anchors.fill: parent
            color: {
                if (root.useNativeGlass) {
                    if (AtStyle.dark) {
                        return Qt.rgba(20 / 255, 22 / 255, 27 / 255, AtStyle.isTinted ? 0.86 : 0.72)
                    }
                    return Qt.rgba(242 / 255, 245 / 255, 251 / 255, AtStyle.isTinted ? 0.86 : 0.70)
                }
                return AtStyle.homeSurface
            }
        }

        // Edge-to-edge ambient studio lighting gradient beneath both left stage and floating Z1 glass panes
        Rectangle {
            anchors.fill: parent
            visible: !AtStyle.highContrastEffective
            gradient: Gradient {
                orientation: Gradient.Vertical
                GradientStop {
                    position: 0.0
                    color: Utils.colorWithAlpha(AtStyle.accent, AtStyle.dark ? 0.09 : 0.065)
                }
                GradientStop {
                    position: 0.45
                    color: AtStyle.dark ? Qt.rgba(1, 1, 1, 0.015) : Qt.rgba(1, 1, 1, 0.24)
                }
                GradientStop {
                    position: 1.0
                    color: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.16) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.05)
                }
            }
        }

        // Subtle right-edge studio glow behind the floating Liquid Glass inspector & footer capsule
        Rectangle {
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            width: root.inspectorWidth + 64
            visible: !AtStyle.highContrastEffective
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: "transparent" }
                GradientStop {
                    position: 0.55
                    color: Utils.colorWithAlpha(AtStyle.accent, AtStyle.dark ? 0.07 : 0.05)
                }
                GradientStop {
                    position: 1.0
                    color: AtStyle.dark ? Qt.rgba(1, 1, 1, 0.03) : Qt.rgba(1, 1, 1, 0.22)
                }
            }
        }

        // Edge-to-edge architectural blueprint dot-grid (paints once per resize/theme so glass refracts real texture)
        Canvas {
            id: blueprintDotGrid

            anchors.fill: parent
            visible: !AtStyle.highContrastEffective && width > 0 && height > 0
            renderTarget: Canvas.Image

            readonly property bool darkTheme: AtStyle.dark
            readonly property color accentColor: AtStyle.accent

            onDarkThemeChanged: requestPaint()
            onAccentColorChanged: requestPaint()
            onWidthChanged: requestPaint()
            onHeightChanged: requestPaint()
            onPainted: root.markBackdropDirty()

            onPaint: {
                var ctx = getContext("2d")
                ctx.clearRect(0, 0, width, height)

                var pitch = 18
                var majorEvery = 5
                var minorFill = darkTheme ? "rgba(255, 255, 255, 0.12)" : "rgba(15, 23, 42, 0.11)"
                var majorStroke = darkTheme ? "rgba(130, 175, 255, 0.22)" : "rgba(30, 64, 175, 0.16)"

                ctx.fillStyle = minorFill
                for (var gy = pitch, row = 1; gy < height; gy += pitch, ++row) {
                    for (var gx = pitch, col = 1; gx < width; gx += pitch, ++col) {
                        if (row % majorEvery === 0 && col % majorEvery === 0) {
                            continue
                        }
                        ctx.fillRect(gx - 0.6, gy - 0.6, 1.2, 1.2)
                    }
                }

                ctx.strokeStyle = majorStroke
                ctx.lineWidth = 1
                ctx.beginPath()
                var majorPitch = pitch * majorEvery
                for (var my = majorPitch; my < height; my += majorPitch) {
                    for (var mx = majorPitch; mx < width; mx += majorPitch) {
                        ctx.moveTo(mx - 3.5, my)
                        ctx.lineTo(mx + 3.5, my)
                        ctx.moveTo(mx, my - 3.5)
                        ctx.lineTo(mx, my + 3.5)
                    }
                }
                ctx.stroke()
            }
        }

        // Unified top drag header band (y=0..44 kept 100% click-free for native macOS window dragging)
        Item {
            id: stageTitleBand

            x: root.titleBarMerged ? Math.max(root.titleBarLeftInset + 14, 84) : 18
            y: 0
            width: Math.max(120, parent.width - root.inspectorWidth - AtStyle.windowMargin - x - 16)
            height: 44

            Row {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                spacing: 8

                AtIcon {
                    anchors.verticalCenter: parent.verticalCenter
                    size: 15
                    name: "page-setup"
                    color: AtStyle.ink
                }

                StyledTextLabel {
                    width: Math.max(0, parent.width - 23)
                    anchors.verticalCenter: parent.verticalCenter
                    horizontalAlignment: Text.AlignLeft
                    elide: Text.ElideRight
                    text: qsTrc("notation/pagesettings", "Page settings")
                    font: AtStyle.font(16, Font.DemiBold)
                    color: AtStyle.text
                }
            }
        }

        Item {
            id: leftStage

            anchors.left: parent.left
            anchors.leftMargin: 14
            anchors.top: parent.top
            anchors.topMargin: 44
            anchors.bottom: parent.bottom
            anchors.bottomMargin: root.footerHeight + root.footerBottomMargin + 12
            width: Math.max(260, parent.width - root.inspectorWidth - AtStyle.windowMargin - 26)

            // Studio unit switcher row cleanly below y=40 so y=0..40 stays 100% pure drag space
            Item {
                id: stageUnitRow

                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right
                height: 28

                StyledTextLabel {
                    anchors.left: parent.left
                    anchors.leftMargin: 4
                    anchors.right: unitSegmented.left
                    anchors.rightMargin: 12
                    anchors.verticalCenter: parent.verticalCenter
                    horizontalAlignment: Text.AlignLeft
                    elide: Text.ElideRight
                    text: pageSettingsModel.pageSizeName + " · "
                          + pageSettingsModel.pageWidth.toFixed(pageSettingsModel.sizeDecimals) + " × "
                          + pageSettingsModel.pageHeight.toFixed(pageSettingsModel.sizeDecimals) + " "
                          + pageSettingsModel.unitSuffix
                    font: AtStyle.tabularFont(12, Font.Medium)
                    color: AtStyle.text3
                }

                AtSegmented {
                    id: unitSegmented

                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter

                    pill: true
                    segmentWidth: 46
                    segmentHeight: 24
                    fontSize: 12

                    currentValue: pageSettingsModel.metricUnit
                    model: [
                        { value: true, title: qsTrc("global", "mm") },
                        { value: false, title: qsTrc("global", "in", "abbreviation of inch") }
                    ]

                    navigationPanel: stageNavPanel
                    navigationRow: 0
                    navigationOrderStart: 10
                    navigationNamePrefix: "Unit"

                    onActivated: function(val) {
                        pageSettingsModel.metricUnit = Boolean(val)
                    }
                }
            }

            PageBlueprintCanvas {
                id: blueprintCanvas

                anchors.top: stageUnitRow.bottom
                anchors.topMargin: 8
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: staffGauge.top
                anchors.bottomMargin: 10

                model: pageSettingsModel
                activeEdge: root.hoveredEdge
                navigationPanel: stageNavPanel

                onEdgeHovered: function(edge) {
                    root.hoveredEdge = edge
                }
                onPreviewModeChanged: root.markBackdropDirty()
            }

            StaffScaleGauge {
                id: staffGauge

                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 132

                model: pageSettingsModel
                navigationPanel: stageNavPanel
                navigationRow: 20
            }
        }
    }

    // ---------- Shared 0.5x Liquid Glass backdrop pipeline (sibling of z0Backdrop) ----------

    Loader {
        id: backdropLoader

        anchors.fill: parent
        active: true

        sourceComponent: AtGlassBackdrop {
            anchors.fill: parent
            sourceItem: z0Backdrop
            dirtyRevision: root.backdropDirtyRev
        }
    }

    // ---------- Z1: Floating Liquid Glass Inspector Pane & Bottom Action Capsule ----------

    Item {
        id: z1Chrome

        anchors.fill: parent
        z: 10

        // Right Floating Liquid Glass Inspector Pane
        Item {
            id: inspectorHost

            anchors.top: parent.top
            anchors.topMargin: AtStyle.windowMargin
            anchors.right: parent.right
            anchors.rightMargin: AtStyle.windowMargin
            anchors.bottom: footerHost.top
            anchors.bottomMargin: 10
            width: root.inspectorWidth

            AtGlassSurface {
                anchors.fill: parent
                tier: "pane"
                backdrop: backdropLoader.item
                radius: AtStyle.paneRadius

                MouseArea {
                    anchors.fill: parent
                    acceptedButtons: Qt.NoButton
                    onWheel: function(wheel) { wheel.accepted = true }
                }

                StyledFlickable {
                    id: inspectorFlick

                    anchors.fill: parent
                    topMargin: 12
                    bottomMargin: 14
                    leftMargin: 12
                    rightMargin: 12
                    clip: true

                    contentWidth: Math.max(0, width - leftMargin - rightMargin)
                    contentHeight: inspectorColumn.implicitHeight

                    ScrollBar.vertical: StyledScrollBar {
                        thickness: 6
                        topPadding: 8
                        bottomPadding: 8
                    }

                    Column {
                        id: inspectorColumn

                        width: inspectorFlick.contentWidth
                        spacing: 10

                        // ----- 1. Paper & Orientation -----
                        InspectorCard {
                            title: qsTrc("notation/pagesettings", "Paper and orientation")

                            // Quick common paper size preset pills
                            Flow {
                                width: parent.width
                                spacing: 5

                                Repeater {
                                    model: pageSettingsModel.commonPageSizes

                                    delegate: AtChip {
                                        height: 24
                                        text: modelData.title
                                        checked: pageSettingsModel.pageSizeId === modelData.id
                                        toolTipTitle: modelData.fullTitle

                                        navigation.panel: inspectorNavPanel
                                        navigation.row: 1
                                        navigation.column: index
                                        navigation.name: "PaperPreset_" + modelData.id

                                        onClicked: {
                                            pageSettingsModel.pageSizeId = modelData.id
                                        }
                                    }
                                }
                            }

                            // Full QPageSize dropdown
                            Item {
                                width: parent.width
                                height: 30

                                StyledTextLabel {
                                    anchors.left: parent.left
                                    anchors.right: pageSizeDropdown.left
                                    anchors.rightMargin: 10
                                    anchors.verticalCenter: parent.verticalCenter
                                    horizontalAlignment: Text.AlignLeft
                                    elide: Text.ElideRight
                                    text: qsTrc("notation/pagesettings", "Paper size")
                                    font: AtStyle.font(13, Font.Normal)
                                    color: AtStyle.text
                                }

                                StyledDropdown {
                                    id: pageSizeDropdown

                                    anchors.right: parent.right
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: 196

                                    model: pageSettingsModel.allPageSizes
                                    textRole: "text"
                                    valueRole: "value"
                                    currentIndex: indexOfValue(pageSettingsModel.pageSizeId)

                                    navigation.panel: inspectorNavPanel
                                    navigation.row: 2
                                    navigation.column: 0
                                    navigation.name: "PaperSizeDropdown"

                                    onActivated: function(index, value) {
                                        pageSettingsModel.pageSizeId = Number(value)
                                    }
                                }
                            }

                            AtDivider { orientation: Qt.Horizontal; sideMargin: 0; width: parent.width }

                            // Portrait / Landscape segmented control
                            Item {
                                width: parent.width
                                height: 30

                                StyledTextLabel {
                                    anchors.left: parent.left
                                    anchors.right: orientationSegmented.left
                                    anchors.rightMargin: 10
                                    anchors.verticalCenter: parent.verticalCenter
                                    horizontalAlignment: Text.AlignLeft
                                    text: qsTrc("notation/pagesettings", "Orientation")
                                    font: AtStyle.font(13, Font.Normal)
                                    color: AtStyle.text
                                }

                                AtSegmented {
                                    id: orientationSegmented

                                    anchors.right: parent.right
                                    anchors.verticalCenter: parent.verticalCenter

                                    segmentWidth: 94
                                    segmentHeight: 24
                                    fontSize: 12

                                    currentValue: pageSettingsModel.landscape
                                    model: [
                                        { value: false, title: qsTrc("notation/pagesettings", "Portrait") },
                                        { value: true, title: qsTrc("notation/pagesettings", "Landscape") }
                                    ]

                                    navigationPanel: inspectorNavPanel
                                    navigationRow: 3
                                    navigationOrderStart: 0
                                    navigationNamePrefix: "Orientation"

                                    onActivated: function(val) {
                                        pageSettingsModel.landscape = Boolean(val)
                                    }
                                }
                            }

                            AtDivider { orientation: Qt.Horizontal; sideMargin: 0; width: parent.width }

                            // Custom Width & Height numeric steppers
                            RowLayout {
                                width: parent.width
                                spacing: 10

                                Column {
                                    Layout.fillWidth: true
                                    Layout.preferredWidth: 1
                                    spacing: 4

                                    StyledTextLabel {
                                        text: qsTrc("notation/pagesettings", "Width")
                                        font: AtStyle.font(11, Font.Medium)
                                        color: AtStyle.text2
                                    }

                                    IncrementalPropertyControl {
                                        width: parent.width
                                        currentValue: pageSettingsModel.pageWidth
                                        minValue: pageSettingsModel.minPageSize
                                        maxValue: pageSettingsModel.maxPageSize
                                        step: pageSettingsModel.sizeStep
                                        decimals: pageSettingsModel.sizeDecimals
                                        measureUnitsSymbol: pageSettingsModel.unitSuffix

                                        navigation.panel: inspectorNavPanel
                                        navigation.row: 4
                                        navigation.column: 0
                                        navigation.name: "PageWidth"

                                        onValueEdited: function(newVal) {
                                            pageSettingsModel.pageWidth = Number(newVal)
                                        }
                                    }
                                }

                                Column {
                                    Layout.fillWidth: true
                                    Layout.preferredWidth: 1
                                    spacing: 4

                                    StyledTextLabel {
                                        text: qsTrc("notation/pagesettings", "Height")
                                        font: AtStyle.font(11, Font.Medium)
                                        color: AtStyle.text2
                                    }

                                    IncrementalPropertyControl {
                                        width: parent.width
                                        currentValue: pageSettingsModel.pageHeight
                                        minValue: pageSettingsModel.minPageSize
                                        maxValue: pageSettingsModel.maxPageSize
                                        step: pageSettingsModel.sizeStep
                                        decimals: pageSettingsModel.sizeDecimals
                                        measureUnitsSymbol: pageSettingsModel.unitSuffix

                                        navigation.panel: inspectorNavPanel
                                        navigation.row: 4
                                        navigation.column: 1
                                        navigation.name: "PageHeight"

                                        onValueEdited: function(newVal) {
                                            pageSettingsModel.pageHeight = Number(newVal)
                                        }
                                    }
                                }
                            }
                        }

                        // ----- 2. Staff Scaling -----
                        InspectorCard {
                            title: qsTrc("notation/pagesettings", "Staff scaling")

                            RowLayout {
                                width: parent.width
                                spacing: 10

                                StyledTextLabel {
                                    Layout.fillWidth: true
                                    horizontalAlignment: Text.AlignLeft
                                    text: qsTrc("notation/pagesettings", "Staff space (sp)")
                                    font: AtStyle.font(13, Font.Normal)
                                    color: AtStyle.text
                                }

                                IncrementalPropertyControl {
                                    Layout.preferredWidth: 124
                                    currentValue: pageSettingsModel.spatium
                                    minValue: pageSettingsModel.minSpatium
                                    maxValue: pageSettingsModel.maxSpatium
                                    step: pageSettingsModel.spatiumStep
                                    decimals: pageSettingsModel.spatiumDecimals
                                    measureUnitsSymbol: pageSettingsModel.unitSuffix

                                    navigation.panel: inspectorNavPanel
                                    navigation.row: 10
                                    navigation.column: 1
                                    navigation.name: "SpatiumSpin"

                                    onValueEdited: function(newVal) {
                                        pageSettingsModel.spatium = Number(newVal)
                                    }
                                }
                            }

                            StyledSlider {
                                id: spatiumSlider

                                width: parent.width
                                from: pageSettingsModel.minSpatium
                                to: pageSettingsModel.maxSpatium
                                stepSize: pageSettingsModel.spatiumStep

                                function syncFromModel() {
                                    if (!pressed) {
                                        value = pageSettingsModel.spatium
                                    }
                                }

                                Component.onCompleted: syncFromModel()

                                Connections {
                                    target: pageSettingsModel
                                    function onSpatiumChanged() { spatiumSlider.syncFromModel() }
                                    function onUnitChanged() { spatiumSlider.syncFromModel() }
                                    function onLoadedChanged() { spatiumSlider.syncFromModel() }
                                }

                                onMoved: {
                                    pageSettingsModel.spatium = value
                                }
                            }

                            StyledTextLabel {
                                width: parent.width
                                horizontalAlignment: Text.AlignLeft
                                wrapMode: Text.WordWrap
                                text: qsTrc("notation/pagesettings",
                                            "Distance between two staff lines. Five-line staff height is %1 %2.")
                                          .arg(pageSettingsModel.staffHeight.toFixed(pageSettingsModel.metricUnit ? 2 : 3))
                                          .arg(pageSettingsModel.unitSuffix)
                                font: AtStyle.font(11, Font.Normal)
                                color: AtStyle.text3
                            }
                        }

                        // ----- 3. Margins -----
                        InspectorCard {
                            title: qsTrc("notation/pagesettings", "Margins")

                            headerTrailing: AtChip {
                                height: 22
                                text: pageSettingsModel.linkAllMargins
                                      ? qsTrc("notation/pagesettings", "Linked")
                                      : qsTrc("notation/pagesettings", "Link all")
                                checked: pageSettingsModel.linkAllMargins

                                navigation.panel: inspectorNavPanel
                                navigation.row: 19
                                navigation.column: 0
                                navigation.name: "LinkAllMargins"

                                onClicked: {
                                    pageSettingsModel.linkAllMargins = !pageSettingsModel.linkAllMargins
                                }
                            }

                            AtSwitchRow {
                                width: parent.width
                                text: qsTrc("notation/pagesettings", "Two-sided (mirrored spread)")
                                checked: pageSettingsModel.twoSided

                                navigation.panel: inspectorNavPanel
                                navigation.row: 20
                                navigation.column: 0
                                navigation.name: "TwoSidedSwitch"

                                onToggled: {
                                    pageSettingsModel.twoSided = !pageSettingsModel.twoSided
                                }
                            }

                            AtDivider { orientation: Qt.Horizontal; sideMargin: 0; width: parent.width }

                            // Primary 2x2 margin grid (Top/Bottom + Left/Right or Inner/Outer)
                            GridLayout {
                                width: parent.width
                                columns: 2
                                columnSpacing: 10
                                rowSpacing: 8

                                MarginField {
                                    Layout.fillWidth: true
                                    Layout.preferredWidth: 1
                                    label: pageSettingsModel.twoSided && !pageSettingsModel.linkEvenVertical
                                           ? qsTrc("notation/pagesettings", "Odd top")
                                           : qsTrc("notation/pagesettings", "Top")
                                    edgeKey: "oddTop"
                                    value: pageSettingsModel.oddTopMargin
                                    maxValue: pageSettingsModel.maxVerticalMargin
                                    navRow: 21
                                    navCol: 0
                                    onEdited: function(v) { pageSettingsModel.oddTopMargin = v }
                                }

                                MarginField {
                                    Layout.fillWidth: true
                                    Layout.preferredWidth: 1
                                    label: pageSettingsModel.twoSided && !pageSettingsModel.linkEvenVertical
                                           ? qsTrc("notation/pagesettings", "Odd bottom")
                                           : qsTrc("notation/pagesettings", "Bottom")
                                    edgeKey: "oddBottom"
                                    value: pageSettingsModel.oddBottomMargin
                                    maxValue: pageSettingsModel.maxVerticalMargin
                                    navRow: 21
                                    navCol: 1
                                    onEdited: function(v) { pageSettingsModel.oddBottomMargin = v }
                                }

                                MarginField {
                                    Layout.fillWidth: true
                                    Layout.preferredWidth: 1
                                    label: pageSettingsModel.twoSided
                                           ? qsTrc("notation/pagesettings", "Inner (binding)")
                                           : qsTrc("notation/pagesettings", "Left")
                                    edgeKey: "oddLeft"
                                    value: pageSettingsModel.oddLeftMargin
                                    maxValue: pageSettingsModel.maxHorizontalMargin
                                    navRow: 22
                                    navCol: 0
                                    onEdited: function(v) { pageSettingsModel.oddLeftMargin = v }
                                }

                                MarginField {
                                    Layout.fillWidth: true
                                    Layout.preferredWidth: 1
                                    label: pageSettingsModel.twoSided
                                           ? qsTrc("notation/pagesettings", "Outer")
                                           : qsTrc("notation/pagesettings", "Right")
                                    edgeKey: "oddRight"
                                    value: pageSettingsModel.oddRightMargin
                                    maxValue: pageSettingsModel.maxHorizontalMargin
                                    navRow: 22
                                    navCol: 1
                                    onEdited: function(v) { pageSettingsModel.oddRightMargin = v }
                                }
                            }

                            // Even page vertical margins option (only relevant in two-sided mode)
                            Column {
                                width: parent.width
                                spacing: 8
                                visible: pageSettingsModel.twoSided

                                AtDivider { orientation: Qt.Horizontal; sideMargin: 0; width: parent.width }

                                AtSwitchRow {
                                    width: parent.width
                                    text: qsTrc("notation/pagesettings", "Match even top & bottom to odd")
                                    font: AtStyle.font(12, Font.Normal)
                                    checked: pageSettingsModel.linkEvenVertical

                                    navigation.panel: inspectorNavPanel
                                    navigation.row: 23
                                    navigation.column: 0
                                    navigation.name: "MatchEvenVerticalSwitch"

                                    onToggled: {
                                        pageSettingsModel.linkEvenVertical = !pageSettingsModel.linkEvenVertical
                                    }
                                }

                                RowLayout {
                                    width: parent.width
                                    spacing: 10
                                    visible: !pageSettingsModel.linkEvenVertical

                                    MarginField {
                                        Layout.fillWidth: true
                                        Layout.preferredWidth: 1
                                        label: qsTrc("notation/pagesettings", "Even top")
                                        edgeKey: "evenTop"
                                        value: pageSettingsModel.evenTopMargin
                                        maxValue: pageSettingsModel.maxVerticalMargin
                                        navRow: 24
                                        navCol: 0
                                        onEdited: function(v) { pageSettingsModel.evenTopMargin = v }
                                    }

                                    MarginField {
                                        Layout.fillWidth: true
                                        Layout.preferredWidth: 1
                                        label: qsTrc("notation/pagesettings", "Even bottom")
                                        edgeKey: "evenBottom"
                                        value: pageSettingsModel.evenBottomMargin
                                        maxValue: pageSettingsModel.maxVerticalMargin
                                        navRow: 24
                                        navCol: 1
                                        onEdited: function(v) { pageSettingsModel.evenBottomMargin = v }
                                    }
                                }
                            }
                        }

                        // ----- 4. Pagination & Live Sync -----
                        InspectorCard {
                            title: qsTrc("notation/pagesettings", "Pagination and preview")

                            Item {
                                width: parent.width
                                height: 30

                                StyledTextLabel {
                                    anchors.left: parent.left
                                    anchors.right: firstPageControl.left
                                    anchors.rightMargin: 10
                                    anchors.verticalCenter: parent.verticalCenter
                                    horizontalAlignment: Text.AlignLeft
                                    text: qsTrc("notation/pagesettings", "First page number")
                                    font: AtStyle.font(13, Font.Normal)
                                    color: AtStyle.text
                                }

                                IncrementalPropertyControl {
                                    id: firstPageControl

                                    anchors.right: parent.right
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: 104
                                    currentValue: pageSettingsModel.firstPageNumber
                                    minValue: -99
                                    maxValue: 999
                                    step: 1
                                    decimals: 0

                                    navigation.panel: inspectorNavPanel
                                    navigation.row: 30
                                    navigation.column: 0
                                    navigation.name: "FirstPageNumber"

                                    onValueEdited: function(newVal) {
                                        pageSettingsModel.firstPageNumber = Math.round(Number(newVal))
                                    }
                                }
                            }

                            AtDivider { orientation: Qt.Horizontal; sideMargin: 0; width: parent.width }

                            AtSwitchRow {
                                width: parent.width
                                text: qsTrc("notation/pagesettings", "Live score preview")
                                checked: pageSettingsModel.liveScoreSync

                                navigation.panel: inspectorNavPanel
                                navigation.row: 31
                                navigation.column: 0
                                navigation.name: "LiveScoreSync"

                                onToggled: {
                                    pageSettingsModel.liveScoreSync = !pageSettingsModel.liveScoreSync
                                }
                            }
                        }
                    }
                }
            }
        }

        // Bottom Floating Liquid Glass Action Capsule
        Item {
            id: footerHost

            anchors.left: parent.left
            anchors.leftMargin: 14
            anchors.right: parent.right
            anchors.rightMargin: 14
            anchors.bottom: parent.bottom
            anchors.bottomMargin: root.footerBottomMargin
            height: root.footerHeight

            AtGlassSurface {
                anchors.fill: parent
                tier: "pill"
                backdrop: backdropLoader.item
                radius: height / 2

                MouseArea {
                    anchors.fill: parent
                    acceptedButtons: Qt.AllButtons
                    onWheel: function(wheel) { wheel.accepted = true }
                }

                // Left secondary actions
                Row {
                    anchors.left: parent.left
                    anchors.leftMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 8

                    AtOutlineButton {
                        pill: true
                        shape: "reset"
                        height: 32
                        enabled: pageSettingsModel.isModified
                        text: qsTrc("notation/pagesettings", "Reset to defaults")

                        navigation.panel: footerNavPanel
                        navigation.column: 0
                        navigation.name: "ResetPageSettings"

                        onClicked: {
                            pageSettingsModel.resetToDefaults()
                        }
                    }

                    AtOutlineButton {
                        pill: true
                        height: 32
                        visible: pageSettingsModel.hasParts
                        enabled: pageSettingsModel.hasParts
                        text: qsTrc("notation/pagesettings", "Apply to all parts (%1)").arg(pageSettingsModel.partsCount)

                        navigation.panel: footerNavPanel
                        navigation.column: 1
                        navigation.name: "ApplyToAllParts"

                        onClicked: {
                            pageSettingsModel.applyToAllParts()
                        }
                    }

                    // Transient applied-to-parts confirmation pill
                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        visible: root.appliedBannerText !== ""
                        height: 24
                        width: appliedLabel.implicitWidth + 16
                        radius: 12
                        color: Utils.colorWithAlpha(AtStyle.success, AtStyle.dark ? 0.22 : 0.14)
                        border.width: 1
                        border.color: Utils.colorWithAlpha(AtStyle.success, 0.45)

                        StyledTextLabel {
                            id: appliedLabel
                            anchors.centerIn: parent
                            text: root.appliedBannerText
                            font: AtStyle.font(11, Font.Medium)
                            color: AtStyle.success
                        }
                    }
                }

                // Right primary Cancel / OK cluster
                Row {
                    anchors.right: parent.right
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 8

                    AtOutlineButton {
                        pill: true
                        height: 32
                        width: Math.max(84, implicitWidth)
                        text: qsTrc("global", "Cancel")

                        navigation.panel: footerNavPanel
                        navigation.column: 2
                        navigation.name: "CancelPageSettings"

                        onClicked: {
                            root.cancelDialog()
                        }
                    }

                    // Vivid Liquid Glass Accent OK Pill
                    Item {
                        id: okPill

                        width: Math.max(92, okLabel.implicitWidth + 32)
                        height: 32

                        NavigationControl {
                            id: okNav
                            name: "OkPageSettings"
                            panel: footerNavPanel
                            row: 0
                            column: 3
                            accessible.role: MUAccessible.Button
                            accessible.name: okLabel.text
                            onTriggered: root.acceptDialog()
                        }

                        Rectangle {
                            anchors.fill: parent
                            radius: height / 2

                            scale: okMouse.pressed && !AtStyle.reduceMotion ? 0.965 : 1.0
                            Behavior on scale {
                                enabled: !AtStyle.reduceMotion
                                NumberAnimation { duration: AtStyle.motionFast; easing.type: Easing.OutCubic }
                            }

                            gradient: Gradient {
                                GradientStop {
                                    position: 0.0
                                    color: okMouse.pressed ? Qt.darker(AtStyle.accentGlassTop, 1.08)
                                                           : (okMouse.containsMouse ? Qt.lighter(AtStyle.accentGlassTop, 1.06)
                                                                                    : AtStyle.accentGlassTop)
                                }
                                GradientStop {
                                    position: 1.0
                                    color: okMouse.pressed ? Qt.darker(AtStyle.accentGlassBottom, 1.08)
                                                           : (okMouse.containsMouse ? Qt.lighter(AtStyle.accentGlassBottom, 1.04)
                                                                                    : AtStyle.accentGlassBottom)
                                }
                            }

                            border.width: AtStyle.highContrastEffective ? 1.5 : 1
                            border.color: AtStyle.highContrastEffective
                                          ? AtStyle.text
                                          : Utils.colorWithAlpha(AtStyle.accent, 0.55)

                            Rectangle {
                                anchors.top: parent.top
                                anchors.topMargin: 1
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.leftMargin: 10
                                anchors.rightMargin: 10
                                height: 1
                                visible: !AtStyle.highContrastEffective
                                color: Qt.rgba(1, 1, 1, 0.36)
                            }

                            NavigationFocusBorder {
                                navigationCtrl: okNav
                                border.color: AtStyle.focusRing
                                border.width: AtStyle.highContrastEffective ? 2.5 : 2
                            }
                        }

                        StyledTextLabel {
                            id: okLabel
                            anchors.centerIn: parent
                            text: qsTrc("global", "OK")
                            font: AtStyle.font(13, Font.DemiBold)
                            color: "#FFFFFF"
                        }

                        MouseArea {
                            id: okMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: {
                                okNav.requestActiveByInteraction()
                                root.acceptDialog()
                            }
                        }
                    }
                }
            }
        }
    }

    // ---------- Reusable non-blurred vibrancy inspector section card ----------

    component InspectorCard: Rectangle {
        id: card

        property string title: ""
        property alias headerTrailing: trailingHost.data
        default property alias bodyData: bodyColumn.data

        width: parent ? parent.width : 0
        height: cardColumn.implicitHeight + 22
        radius: 10
        color: AtStyle.cell
        border.width: 1
        border.color: AtStyle.dividerHairline

        Column {
            id: cardColumn

            x: 12
            y: 10
            width: parent.width - 24
            spacing: 8

            Item {
                width: parent.width
                height: Math.max(20, trailingHost.childrenRect.height)

                StyledTextLabel {
                    anchors.left: parent.left
                    anchors.right: trailingHost.left
                    anchors.rightMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    horizontalAlignment: Text.AlignLeft
                    text: card.title
                    font: AtStyle.font(12, Font.DemiBold)
                    color: AtStyle.text2
                }

                Item {
                    id: trailingHost
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    width: childrenRect.width
                    height: childrenRect.height
                }
            }

            Column {
                id: bodyColumn
                width: parent.width
                spacing: 8
            }
        }
    }

    // ---------- Reusable margin input with bidirectional blueprint hover/focus highlight ----------

    component MarginField: Column {
        id: field

        property string label: ""
        property string edgeKey: ""
        property real value: 0
        property real maxValue: 100
        property int navRow: 0
        property int navCol: 0

        signal edited(real newValue)

        spacing: 4

        readonly property bool isFocused: marginSpin.activeFocus || marginSpin.navigation.active
        readonly property bool isHighlighted: root.isMarginFieldHighlighted(edgeKey)
                                              || fieldHover.hovered
                                              || isFocused

        onIsFocusedChanged: {
            if (isFocused) {
                root.hoveredEdge = field.edgeKey
            } else if (root.hoveredEdge === field.edgeKey && !fieldHover.hovered) {
                root.hoveredEdge = ""
            }
        }

        HoverHandler {
            id: fieldHover
            onHoveredChanged: {
                if (hovered) {
                    root.hoveredEdge = field.edgeKey
                } else if (root.hoveredEdge === field.edgeKey && !field.isFocused) {
                    root.hoveredEdge = ""
                }
            }
        }

        StyledTextLabel {
            width: parent.width
            horizontalAlignment: Text.AlignLeft
            text: field.label
            font: AtStyle.font(11, field.isHighlighted ? Font.DemiBold : Font.Medium)
            color: field.isHighlighted ? AtStyle.ink : AtStyle.text2
        }

        IncrementalPropertyControl {
            id: marginSpin

            width: parent.width
            currentValue: field.value
            minValue: 0
            maxValue: field.maxValue
            step: pageSettingsModel.sizeStep
            decimals: pageSettingsModel.sizeDecimals
            measureUnitsSymbol: pageSettingsModel.unitSuffix

            navigation.panel: inspectorNavPanel
            navigation.row: field.navRow
            navigation.column: field.navCol
            navigation.name: "Margin_" + field.edgeKey
            navigation.accessible.name: field.label

            onValueEdited: function(newVal) {
                field.edited(Number(newVal))
            }
        }
    }
}
