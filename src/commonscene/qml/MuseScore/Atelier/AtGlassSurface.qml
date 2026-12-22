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

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import Muse.GraphicalEffects 1.0

//! NOTE: Unified Apple iOS 26 Liquid Glass surface container for Z1/Z2 Atelier chrome.
//! Uses single-pass GPU LiquidGlassEffect (dual blurred + raw mipmapped backdrop, squircle meniscus
//! refraction, Cauchy RGB dispersion, live local-luma adaptive scrim, dual-angle specular rim,
//! pointer rim glint, and folded dual elevation shadows) when available, and gracefully degrades on
//! Software Renderer or accessibility fallbacks.
Item {
    id: root

    property string tier: "pill" // "pill" | "strip" | "pane" | "popover"
    property var backdrop: null
    property real radius: AtStyle.radiusForTier(tier, height)
    property color accentTint: "transparent"
    property real materialize: 1.0

    property bool interactive: false
    property bool hovered: false
    property bool pressed: false
    property var hoverPos: Qt.vector2d(-1, -1)
    property real pressScaleTarget: tier === "pill" ? 1.032 : (tier === "strip" ? 1.012 : 1.0)

    property bool shadowEnabled: true
    property bool clipContent: false

    //! NOTE: off for content which stays away from the corners. The content is then drawn right into the window,
    //! while round corners need a picture of the size of the surface, made again each time that the size changes
    property bool clipCorners: true

    default property alias contentData: contentLayer.data

    readonly property bool isSoftwareBackend: !ui.isEffectsAllowed || GraphicsInfo.api === GraphicsInfo.Software
    readonly property bool useGpuGlass: AtStyle.useGpuGlass
                                        && !isSoftwareBackend
                                        && Boolean(backdrop)
                                        && Boolean(backdrop.textureProvider)
                                        && Boolean(backdrop.originItem)
    readonly property bool useGpuShadows: !isSoftwareBackend
                                          && shadowEnabled
                                          && !AtStyle.highContrastEffective
    readonly property bool effectiveHovered: prv.effectiveHovered
    readonly property bool effectivePressed: prv.effectivePressed
    readonly property vector2d effectiveHoverPos: prv.effectiveHoverPos

    function syncBackdropMapping() {
        prv.uvTrigger++
    }

    AtSpring {
        id: pressScaleSpring
        target: (root.interactive && prv.effectivePressed && !AtStyle.reduceMotion) ? root.pressScaleTarget : 1.0
        preset: prv.effectivePressed ? AtStyle.springPress : AtStyle.springBouncy
    }

    scale: pressScaleSpring.value

    Component.onCompleted: Qt.callLater(syncBackdropMapping)

    // Non-intrusive pointer hover + passive press tracking (never blocks clicks or child controls)
    HoverHandler {
        id: internalHover
        enabled: root.interactive && !AtStyle.highContrastEffective
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        blocking: false
    }

    PointHandler {
        id: internalPress
        enabled: root.interactive && !AtStyle.highContrastEffective
        acceptedButtons: Qt.LeftButton
    }

    AtSpring {
        id: hoverLiftSpring
        target: prv.targetHoverLift
        preset: prv.effectivePressed ? AtStyle.springPress : AtStyle.springSnappy
    }

    QtObject {
        id: prv

        property int uvTrigger: 0

        readonly property bool hasManualHoverPos: Boolean(root.hoverPos)
                                                  && root.hoverPos.x >= 0
                                                  && root.hoverPos.y >= 0
        readonly property bool effectiveHovered: root.hovered || internalHover.hovered
        readonly property bool effectivePressed: root.pressed || internalPress.active

        readonly property vector2d rawEffectiveHoverPos: {
            if (hasManualHoverPos) {
                return Qt.vector2d(root.hoverPos.x, root.hoverPos.y)
            }
            if (internalPress.active && root.width > 0 && root.height > 0) {
                return Qt.vector2d(internalPress.point.position.x / root.width,
                                   internalPress.point.position.y / root.height)
            }
            if (internalHover.hovered && root.width > 0 && root.height > 0) {
                return Qt.vector2d(internalHover.point.position.x / root.width,
                                   internalHover.point.position.y / root.height)
            }
            return Qt.vector2d(-1, -1)
        }

        // Hold last valid cursor position while hoverLift fades out so pointer glint decays smoothly in place
        property vector2d latchedHoverPos: Qt.vector2d(-1, -1)
        onRawEffectiveHoverPosChanged: {
            if (rawEffectiveHoverPos.x >= 0 && rawEffectiveHoverPos.y >= 0) {
                latchedHoverPos = rawEffectiveHoverPos
            }
        }

        readonly property vector2d effectiveHoverPos: {
            if (rawEffectiveHoverPos.x >= 0 && rawEffectiveHoverPos.y >= 0) {
                return rawEffectiveHoverPos
            }
            return hoverLift > 0.001 ? latchedHoverPos : Qt.vector2d(-1, -1)
        }

        readonly property real targetHoverLift: root.interactive
                                                ? (effectivePressed ? 1.55 : (effectiveHovered ? 1.0 : 0.0))
                                                : 0.0
        readonly property real hoverLift: Math.max(0.0, hoverLiftSpring.value)

        readonly property color tintTop: {
            switch (root.tier) {
            case "strip": return AtStyle.stripTintTop
            case "pane": return AtStyle.paneTintTop
            case "popover": return AtStyle.popoverGlassTintTop
            case "pill":
            default: return AtStyle.pillTintTop
            }
        }

        readonly property color tintBottom: {
            switch (root.tier) {
            case "strip": return AtStyle.stripTintBottom
            case "pane": return AtStyle.paneTintBottom
            case "popover": return AtStyle.popoverGlassTintBottom
            case "pill":
            default: return AtStyle.pillTintBottom
            }
        }

        // High-legibility fallback fill whenever live GPU backdrop glass is unavailable
        readonly property color fallbackTop: {
            if (AtStyle.highContrastEffective || AtStyle.reduceTransparency) {
                return tintTop
            }
            if (root.tier === "popover") {
                return AtStyle.dark ? "#F5303440" : "#F7FFFFFF"
            }
            if (root.tier === "pane") {
                return AtStyle.dark ? "#F02A2D37" : "#F2FAFBFD"
            }
            return AtStyle.dark ? "#EE2E323D" : "#F2FFFFFF"
        }

        readonly property color fallbackBottom: {
            if (AtStyle.highContrastEffective || AtStyle.reduceTransparency) {
                return tintBottom
            }
            if (root.tier === "popover") {
                return AtStyle.dark ? "#F721242D" : "#F4F5F7FB"
            }
            if (root.tier === "pane") {
                return AtStyle.dark ? "#F320222A" : "#EEF0F3F8"
            }
            return AtStyle.dark ? "#F222252E" : "#EEF1F4F9"
        }

        readonly property color outerBorderColor: root.tier === "popover"
                                                  ? AtStyle.popoverHairline
                                                  : AtStyle.outerHairline

        // Convex squircle meniscus bevel cap in logical pixels (shader further caps to 22% of smaller edge)
        readonly property real bevelWidth: AtStyle.glassBevel(root.tier)

        // vec4(bevelHeightRatio, baseThicknessPx, ior, dispersionScale)
        readonly property vector4d lensParams: {
            var tinted = AtStyle.isTinted
            switch (root.tier) {
            case "pane":
                return tinted ? Qt.vector4d(0.36, 5.4, 1.44, 0.008)
                              : Qt.vector4d(0.46, 6.4, 1.45, AtStyle.glassDispersion(root.tier))
            case "popover":
                return tinted ? Qt.vector4d(0.42, 5.5, 1.45, 0.006)
                              : Qt.vector4d(0.52, 6.2, 1.46, AtStyle.glassDispersion(root.tier))
            case "strip":
                return tinted ? Qt.vector4d(0.44, 4.8, 1.45, 0.0)
                              : Qt.vector4d(0.54, 5.6, 1.47, AtStyle.glassDispersion(root.tier))
            case "pill":
            default:
                return tinted ? Qt.vector4d(0.46, 4.4, 1.46, 0.0)
                              : Qt.vector4d(0.58, 5.2, 1.48, AtStyle.glassDispersion(root.tier))
            }
        }

        // vec4(interiorBlurMix, edgeClarity, vibrancySat, darkFloorLift)
        readonly property vector4d clarityParams: {
            var tinted = AtStyle.isTinted
            var dark = AtStyle.dark
            switch (root.tier) {
            case "pane":
                return tinted ? Qt.vector4d(1.00, 0.55, 1.28, dark ? 0.020 : 0.0)
                              : Qt.vector4d(1.00, 0.64, dark ? 1.42 : 1.40, dark ? 0.028 : 0.0)
            case "popover":
                return tinted ? Qt.vector4d(0.95, 0.68, 1.28, dark ? 0.022 : 0.0)
                              : Qt.vector4d(0.88, 0.72, dark ? 1.42 : 1.40, dark ? 0.032 : 0.0)
            case "strip":
                return tinted ? Qt.vector4d(0.68, 0.80, 1.30, dark ? 0.020 : 0.0)
                              : Qt.vector4d(0.45, 0.90, dark ? 1.48 : 1.46, dark ? 0.030 : 0.0)
            case "pill":
            default:
                return tinted ? Qt.vector4d(0.62, 0.84, 1.30, dark ? 0.022 : 0.0)
                              : Qt.vector4d(0.32, 0.94, dark ? 1.50 : 1.48, dark ? 0.032 : 0.0)
            }
        }

        // vec4(adaptiveAlphaMax, paperTintStrength, boldness, darkMode)
        readonly property vector4d adaptParams: {
            var tinted = AtStyle.isTinted
            var dark = AtStyle.dark
            var darkFlag = dark ? 1.0 : 0.0
            switch (root.tier) {
            case "pane":
                return dark ? Qt.vector4d(tinted ? 0.90 : 0.79, 0.0, AtStyle.glassBoldness, darkFlag)
                            : Qt.vector4d(tinted ? 0.87 : 0.75, tinted ? 0.045 : 0.032, AtStyle.glassBoldness, darkFlag)
            case "popover":
                return dark ? Qt.vector4d(tinted ? 0.88 : 0.78, 0.0, AtStyle.glassBoldness, darkFlag)
                            : Qt.vector4d(tinted ? 0.84 : 0.74, tinted ? 0.045 : 0.032, AtStyle.glassBoldness, darkFlag)
            case "strip":
                return dark ? Qt.vector4d(tinted ? 0.80 : 0.68, 0.0, AtStyle.glassBoldness, darkFlag)
                            : Qt.vector4d(tinted ? 0.74 : 0.60, tinted ? 0.050 : 0.035, AtStyle.glassBoldness, darkFlag)
            case "pill":
            default:
                return dark ? Qt.vector4d(tinted ? 0.78 : 0.66, 0.0, AtStyle.glassBoldness, darkFlag)
                            : Qt.vector4d(tinted ? 0.72 : 0.58, tinted ? 0.050 : 0.035, AtStyle.glassBoldness, darkFlag)
            }
        }

        // Feather-soft Apple two-layer elevation shadow (airy ambient float + whisper contact lift)
        readonly property real contactOffsetY: (root.tier === "pane" || root.tier === "popover") ? 1.5 : 1.0
        readonly property real contactBlur: {
            if (root.tier === "popover") {
                return AtStyle.dark ? 9 : 7
            }
            if (root.tier === "pane") {
                return AtStyle.dark ? 7 : 6
            }
            return AtStyle.dark ? 5 : 4
        }
        readonly property color contactColor: {
            if (root.tier === "popover") {
                return AtStyle.dark ? Qt.rgba(0, 0, 0, 0.32) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.09)
            }
            if (root.tier === "pane") {
                return AtStyle.dark ? Qt.rgba(0, 0, 0, 0.26) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.08)
            }
            return AtStyle.dark ? Qt.rgba(0, 0, 0, 0.22) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.075)
        }

        readonly property real ambientOffsetY: {
            if (root.tier === "popover") {
                return AtStyle.dark ? 16 : 12
            }
            if (root.tier === "pane") {
                return AtStyle.dark ? 12 : 9
            }
            return AtStyle.dark ? 7 : 5
        }
        readonly property real ambientBlur: {
            if (root.tier === "popover") {
                return AtStyle.dark ? 52 : 46
            }
            if (root.tier === "pane") {
                return AtStyle.dark ? 44 : 38
            }
            return AtStyle.dark ? 30 : 26
        }
        readonly property color ambientColor: {
            if (root.tier === "popover") {
                return AtStyle.dark ? Qt.rgba(0, 0, 0, 0.42) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.13)
            }
            if (root.tier === "pane") {
                return AtStyle.dark ? Qt.rgba(0, 0, 0, 0.34) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.10)
            }
            return AtStyle.dark ? Qt.rgba(0, 0, 0, 0.26) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.095)
        }

        readonly property Item backdropOrigin: (root.backdrop && root.backdrop.originItem)
                                               ? root.backdrop.originItem
                                               : null
        readonly property Item backdropCommonAncestor: backdropOrigin ? backdropOrigin.parent : null

        // Walk up only to the shared container of Z0 and Z1 (depth 1-4) and track translations only.
        readonly property Item a1: (root.parent && root.parent !== backdropCommonAncestor) ? root.parent : null
        readonly property Item a2: (a1 && a1.parent && a1.parent !== backdropCommonAncestor) ? a1.parent : null
        readonly property Item a3: (a2 && a2.parent && a2.parent !== backdropCommonAncestor) ? a2.parent : null
        readonly property Item a4: (a3 && a3.parent && a3.parent !== backdropCommonAncestor) ? a3.parent : null

        readonly property real shadowPadX: root.useGpuShadows
                                           ? Math.ceil(Math.max(ambientBlur, contactBlur) + 2)
                                           : 0
        readonly property real shadowPadTop: root.useGpuShadows
                                             ? Math.ceil(Math.max(0, Math.max(ambientBlur - ambientOffsetY,
                                                                              contactBlur - contactOffsetY)) + 2)
                                             : 0
        readonly property real shadowPadBottom: root.useGpuShadows
                                                ? Math.ceil(Math.max(ambientBlur + ambientOffsetY,
                                                                     contactBlur + contactOffsetY) + 2)
                                                : 0

        readonly property vector4d shadowPadVec: Qt.vector4d(shadowPadX,
                                                             shadowPadTop,
                                                             shadowPadX * 2,
                                                             shadowPadTop + shadowPadBottom)
        readonly property vector4d shadowParamsVec: root.useGpuShadows
                                                    ? Qt.vector4d(ambientOffsetY, ambientBlur, contactOffsetY, contactBlur)
                                                    : Qt.vector4d(0, 0, 0, 0)

        // Short-circuit BEFORE reading ancestor x/y so hidden or non-GPU surfaces unsubscribe completely.
        readonly property vector4d uvRect: {
            if (!root.useGpuGlass || !root.visible || root.opacity <= 0.001 || !backdropOrigin) {
                return Qt.vector4d(0.0, 0.0, 1.0, 1.0)
            }

            void root.x
            void root.y
            void root.width
            void root.height
            void root.scale
            void root.materialize
            void (a1 ? (a1.x + a1.y) : 0)
            void (a2 ? (a2.x + a2.y) : 0)
            void (a3 ? (a3.x + a3.y) : 0)
            void (a4 ? (a4.x + a4.y) : 0)
            void (root.backdrop ? root.backdrop.layoutRevision : 0)
            void prv.uvTrigger

            var origin = backdropOrigin
            var ow = origin.width
            var oh = origin.height
            if (ow <= 0 || oh <= 0 || root.width <= 0 || root.height <= 0) {
                return Qt.vector4d(0.0, 0.0, 1.0, 1.0)
            }

            var pt = root.mapToItem(origin, 0, 0)
            var pt2 = root.mapToItem(origin, root.width, root.height)
            return Qt.vector4d(pt.x / ow, pt.y / oh, (pt2.x - pt.x) / ow, (pt2.y - pt.y) / oh)
        }
    }

    // Layer 0 (GPU fallback only when Reduce Transparency disables LiquidGlassEffect):
    // When useGpuGlass is active, ambient + contact shadows are folded directly into liquidglass.frag.
    Loader {
        id: shadowLoader
        anchors.fill: parent
        active: root.useGpuShadows && !root.useGpuGlass
        opacity: Math.max(0.0, Math.min(1.0, root.materialize))

        sourceComponent: StyledRectangularShadow {
            anchors.fill: parent
            offset.x: 0
            offset.y: prv.ambientOffsetY
            blur: prv.ambientBlur
            radius: root.radius
            color: prv.ambientColor
        }
    }

    // Layer 0 (Software fallback): layered vector ambient + contact elevation silhouettes
    Item {
        anchors.fill: parent
        visible: !root.useGpuShadows && root.shadowEnabled && !AtStyle.highContrastEffective
        opacity: Math.max(0.0, Math.min(1.0, root.materialize))

        Rectangle {
            x: -1
            y: 2
            width: root.width + 2
            height: root.height + 2
            radius: root.radius + 1
            color: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.18) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.06)
        }

        Rectangle {
            x: 0
            y: 1
            width: root.width
            height: root.height + 1
            radius: root.radius
            color: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.34) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.14)
        }
    }

    // Layers 0-4 (GPU): Unified single-pass LiquidGlassEffect + folded Dual Elevation Shadows
    Loader {
        id: gpuGlassLoader
        anchors.fill: parent
        anchors.leftMargin: -prv.shadowPadX
        anchors.rightMargin: -prv.shadowPadX
        anchors.topMargin: -prv.shadowPadTop
        anchors.bottomMargin: -prv.shadowPadBottom
        active: root.useGpuGlass
        visible: root.width > 0 && root.height > 0

        sourceComponent: LiquidGlassEffect {
            anchors.fill: parent
            source: root.backdrop ? root.backdrop.textureProvider : null
            rawSource: root.backdrop
                       ? (root.backdrop.rawTextureProvider ? root.backdrop.rawTextureProvider : root.backdrop.textureProvider)
                       : null
            tintTop: prv.tintTop
            tintBottom: prv.tintBottom
            outerBorderColor: prv.outerBorderColor
            specularTopColor: AtStyle.specularTop
            specularBotColor: AtStyle.specularBottom
            accentTint: root.accentTint
            uvRect: prv.uvRect
            shadowPad: prv.shadowPadVec
            shadowParams: prv.shadowParamsVec
            ambientColor: root.useGpuShadows ? prv.ambientColor : "transparent"
            contactColor: root.useGpuShadows ? prv.contactColor : "transparent"
            lensParams: prv.lensParams
            clarityParams: prv.clarityParams
            toneRange: AtStyle.glassToneRange(root.tier)
            adaptParams: prv.adaptParams
            itemSize: Qt.vector2d(Math.max(1, root.width), Math.max(1, root.height))
            hoverPos: prv.effectiveHoverPos
            radius: root.radius
            bevelWidth: prv.bevelWidth
            hoverLift: prv.hoverLift
            materialize: root.materialize
        }
    }

    // Layers 1-4 (Pure QML Vector Fallback for Software backend / Reduce Transparency / High Contrast / Z2)
    Item {
        anchors.fill: parent
        visible: !root.useGpuGlass
        opacity: Math.max(0.0, Math.min(1.0, root.materialize))

        Rectangle {
            anchors.fill: parent
            radius: root.radius
            gradient: Gradient {
                GradientStop { position: 0.0; color: prv.fallbackTop }
                GradientStop { position: 1.0; color: prv.fallbackBottom }
            }
        }

        Rectangle {
            anchors.fill: parent
            radius: root.radius
            visible: root.accentTint.a > 0
            color: root.accentTint
        }

        // Subtle interactive hover sheen in fallback path
        Rectangle {
            anchors.fill: parent
            radius: root.radius
            visible: root.interactive && prv.hoverLift > 0.001 && !AtStyle.highContrastEffective
            color: AtStyle.dark ? Qt.rgba(1, 1, 1, 0.07 * prv.hoverLift)
                                : Qt.rgba(1, 1, 1, 0.18 * prv.hoverLift)
        }

        // Subtle sculpted upper-bevel sheen in fallback path (avoids flat uniform box feel)
        Rectangle {
            anchors.fill: parent
            anchors.margins: 1
            visible: !AtStyle.highContrastEffective
            radius: Math.max(0, root.radius - 1)
            gradient: Gradient {
                GradientStop { position: 0.0; color: AtStyle.dark ? Qt.rgba(1, 1, 1, 0.09) : Qt.rgba(1, 1, 1, 0.34) }
                GradientStop { position: 0.24; color: "transparent" }
                GradientStop { position: 0.82; color: "transparent" }
                GradientStop { position: 1.0; color: AtStyle.dark ? Qt.rgba(1, 1, 1, 0.03) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.03) }
            }
        }

        // Inner 1px specular rim
        Rectangle {
            anchors.fill: parent
            anchors.margins: 1
            visible: !AtStyle.highContrastEffective
            radius: Math.max(0, root.radius - 1)
            color: "transparent"
            border.width: 1
            border.color: AtStyle.dark ? Qt.rgba(1, 1, 1, 0.18 + prv.hoverLift * 0.10)
                                       : Qt.rgba(1, 1, 1, 0.78)
        }

        // Outer 1px lock hairline (thickened under High Contrast / Increase Contrast)
        Rectangle {
            anchors.fill: parent
            radius: root.radius
            color: "transparent"
            border.width: AtStyle.highContrastEffective ? 1.5 : 1
            border.color: prv.outerBorderColor
        }
    }

    // Layer 5: Foreground content host (emerges cleanly slightly after glass condensation)
    Item {
        id: contentLayer
        anchors.fill: parent
        opacity: root.materialize >= 0.999
                 ? 1.0
                 : Math.max(0.0, Math.min(1.0, (root.materialize - 0.24) / 0.70))
        clip: root.clipContent
        layer.enabled: root.clipContent
                       && root.clipCorners
                       && !root.isSoftwareBackend
                       && root.radius > 0
                       && root.width > 0
                       && root.height > 0
        layer.smooth: true
        layer.effect: RoundedCornersEffect {
            radius: root.radius
        }
    }
}
