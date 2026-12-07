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

//! NOTE: a set of reference-span tie curves shown side by side as diagrams with their span, height and
//! control-point distance fields, plus a real preview under them
EoOption {
    kind: "curveSet"

    //! NOTE: list of { title, spanSid, heightSid, distanceSid }
    property var curves: []

    //! NOTE: false while the reference-span switch is off: diagrams and fields are dimmed and show formula values
    property bool curvesEnabled: true

    //! NOTE: optional EoContext (e.g. short / medium / long) shared with the real preview under the diagrams
    property var previewContext: null

    //! NOTE: session state (not a style value): while on, editing a span scales that curve's control-point distance
    property bool keepProportion: false

    //! NOTE: the curve field currently hovered or focused inside EoCurveSetEditor, so EoPreviewPane can
    //! highlight and drag that specific reference-span value live
    property string activeFieldSid: ""
    property string activeFieldTitle: ""
    property real activeFieldMin: 0
    property real activeFieldMax: 30
    property real activeFieldStep: 0.05
    property int activeFieldDecimals: 2

    onCurvesEnabledChanged: {
        if (!curvesEnabled) {
            activeFieldSid = ""
            activeFieldTitle = ""
        }
    }

    //! NOTE: applies a field change (from editor, per-field reset or preview drag handle), keeping span/distance invariants
    function applyFieldValue(sid, newValue, optionsModel) {
        if (!Boolean(optionsModel) || !Boolean(sid)) {
            return
        }

        for (var i = 0; i < curves.length; ++i) {
            var curve = curves[i]
            if (curve.spanSid === sid) {
                var spanItem = optionsModel.item(curve.spanSid)
                var oldSpan = Number(spanItem.value)
                spanItem.value = newValue
                var distItem = optionsModel.item(curve.distanceSid)
                if (keepProportion && oldSpan > 1e-6) {
                    var scaled = Number(distItem.value) * (newValue / oldSpan)
                    distItem.value = Math.max(0.0, Math.min(newValue, Math.round(scaled * 100) / 100))
                } else if (Number(distItem.value) > newValue) {
                    distItem.value = newValue
                }
                return
            }
            if (curve.distanceSid === sid) {
                var distSpanItem = optionsModel.item(curve.spanSid)
                var targetDistItem = optionsModel.item(curve.distanceSid)
                if (Boolean(targetDistItem)) {
                    var maxDist = Boolean(distSpanItem) ? Math.max(0.0, Number(distSpanItem.value)) : newValue
                    targetDistItem.value = Math.max(0.0, Math.min(maxDist, newValue))
                }
                return
            }
        }

        var item = optionsModel.item(sid)
        if (Boolean(item)) {
            item.value = newValue
        }
    }

    //! NOTE: target value when resetting a single curve field, clamped to active span/height bounds
    function resetTargetValue(sid, optionsModel) {
        if (!Boolean(optionsModel) || !Boolean(sid)) {
            return undefined
        }

        var item = optionsModel.item(sid)
        if (!Boolean(item) || item.defaultValue === undefined) {
            return undefined
        }

        var target = Number(item.defaultValue)
        for (var i = 0; i < curves.length; ++i) {
            var curve = curves[i]
            if (curve.distanceSid === sid) {
                var spanItem = optionsModel.item(curve.spanSid)
                var span = Boolean(spanItem) ? Math.max(0.0, Number(spanItem.value)) : target
                return Math.max(0.0, Math.min(span, target))
            }
            if (curve.heightSid === sid) {
                var minItem = optionsModel.item("tieMinShoulderHeight")
                var maxItem = optionsModel.item("tieMaxShoulderHeight")
                var minH = Boolean(minItem) ? Number(minItem.value) : 0.3
                var maxH = Math.max(minH, Boolean(maxItem) ? Number(maxItem.value) : 2.0)
                return Math.max(minH, Math.min(maxH, target))
            }
        }

        return target
    }

    //! NOTE: true only when resetting the field actually moves it towards its clamped default
    function canResetField(sid, optionsModel) {
        if (!curvesEnabled || !Boolean(optionsModel) || !Boolean(sid)) {
            return false
        }

        var item = optionsModel.item(sid)
        if (!Boolean(item) || item.isDefault) {
            return false
        }

        var target = resetTargetValue(sid, optionsModel)
        return target !== undefined && Math.abs(Number(item.value) - target) > 1e-6
    }

    function resetFieldValue(sid, optionsModel) {
        var target = resetTargetValue(sid, optionsModel)
        if (target === undefined) {
            return
        }
        applyFieldValue(sid, target, optionsModel)
    }

    extraSids: {
        var result = []
        for (var i = 0; i < curves.length; ++i) {
            var curve = curves[i]
            if (Boolean(curve.spanSid)) {
                result.push(curve.spanSid)
            }
            if (Boolean(curve.heightSid)) {
                result.push(curve.heightSid)
            }
            if (Boolean(curve.distanceSid)) {
                result.push(curve.distanceSid)
            }
        }
        return result
    }
}
