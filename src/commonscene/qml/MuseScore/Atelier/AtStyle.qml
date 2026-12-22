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
pragma Singleton

import QtQuick

import Muse.Ui 1.0
import Muse.UiComponents 1.0

//! NOTE: Design tokens for the Atelier Liquid Glass skin (calibrated Demo v3 optical values).
QtObject {
    // Theme & accessibility state
    readonly property bool dark: ui.theme.isDark
    readonly property bool isHighContrast: ui.theme.isHighContrast
    readonly property bool reduceTransparency: ui.theme.reduceTransparency
    readonly property bool increaseContrast: ui.theme.increaseContrast
    readonly property bool reduceMotion: ui.theme.reduceMotion
    readonly property bool isTinted: ui.theme.glassAppearance === "tinted"
    readonly property bool highContrastEffective: isHighContrast || increaseContrast

    // AtStyle is a QtObject singleton, so GPU availability is queried via ui.isEffectsAllowed
    // (Item-based glass components additionally check GraphicsInfo.api !== GraphicsInfo.Software).
    readonly property bool useGpuGlass: ui.isEffectsAllowed
                                        && !reduceTransparency
                                        && !highContrastEffective

    // Z0 content & canvas tokens (strictly opaque, never glass)
    readonly property color canvas: isHighContrast
                                    ? (dark ? "#0A0B0E" : "#D4D8E2")
                                    : (dark ? "#15161A" : "#E6E8EE")
    readonly property color homeSurface: isHighContrast
                                         ? (dark ? "#000000" : "#FFFFFF")
                                         : (dark ? "#18191D" : "#F5F6F9")
    readonly property color cardSurface: isHighContrast
                                         ? (dark ? "#0A0B0E" : "#FFFFFF")
                                         : (dark ? "#22242A" : "#FFFFFF")
    readonly property color cardBorder: highContrastEffective
                                        ? (dark ? "#FFFFFF" : "#000000")
                                        : (dark ? Qt.rgba(1, 1, 1, 0.10) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.08))
    readonly property color scrollEdgeTop: dark
                                           ? Qt.rgba(21 / 255, 22 / 255, 26 / 255, 0.35)
                                           : Qt.rgba(230 / 255, 232 / 255, 238 / 255, 0.24)

    // Z1 & Z2 Liquid Glass calibrated Apple optical tints (clear small lenses + adaptive local-luma scrim)
    readonly property color pillTintTop: {
        if (highContrastEffective) {
            return dark ? "#000000" : "#FFFFFF"
        }
        if (reduceTransparency) {
            return dark ? "#2F323B" : "#FFFFFF"
        }
        if (dark) {
            return isTinted ? Qt.rgba(40 / 255, 44 / 255, 54 / 255, 0.50)
                            : Qt.rgba(44 / 255, 48 / 255, 60 / 255, 0.28)
        }
        return Qt.rgba(1, 1, 1, isTinted ? 0.56 : 0.36)
    }

    readonly property color pillTintBottom: {
        if (highContrastEffective) {
            return dark ? "#000000" : "#FFFFFF"
        }
        if (reduceTransparency) {
            return dark ? "#26282F" : "#F6F7FA"
        }
        if (dark) {
            return isTinted ? Qt.rgba(25 / 255, 28 / 255, 36 / 255, 0.56)
                            : Qt.rgba(28 / 255, 31 / 255, 40 / 255, 0.34)
        }
        return isTinted ? Qt.rgba(246 / 255, 248 / 255, 253 / 255, 0.50)
                        : Qt.rgba(248 / 255, 250 / 255, 1, 0.30)
    }

    readonly property color stripTintTop: {
        if (highContrastEffective) {
            return dark ? "#000000" : "#FFFFFF"
        }
        if (reduceTransparency) {
            return dark ? "#2D3038" : "#FDFEFF"
        }
        if (dark) {
            return isTinted ? Qt.rgba(38 / 255, 42 / 255, 52 / 255, 0.52)
                            : Qt.rgba(42 / 255, 46 / 255, 58 / 255, 0.30)
        }
        return Qt.rgba(1, 1, 1, isTinted ? 0.58 : 0.38)
    }

    readonly property color stripTintBottom: {
        if (highContrastEffective) {
            return dark ? "#000000" : "#FFFFFF"
        }
        if (reduceTransparency) {
            return dark ? "#24262D" : "#F3F5FA"
        }
        if (dark) {
            return isTinted ? Qt.rgba(24 / 255, 27 / 255, 35 / 255, 0.58)
                            : Qt.rgba(26 / 255, 29 / 255, 38 / 255, 0.36)
        }
        return isTinted ? Qt.rgba(245 / 255, 247 / 255, 252 / 255, 0.52)
                        : Qt.rgba(247 / 255, 249 / 255, 1, 0.32)
    }

    readonly property color paneTintTop: {
        if (highContrastEffective) {
            return dark ? "#000000" : "#FFFFFF"
        }
        if (reduceTransparency) {
            return dark ? "#26282F" : "#F6F7FA"
        }
        if (dark) {
            return isTinted ? Qt.rgba(34 / 255, 37 / 255, 46 / 255, 0.69)
                            : Qt.rgba(38 / 255, 42 / 255, 52 / 255, 0.47)
        }
        return Qt.rgba(252 / 255, 253 / 255, 1, isTinted ? 0.77 : 0.55)
    }

    readonly property color paneTintBottom: {
        if (highContrastEffective) {
            return dark ? "#000000" : "#FFFFFF"
        }
        if (reduceTransparency) {
            return dark ? "#1E2026" : "#EEF0F5"
        }
        if (dark) {
            return isTinted ? Qt.rgba(22 / 255, 24 / 255, 31 / 255, 0.75)
                            : Qt.rgba(24 / 255, 27 / 255, 35 / 255, 0.53)
        }
        return isTinted ? Qt.rgba(244 / 255, 246 / 255, 251 / 255, 0.73)
                        : Qt.rgba(245 / 255, 247 / 255, 252 / 255, 0.49)
    }

    // High-opacity popover tints preserved for non-blurred popovers (e.g. SearchPopup)
    readonly property color popoverTintTop: {
        if (highContrastEffective) {
            return dark ? "#111318" : "#FFFFFF"
        }
        if (reduceTransparency) {
            return dark ? "#30333E" : "#FFFFFF"
        }
        if (dark) {
            return Qt.rgba(40 / 255, 43 / 255, 52 / 255, isTinted ? 0.95 : 0.90)
        }
        return Qt.rgba(1, 1, 1, isTinted ? 0.95 : 0.90)
    }

    readonly property color popoverTintBottom: {
        if (highContrastEffective) {
            return dark ? "#000000" : "#FFFFFF"
        }
        if (reduceTransparency) {
            return dark ? "#24262E" : "#F6F8FC"
        }
        if (dark) {
            return Qt.rgba(28 / 255, 30 / 255, 37 / 255, isTinted ? 0.96 : 0.92)
        }
        return Qt.rgba(246 / 255, 248 / 255, 252 / 255, isTinted ? 0.93 : 0.86)
    }

    // GPU-backed popover glass tints (used by AtGlassSurface tier: "popover" when live backdrop is bound)
    readonly property color popoverGlassTintTop: {
        if (highContrastEffective) {
            return dark ? "#111318" : "#FFFFFF"
        }
        if (reduceTransparency) {
            return dark ? "#30333E" : "#FFFFFF"
        }
        if (dark) {
            return isTinted ? Qt.rgba(40 / 255, 43 / 255, 52 / 255, 0.72)
                            : Qt.rgba(44 / 255, 48 / 255, 58 / 255, 0.52)
        }
        return Qt.rgba(1, 1, 1, isTinted ? 0.76 : 0.56)
    }

    readonly property color popoverGlassTintBottom: {
        if (highContrastEffective) {
            return dark ? "#000000" : "#FFFFFF"
        }
        if (reduceTransparency) {
            return dark ? "#24262E" : "#F6F8FC"
        }
        if (dark) {
            return isTinted ? Qt.rgba(26 / 255, 29 / 255, 37 / 255, 0.76)
                            : Qt.rgba(28 / 255, 31 / 255, 40 / 255, 0.58)
        }
        return isTinted ? Qt.rgba(245 / 255, 247 / 255, 252 / 255, 0.72)
                        : Qt.rgba(246 / 255, 248 / 255, 252 / 255, 0.50)
    }

    // Luminous specular rims, crisp light-only separation hairlines & internal vibrancy partitions
    readonly property color outerHairline: highContrastEffective
                                           ? (dark ? "#FFFFFF" : "#000000")
                                           : (dark ? Qt.rgba(1, 1, 1, isTinted ? 0.14 : 0.11)
                                                   : Qt.rgba(15 / 255, 23 / 255, 42 / 255, isTinted ? 0.065 : 0.05))
    readonly property color popoverHairline: highContrastEffective
                                             ? (dark ? "#FFFFFF" : "#000000")
                                             : (dark ? Qt.rgba(1, 1, 1, 0.15)
                                                     : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.065))
    readonly property color specularTop: highContrastEffective
                                         ? (dark ? Qt.rgba(1, 1, 1, 0.20) : "transparent")
                                         : (dark ? Qt.rgba(1, 1, 1, 0.34) : Qt.rgba(1, 1, 1, 0.96))
    readonly property color specularBottom: highContrastEffective
                                            ? "transparent"
                                            : (dark ? Qt.rgba(220 / 255, 234 / 255, 1, 0.18) : Qt.rgba(1, 1, 1, 0.68))
    readonly property color dividerHairline: highContrastEffective
                                             ? (dark ? Qt.rgba(1, 1, 1, 0.45) : Qt.rgba(0, 0, 0, 0.35))
                                             : (dark ? Qt.rgba(1, 1, 1, 0.09)
                                                     : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.08))
    readonly property color railTint: highContrastEffective
                                      ? (dark ? "#111318" : "#F2F3F7")
                                      : (dark ? Qt.rgba(0, 0, 0, 0.16)
                                              : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.035))

    // Foreground label hierarchy
    readonly property color text: isHighContrast
                                  ? ui.theme.fontPrimaryColor
                                  : (increaseContrast
                                     ? (dark ? "#FFFFFF" : "#000000")
                                     : (dark ? Qt.rgba(248 / 255, 249 / 255, 252 / 255, 0.94)
                                             : Qt.rgba(18 / 255, 20 / 255, 26 / 255, 0.90)))
    readonly property color text2: isHighContrast
                                   ? ui.theme.fontSecondaryColor
                                   : (increaseContrast
                                      ? (dark ? "#E8EAF2" : "#1D1F26")
                                      : (dark ? Qt.rgba(235 / 255, 237 / 255, 245 / 255, 0.74)
                                              : Qt.rgba(18 / 255, 20 / 255, 26 / 255, 0.62)))
    readonly property color text3: highContrastEffective
                                   ? (dark ? "#C8CCD8" : "#383C47")
                                   : (dark ? Qt.rgba(235 / 255, 237 / 255, 245 / 255, 0.48)
                                           : Qt.rgba(18 / 255, 20 / 255, 26 / 255, 0.42))
    readonly property color textDisabled: highContrastEffective
                                          ? (dark ? "#8E93A2" : "#5A5F6E")
                                          : (dark ? Qt.rgba(235 / 255, 237 / 255, 245 / 255, 0.40)
                                                  : Qt.rgba(18 / 255, 20 / 255, 26 / 255, 0.38))

    // Non-blurred vibrancy interactive fills (never glass-on-glass)
    readonly property color controlNormal: highContrastEffective
                                           ? (dark ? Qt.rgba(1, 1, 1, 0.14) : Qt.rgba(0, 0, 0, 0.09))
                                           : (dark ? Qt.rgba(1, 1, 1, 0.065)
                                                   : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.045))
    readonly property color controlHover: highContrastEffective
                                          ? (dark ? Qt.rgba(1, 1, 1, 0.24) : Qt.rgba(0, 0, 0, 0.16))
                                          : (dark ? Qt.rgba(1, 1, 1, 0.12)
                                                  : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.085))
    readonly property color controlPressed: highContrastEffective
                                            ? (dark ? Qt.rgba(1, 1, 1, 0.34) : Qt.rgba(0, 0, 0, 0.24))
                                            : (dark ? Qt.rgba(1, 1, 1, 0.18)
                                                    : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.13))
    readonly property color segmentedThumb: highContrastEffective
                                            ? (dark ? "#2E323D" : "#FFFFFF")
                                            : (dark ? Qt.rgba(1, 1, 1, 0.17) : Qt.rgba(1, 1, 1, 0.92))
    readonly property color segmentedThumbBorder: highContrastEffective
                                                  ? (dark ? "#FFFFFF" : "#000000")
                                                  : (dark ? Qt.rgba(1, 1, 1, 0.18)
                                                          : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.08))

    // Legacy surface & interaction aliases preserved for existing callers
    readonly property color island: ui.theme.backgroundPrimaryColor
    readonly property color island2: ui.theme.backgroundSecondaryColor
    readonly property color raised: ui.theme.popupBackgroundColor
    readonly property color field: (highContrastEffective || reduceTransparency)
                                   ? ui.theme.textFieldColor
                                   : (dark ? Qt.rgba(12 / 255, 13 / 255, 17 / 255, 0.48)
                                           : Qt.rgba(1, 1, 1, 0.72))
    readonly property color stroke: ui.theme.strokeColor
    readonly property color stroke2: ui.theme.controlBorderColor.valid
                                     ? ui.theme.controlBorderColor
                                     : ui.theme.strokeColor
    readonly property color button: controlNormal
    readonly property color hover: controlHover
    readonly property color pressed: controlPressed
    readonly property color cell: highContrastEffective
                                  ? (dark ? "#14161C" : "#F0F2F7")
                                  : (dark ? Qt.rgba(1, 1, 1, 0.055)
                                          : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.035))

    // Brand accent & engraving semantic colors
    readonly property color accent: ui.theme.accentColor
    readonly property color ink: dark ? ui.theme.linkColor : ui.theme.accentColor
    readonly property color soft: Utils.colorWithAlpha(ui.theme.accentColor, ui.theme.accentOpacityNormal)
    readonly property color accentGlassTop: Utils.colorWithAlpha(
                                                Qt.lighter(accent, dark ? 1.05 : 1.12),
                                                highContrastEffective ? 1.0 : (dark ? 0.93 : 0.94))
    readonly property color accentGlassBottom: Utils.colorWithAlpha(
                                                   Qt.darker(accent, dark ? 1.24 : 1.12),
                                                   highContrastEffective ? 1.0 : (dark ? 0.88 : 0.90))
    // Translucent tinted glass wash for live AtGlassSurface capsules (e.g. primary CTA pills)
    readonly property color accentGlassTint: Utils.colorWithAlpha(
                                                 accent,
                                                 highContrastEffective
                                                 ? 1.0
                                                 : (reduceTransparency
                                                    ? 0.92
                                                    : (isTinted ? (dark ? 0.68 : 0.74)
                                                                : (dark ? 0.50 : 0.56))))
    readonly property color focusRing: Utils.colorWithAlpha(
                                           accent,
                                           highContrastEffective ? 1.0 : (dark ? 0.65 : 0.55))

    //! NOTE: vermilion, only for alignment guides, anchors, and layout consistency warnings
    readonly property color guide: dark ? "#FF5B45" : "#D9381E"
    readonly property color success: dark ? "#30D158" : "#248A3D"
    readonly property color warning: dark ? "#FF9F0A" : "#B25000"

    // Layout & concentric geometry tokens
    readonly property int toolBarHeight: 52
    readonly property int statusBarHeight: 30
    readonly property int libraryWidth: 284
    readonly property int railWidth: 48
    readonly property int propertiesWidth: 284

    readonly property int paneRadius: 16
    readonly property int stripRadius: 18
    readonly property int popoverRadius: 14
    readonly property int controlRadius: 8
    readonly property int chipRadius: 12
    readonly property int windowMargin: 10
    readonly property int chromeGap: 8
    readonly property int toolbarCapsuleHeight: 36
    readonly property int toolbarButtonSize: 30

    // Motion durations for color/opacity fades (collapsed to 0 when system Reduce Motion is active)
    readonly property int motionFast: reduceMotion ? 0 : 110
    readonly property int motionMorph: reduceMotion ? 0 : 220
    readonly property int motionPane: reduceMotion ? 0 : 260
    readonly property int motionPopover: reduceMotion ? 0 : 180

    // iOS 26 physics spring presets (SwiftUI-equivalent response in seconds & dampingFraction)
    //! NOTE: the optics of the Liquid Glass, for each tier of surfaces. The Standard glass is bold: a wide clear rim
    //! which bends what is behind it, and a tone curve in place of a grey layer. The Tinted glass is calm,
    //! and there is nothing bold without the glass itself (Reduce Transparency, High Contrast, software renderer)
    readonly property real glassBoldness: (isTinted || !useGpuGlass) ? 0.0 : 1.0

    //! NOTE: logical px. The shader keeps the rim away from the labels on small surfaces
    function glassBevel(tier) {
        switch (tier) {
        case "pane": return isTinted ? 13.0 : 16.0
        case "popover": return isTinted ? 12.0 : 18.0
        case "strip": return isTinted ? 11.0 : 16.0
        default: return isTinted ? 10.0 : 14.0
        }
    }

    //! NOTE: how the bold rim splits the light into its colors (a part of the displacement)
    function glassDispersion(tier) {
        return (tier === "pill" || tier === "popover") ? 0.06 : 0.0
    }

    //! NOTE: the darkest and the brightest that the picture behind the bold glass may be, so that the labels
    //! have a contrast of 4.5 : 1 at least over white paper, over the canvas and over dense notes.
    //! The third number is how clear the rim is. The large panes lie over the edge of the page: they are frosted up
    //! to their edge, and darker in the dark theme, so that the page does not seem to run on into them
    function glassToneRange(tier) {
        if (tier === "pane") {
            return dark ? Qt.vector4d(0.090, 0.205, 0.15, 0.0) : Qt.vector4d(0.790, 0.950, 0.15, 0.0)
        }
        if (tier === "popover") {
            return dark ? Qt.vector4d(0.090, 0.270, 1.0, 0.0) : Qt.vector4d(0.790, 0.958, 1.0, 0.0)
        }
        return dark ? Qt.vector4d(0.080, 0.330, 1.0, 0.0) : Qt.vector4d(0.750, 0.968, 1.0, 0.0)
    }

    //! NOTE: for the epsilon of a spring whose value is a number of pixels: less can not be seen
    readonly property real springPixelEpsilon: 0.1

    readonly property var springSnappy:  ({ response: 0.30, damping: 0.74 })
    readonly property var springDrag:    ({ response: 0.12, damping: 1.00 })
    readonly property var springPress:   ({ response: 0.20, damping: 0.70 })
    readonly property var springBouncy:  ({ response: 0.36, damping: 0.62 })
    readonly property var springSmooth:  ({ response: 0.36, damping: 0.85 })
    readonly property var springMorph:   ({ response: 0.32, damping: 0.80 })
    readonly property var springPopover: ({ response: 0.27, damping: 0.75 })
    readonly property var springRetract: ({ response: 0.16, damping: 1.00 })

    //! NOTE: Concentric inner corner radius rule (Apple HIG: inner = outer - inset, clamped >= 4)
    function concentric(outerRadius, inset) {
        return Math.max(4, outerRadius - inset)
    }

    function radiusForTier(tier, h) {
        switch (tier) {
        case "pill":
            return h !== undefined && h > 0 ? h / 2 : toolbarCapsuleHeight / 2
        case "strip":
            return stripRadius
        case "pane":
            return paneRadius
        case "popover":
            return popoverRadius
        default:
            return paneRadius
        }
    }

    //! NOTE: the first shortcut of an action, written as on the keys (e.g. "Ctrl+Alt+1" is "⌥⌘1" on a Mac)
    function keyHint(shortcuts) {
        if (!Boolean(shortcuts)) {
            return ""
        }

        var isMac = Qt.platform.os === "osx"
        var first = String(shortcuts).split(/[;,] ?/)[0]

        return first.replace(/Ctrl\+/g, isMac ? "⌘" : "Ctrl+")
                    .replace(/Meta\+/g, isMac ? "⌃" : "Meta+")
                    .replace(/Alt\+/g, isMac ? "⌥" : "Alt+")
                    .replace(/Shift\+/g, isMac ? "⇧" : "Shift+")
    }

    //! NOTE: the title of an action for a button. In some languages the access key of the menu item
    //! is written after the title, in brackets (e.g. "样式… (S)"), which a button does not need
    function plainTitle(title) {
        return String(title).replace(/\s*[(（][A-Za-z0-9][)）]\s*(…|\.\.\.)?\s*$/, "$1")
    }

    function font(pixelSize, weight) {
        return Qt.font({
            family: ui.theme.bodyFont.family,
            pixelSize: pixelSize,
            weight: weight === undefined ? Font.Normal : weight
        })
    }

    function tabularFont(pixelSize, weight) {
        var f = font(pixelSize, weight)
        if (f.features !== undefined) {
            f.features = { "tnum": 1 }
        }
        return f
    }
}
