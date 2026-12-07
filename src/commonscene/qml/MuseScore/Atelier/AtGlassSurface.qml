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

//! NOTE: Unified Apple Liquid Glass surface container for Z1/Z2 Atelier chrome.
//! Uses single-pass GPU LiquidGlassEffect (with folded ambient + contact elevation shadows)
//! when available, and skips all GPU nodes completely on Software Renderer or accessibility fallbacks.
Item {
    id: root

    property string tier: "pill" // "pill" | "strip" | "pane" | "popover"
    property var backdrop: null
    property real radius: AtStyle.radiusForTier(tier, height)
    property color accentTint: "transparent"

    property bool interactive: false
    property bool hovered: false
    property bool pressed: false
    property var hoverPos: Qt.vector2d(-1, -1)

    property bool shadowEnabled: true
    property bool clipContent: false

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

    function syncBackdropMapping() {
        prv.uvTrigger++
    }

    scale: (root.interactive && root.pressed && !AtStyle.reduceMotion) ? 0.985 : 1.0
    Behavior on scale {
        enabled: !AtStyle.reduceMotion
        NumberAnimation { duration: AtStyle.motionFast; easing.type: Easing.OutCubic }
    }

    Component.onCompleted: Qt.callLater(syncBackdropMapping)

    QtObject {
        id: prv

        property int uvTrigger: 0

        readonly property real targetHoverLift: root.interactive
                                                ? (root.pressed ? 0.55 : (root.hovered ? 1.0 : 0.0))
                                                : 0.0
        property real hoverLift: targetHoverLift
        Behavior on hoverLift {
            enabled: !AtStyle.reduceMotion
            NumberAnimation { duration: AtStyle.motionFast; easing.type: Easing.OutCubic }
        }

        readonly property color tintTop: {
            switch (root.tier) {
            case "strip": return AtStyle.stripTintTop
            case "pane": return AtStyle.paneTintTop
            case "popover": return AtStyle.popoverTintTop
            case "pill":
            default: return AtStyle.pillTintTop
            }
        }

        readonly property color tintBottom: {
            switch (root.tier) {
            case "strip": return AtStyle.stripTintBottom
            case "pane": return AtStyle.paneTintBottom
            case "popover": return AtStyle.popoverTintBottom
            case "pill":
            default: return AtStyle.pillTintBottom
            }
        }

        readonly property color fallbackTop: {
            if (AtStyle.highContrastEffective || AtStyle.reduceTransparency) {
                return tintTop
            }
            if (root.isSoftwareBackend) {
                if (root.tier === "popover") {
                    return AtStyle.dark ? "#F5282B34" : "#F5FFFFFF"
                }
                return AtStyle.dark ? "#EE272930" : "#EEF9FAFC"
            }
            return tintTop
        }

        readonly property color fallbackBottom: {
            if (AtStyle.highContrastEffective || AtStyle.reduceTransparency) {
                return tintBottom
            }
            if (root.isSoftwareBackend) {
                if (root.tier === "popover") {
                    return AtStyle.dark ? "#F71C1E25" : "#F2F6F8FC"
                }
                return AtStyle.dark ? "#F21E2026" : "#EBF0F2F7"
            }
            return tintBottom
        }

        readonly property color outerBorderColor: root.tier === "popover"
                                                  ? AtStyle.popoverHairline
                                                  : AtStyle.outerHairline

        readonly property real bevelWidth: {
            switch (root.tier) {
            case "pane": return 8.5
            case "strip": return 7.5
            case "popover": return 7.0
            case "pill":
            default: return 7.0
            }
        }

        readonly property real refraction: AtStyle.isTinted
                                           ? 0.005
                                           : (root.tier === "pane" ? 0.009 : 0.010)
        readonly property real dispersion: AtStyle.isTinted ? 0.0005 : 0.0010

        readonly property real contactOffsetY: (root.tier === "pane" || root.tier === "popover") ? 2 : 1
        readonly property real contactBlur: {
            if (root.tier === "popover") {
                return AtStyle.dark ? 8 : 6
            }
            if (root.tier === "pane") {
                return AtStyle.dark ? 6 : 5
            }
            return AtStyle.dark ? 4 : 3
        }
        readonly property color contactColor: {
            if (root.tier === "popover") {
                return AtStyle.dark ? Qt.rgba(0, 0, 0, 0.50) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.10)
            }
            if (root.tier === "pane") {
                return AtStyle.dark ? Qt.rgba(0, 0, 0, 0.45) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.07)
            }
            return AtStyle.dark ? Qt.rgba(0, 0, 0, 0.40) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.08)
        }

        readonly property real ambientOffsetY: {
            if (root.tier === "popover") {
                return AtStyle.dark ? 18 : 16
            }
            if (root.tier === "pane") {
                return AtStyle.dark ? 14 : 12
            }
            return AtStyle.dark ? 8 : 6
        }
        readonly property real ambientBlur: {
            if (root.tier === "popover") {
                return AtStyle.dark ? 44 : 40
            }
            if (root.tier === "pane") {
                return AtStyle.dark ? 36 : 32
            }
            return AtStyle.dark ? 22 : 18
        }
        readonly property color ambientColor: {
            if (root.tier === "popover") {
                return AtStyle.dark ? Qt.rgba(0, 0, 0, 0.62) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.18)
            }
            if (root.tier === "pane") {
                return AtStyle.dark ? Qt.rgba(0, 0, 0, 0.52) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.12)
            }
            return AtStyle.dark ? Qt.rgba(0, 0, 0, 0.42) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.10)
        }

        readonly property vector2d normalizedHoverPos: root.hoverPos
                                                       ? Qt.vector2d(root.hoverPos.x, root.hoverPos.y)
                                                       : Qt.vector2d(-1, -1)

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
            return Qt.vector4d(pt.x / ow, pt.y / oh, root.width / ow, root.height / oh)
        }
    }

    // Layer 0 (GPU fallback only when Reduce Transparency disables LiquidGlassEffect):
    // When useGpuGlass is active, ambient + contact shadows are folded directly into liquidglass.frag.
    Loader {
        id: shadowLoader
        anchors.fill: parent
        active: root.useGpuShadows && !root.useGpuGlass

        sourceComponent: StyledRectangularShadow {
            anchors.fill: parent
            offset.x: 0
            offset.y: prv.ambientOffsetY
            blur: prv.ambientBlur
            radius: root.radius
            color: prv.ambientColor
        }
    }

    // Layer 0 (Software fallback): subtle vector contact elevation rim
    Rectangle {
        visible: !root.useGpuShadows && root.shadowEnabled && !AtStyle.highContrastEffective
        x: 0
        y: 1
        width: root.width
        height: root.height + 1
        radius: root.radius
        color: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.36) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.08)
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
            blurredBackdrop: root.backdrop ? root.backdrop.textureProvider : null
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
            itemSize: Qt.vector2d(Math.max(1, root.width), Math.max(1, root.height))
            hoverPos: prv.normalizedHoverPos
            radius: root.radius
            bevelWidth: prv.bevelWidth
            refraction: prv.refraction
            dispersion: prv.dispersion
            hoverLift: prv.hoverLift
        }
    }

    // Layers 1-4 (Pure QML Vector Fallback for Software backend / Reduce Transparency / High Contrast / Z2)
    Item {
        anchors.fill: parent
        visible: !root.useGpuGlass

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
            color: AtStyle.dark ? Qt.rgba(1, 1, 1, 0.05 * prv.hoverLift)
                                : Qt.rgba(1, 1, 1, 0.14 * prv.hoverLift)
        }

        // Inner 1px specular rim
        Rectangle {
            anchors.fill: parent
            anchors.margins: 1
            visible: !AtStyle.highContrastEffective
            radius: Math.max(0, root.radius - 1)
            color: "transparent"
            border.width: 1
            border.color: AtStyle.specularTop
            opacity: AtStyle.dark ? (0.85 + prv.hoverLift * 0.15) : 0.85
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

    // Layer 5: Foreground content host
    Item {
        id: contentLayer
        anchors.fill: parent
        clip: root.clipContent
    }
}
