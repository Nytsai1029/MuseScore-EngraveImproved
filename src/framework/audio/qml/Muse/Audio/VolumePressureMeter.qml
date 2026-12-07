/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore BVBA and others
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

import Muse.UiComponents 1.0
import Muse.Ui 1.0
import Muse.Audio 1.0

Canvas {
    id: root

    property real currentVolumePressure: -60.0
    property real minDisplayedVolumePressure: -60.0
    property real maxDisplayedVolumePressure: 0.0

    property bool showRuler: false

    property bool isClipping: currentVolumePressure >= maxDisplayedVolumePressure

    width: root.showRuler ? prv.indicatorWidth + (prv.isAtelier ? 28 : 20) : prv.indicatorWidth
    height: prv.indicatorHeight + (prv.overloadHeight * 2)

    QtObject {
        id: prv

        readonly property bool isAtelier: ui.theme.skin === "atelier"
        readonly property bool isDark: ui.theme.isDark

        property var gradient: null
        property bool gradientIsAtelier: false
        readonly property int overloadHeight: 4

        readonly property real indicatorHeight: 140
        readonly property real indicatorWidth: 6

        // value ranges
        readonly property int fullValueRangeLength: root.maxDisplayedVolumePressure - root.minDisplayedVolumePressure
        readonly property real divisionPixels: (prv.indicatorHeight - prv.overloadHeight) / fullValueRangeLength

        readonly property real unitsTextWidth: 12
        readonly property color unitTextColor: isAtelier
                                               ? (isDark ? Qt.rgba(235 / 255, 237 / 255, 245 / 255, 0.62)
                                                         : Qt.rgba(18 / 255, 20 / 255, 26 / 255, 0.56))
                                               : Utils.colorWithAlpha(ui.theme.fontPrimaryColor, 0.8)
        readonly property string unitTextFont: {
            var pxSize = String('8px')
            var family = String('\'' + ui.theme.bodyFont.family + '\'')

            return pxSize + ' ' + family
        }

        onIsAtelierChanged: { prv.rulerNeedsPaint = true; root.requestPaint() }
        onUnitTextColorChanged: { prv.rulerNeedsPaint = true; root.requestPaint() }
        onUnitTextFontChanged: { prv.rulerNeedsPaint = true; root.requestPaint() }

        // strokes
        readonly property real strokeHorizontalMargin: 2
        readonly property real longStrokeHeight: 1
        readonly property real longStrokeWidth: 5
        readonly property color longStrokeColor: isAtelier
                                                 ? (isDark ? Qt.rgba(1, 1, 1, 0.28) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.24))
                                                 : Utils.colorWithAlpha(ui.theme.fontPrimaryColor, 0.5)
        readonly property real shortStrokeHeight: 1
        readonly property real shortStrokeWidth: 2
        readonly property color shortStrokeColor: isAtelier
                                                  ? (isDark ? Qt.rgba(1, 1, 1, 0.14) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.12))
                                                  : Utils.colorWithAlpha(ui.theme.fontPrimaryColor, 0.3)

        onLongStrokeColorChanged: { prv.rulerNeedsPaint = true; root.requestPaint() }
        onShortStrokeColorChanged: { prv.rulerNeedsPaint = true; root.requestPaint() }

        property bool rulerNeedsPaint: true
    }

    function drawRuler(ctx, originVPos, originHPos, fullStep, smallStep, strokeHeight, strokeWidth) {
        ctx.clearRect(0, prv.indicatorWidth, root.height, root.width - prv.indicatorWidth)
        ctx.font = prv.unitTextFont

        var currentStrokeVPos = 0

        for (var i = 0; i <= prv.fullValueRangeLength; i+=smallStep) {
            if (i == 0) {
                currentStrokeVPos = originVPos
            } else {
                currentStrokeVPos += prv.divisionPixels * smallStep
            }

            if (i % fullStep) {
                ctx.fillStyle = prv.shortStrokeColor
                ctx.fillRect(currentStrokeVPos,
                             originHPos,
                             prv.shortStrokeHeight,
                             prv.shortStrokeWidth)

            } else {
                ctx.fillStyle = prv.longStrokeColor
                ctx.fillRect(currentStrokeVPos,
                             originHPos,
                             prv.longStrokeHeight,
                             prv.longStrokeWidth)

                let textHPos = originHPos + prv.longStrokeWidth + prv.strokeHorizontalMargin

                ctx.save()

                ctx.rotate(Math.PI/2)
                ctx.fillStyle = prv.unitTextColor
                ctx.fillText(prv.fullValueRangeLength - i, textHPos, -currentStrokeVPos + 2)

                ctx.restore()
            }
        }

        prv.rulerNeedsPaint = false
    }

    onPaint: {
        var ctx = root.context

        if (!ctx) {
            ctx = getContext("2d")
            ctx.translate(0, root.height)
            ctx.rotate(3 * (Math.PI/2))

            if (ui.currentLanguageLayoutDirection() === Qt.RightToLeft) {
                ctx.textAlign = "end"
            } else {
                ctx.textAlign = "start"
            }
        }

        ctx.clearRect(0, 0, root.height, prv.indicatorWidth)

        ctx.fillStyle = prv.isAtelier
                        ? (prv.isDark ? "rgba(255, 255, 255, 0.10)" : "rgba(15, 23, 42, 0.10)")
                        : "#4D4D4D"
        ctx.fillRect(prv.overloadHeight, 0, prv.indicatorHeight, prv.indicatorWidth)

        ctx.fillStyle = root.isClipping
                        ? (prv.isAtelier ? "#FF453A" : "#FF1C1C")
                        : (prv.isAtelier ? (prv.isDark ? "rgba(255, 255, 255, 0.16)" : "rgba(15, 23, 42, 0.16)") : "#666666")
        ctx.fillRect(prv.indicatorHeight, 0, prv.overloadHeight, prv.indicatorWidth)

        if (!prv.gradient || prv.gradientIsAtelier !== prv.isAtelier) {
            prv.gradientIsAtelier = prv.isAtelier
            prv.gradient = ctx.createLinearGradient(prv.overloadHeight, 0, prv.indicatorHeight - prv.overloadHeight, prv.indicatorWidth)
            if (prv.isAtelier) {
                prv.gradient.addColorStop(0.0, "#30D158")
                prv.gradient.addColorStop(0.55, "#FFD60A")
                prv.gradient.addColorStop(0.85, "#FF9F0A")
            } else {
                prv.gradient.addColorStop(0.0, "#26E386")
                prv.gradient.addColorStop(0.55, "#CBED41")
                prv.gradient.addColorStop(0.80, "#FC8226")
            }
        }

        ctx.fillStyle = prv.gradient
        ctx.fillRect(prv.overloadHeight, 0, prv.divisionPixels * (prv.fullValueRangeLength - Math.abs(root.currentVolumePressure)), prv.indicatorWidth)

        if (prv.rulerNeedsPaint) {
            var originVPos = prv.overloadHeight
            var originHPos = prv.indicatorWidth + prv.strokeHorizontalMargin

            drawRuler(ctx, originVPos, originHPos, 6/*fullStep*/, 3/*smallStep*/)
        }
    }

    onWidthChanged: {
        prv.rulerNeedsPaint = true
        requestPaint()
    }

    onCurrentVolumePressureChanged: {
        requestPaint()
    }

    Component.onCompleted: {
        prv.rulerNeedsPaint = true
        requestPaint()
    }
}
