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

    //! NOTE: applies a field change (from editor or preview drag handle), keeping span/distance invariants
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
        }

        var item = optionsModel.item(sid)
        if (Boolean(item)) {
            item.value = newValue
        }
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
