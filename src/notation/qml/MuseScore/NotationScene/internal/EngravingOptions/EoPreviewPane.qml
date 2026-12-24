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

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.NotationScene 1.0
import MuseScore.Atelier 1.0

import "EoMusic.js" as EoMusic
import "EoTitles.js" as EoTitles

//! NOTE: the right live engraving preview stage: elevated crisp white paper sheet with floating
//! glass HUD pills (Guides / Compare / Default / Reset + Zoom) and an opaque Z0 option inspector card below.
Item {
    id: root

    //! NOTE: the EoSession
    required property var session

    //! NOTE: the EngravingOptionsModel
    required property var optionsModel

    //! NOTE: the EngravingOptionsDialogState, which keeps whether the handles are shown
    property var dialogState: null

    property NavigationPanel navigationPanel: null

    property int topInset: 0
    property int bottomInset: 0

    readonly property bool isActivelyScrolling: previewFlickable.moving || previewFlickable.dragging || card.isDragging
    readonly property real scrollPosition: previewFlickable.contentY

    readonly property var option: session.activeOption
    readonly property var section: session.activeSection
    readonly property var page: session.activePage

    readonly property var musicInfo: EoMusic.musicInfoOf(option, section, page)
    readonly property string music: musicInfo.music
    readonly property var musicStyle: EoMusic.musicStyleOf(option, section, page)
    readonly property bool isCurveField: Boolean(option) && option.kind === "curveSet"
                                         && Boolean(option.curvesEnabled) && Boolean(option.activeFieldSid)
    readonly property string effectiveSid: Boolean(option)
                                           ? (Boolean(option.sid) ? option.sid
                                              : (isCurveField ? option.activeFieldSid : ""))
                                           : ""
    readonly property var styleItem: Boolean(effectiveSid) ? optionsModel.item(effectiveSid) : null
    readonly property string valueKind: Boolean(effectiveSid) ? optionsModel.valueKind(effectiveSid) : ""

    //! NOTE: a switch, a distance, an offset or a number changes the picture in a way which can be seen
    readonly property bool isShownByEffect: ["spatium", "real", "int", "bool", "point"].indexOf(valueKind) >= 0

    //! NOTE: true while the preview pane's split handle is being dragged, so zoom stays steady until release
    property bool isResizing: false

    //! NOTE: the zoom of the picture is the scale of the user times the fit of the picture to the paper
    property real userScale: 1.0
    property real frozenFit: 1.0
    readonly property bool isFitFrozen: card.isDragging || root.isResizing

    onIsFitFrozenChanged: {
        if (isFitFrozen) {
            frozenFit = liveFit
        }
    }

    readonly property real liveFit: {
        const innerWidth = card.width - 2 * card.padding
        const naturalWidth = musicInfo.showsPage ? card.naturalPageSize.width : card.naturalSize.width
        if (innerWidth <= 0.0 || naturalWidth <= 0.0) {
            return 1.0
        }
        if (musicInfo.showsPage) {
            return innerWidth / naturalWidth
        }

        //! NOTE: a small detail is shown larger, so that it can be seen: then the picture is scrolled to it
        const detailZoom = card.hasEffect && card.changeDetail > 0
                           ? Math.min(largestDetailZoom, seenDetail / card.changeDetail) : 0
        return Math.max(0.8, Math.min(2.6, innerWidth / naturalWidth), detailZoom)
    }
    readonly property real fit: isFitFrozen ? frozenFit : liveFit
    readonly property real zoom: userScale * fit

    //! NOTE: the zoom at which a detail of one staff space is seen well, and the most a picture is enlarged for one
    readonly property real seenDetail: 1.1
    readonly property real largestDetailZoom: 4.4

    readonly property int sideMargin: 18

    //! NOTE: show music variables which the current example uses; ordinary contexts remain section-scoped
    readonly property var contexts: {
        if (!Boolean(section)) {
            return []
        }

        return section.options.filter(function(candidate) {
            if (candidate.kind !== "context") {
                return false
            }
            return Boolean(candidate.variable)
                   ? musicInfo.variables.indexOf("$" + candidate.variable) >= 0
                   : musicInfo.fromSection
        })
    }

    readonly property real unitsPerShownUnit: EoMusic.unitsPerShownUnit(option)

    //! NOTE: formats a style value (in UI units) into a concise human-readable label for preview/default comparison
    function formatOptionValue(val) {
        if (!Boolean(root.option) || val === undefined || val === null) {
            return ""
        }

        if (root.option.kind === "toggle") {
            return Boolean(val) ? qsTrc("notation/engravingoptions", "On")
                                : qsTrc("notation/engravingoptions", "Off")
        }

        if (root.option.kind === "choice" && Boolean(root.option.choices)) {
            for (var i = 0; i < root.option.choices.length; ++i) {
                if (root.option.choices[i].value === val) {
                    return String(root.option.choices[i].title)
                }
            }
            return ""
        }

        if (root.option.kind === "number" || root.isCurveField) {
            var scalar = val
            if (!root.isCurveField && root.option.axis === "x" && val.x !== undefined) {
                scalar = val.x
            } else if (!root.isCurveField && root.option.axis === "y" && val.y !== undefined) {
                scalar = val.y
            }
            const shown = root.isCurveField ? Number(scalar) : EoMusic.toShown(root.option, scalar)
            if (isNaN(shown)) {
                return ""
            }
            const decimals = root.isCurveField
                             ? root.option.activeFieldDecimals
                             : (root.option.decimals !== undefined ? root.option.decimals : 2)
            const formatted = Number(shown).toFixed(decimals)
            if (!root.isCurveField && root.option.percent) {
                return formatted + " %"
            }
            if (!root.isCurveField && Boolean(root.option.unit) && root.option.unit !== "auto") {
                return formatted + " " + root.option.unit
            }
            return root.optionsModel.isInStaffSpaces(root.effectiveSid)
                   ? formatted + " " + qsTrc("global", "sp")
                   : formatted
        }

        if (root.option.kind === "offset" && val.x !== undefined && val.y !== undefined) {
            const dec = root.option.decimals !== undefined ? root.option.decimals : 2
            const u = (!Boolean(root.option.unit) || root.option.unit === "auto")
                      ? qsTrc("global", "sp") : root.option.unit
            return Number(val.x).toFixed(dec) + ", " + Number(val.y).toFixed(dec) + (Boolean(u) ? (" " + u) : "")
        }

        if (root.option.kind === "scale" && val.width !== undefined && val.height !== undefined) {
            const dec = root.option.decimals !== undefined ? root.option.decimals : 2
            return Number(val.width).toFixed(dec) + "×" + Number(val.height).toFixed(dec)
        }

        return ""
    }

    readonly property string effectiveAxis: Boolean(option) && Boolean(option.axis) ? option.axis : ""
    readonly property string probeValueLabel: card.activeSid === effectiveSid && card.activeAxis === effectiveAxis
                                              ? formatOptionValue(card.activeProbeValue) : ""
    readonly property bool canCompareDefault: card.visible && Boolean(root.styleItem) && !root.styleItem.isDefault
    readonly property string defaultValueLabel: canCompareDefault ? formatOptionValue(root.styleItem.defaultValue) : ""
    readonly property string currentValueLabel: {
        root.optionsModel.revision
        return Boolean(root.styleItem) ? formatOptionValue(root.styleItem.value) : ""
    }

    readonly property bool showsControlPointsFlag: (Boolean(root.option) && Boolean(root.option.showsControlPoints))
                                                   || (Boolean(root.section) && Boolean(root.section.showsControlPoints))
    readonly property bool canShowGuides: (Boolean(card.activeSid) && card.hasEffect) || showsControlPointsFlag

    //! NOTE: what a distance measures on the picture, with the value which the picture shows at the moment
    readonly property string dimensionText: {
        root.optionsModel.revision
        if (!card.hasDimension || !Boolean(root.styleItem)) {
            return ""
        }

        const value = card.shownValue !== undefined ? card.shownValue : root.styleItem.value
        if (value !== undefined && value !== null && value.x !== undefined && value.y !== undefined) {
            const decimals = root.option.decimals !== undefined ? root.option.decimals : 2
            const coordinate = Number(card.isDimensionHorizontal ? value.x : value.y)
            return coordinate.toFixed(decimals) + " " + qsTrc("global", "sp")
        }
        return formatOptionValue(value)
    }

    //! NOTE: an option which was just chosen shows what it does, once
    property bool isDemonstrationDue: false

    function announceOption() {
        card.clearCompareToggles()
        demonstrationTimer.stop()
        isDemonstrationDue = Boolean(effectiveSid)
        demonstrateWhenReady()
    }

    function demonstrateWhenReady() {
        if (isDemonstrationDue && card.hasEffect) {
            isDemonstrationDue = false
            demonstrationTimer.restart()
        }
    }

    Timer {
        id: demonstrationTimer
        interval: 300
        onTriggered: card.demonstrate()
    }

    Connections {
        target: root.optionsModel

        //! NOTE: whoever changes a value looks at the result, not at a demonstration
        function onRevisionChanged() {
            root.isDemonstrationDue = false
            demonstrationTimer.stop()
        }
    }

    onPageChanged: {
        userScale = 1.0
        announceOption()
    }

    onOptionChanged: announceOption()

    onEffectiveSidChanged: announceOption()

    StyledFlickable {
        id: previewFlickable

        anchors.fill: parent

        contentWidth: width
        contentHeight: column.y + column.height + root.bottomInset + 24

        Column {
            id: column

            x: root.sideMargin
            y: root.topInset + 10
            width: Math.max(0, parent.width - 2 * root.sideMargin)

            spacing: 12

            // ----- elevated live preview sheet with floating glass HUD pills -----

            EoPreviewCard {
                id: card

                width: parent.width
                height: Math.min(Math.max(210, implicitHeight), Math.max(260, Math.round(root.height * 0.56)))

                elevated: true
                showHud: true

                visible: Boolean(root.music)
                         && !(Boolean(root.option)
                              && (Boolean(root.option.playbackOnly) || Boolean(root.option.noPreviewReason)))

                music: root.music
                systemWidth: root.musicInfo.systemWidth
                showsPage: root.musicInfo.showsPage
                overrides: root.musicStyle
                sessionOverrides: root.optionsModel.pendingOverrides
                zoom: root.zoom

                activeSid: root.effectiveSid
                activeAxis: root.effectiveAxis
                probeValue: EoMusic.probeValueOf(root.option, root.styleItem)
                isDraggable: (Boolean(root.option) && root.option.enabled && root.option.kind === "number")
                             || root.isCurveField
                showsHandles: Boolean(root.dialogState) && root.dialogState.showsHandles
                showsControlPoints: Boolean(root.dialogState) && root.dialogState.showsHandles && root.showsControlPointsFlag
                showingDefault: card.defaultHeld
                showsDimension: Boolean(root.option) && root.option.showsDimension !== false
                dimensionText: root.dimensionText

                onHasEffectChanged: root.demonstrateWhenReady()

                userScale: root.userScale
                canShowGuides: root.canShowGuides
                canCompareDefault: root.canCompareDefault
                navigationPanel: root.navigationPanel

                guidesToolTip: root.showsControlPointsFlag
                               ? qsTrc("notation/engravingoptions", "Show control points & guides")
                               : (card.hasHandle
                                  ? qsTrc("notation/engravingoptions", "Show guides & handle")
                                  : qsTrc("notation/engravingoptions", "Show change guides"))
                compareToolTip: Boolean(root.probeValueLabel)
                                ? qsTrc("notation/engravingoptions", "Hold to preview: %1").arg(root.probeValueLabel)
                                : qsTrc("notation/engravingoptions", "Hold to preview change")
                defaultToolTip: Boolean(root.defaultValueLabel)
                                ? qsTrc("notation/engravingoptions", "Hold for default: %1").arg(root.defaultValueLabel)
                                : qsTrc("notation/engravingoptions", "Hold to compare default")

                dragMinimum: root.isCurveField
                             ? root.option.activeFieldMin
                             : (Boolean(root.option) && root.option.min !== undefined
                                ? root.option.min * root.unitsPerShownUnit : -1e9)
                dragMaximum: root.isCurveField
                             ? root.option.activeFieldMax
                             : (Boolean(root.option) && root.option.max !== undefined
                                ? root.option.max * root.unitsPerShownUnit : 1e9)
                dragStep: root.isCurveField
                          ? root.option.activeFieldStep
                          : (Boolean(root.option) && root.option.step !== undefined
                             ? root.option.step * root.unitsPerShownUnit : 0.01)

                dragReadoutText: isDragging ? root.formatOptionValue(dragValue) : ""
                comparePillText: {
                    if (card.defaultHeld) {
                        return Boolean(root.defaultValueLabel)
                               ? qsTrc("notation/engravingoptions", "Default: %1").arg(root.defaultValueLabel)
                               : qsTrc("notation/engravingoptions", "Default")
                    }
                    if (card.isShowingChange && !card.hasDimension && Boolean(root.probeValueLabel)) {
                        return root.currentValueLabel + " → " + root.probeValueLabel
                    }
                    return ""
                }
                comparePillAccent: !card.defaultHeld

                onIsDraggingChanged: {
                    root.session.dragValue = isDragging ? dragValue : null
                    root.session.dragSid = isDragging ? root.effectiveSid : ""
                }

                onDragValueChanged: {
                    if (isDragging) {
                        root.session.dragValue = dragValue
                    }
                }

                onValueDropped: function(value) {
                    if (root.isCurveField && Boolean(root.option.applyFieldValue)) {
                        root.option.applyFieldValue(root.effectiveSid, value, root.optionsModel)
                    } else if (Boolean(root.styleItem)) {
                        root.styleItem.value = value
                    }
                }

                onWheelZoomRequested: function(stepDelta) {
                    root.userScale = Math.max(0.5, Math.min(3.0, Math.round((root.userScale + stepDelta) * 100) / 100))
                }
                onZoomInRequested: {
                    root.userScale = Math.min(3.0, root.userScale + 0.25)
                }
                onZoomOutRequested: {
                    root.userScale = Math.max(0.5, root.userScale - 0.25)
                }
                onZoomResetRequested: {
                    root.userScale = 1.0
                }
                onToggleGuidesRequested: {
                    if (Boolean(root.dialogState)) {
                        root.dialogState.showsHandles = !root.dialogState.showsHandles
                    }
                }
                onResetOptionRequested: {
                    if (Boolean(root.effectiveSid)) {
                        root.optionsModel.resetValues([root.effectiveSid])
                    }
                }
            }

            // ----- paused live-sync status banner -----

            Rectangle {
                width: parent.width
                height: pausedSyncLabel.implicitHeight + 16
                visible: !root.optionsModel.liveScoreSync && root.optionsModel.pendingChangesCount > 0

                radius: 10
                color: Utils.colorWithAlpha(AtStyle.warning, AtStyle.dark ? 0.16 : 0.12)
                border.width: 1
                border.color: Utils.colorWithAlpha(AtStyle.warning, AtStyle.dark ? 0.36 : 0.28)

                StyledTextLabel {
                    id: pausedSyncLabel

                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.margins: 10

                    horizontalAlignment: Text.AlignLeft
                    wrapMode: Text.WordWrap

                    text: qsTrc("notation/engravingoptions",
                                "Live score sync is paused — preview shows buffered edits until applied or OK.")
                    font: AtStyle.font(12)
                    color: AtStyle.text
                }
            }

            // ----- non-visual / playback-only notice -----

            Rectangle {
                width: parent.width
                height: noPreviewLabel.implicitHeight + 28

                visible: !card.visible && Boolean(root.option)
                radius: 12
                color: AtStyle.cardSurface
                border.width: 1
                border.color: AtStyle.cardBorder

                StyledTextLabel {
                    id: noPreviewLabel

                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.margins: 14

                    horizontalAlignment: Text.AlignLeft
                    wrapMode: Text.WordWrap

                    text: Boolean(root.option) && Boolean(root.option.noPreviewReason)
                          ? root.option.noPreviewReason
                          : (Boolean(root.option) && Boolean(root.option.playbackOnly)
                             ? qsTrc("notation/engravingoptions",
                                     "Playback option — affects audio playback only and does not change score engraving.")
                             : qsTrc("notation/engravingoptions", "No live preview is available for this option."))
                    font: AtStyle.font(12)
                    color: AtStyle.text2
                }
            }

            // ----- opaque Z0 active-option inspector & preview context card -----

            Rectangle {
                id: inspectorCard

                width: parent.width
                height: inspectorColumn.implicitHeight + 24
                visible: Boolean(root.option)

                radius: 12
                color: AtStyle.cardSurface
                border.width: 1
                border.color: AtStyle.cardBorder

                Column {
                    id: inspectorColumn

                    x: 14
                    y: 12
                    width: parent.width - 28
                    spacing: 8

                    Item {
                        width: parent.width
                        height: Math.max(optionTitleLabel.implicitHeight, currentValBadge.visible ? currentValBadge.height : 0)

                        Row {
                            anchors.left: parent.left
                            anchors.right: currentValBadge.visible ? currentValBadge.left : parent.right
                            anchors.rightMargin: currentValBadge.visible ? 8 : 0
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 6

                            Rectangle {
                                anchors.verticalCenter: parent.verticalCenter
                                width: 6
                                height: 6
                                radius: 3
                                visible: root.canCompareDefault
                                color: AtStyle.accent
                            }

                            StyledTextLabel {
                                id: optionTitleLabel

                                width: parent.width - (root.canCompareDefault ? 12 : 0)
                                horizontalAlignment: Text.AlignLeft
                                wrapMode: Text.WordWrap

                                text: root.isCurveField && Boolean(root.option.activeFieldTitle)
                                      ? root.option.activeFieldTitle
                                      : (Boolean(root.option) ? EoTitles.plain(root.option.fullTitle) : "")
                                font: AtStyle.font(13, Font.DemiBold)
                                color: AtStyle.text
                            }
                        }

                        Rectangle {
                            id: currentValBadge

                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            visible: Boolean(root.currentValueLabel)
                            width: currentValText.implicitWidth + 12
                            height: 20
                            radius: 6
                            color: root.canCompareDefault ? AtStyle.soft : AtStyle.controlNormal

                            StyledTextLabel {
                                id: currentValText
                                anchors.centerIn: parent
                                text: root.currentValueLabel
                                font: AtStyle.tabularFont(11, Font.DemiBold)
                                color: root.canCompareDefault ? AtStyle.ink : AtStyle.text2
                            }
                        }
                    }

                    StyledTextLabel {
                        width: parent.width
                        horizontalAlignment: Text.AlignLeft
                        wrapMode: Text.WordWrap

                        //! NOTE: the row of an option has its hint already; a cell of a grid shows it only here
                        visible: Boolean(root.option) && Boolean(root.option.hint) && Boolean(root.option.grid)
                        text: Boolean(root.option) ? root.option.hint : ""
                        font: AtStyle.font(12)
                        color: AtStyle.text2
                    }

                    StyledTextLabel {
                        width: parent.width
                        horizontalAlignment: Text.AlignLeft
                        wrapMode: Text.WordWrap

                        visible: card.visible && card.isValid && root.isShownByEffect && !card.hasEffect
                        text: qsTrc("notation/engravingoptions", "This music does not show the option.")
                        font: AtStyle.font(12)
                        color: AtStyle.text3
                    }

                    AtDivider {
                        width: parent.width
                        orientation: Qt.Horizontal
                        sideMargin: 0
                        visible: root.contexts.length > 0
                    }

                    // ----- preview situation contexts -----

                    Flow {
                        width: parent.width
                        spacing: 12
                        visible: root.contexts.length > 0

                        Repeater {
                            model: root.contexts

                            delegate: Column {
                                readonly property var contextChoices: modelData.choices
                                readonly property int contextSegmentWidth: EoMusic.segmentWidthFor(contextChoices)
                                readonly property int segmentedWidth: contextChoices.length > 0
                                                                      ? contextChoices.length * (contextSegmentWidth + 2) + 2
                                                                      : 0
                                readonly property bool asDropdown: contextChoices.length > 3
                                                                   || segmentedWidth > inspectorColumn.width

                                width: asDropdown
                                       ? Math.min(280, inspectorColumn.width)
                                       : Math.min(inspectorColumn.width, Math.max(150, segmentedWidth))
                                spacing: 6

                                StyledTextLabel {
                                    width: parent.width
                                    horizontalAlignment: Text.AlignLeft
                                    wrapMode: Text.WordWrap

                                    text: modelData.title
                                    font: AtStyle.font(12, Font.Medium)
                                    color: AtStyle.text2
                                }

                                AtSegmented {
                                    visible: !parent.asDropdown

                                    model: modelData.choices
                                    currentValue: modelData.value
                                    segmentWidth: parent.contextSegmentWidth

                                    navigationPanel: root.navigationPanel
                                    navigationRow: 90000100 + index * 10
                                    navigationOrderStart: 1
                                    navigationNamePrefix: "Context_" + index

                                    onActivated: function(value) {
                                        modelData.value = value
                                    }
                                }

                                StyledDropdown {
                                    visible: parent.asDropdown
                                    width: parent.width

                                    model: modelData.choices
                                    textRole: "title"
                                    valueRole: "value"

                                    currentIndex: {
                                        for (var i = 0; i < modelData.choices.length; ++i) {
                                            if (modelData.choices[i].value === modelData.value) {
                                                return i
                                            }
                                        }
                                        return -1
                                    }

                                    navigation.panel: root.navigationPanel
                                    navigation.row: 90000100 + index * 10
                                    navigation.column: 1
                                    navigation.name: "Context_" + index

                                    onActivated: function(index, value) {
                                        modelData.value = value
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
