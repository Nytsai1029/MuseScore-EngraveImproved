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

//! NOTE: Unified Apple Liquid Glass merging container (SwiftUI GlassEffectContainer equivalent).
//! Renders up to 4 neighboring glass capsules in a single GPU pass with a C2 cubic smooth-min SDF
//! union so adjacent capsules exhibit surface tension, fuse fluidly when swelling or budding apart,
//! and share continuous refraction, specular highlights, and unified shadows.
Item {
    id: root

    property string tier: "pill" // "pill" | "strip"
    property var backdrop: null
    property var shapes: []      // Up to 4 child Items whose geometry defines the liquid shapes
    property color accentTint: "transparent"
    property real mergeK: 16.0   // Smooth-min liquid bridge radius in logical pixels

    property bool interactive: true
    property bool shadowEnabled: true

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

    Component.onCompleted: Qt.callLater(syncBackdropMapping)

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
        target: root.interactive ? (internalPress.active ? 1.55 : (internalHover.hovered ? 1.0 : 0.0)) : 0.0
        preset: internalPress.active ? AtStyle.springPress : AtStyle.springSnappy
    }

    QtObject {
        id: prv

        property int uvTrigger: 0

        readonly property Item m0: (root.shapes && root.shapes.length > 0 && root.shapes[0]) ? root.shapes[0] : null
        readonly property Item m1: (root.shapes && root.shapes.length > 1 && root.shapes[1]) ? root.shapes[1] : null
        readonly property Item m2: (root.shapes && root.shapes.length > 2 && root.shapes[2]) ? root.shapes[2] : null
        readonly property Item m3: (root.shapes && root.shapes.length > 3 && root.shapes[3]) ? root.shapes[3] : null

        function evalMemberRect(item) {
            if (!item || !item.visible || item.opacity <= 0.01 || item.width <= 1 || item.height <= 1) {
                return Qt.vector4d(0, 0, 0, 0)
            }
            var pt = item.mapToItem(root, 0, 0)
            var pt2 = item.mapToItem(root, item.width, item.height)
            var w = Math.abs(pt2.x - pt.x)
            var h = Math.abs(pt2.y - pt.y)
            if (w <= 1 || h <= 1) {
                return Qt.vector4d(0, 0, 0, 0)
            }
            return Qt.vector4d(pt.x + w * 0.5, pt.y + h * 0.5, w * 0.5, h * 0.5)
        }

        function evalMemberRadius(item) {
            if (!item || !item.visible || item.height <= 0) {
                return AtStyle.radiusForTier(root.tier, AtStyle.toolbarCapsuleHeight)
            }
            var baseR = (item.glassRadius !== undefined)
                        ? item.glassRadius
                        : AtStyle.radiusForTier(root.tier, item.height)
            return baseR * Math.abs(item.scale)
        }

        function evalMemberAccent(item) {
            if (!item || !item.visible || item.glassAccentWeight === undefined) {
                return 0.0
            }
            return item.glassAccentWeight
        }

        readonly property vector4d shape0: {
            if (!m0) return Qt.vector4d(0, 0, 0, 0)
            void m0.x; void m0.y; void m0.width; void m0.height; void m0.scale; void m0.visible; void m0.opacity
            void (m0.parent ? (m0.parent.x + m0.parent.y + m0.parent.width) : 0)
            void root.width; void root.height; void prv.uvTrigger
            return evalMemberRect(m0)
        }
        readonly property vector4d shape1: {
            if (!m1) return Qt.vector4d(0, 0, 0, 0)
            void m1.x; void m1.y; void m1.width; void m1.height; void m1.scale; void m1.visible; void m1.opacity
            void (m1.parent ? (m1.parent.x + m1.parent.y + m1.parent.width) : 0)
            void root.width; void root.height; void prv.uvTrigger
            return evalMemberRect(m1)
        }
        readonly property vector4d shape2: {
            if (!m2) return Qt.vector4d(0, 0, 0, 0)
            void m2.x; void m2.y; void m2.width; void m2.height; void m2.scale; void m2.visible; void m2.opacity
            void (m2.parent ? (m2.parent.x + m2.parent.y + m2.parent.width) : 0)
            void root.width; void root.height; void prv.uvTrigger
            return evalMemberRect(m2)
        }
        readonly property vector4d shape3: {
            if (!m3) return Qt.vector4d(0, 0, 0, 0)
            void m3.x; void m3.y; void m3.width; void m3.height; void m3.scale; void m3.visible; void m3.opacity
            void (m3.parent ? (m3.parent.x + m3.parent.y + m3.parent.width) : 0)
            void root.width; void root.height; void prv.uvTrigger
            return evalMemberRect(m3)
        }

        readonly property vector4d radii: Qt.vector4d(evalMemberRadius(m0),
                                                      evalMemberRadius(m1),
                                                      evalMemberRadius(m2),
                                                      evalMemberRadius(m3))
        readonly property vector4d accentWeights: Qt.vector4d(evalMemberAccent(m0),
                                                              evalMemberAccent(m1),
                                                              evalMemberAccent(m2),
                                                              evalMemberAccent(m3))

        readonly property vector2d rawHoverPos: {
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

        property vector2d latchedHoverPos: Qt.vector2d(-1, -1)
        onRawHoverPosChanged: {
            if (rawHoverPos.x >= 0 && rawHoverPos.y >= 0) {
                latchedHoverPos = rawHoverPos
            }
        }

        readonly property real hoverLift: Math.max(0.0, hoverLiftSpring.value)
        readonly property vector2d effectiveHoverPos: {
            if (rawHoverPos.x >= 0 && rawHoverPos.y >= 0) {
                return rawHoverPos
            }
            return hoverLift > 0.001 ? latchedHoverPos : Qt.vector2d(-1, -1)
        }

        readonly property color tintTop: root.tier === "strip" ? AtStyle.stripTintTop : AtStyle.pillTintTop
        readonly property color tintBottom: root.tier === "strip" ? AtStyle.stripTintBottom : AtStyle.pillTintBottom
        readonly property color fallbackTop: (AtStyle.highContrastEffective || AtStyle.reduceTransparency)
                                             ? tintTop
                                             : (AtStyle.dark ? "#EE2E323D" : "#F2FFFFFF")
        readonly property color fallbackBottom: (AtStyle.highContrastEffective || AtStyle.reduceTransparency)
                                                ? tintBottom
                                                : (AtStyle.dark ? "#F222252E" : "#EEF1F4F9")

        readonly property real bevelWidth: AtStyle.glassBevel(root.tier)

        readonly property vector4d lensParams: {
            var tinted = AtStyle.isTinted
            if (root.tier === "strip") {
                return tinted ? Qt.vector4d(0.44, 4.8, 1.45, 0.0)
                              : Qt.vector4d(0.54, 5.6, 1.47, AtStyle.glassDispersion(root.tier))
            }
            return tinted ? Qt.vector4d(0.46, 4.4, 1.46, 0.0)
                          : Qt.vector4d(0.58, 5.2, 1.48, AtStyle.glassDispersion(root.tier))
        }

        readonly property vector4d clarityParams: {
            var tinted = AtStyle.isTinted
            var dark = AtStyle.dark
            if (root.tier === "strip") {
                return tinted ? Qt.vector4d(0.68, 0.80, 1.30, dark ? 0.020 : 0.0)
                              : Qt.vector4d(0.45, 0.90, dark ? 1.48 : 1.46, dark ? 0.030 : 0.0)
            }
            return tinted ? Qt.vector4d(0.62, 0.84, 1.30, dark ? 0.022 : 0.0)
                          : Qt.vector4d(0.32, 0.94, dark ? 1.50 : 1.48, dark ? 0.032 : 0.0)
        }

        readonly property vector4d adaptParams: {
            var tinted = AtStyle.isTinted
            var dark = AtStyle.dark
            var darkFlag = dark ? 1.0 : 0.0
            if (root.tier === "strip") {
                return dark ? Qt.vector4d(tinted ? 0.80 : 0.68, 0.0, AtStyle.glassBoldness, darkFlag)
                            : Qt.vector4d(tinted ? 0.74 : 0.60, tinted ? 0.050 : 0.035, AtStyle.glassBoldness, darkFlag)
            }
            return dark ? Qt.vector4d(tinted ? 0.78 : 0.66, 0.0, AtStyle.glassBoldness, darkFlag)
                        : Qt.vector4d(tinted ? 0.72 : 0.58, tinted ? 0.050 : 0.035, AtStyle.glassBoldness, darkFlag)
        }

        readonly property real contactOffsetY: 1.0
        readonly property real contactBlur: AtStyle.dark ? 5 : 4
        readonly property color contactColor: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.22)
                                                           : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.075)
        readonly property real ambientOffsetY: AtStyle.dark ? 7 : 5
        readonly property real ambientBlur: AtStyle.dark ? 30 : 26
        readonly property color ambientColor: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.26)
                                                           : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.095)

        readonly property real shadowPadX: root.useGpuShadows
                                           ? Math.ceil(Math.max(ambientBlur, contactBlur) + 6)
                                           : 8
        readonly property real shadowPadTop: root.useGpuShadows
                                             ? Math.ceil(Math.max(0, Math.max(ambientBlur - ambientOffsetY,
                                                                              contactBlur - contactOffsetY)) + 6)
                                             : 8
        readonly property real shadowPadBottom: root.useGpuShadows
                                                ? Math.ceil(Math.max(ambientBlur + ambientOffsetY,
                                                                     contactBlur + contactOffsetY) + 6)
                                                : 8

        readonly property vector4d shadowPadVec: Qt.vector4d(shadowPadX,
                                                             shadowPadTop,
                                                             shadowPadX * 2,
                                                             shadowPadTop + shadowPadBottom)
        readonly property vector4d shadowParamsVec: root.useGpuShadows
                                                    ? Qt.vector4d(ambientOffsetY, ambientBlur, contactOffsetY, contactBlur)
                                                    : Qt.vector4d(0, 0, 0, 0)

        readonly property Item backdropOrigin: (root.backdrop && root.backdrop.originItem)
                                               ? root.backdrop.originItem
                                               : null
        readonly property Item backdropCommonAncestor: backdropOrigin ? backdropOrigin.parent : null
        readonly property Item a1: (root.parent && root.parent !== backdropCommonAncestor) ? root.parent : null
        readonly property Item a2: (a1 && a1.parent && a1.parent !== backdropCommonAncestor) ? a1.parent : null
        readonly property Item a3: (a2 && a2.parent && a2.parent !== backdropCommonAncestor) ? a2.parent : null

        readonly property vector4d uvRect: {
            if (!root.useGpuGlass || !root.visible || root.opacity <= 0.001 || !backdropOrigin) {
                return Qt.vector4d(0.0, 0.0, 1.0, 1.0)
            }

            void root.x; void root.y; void root.width; void root.height
            void (a1 ? (a1.x + a1.y) : 0)
            void (a2 ? (a2.x + a2.y) : 0)
            void (a3 ? (a3.x + a3.y) : 0)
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

    // Unified GPU smooth-min Liquid Glass group pass
    Loader {
        id: gpuGroupLoader
        anchors.fill: parent
        anchors.leftMargin: -prv.shadowPadX
        anchors.rightMargin: -prv.shadowPadX
        anchors.topMargin: -prv.shadowPadTop
        anchors.bottomMargin: -prv.shadowPadBottom
        active: root.useGpuGlass
        visible: root.width > 0 && root.height > 0

        sourceComponent: LiquidGlassGroupEffect {
            anchors.fill: parent
            source: root.backdrop ? root.backdrop.textureProvider : null
            rawSource: root.backdrop
                       ? (root.backdrop.rawTextureProvider ? root.backdrop.rawTextureProvider : root.backdrop.textureProvider)
                       : null
            tintTop: prv.tintTop
            tintBottom: prv.tintBottom
            outerBorderColor: AtStyle.outerHairline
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
            shape0: prv.shape0
            shape1: prv.shape1
            shape2: prv.shape2
            shape3: prv.shape3
            radii: prv.radii
            accentWeights: prv.accentWeights
            itemSize: Qt.vector2d(Math.max(1, root.width), Math.max(1, root.height))
            hoverPos: prv.effectiveHoverPos
            bevelWidth: prv.bevelWidth
            hoverLift: prv.hoverLift
            mergeK: AtStyle.reduceMotion ? 0.5 : root.mergeK
        }
    }

    // Vector fallback for Software / Reduce Transparency / High Contrast
    Item {
        anchors.fill: parent
        visible: !root.useGpuGlass

        Repeater {
            model: 4

            delegate: Item {
                readonly property vector4d shapeVec: index === 0 ? prv.shape0
                                                   : (index === 1 ? prv.shape1
                                                   : (index === 2 ? prv.shape2 : prv.shape3))
                readonly property real shapeRadius: index === 0 ? prv.radii.x
                                                  : (index === 1 ? prv.radii.y
                                                  : (index === 2 ? prv.radii.z : prv.radii.w))
                readonly property real accentW: index === 0 ? prv.accentWeights.x
                                              : (index === 1 ? prv.accentWeights.y
                                              : (index === 2 ? prv.accentWeights.z : prv.accentWeights.w))

                visible: shapeVec.z > 0.5 && shapeVec.w > 0.5
                x: shapeVec.x - shapeVec.z
                y: shapeVec.y - shapeVec.w
                width: shapeVec.z * 2
                height: shapeVec.w * 2

                Rectangle {
                    visible: root.shadowEnabled && !AtStyle.highContrastEffective
                    x: 0
                    y: 1
                    width: parent.width
                    height: parent.height + 1
                    radius: parent.shapeRadius
                    color: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.28) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.09)
                }

                Rectangle {
                    anchors.fill: parent
                    radius: parent.shapeRadius
                    gradient: Gradient {
                        GradientStop { position: 0.0; color: prv.fallbackTop }
                        GradientStop { position: 1.0; color: prv.fallbackBottom }
                    }
                }

                Rectangle {
                    anchors.fill: parent
                    radius: parent.shapeRadius
                    visible: root.accentTint.a > 0 && parent.accentW > 0.01
                    opacity: parent.accentW
                    color: root.accentTint
                }

                Rectangle {
                    anchors.fill: parent
                    radius: parent.shapeRadius
                    color: "transparent"
                    border.width: AtStyle.highContrastEffective ? 1.5 : 1
                    border.color: AtStyle.outerHairline
                }
            }
        }
    }

    Item {
        id: contentLayer
        anchors.fill: parent
    }
}
