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
import QtQuick.Window

import Muse.GraphicalEffects 1.0

//! NOTE: Single shared dirty-driven Liquid Glass backdrop pipeline for all Z1 Atelier surfaces.
//! Captures Z0 at 1.0x logical with hardware mipmaps (exposed ungraded as rawTextureProvider / rawTexture
//! for crisp bevel refraction & live local-luma sampling), then runs a 2-pass neutral 17-tap separable
//! Gaussian (sigma = 16px logical) into blurredTex, and freezes to live: false (0.00 ms GPU) at rest.
//! Must be a sibling of sourceItem (never an ancestor or descendant) to prevent recursive sampling.
Item {
    id: root

    required property Item sourceItem
    property int layoutRevision: 0
    property int dirtyRevision: 0
    property bool continuousLive: false

    readonly property bool active: AtStyle.useGpuGlass
                                   && GraphicsInfo.api !== GraphicsInfo.Software
                                   && Boolean(sourceItem)
                                   && width > 0 && height > 0

    readonly property Item textureProvider: pipelineLoader.item ? pipelineLoader.item.blurredProvider : null
    readonly property Item rawTextureProvider: pipelineLoader.item ? pipelineLoader.item.rawProvider : null
    readonly property var rawTexture: rawTextureProvider
    readonly property Item originItem: root.sourceItem

    visible: active
    enabled: false

    function markDirty(burstMs, force) {
        if (!root.active || !pipelineLoader.item) {
            return
        }

        pipelineLoader.item.triggerBurst(burstMs !== undefined ? burstMs : 320, Boolean(force))
    }

    onWidthChanged: {
        layoutRevision++
        markDirty(320, true)
    }
    onHeightChanged: {
        layoutRevision++
        markDirty(320, true)
    }
    onSourceItemChanged: {
        layoutRevision++
        markDirty(320, true)
    }
    onDirtyRevisionChanged: markDirty(320, false)

    Connections {
        target: root.sourceItem
        ignoreUnknownSignals: true
        function onWidthChanged() {
            root.layoutRevision++
            root.markDirty(320, true)
        }
        function onHeightChanged() {
            root.layoutRevision++
            root.markDirty(320, true)
        }
    }

    Connections {
        target: AtStyle
        function onDarkChanged() { root.markDirty(320, true) }
        function onIsTintedChanged() { root.markDirty(320, true) }
        function onCanvasChanged() { root.markDirty(320, true) }
        function onUseGpuGlassChanged() { root.markDirty(320, true) }
    }

    Loader {
        id: pipelineLoader
        anchors.fill: parent
        active: root.active

        sourceComponent: Item {
            id: pipeline
            anchors.fill: parent

            readonly property alias blurredProvider: blurredTex
            readonly property alias rawProvider: rawCapture

            property bool burstLive: true
            readonly property bool windowVisible: root.active
                                                  && Boolean(root.Window.window)
                                                  && root.Window.window.visible
            readonly property bool liveActive: windowVisible && (burstLive || root.continuousLive)

            // 1.0x logical capture matches 2x Retina backing mip1 1:1 (even on odd heights) and lets
            // hardware mipmap generation build an exact 4x4 box prefilter at mip2 = floor(N / 4).
            readonly property int captureWidth: Math.max(64, Math.round(root.width))
            readonly property int captureHeight: Math.max(64, Math.round(root.height))
            readonly property int blurWidth: Math.max(64, Math.floor(captureWidth / 4))
            readonly property int blurHeight: Math.max(64, Math.floor(captureHeight / 4))
            readonly property real captureMipLod: Math.max(0.0,
                                                           Math.log(Math.max(captureWidth / blurWidth,
                                                                             captureHeight / blurHeight)) / Math.LN2)

            function triggerBurst(ms, force) {
                if (!windowVisible) {
                    return
                }

                var duration = Math.max(320, ms)
                var wasLive = liveActive
                burstLive = true

                // Avoid redundant scheduleUpdate() churn on every scroll tick while already live.
                if (!wasLive || force) {
                    rawCapture.scheduleUpdate()
                    gaussHTex.scheduleUpdate()
                    blurredTex.scheduleUpdate()
                }

                if (!freezeTimer.running || duration >= freezeTimer.interval) {
                    freezeTimer.interval = duration
                }
                freezeTimer.restart()
            }

            onWindowVisibleChanged: {
                if (windowVisible) {
                    triggerBurst(320, true)
                } else {
                    freezeTimer.stop()
                    burstLive = false
                }
            }

            onCaptureWidthChanged: triggerBurst(320, true)
            onCaptureHeightChanged: triggerBurst(320, true)
            onBlurWidthChanged: triggerBurst(320, true)
            onBlurHeightChanged: triggerBurst(320, true)

            Timer {
                id: freezeTimer
                interval: 320
                repeat: false
                running: pipeline.windowVisible
                onTriggered: pipeline.burstLive = false
            }

            Connections {
                target: root.Window.window
                ignoreUnknownSignals: true
                function onScreenChanged() { pipeline.triggerBurst(320, true) }
            }

            // Keep ShaderEffectSource nodes visible inside 0x0 clip containers so SceneGraph syncs
            // textureSize and burst-live updates while rasterizing zero pixels directly to screen.
            Item {
                width: 0
                height: 0
                clip: true

                ShaderEffectSource {
                    id: rawCapture
                    width: pipeline.captureWidth
                    height: pipeline.captureHeight
                    sourceItem: root.sourceItem
                    textureSize: Qt.size(pipeline.captureWidth, pipeline.captureHeight)
                    wrapMode: ShaderEffectSource.ClampToEdge
                    live: pipeline.liveActive
                    smooth: true
                    mipmap: true
                    hideSource: false
                }
            }

            // Pass 2: horizontal 17-tap Gaussian sampling rawCapture at explicit mip LOD.
            SeparableBlurEffect {
                id: gaussH
                width: pipeline.blurWidth
                height: pipeline.blurHeight
                source: rawCapture
                texelStep: Qt.vector2d(1.0 / pipeline.blurWidth, 0.0)
                sourceLod: pipeline.captureMipLod
                gradeEnabled: 0.0
            }

            Item {
                width: 0
                height: 0
                clip: true

                ShaderEffectSource {
                    id: gaussHTex
                    width: pipeline.blurWidth
                    height: pipeline.blurHeight
                    sourceItem: gaussH
                    textureSize: Qt.size(pipeline.blurWidth, pipeline.blurHeight)
                    wrapMode: ShaderEffectSource.ClampToEdge
                    hideSource: true
                    live: pipeline.liveActive
                    smooth: true
                    mipmap: false
                }
            }

            // Pass 3: vertical 17-tap Gaussian into neutral, ungraded 0.25x frosted backdrop.
            // Vibrancy, dark-floor lift, and adaptive local-luma scrim are evaluated in liquidglass.frag
            // so rawTexture and blurredTex remain color-matched and dark canvas is never black-crushed.
            SeparableBlurEffect {
                id: gaussV
                width: pipeline.blurWidth
                height: pipeline.blurHeight
                source: gaussHTex
                texelStep: Qt.vector2d(0.0, 1.0 / pipeline.blurHeight)
                sourceLod: 0.0
                gradeEnabled: 0.0
                brightness: 0.0
                saturation: 0.0
            }

            Item {
                width: 0
                height: 0
                clip: true

                ShaderEffectSource {
                    id: blurredTex
                    width: pipeline.blurWidth
                    height: pipeline.blurHeight
                    sourceItem: gaussV
                    textureSize: Qt.size(pipeline.blurWidth, pipeline.blurHeight)
                    wrapMode: ShaderEffectSource.ClampToEdge
                    hideSource: true
                    live: pipeline.liveActive
                    smooth: true
                    mipmap: false
                }
            }
        }
    }
}
