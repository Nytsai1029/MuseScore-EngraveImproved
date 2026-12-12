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
import QtQuick

//! NOTE: Interruptible, velocity-preserving damped harmonic spring parameterized identically to
//! SwiftUI .spring(response:dampingFraction:). Advances per display refresh via FrameAnimation
//! (120 Hz ProMotion friendly, zero CPU when settled) and snaps immediately under Reduce Motion.
QtObject {
    id: root

    property real target: 0
    property var preset: null
    property real response: 0.34
    property real dampingFraction: 0.78
    property real epsilon: 0.0005
    property bool enabled: true

    readonly property real value: _prv.value
    readonly property real velocity: _prv.velocity
    readonly property bool running: _frameAnim.running

    function snap(v) {
        _prv.value = v
        _prv.velocity = 0
        _prv.active = false
    }

    function restart(fromValue, initialVelocity) {
        if (!root.enabled || AtStyle.reduceMotion) {
            snap(root.target)
            return
        }
        _prv.value = fromValue
        _prv.velocity = initialVelocity !== undefined ? initialVelocity : 0
        _prv.active = true
    }

    function impulse(dv) {
        if (!root.enabled || AtStyle.reduceMotion) {
            return
        }
        _prv.velocity += dv
        _prv.active = true
    }

    onTargetChanged: {
        if (!_prv.initialized || !root.enabled || AtStyle.reduceMotion) {
            snap(root.target)
            return
        }
        if (Math.abs(root.target - _prv.value) < root.epsilon
                && Math.abs(_prv.velocity) < root.epsilon * 12) {
            snap(root.target)
            return
        }
        _prv.active = true
    }

    onEnabledChanged: {
        if (!root.enabled) {
            snap(root.target)
        }
    }

    Component.onCompleted: {
        _prv.value = root.target
        _prv.velocity = 0
        _prv.active = false
        _prv.initialized = true
    }

    readonly property QtObject _prv: QtObject {
        property real value: 0
        property real velocity: 0
        property bool active: false
        property bool initialized: false

        function step(rawDt) {
            var dt = (rawDt > 0) ? Math.min(rawDt, 0.05) : (1.0 / 60.0)
            var resp = root.preset ? root.preset.response : root.response
            var damp = root.preset ? root.preset.damping : root.dampingFraction
            var w = (2.0 * Math.PI) / Math.max(resp, 0.02)
            var k = w * w
            var c = 2.0 * Math.max(damp, 0.05) * w

            var subSteps = Math.max(1, Math.ceil(dt / 0.004))
            var h = dt / subSteps
            var v = value
            var vel = velocity
            var tgt = root.target

            for (var i = 0; i < subSteps; ++i) {
                var accel = k * (tgt - v) - c * vel
                vel += accel * h
                v += vel * h
            }

            if (Math.abs(tgt - v) < root.epsilon && Math.abs(vel) < root.epsilon * 12) {
                value = tgt
                velocity = 0
                active = false
                return
            }

            value = v
            velocity = vel
        }
    }

    readonly property FrameAnimation _frameAnim: FrameAnimation {
        running: root._prv.active && root.enabled && !AtStyle.reduceMotion
        onTriggered: root._prv.step(frameTime)
    }

    readonly property Connections _a11yConn: Connections {
        target: AtStyle
        function onReduceMotionChanged() {
            if (AtStyle.reduceMotion) {
                root.snap(root.target)
            }
        }
    }
}
