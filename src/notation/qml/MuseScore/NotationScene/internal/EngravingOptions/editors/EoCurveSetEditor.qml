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

import ".."
import "../EoMusic.js" as EoMusic

//! NOTE: editor for EoCurveSet: side-by-side tie diagrams sharing one scale, their span / height / control-distance
//! fields (dimmed with formula values while reference spans are off), a session-only proportion-lock switch, and a
//! real preview with control points shown underneath
Column {
    id: root

    required property var option
    required property var optionsModel

    property var session: null

    property NavigationPanel navigationPanel: null
    property int navigationRow: 0
    property int navigationColumn: 1
    property bool compact: false

    property var musicInfo: null
    property var musicStyle: ({})

    readonly property var curves: Boolean(option) && Boolean(option.curves) ? option.curves : []
    readonly property bool curvesEnabled: Boolean(option) && Boolean(option.curvesEnabled)
    readonly property int columnSpacing: 12
    readonly property real diagramHeight: 76
    readonly property real columnWidth: curves.length > 0
                                        ? Math.max(100, (width - (curves.length - 1) * columnSpacing) / curves.length)
                                        : width

    //! NOTE: reads a numeric style value, using the live preview drag value while that sid is dragged
    function styleNumber(sid, fallback) {
        if (Boolean(root.session) && root.session.dragSid === sid && root.session.dragValue !== null) {
            return Number(root.session.dragValue)
        }
        var rev = optionsModel.revision
        var item = optionsModel.item(sid)
        return Boolean(item) && item.value !== undefined ? Number(item.value) : fallback
    }

    readonly property real minShoulderHeight: styleNumber("tieMinShoulderHeight", 0.3)
    readonly property real maxShoulderHeight: Math.max(minShoulderHeight, styleNumber("tieMaxShoulderHeight", 2.0))

    function activateField(curveIndex, curveTitle, fieldLabel, sid, minVal, maxVal, stepVal, decimalsVal) {
        if (!root.curvesEnabled || !Boolean(root.option)) {
            return
        }
        if (Boolean(root.session) && Boolean(root.session.dragSid)) {
            return
        }

        root.option.activeFieldSid = sid
        root.option.activeFieldTitle = curveTitle + " — " + fieldLabel
        root.option.activeFieldMin = minVal
        root.option.activeFieldMax = maxVal
        root.option.activeFieldStep = stepVal
        root.option.activeFieldDecimals = decimalsVal

        if (Boolean(root.option.previewContext) && curveIndex >= 0
            && curveIndex < root.option.previewContext.choices.length) {
            root.option.previewContext.value = root.option.previewContext.choices[curveIndex].value
        }
    }

    function formulaHeight(spanSp) {
        var minH = root.minShoulderHeight
        var maxH = root.maxShoulderHeight
        var factor = styleNumber("tieShoulderHeightFactor", 0.3)
        var refLen = styleNumber("tieShoulderHeightReferenceLength", 1.0)
        var h = minH + factor * Math.sqrt(Math.abs(spanSp - refLen))
        return Math.max(minH, Math.min(maxH, h))
    }

    function formulaDistance(spanSp) {
        var widthRatio = styleNumber("tieShoulderWidth", 0.6)
        return Math.max(0.0, Math.min(spanSp, spanSp * widthRatio))
    }

    function curveValues(curve) {
        var span = Math.max(0.1, styleNumber(curve.spanSid, 2.0))
        if (!curvesEnabled) {
            return {
                span: span,
                height: formulaHeight(span),
                distance: formulaDistance(span)
            }
        }

        var minH = root.minShoulderHeight
        var maxH = root.maxShoulderHeight
        var h = Math.max(minH, Math.min(maxH, styleNumber(curve.heightSid, 0.6)))
        var d = Math.max(0.0, Math.min(span, styleNumber(curve.distanceSid, 1.2)))
        return { span: span, height: h, distance: d }
    }

    //! NOTE: shared staff-space scale so short, medium and long diagrams are directly comparable
    readonly property real sharedPixelsPerSp: {
        optionsModel.revision
        Boolean(root.session) && root.session.dragValue
        var maxSpan = 2.0
        var maxHeight = 0.8
        for (var i = 0; i < curves.length; ++i) {
            var m = curveValues(curves[i])
            maxSpan = Math.max(maxSpan, m.span)
            maxHeight = Math.max(maxHeight, m.height)
        }
        var availW = Math.max(40, columnWidth - 24)
        var availH = Math.max(30, diagramHeight - 24)
        return Math.min(availW / maxSpan, availH / (maxHeight + 0.35))
    }

    //! NOTE: matches SlurTieLayout::computeMidThickness so the diagram reflects real tie thickness
    function midThicknessSp(spanSp) {
        var endW = styleNumber("tieEndWidth", 0.05)
        var midW = styleNumber("tieMidWidth", 0.21)
        var minLen = styleNumber("minTieLength", 1.0)
        var shortLimit = styleNumber("slurTieShortLengthLimit", 4.0)
        var shortMidW = styleNumber("slurTieShortMidWidth", 0.15)
        var normalT = Math.max(0.0, midW - endW)
        var minT = Math.max(0.0, shortMidW - endW)
        if (spanSp > shortLimit || minLen >= shortLimit) {
            return normalT
        }
        var t = (spanSp - minLen) / (shortLimit - minLen)
        return Math.max(0.0, Math.min(normalT, minT + t * (normalT - minT)))
    }

    function endNormal(fx, fy, tx, ty) {
        var dx = tx - fx
        var dy = ty - fy
        var len = Math.hypot(dx, dy)
        if (len < 1e-6) {
            return { x: 0, y: -1 }
        }
        var nx = dy / len
        var ny = -dx / len
        if (ny > 0) {
            nx = -nx
            ny = -ny
        }
        return { x: nx, y: ny }
    }

    function appendRoundCap(ctx, fx, fy, tx, ty, ox, oy) {
        var cx = 0.5 * (fx + tx)
        var cy = 0.5 * (fy + ty)
        var rx = fx - cx
        var ry = fy - cy
        var radius = Math.hypot(rx, ry)
        if (radius < 1e-6) {
            ctx.lineTo(tx, ty)
            return
        }
        var rux = rx / radius
        var ruy = ry / radius
        var proj = ox * rux + oy * ruy
        var outX = ox - rux * proj
        var outY = oy - ruy * proj
        var outLen = Math.hypot(outX, outY)
        if (outLen < 1e-6) {
            ctx.lineTo(tx, ty)
            return
        }
        var k = 0.5522847498
        var vx = (outX / outLen) * radius
        var vy = (outY / outLen) * radius
        var ax = cx + vx
        var ay = cy + vy
        ctx.bezierCurveTo(fx + vx * k, fy + vy * k, ax + rx * k, ay + ry * k, ax, ay)
        ctx.bezierCurveTo(ax - rx * k, ay - ry * k, tx + vx * k, ty + vy * k, tx, ty)
    }

    spacing: 12

    // ----- side-by-side reference curve diagrams and fields -----

    Row {
        id: curveColumns

        width: parent.width
        spacing: root.columnSpacing

        enabled: root.curvesEnabled
        opacity: root.curvesEnabled ? 1.0 : 0.55

        Repeater {
            model: root.curves

            delegate: Column {
                id: curveColumn

                readonly property var curve: modelData
                readonly property int curveIndex: index
                readonly property var values: {
                    root.optionsModel.revision
                    root.curvesEnabled
                    Boolean(root.session) && root.session.dragValue
                    return root.curveValues(curve)
                }

                readonly property bool isActiveCurve: root.curvesEnabled && Boolean(root.option)
                                                      && (root.option.activeFieldSid === curve.spanSid
                                                          || root.option.activeFieldSid === curve.heightSid
                                                          || root.option.activeFieldSid === curve.distanceSid)

                width: root.columnWidth
                spacing: 6

                StyledTextLabel {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter

                    text: curveColumn.curve.title
                    font: AtStyle.font(12, curveColumn.isActiveCurve ? Font.DemiBold : Font.Medium)
                    color: curveColumn.isActiveCurve ? AtStyle.ink : AtStyle.text
                }

                Rectangle {
                    width: parent.width
                    height: root.diagramHeight

                    radius: AtStyle.controlRadius
                    color: "#FFFFFF"
                    border.width: curveColumn.isActiveCurve ? 2 : 1
                    border.color: curveColumn.isActiveCurve ? AtStyle.accent : AtStyle.cardBorder

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: root.curvesEnabled ? Qt.PointingHandCursor : Qt.ArrowCursor

                        onClicked: {
                            root.activateField(curveColumn.curveIndex, curveColumn.curve.title,
                                               qsTrc("notation/engravingoptions", "Control-point height"),
                                               curveColumn.curve.heightSid, heightControl.minValue,
                                               heightControl.maxValue, heightControl.step, heightControl.decimals)
                        }
                    }

                    Canvas {
                        id: diagram

                        anchors.fill: parent
                        anchors.margins: 1
                        antialiasing: true

                        readonly property real rev: root.optionsModel.revision
                        readonly property var liveDrag: Boolean(root.session) ? root.session.dragValue : null
                        readonly property real scalePx: root.sharedPixelsPerSp
                        readonly property bool activeCurves: root.curvesEnabled
                        readonly property color accent: AtStyle.accent

                        onRevChanged: requestPaint()
                        onLiveDragChanged: requestPaint()
                        onScalePxChanged: requestPaint()
                        onActiveCurvesChanged: requestPaint()
                        onAccentChanged: requestPaint()
                        onWidthChanged: requestPaint()
                        onHeightChanged: requestPaint()

                        onPaint: {
                            var ctx = getContext("2d")
                            ctx.clearRect(0, 0, width, height)

                            var v = root.curveValues(curveColumn.curve)
                            var px = root.sharedPixelsPerSp
                            if (px <= 0 || width <= 4 || height <= 4) {
                                return
                            }

                            var spanPx = v.span * px
                            var heightPx = v.height * px
                            var distPx = v.distance * px

                            var cx = width * 0.5
                            var baseY = height - 13
                            var p0x = cx - spanPx * 0.5
                            var p0y = baseY
                            var p3x = cx + spanPx * 0.5
                            var p3y = baseY
                            var p1x = cx - distPx * 0.5
                            var p1y = baseY - heightPx
                            var p2x = cx + distPx * 0.5
                            var p2y = baseY - heightPx

                            var endHalfW = Math.max(0.35, 0.5 * root.styleNumber("tieEndWidth", 0.05) * px)
                            var midThick = root.midThicknessSp(v.span) * px
                            var widened = midThick + endHalfW
                            var isRound = Math.round(root.styleNumber("tieEndStyle", 0)) === 1

                            var nStart = root.endNormal(p0x, p0y, p1x, p1y)
                            var nEnd = root.endNormal(p2x, p2y, p3x, p3y)
                            var sOffX = nStart.x * endHalfW
                            var sOffY = nStart.y * endHalfW
                            var eOffX = nEnd.x * endHalfW
                            var eOffY = nEnd.y * endHalfW

                            // Filled tie outline (matches buildSolidLensPath)
                            ctx.save()
                            ctx.fillStyle = "#141418"
                            ctx.beginPath()
                            ctx.moveTo(p0x + sOffX, p0y + sOffY)
                            ctx.bezierCurveTo(p1x, p1y - widened, p2x, p2y - widened, p3x + eOffX, p3y + eOffY)
                            if (isRound) {
                                root.appendRoundCap(ctx, p3x + eOffX, p3y + eOffY,
                                                    p3x - eOffX, p3y - eOffY, p3x - p2x, p3y - p2y)
                            } else {
                                ctx.lineTo(p3x - eOffX, p3y - eOffY)
                            }
                            ctx.bezierCurveTo(p2x, p2y + widened, p1x, p1y + widened, p0x - sOffX, p0y - sOffY)
                            if (isRound) {
                                root.appendRoundCap(ctx, p0x - sOffX, p0y - sOffY,
                                                    p0x + sOffX, p0y + sOffY, p0x - p1x, p0y - p1y)
                            }
                            ctx.closePath()
                            ctx.fill()

                            // Dashed chord baseline
                            ctx.strokeStyle = "#C8C8CE"
                            ctx.lineWidth = 1.0
                            ctx.setLineDash([3, 3])
                            ctx.beginPath()
                            ctx.moveTo(p0x, p0y)
                            ctx.lineTo(p3x, p3y)
                            ctx.stroke()

                            // Dashed control polygon + accent squares (matching PreviewOverlay::paintControlPolygons)
                            ctx.strokeStyle = "#8A8A8F"
                            ctx.setLineDash([4, 3])
                            ctx.beginPath()
                            ctx.moveTo(p0x, p0y)
                            ctx.lineTo(p1x, p1y)
                            ctx.lineTo(p2x, p2y)
                            ctx.lineTo(p3x, p3y)
                            ctx.stroke()

                            ctx.setLineDash([])
                            ctx.fillStyle = AtStyle.accent
                            var pts = [[p0x, p0y], [p1x, p1y], [p2x, p2y], [p3x, p3y]]
                            for (var k = 0; k < pts.length; ++k) {
                                ctx.fillRect(pts[k][0] - 2.0, pts[k][1] - 2.0, 4.0, 4.0)
                            }
                            ctx.restore()
                        }
                    }
                }

                // Span field
                Item {
                    width: parent.width
                    height: Math.max(spanLabel.implicitHeight, 22)

                    StyledTextLabel {
                        id: spanLabel

                        anchors.left: parent.left
                        anchors.right: spanResetButton.visible ? spanResetButton.left : parent.right
                        anchors.rightMargin: spanResetButton.visible ? 4 : 0
                        anchors.verticalCenter: parent.verticalCenter
                        horizontalAlignment: Text.AlignLeft
                        elide: Text.ElideRight

                        text: qsTrc("notation/engravingoptions", "Span")
                        font: AtStyle.font(11, Font.Medium)
                        color: AtStyle.text2
                    }

                    AtToolButton {
                        id: spanResetButton

                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter

                        width: 22
                        height: 22
                        radius: 5
                        shape: "reset"
                        visible: {
                            root.optionsModel.revision
                            return Boolean(root.option)
                                   && root.option.canResetField(curveColumn.curve.spanSid, root.optionsModel)
                        }

                        toolTipTitle: qsTrc("notation/engravingoptions", "Reset to default")

                        navigation.panel: root.navigationPanel
                        navigation.row: root.navigationRow + 1
                        navigation.column: root.navigationColumn + curveColumn.curveIndex * 2 + 1
                        navigation.name: "Reset_" + curveColumn.curve.spanSid
                        navigation.accessible.name: toolTipTitle + ": " + curveColumn.curve.title + " — "
                                                    + spanLabel.text

                        onClicked: {
                            root.option.resetFieldValue(curveColumn.curve.spanSid, root.optionsModel)
                        }
                    }
                }

                IncrementalPropertyControl {
                    id: spanControl

                    width: parent.width
                    currentValue: curveColumn.values.span
                    minValue: 0.5
                    maxValue: 30
                    step: 0.1
                    decimals: 2
                    measureUnitsSymbol: qsTrc("global", "sp")

                    navigation.panel: root.navigationPanel
                    navigation.row: root.navigationRow + 1
                    navigation.column: root.navigationColumn + curveColumn.curveIndex * 2
                    navigation.name: "Value_" + curveColumn.curve.spanSid
                    navigation.accessible.name: curveColumn.curve.title + " — "
                                                + qsTrc("notation/engravingoptions", "Span")
                    navigation.onActiveChanged: {
                        if (navigation.active) {
                            root.activateField(curveColumn.curveIndex, curveColumn.curve.title,
                                               qsTrc("notation/engravingoptions", "Span"),
                                               curveColumn.curve.spanSid, minValue, maxValue, step, decimals)
                        }
                    }

                    onActiveFocusChanged: {
                        if (activeFocus) {
                            root.activateField(curveColumn.curveIndex, curveColumn.curve.title,
                                               qsTrc("notation/engravingoptions", "Span"),
                                               curveColumn.curve.spanSid, minValue, maxValue, step, decimals)
                        }
                    }

                    PointHandler {
                        onActiveChanged: {
                            if (active) {
                                root.activateField(curveColumn.curveIndex, curveColumn.curve.title,
                                                   qsTrc("notation/engravingoptions", "Span"),
                                                   curveColumn.curve.spanSid, spanControl.minValue,
                                                   spanControl.maxValue, spanControl.step, spanControl.decimals)
                            }
                        }
                    }

                    onValueEdited: function(newValue) {
                        root.option.applyFieldValue(curveColumn.curve.spanSid, newValue, root.optionsModel)
                    }
                }

                // Height field
                Item {
                    width: parent.width
                    height: Math.max(heightLabel.implicitHeight, 22)

                    StyledTextLabel {
                        id: heightLabel

                        anchors.left: parent.left
                        anchors.right: heightResetButton.visible ? heightResetButton.left : parent.right
                        anchors.rightMargin: heightResetButton.visible ? 4 : 0
                        anchors.verticalCenter: parent.verticalCenter
                        horizontalAlignment: Text.AlignLeft
                        elide: Text.ElideRight

                        text: qsTrc("notation/engravingoptions", "Control-point height")
                        font: AtStyle.font(11, Font.Medium)
                        color: AtStyle.text2
                    }

                    AtToolButton {
                        id: heightResetButton

                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter

                        width: 22
                        height: 22
                        radius: 5
                        shape: "reset"
                        visible: {
                            root.optionsModel.revision
                            return Boolean(root.option)
                                   && root.option.canResetField(curveColumn.curve.heightSid, root.optionsModel)
                        }

                        toolTipTitle: qsTrc("notation/engravingoptions", "Reset to default")

                        navigation.panel: root.navigationPanel
                        navigation.row: root.navigationRow + 2
                        navigation.column: root.navigationColumn + curveColumn.curveIndex * 2 + 1
                        navigation.name: "Reset_" + curveColumn.curve.heightSid
                        navigation.accessible.name: toolTipTitle + ": " + curveColumn.curve.title + " — "
                                                    + heightLabel.text

                        onClicked: {
                            root.option.resetFieldValue(curveColumn.curve.heightSid, root.optionsModel)
                        }
                    }
                }

                IncrementalPropertyControl {
                    id: heightControl

                    width: parent.width
                    currentValue: curveColumn.values.height
                    minValue: root.minShoulderHeight
                    maxValue: root.maxShoulderHeight
                    step: 0.05
                    decimals: 2
                    measureUnitsSymbol: qsTrc("global", "sp")

                    navigation.panel: root.navigationPanel
                    navigation.row: root.navigationRow + 2
                    navigation.column: root.navigationColumn + curveColumn.curveIndex * 2
                    navigation.name: "Value_" + curveColumn.curve.heightSid
                    navigation.accessible.name: curveColumn.curve.title + " — "
                                                + qsTrc("notation/engravingoptions", "Control-point height")
                    navigation.onActiveChanged: {
                        if (navigation.active) {
                            root.activateField(curveColumn.curveIndex, curveColumn.curve.title,
                                               qsTrc("notation/engravingoptions", "Control-point height"),
                                               curveColumn.curve.heightSid, minValue, maxValue, step, decimals)
                        }
                    }

                    onActiveFocusChanged: {
                        if (activeFocus) {
                            root.activateField(curveColumn.curveIndex, curveColumn.curve.title,
                                               qsTrc("notation/engravingoptions", "Control-point height"),
                                               curveColumn.curve.heightSid, minValue, maxValue, step, decimals)
                        }
                    }

                    PointHandler {
                        onActiveChanged: {
                            if (active) {
                                root.activateField(curveColumn.curveIndex, curveColumn.curve.title,
                                                   qsTrc("notation/engravingoptions", "Control-point height"),
                                                   curveColumn.curve.heightSid, heightControl.minValue,
                                                   heightControl.maxValue, heightControl.step, heightControl.decimals)
                            }
                        }
                    }

                    onValueEdited: function(newValue) {
                        root.option.applyFieldValue(curveColumn.curve.heightSid, newValue, root.optionsModel)
                    }
                }

                // Control-point distance field
                Item {
                    width: parent.width
                    height: Math.max(distanceLabel.implicitHeight, 22)

                    StyledTextLabel {
                        id: distanceLabel

                        anchors.left: parent.left
                        anchors.right: distanceResetButton.visible ? distanceResetButton.left : parent.right
                        anchors.rightMargin: distanceResetButton.visible ? 4 : 0
                        anchors.verticalCenter: parent.verticalCenter
                        horizontalAlignment: Text.AlignLeft
                        elide: Text.ElideRight

                        text: qsTrc("notation/engravingoptions", "Control-point distance")
                        font: AtStyle.font(11, Font.Medium)
                        color: AtStyle.text2
                    }

                    AtToolButton {
                        id: distanceResetButton

                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter

                        width: 22
                        height: 22
                        radius: 5
                        shape: "reset"
                        visible: {
                            root.optionsModel.revision
                            return Boolean(root.option)
                                   && root.option.canResetField(curveColumn.curve.distanceSid, root.optionsModel)
                        }

                        toolTipTitle: qsTrc("notation/engravingoptions", "Reset to default")

                        navigation.panel: root.navigationPanel
                        navigation.row: root.navigationRow + 3
                        navigation.column: root.navigationColumn + curveColumn.curveIndex * 2 + 1
                        navigation.name: "Reset_" + curveColumn.curve.distanceSid
                        navigation.accessible.name: toolTipTitle + ": " + curveColumn.curve.title + " — "
                                                    + distanceLabel.text

                        onClicked: {
                            root.option.resetFieldValue(curveColumn.curve.distanceSid, root.optionsModel)
                        }
                    }
                }

                IncrementalPropertyControl {
                    id: distanceControl

                    width: parent.width
                    currentValue: curveColumn.values.distance
                    minValue: 0
                    maxValue: curveColumn.values.span
                    step: 0.1
                    decimals: 2
                    measureUnitsSymbol: qsTrc("global", "sp")

                    navigation.panel: root.navigationPanel
                    navigation.row: root.navigationRow + 3
                    navigation.column: root.navigationColumn + curveColumn.curveIndex * 2
                    navigation.name: "Value_" + curveColumn.curve.distanceSid
                    navigation.accessible.name: curveColumn.curve.title + " — "
                                                + qsTrc("notation/engravingoptions", "Control-point distance")
                    navigation.onActiveChanged: {
                        if (navigation.active) {
                            root.activateField(curveColumn.curveIndex, curveColumn.curve.title,
                                               qsTrc("notation/engravingoptions", "Control-point distance"),
                                               curveColumn.curve.distanceSid, minValue, maxValue, step, decimals)
                        }
                    }

                    onActiveFocusChanged: {
                        if (activeFocus) {
                            root.activateField(curveColumn.curveIndex, curveColumn.curve.title,
                                               qsTrc("notation/engravingoptions", "Control-point distance"),
                                               curveColumn.curve.distanceSid, minValue, maxValue, step, decimals)
                        }
                    }

                    PointHandler {
                        onActiveChanged: {
                            if (active) {
                                root.activateField(curveColumn.curveIndex, curveColumn.curve.title,
                                                   qsTrc("notation/engravingoptions", "Control-point distance"),
                                                   curveColumn.curve.distanceSid, distanceControl.minValue,
                                                   distanceControl.maxValue, distanceControl.step,
                                                   distanceControl.decimals)
                            }
                        }
                    }

                    onValueEdited: function(newValue) {
                        root.option.applyFieldValue(curveColumn.curve.distanceSid, newValue, root.optionsModel)
                    }
                }
            }
        }
    }

    // ----- session-only proportion switch -----

    Row {
        width: parent.width
        spacing: 8

        enabled: root.curvesEnabled
        opacity: root.curvesEnabled ? 1.0 : 0.55

        AtSwitch {
            id: proportionSwitch

            anchors.verticalCenter: parent.verticalCenter

            checked: Boolean(root.option) && root.option.keepProportion

            navigation.panel: root.navigationPanel
            navigation.row: root.navigationRow + 4
            navigation.column: root.navigationColumn
            navigation.name: "KeepCurveProportion"
            navigation.accessible.name: proportionLabel.text

            onToggled: {
                root.option.keepProportion = !root.option.keepProportion
            }
        }

        StyledTextLabel {
            id: proportionLabel

            width: Math.max(0, parent.width - proportionSwitch.width - parent.spacing)
            anchors.verticalCenter: parent.verticalCenter
            horizontalAlignment: Text.AlignLeft
            wrapMode: Text.WordWrap

            text: qsTrc("notation/engravingoptions", "Keep the proportion of span and control-point distance")
            font: AtStyle.font(12)
            color: AtStyle.text2
        }
    }
}
