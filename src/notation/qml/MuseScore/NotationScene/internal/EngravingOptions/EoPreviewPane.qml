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

//! NOTE: the column beside the options of a page: the picture of the music which the option being edited shows,
//! with what the option changes marked and a handle to drag its value, the situations which the picture can show,
//! and what the option is. The option is the one under the pointer or with the focus (see EoSession)
Item {
    id: root

    //! NOTE: the EoSession
    required property var session

    //! NOTE: the EngravingOptionsModel
    required property var optionsModel

    //! NOTE: the EngravingOptionsDialogState, which keeps whether the handles are shown
    property var dialogState: null

    property NavigationPanel navigationPanel: null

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
    //! (so that 100 % always fills the room inside it). Music is not made smaller than readable nor larger than
    //! sensible; of pages, one fits the width of the paper whatever its size (the others are scrolled to)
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
        return Math.max(0.8, Math.min(2.6, innerWidth / naturalWidth))
    }
    readonly property real fit: isFitFrozen ? frozenFit : liveFit
    readonly property real zoom: userScale * fit

    readonly property int sideMargin: 20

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

    //! NOTE: an option shown in other units than it is stored in (a percentage, quarter spaces)
    //! is dragged in the units of the style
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

    onPageChanged: {
        userScale = 1.0
        compareButton.keyToggled = false
        defaultCompareButton.keyToggled = false
    }

    onOptionChanged: {
        compareButton.keyToggled = false
        defaultCompareButton.keyToggled = false
    }

    onEffectiveSidChanged: {
        compareButton.keyToggled = false
        defaultCompareButton.keyToggled = false
    }

    Rectangle {
        anchors.left: parent.left
        width: 1
        height: parent.height

        color: AtStyle.stroke
    }

    StyledFlickable {
        anchors.fill: parent
        anchors.leftMargin: 1

        contentWidth: width
        contentHeight: column.y + column.height + 24

        Column {
            id: column

            x: root.sideMargin
            y: 16
            width: parent.width - 2 * root.sideMargin

            spacing: 12

            // ----- the picture -----

            EoPreviewCard {
                id: card

                width: parent.width
                height: Math.min(Math.max(190, implicitHeight), Math.max(240, Math.round(root.height * 0.56)))

                visible: Boolean(root.music)
                         && !(Boolean(root.option)
                              && (Boolean(root.option.playbackOnly) || Boolean(root.option.noPreviewReason)))

                music: root.music
                systemWidth: root.musicInfo.systemWidth
                showsPage: root.musicInfo.showsPage
                overrides: root.musicStyle
                zoom: root.zoom

                activeSid: root.effectiveSid
                activeAxis: root.effectiveAxis
                probeValue: EoMusic.probeValueOf(root.option, root.styleItem)
                isDraggable: (Boolean(root.option) && root.option.enabled && root.option.kind === "number")
                             || root.isCurveField
                showsHandles: root.dialogState.showsHandles
                showsControlPoints: root.dialogState.showsHandles
                                    && ((Boolean(root.option) && Boolean(root.option.showsControlPoints))
                                        || (Boolean(root.section) && Boolean(root.section.showsControlPoints)))
                showingProbed: compareButton.held
                showingDefault: defaultCompareButton.held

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
                    if (defaultCompareButton.held) {
                        return Boolean(root.defaultValueLabel)
                               ? qsTrc("notation/engravingoptions", "Default: %1").arg(root.defaultValueLabel)
                               : qsTrc("notation/engravingoptions", "Default")
                    }
                    if (compareButton.held) {
                        return Boolean(root.probeValueLabel)
                               ? qsTrc("notation/engravingoptions", "Preview: %1").arg(root.probeValueLabel)
                               : qsTrc("notation/engravingoptions", "Preview")
                    }
                    return ""
                }
                comparePillAccent: !defaultCompareButton.held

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
            }

            // ----- non-visual / playback-only notice -----

            Rectangle {
                width: parent.width
                height: noPreviewLabel.implicitHeight + 32

                visible: !card.visible && Boolean(root.option)
                radius: 8
                color: AtStyle.cell
                border.width: 1
                border.color: AtStyle.stroke

                StyledTextLabel {
                    id: noPreviewLabel

                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.margins: 16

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

            // ----- guides / handles and zoom -----

            Item {
                width: parent.width
                height: Math.max(28, handlesRow.visible ? handlesRow.implicitHeight : 0, zoomRow.implicitHeight)

                visible: card.visible

                Row {
                    id: handlesRow

                    anchors.left: parent.left
                    anchors.right: zoomRow.left
                    anchors.rightMargin: 8
                    anchors.verticalCenter: parent.verticalCenter

                    visible: (Boolean(card.activeSid) && card.hasEffect)
                             || (Boolean(root.option) && Boolean(root.option.showsControlPoints))
                             || (Boolean(root.section) && Boolean(root.section.showsControlPoints))
                    spacing: 8

                    AtSwitch {
                        id: handlesSwitch

                        anchors.verticalCenter: parent.verticalCenter

                        checked: root.dialogState.showsHandles

                        navigation.panel: root.navigationPanel
                        navigation.row: 90000000
                        navigation.column: 1
                        navigation.name: "ShowHandles"
                        navigation.accessible.name: handlesLabel.text

                        onToggled: {
                            root.dialogState.showsHandles = !root.dialogState.showsHandles
                        }
                    }

                    StyledTextLabel {
                        id: handlesLabel

                        width: Math.max(0, handlesRow.width - handlesSwitch.width - handlesRow.spacing)
                        anchors.verticalCenter: parent.verticalCenter
                        horizontalAlignment: Text.AlignLeft
                        wrapMode: Text.WordWrap

                        text: (Boolean(root.option) && Boolean(root.option.showsControlPoints))
                              || (Boolean(root.section) && Boolean(root.section.showsControlPoints))
                              ? qsTrc("notation/engravingoptions", "Show control points & guides")
                              : (card.hasHandle
                                 ? qsTrc("notation/engravingoptions", "Show guides & handle")
                                 : qsTrc("notation/engravingoptions", "Show change guides"))
                        font: AtStyle.font(12)
                        color: AtStyle.text2
                    }
                }

                Row {
                    id: zoomRow

                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter

                    spacing: 2

                    AtToolButton {
                        width: 24
                        height: 24

                        shape: "minus"
                        enabled: root.userScale > 0.5

                        toolTipTitle: qsTrc("notation", "Zoom out")

                        navigation.panel: root.navigationPanel
                        navigation.row: 90000000
                        navigation.column: 2
                        navigation.name: "PreviewZoomOut"

                        onClicked: {
                            root.userScale = Math.max(0.5, root.userScale - 0.25)
                        }
                    }

                    AtToolButton {
                        height: 24
                        width: 52

                        text: Math.round(root.userScale * 100) + " %"
                        textFont: AtStyle.font(11.5)
                        contentColor: AtStyle.text2
                        toolTipTitle: qsTrc("notation/engravingoptions", "Reset zoom")

                        navigation.panel: root.navigationPanel
                        navigation.row: 90000000
                        navigation.column: 3
                        navigation.name: "PreviewZoomReset"

                        onClicked: {
                            root.userScale = 1.0
                        }
                    }

                    AtToolButton {
                        width: 24
                        height: 24

                        shape: "plus"
                        enabled: root.userScale < 3.0

                        toolTipTitle: qsTrc("notation", "Zoom in")

                        navigation.panel: root.navigationPanel
                        navigation.row: 90000000
                        navigation.column: 4
                        navigation.name: "PreviewZoomIn"

                        onClicked: {
                            root.userScale = Math.min(3.0, root.userScale + 0.25)
                        }
                    }
                }
            }

            StyledTextLabel {
                width: parent.width
                horizontalAlignment: Text.AlignLeft
                wrapMode: Text.WordWrap

                visible: card.visible && card.hasHandle && root.dialogState.showsHandles
                text: qsTrc("notation/engravingoptions", "Drag the blue handle on the preview to adjust.")
                font: AtStyle.font(11.5)
                color: AtStyle.text3
            }

            // ----- before / after and default comparison -----

            Flow {
                width: parent.width
                spacing: 8
                visible: (card.visible && card.hasEffect) || root.canCompareDefault

                AtOutlineButton {
                    id: compareButton

                    property bool keyToggled: false
                    readonly property bool held: (mouseArea.pressed || keyToggled) && enabled

                    height: 26
                    visible: card.visible && card.hasEffect
                    enabled: visible && !card.isDragging
                    checked: held
                    isClickOnKeyNavTriggered: false

                    text: Boolean(root.probeValueLabel)
                          ? qsTrc("notation/engravingoptions", "Hold to preview: %1").arg(root.probeValueLabel)
                          : qsTrc("notation/engravingoptions", "Hold to preview change")
                    textFont: AtStyle.font(12, Font.Medium)

                    navigation.panel: root.navigationPanel
                    navigation.row: 90000050
                    navigation.column: 1
                    navigation.name: "PreviewCompare"

                    navigation.onTriggered: {
                        keyToggled = !keyToggled
                    }

                    navigation.onActiveChanged: {
                        if (!navigation.active) {
                            keyToggled = false
                        }
                    }

                    onVisibleChanged: {
                        if (!visible) {
                            keyToggled = false
                        }
                    }
                }

                AtOutlineButton {
                    id: defaultCompareButton

                    property bool keyToggled: false
                    readonly property bool held: (mouseArea.pressed || keyToggled) && enabled

                    height: 26
                    visible: root.canCompareDefault
                    enabled: visible && !card.isDragging
                    checked: held
                    isClickOnKeyNavTriggered: false

                    text: Boolean(root.defaultValueLabel)
                          ? qsTrc("notation/engravingoptions", "Hold for default: %1").arg(root.defaultValueLabel)
                          : qsTrc("notation/engravingoptions", "Hold to compare default")
                    textFont: AtStyle.font(12, Font.Medium)

                    navigation.panel: root.navigationPanel
                    navigation.row: 90000050
                    navigation.column: 2
                    navigation.name: "PreviewCompareDefault"

                    navigation.onTriggered: {
                        keyToggled = !keyToggled
                    }

                    navigation.onActiveChanged: {
                        if (!navigation.active) {
                            keyToggled = false
                        }
                    }

                    onVisibleChanged: {
                        if (!visible) {
                            keyToggled = false
                        }
                    }
                }
            }

            // ----- the situations the picture can show -----

            Flow {
                width: column.width
                spacing: 12
                visible: root.contexts.length > 0

                Repeater {
                    model: root.contexts

                    delegate: Column {
                        readonly property var contextChoices: modelData.choices
                        readonly property int contextSegmentWidth: EoMusic.segmentWidthFor(contextChoices)
                        //! NOTE: matches AtSegmented.implicitWidth (outer 4 px margin + 2 px spacing between segments)
                        readonly property int segmentedWidth: contextChoices.length > 0
                                                              ? contextChoices.length * (contextSegmentWidth + 2) + 2
                                                              : 0
                        //! NOTE: a segmented control shows the situations when they fit; more than three
                        //! or ones which do not fit are a dropdown
                        readonly property bool asDropdown: contextChoices.length > 3 || segmentedWidth > column.width

                        width: asDropdown
                               ? Math.min(280, column.width)
                               : Math.min(column.width, Math.max(150, segmentedWidth))
                        spacing: 6

                        StyledTextLabel {
                            width: parent.width
                            horizontalAlignment: Text.AlignLeft
                            wrapMode: Text.WordWrap

                            text: modelData.title
                            font: AtStyle.font(12)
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

            // ----- the option -----

            Column {
                width: parent.width
                spacing: 4

                visible: Boolean(root.option)

                StyledTextLabel {
                    width: parent.width
                    horizontalAlignment: Text.AlignLeft
                    wrapMode: Text.WordWrap

                    text: root.isCurveField && Boolean(root.option.activeFieldTitle)
                          ? root.option.activeFieldTitle
                          : (Boolean(root.option) ? EoTitles.plain(root.option.fullTitle) : "")
                    font: AtStyle.font(13, Font.Medium)
                }

                StyledTextLabel {
                    width: parent.width
                    horizontalAlignment: Text.AlignLeft
                    wrapMode: Text.WordWrap

                    visible: Boolean(root.option) && Boolean(root.option.hint)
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
            }
        }
    }
}
