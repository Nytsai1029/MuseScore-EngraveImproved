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
import QtQuick.Shapes
import QtQuick.Window

import Muse.Ui 1.0
import Muse.UiComponents 1.0

//! NOTE: one choice of several, shown as a unified track with a single shared floating active thumb.
//! The model is a list of { "title", "value", "enabled", "icon", "shape" }
Rectangle {
    id: root

    property var model: []
    property var currentValue: undefined

    //! NOTE: <= 0 sizes each segment to its content
    property int segmentWidth: 84
    property int minSegmentWidth: 32
    property int segmentHeight: 26
    property real segmentRadius: pill ? segmentHeight / 2 : AtStyle.controlRadius

    property int trackPadding: pill ? 3 : 2
    property int segmentSpacing: 2

    //! NOTE: full-capsule concentric geometry
    property bool pill: false

    //! NOTE: transparent outer track when hosted directly inside an AtGlassSurface pill
    property bool glassTrack: false

    property real fontSize: 13
    property bool tabularNumbers: false

    property NavigationPanel navigationPanel: null
    property int navigationRow: -1
    property int navigationOrderStart: 0
    property string navigationNamePrefix: "Segment"

    signal activated(var value)

    readonly property int currentIndex: {
        if (!Boolean(root.model)) {
            return -1
        }

        for (var i = 0; i < root.model.length; ++i) {
            if (root.model[i].value === root.currentValue) {
                return i
            }
        }

        return -1
    }

    implicitWidth: row.width + 2 * trackPadding
    implicitHeight: segmentHeight + 2 * trackPadding

    width: implicitWidth
    height: implicitHeight

    radius: root.pill ? height / 2 : root.segmentRadius + root.trackPadding
    color: root.glassTrack ? "transparent" : AtStyle.controlNormal
    border.width: !root.glassTrack && AtStyle.highContrastEffective ? 1 : 0
    border.color: AtStyle.outerHairline

    AtSpring {
        id: thumbXSpring
        target: prv.thumbX
        preset: AtStyle.springSnappy
        enabled: prv.animateThumb && prv.fluidMotion
    }

    AtSpring {
        id: thumbWidthSpring
        target: prv.thumbWidth
        preset: AtStyle.springSnappy
        enabled: prv.animateThumb && prv.fluidMotion
    }

    AtSpring {
        id: pressScaleSpring
        target: (prv.pressedCurrent && prv.fluidMotion) ? 1.085 : 1.0
        preset: prv.pressedCurrent ? AtStyle.springPress : AtStyle.springBouncy
        enabled: prv.fluidMotion
    }

    AtSpring {
        id: lensBloomSpring
        target: (prv.pressedCurrent || Math.abs(thumbXSpring.velocity) > 65) ? 1.0 : 0.0
        preset: prv.pressedCurrent ? AtStyle.springPress : AtStyle.springSmooth
        enabled: prv.fluidMotion
    }

    QtObject {
        id: prv

        property bool alive: true
        property int prevIndex: -1
        property bool animateThumb: false
        property bool hasThumb: false
        property bool pressedCurrent: false
        property real thumbX: 0
        property real thumbWidth: 0

        readonly property bool fluidMotion: !AtStyle.reduceMotion && ui.isEffectsAllowed
        readonly property bool useSculptedGlass: !AtStyle.highContrastEffective && !AtStyle.reduceTransparency
        readonly property bool isGpuBackend: ui.isEffectsAllowed && root.GraphicsInfo.api !== GraphicsInfo.Software

        // Velocity-coupled organic stretch (proportional to instantaneous spring velocity, volume-preserving)
        readonly property real velocityStretch: fluidMotion
                                                ? Math.min(0.16, Math.abs(thumbXSpring.velocity) * 0.00018)
                                                : 0.0
        readonly property real morphScaleX: (1.0 + velocityStretch) * pressScaleSpring.value
        readonly property real morphScaleY: (1.0 / Math.sqrt(1.0 + velocityStretch)) * pressScaleSpring.value
        readonly property real morphGlow: Math.max(0.0, Math.min(1.0, lensBloomSpring.value))

        function roundedRectSubpath(x, y, rw, rh, rr) {
            if (rw <= 0.1 || rh <= 0.1) {
                return ""
            }
            var cr = Math.max(0, Math.min(rr, rw * 0.5, rh * 0.5))
            var x1 = x + rw
            var y1 = y + rh
            if (cr <= 0.05) {
                return "M " + x + " " + y
                       + " H " + x1 + " V " + y1 + " H " + x + " Z"
            }
            var hasH = (rw - 2 * cr) > 0.05
            var hasV = (rh - 2 * cr) > 0.05
            var d = "M " + (x + cr) + " " + y
            if (hasH) {
                d += " H " + (x1 - cr)
            }
            d += " A " + cr + " " + cr + " 0 0 1 " + x1 + " " + (y + cr)
            if (hasV) {
                d += " V " + (y1 - cr)
            }
            d += " A " + cr + " " + cr + " 0 0 1 " + (x1 - cr) + " " + y1
            if (hasH) {
                d += " H " + (x + cr)
            }
            d += " A " + cr + " " + cr + " 0 0 1 " + x + " " + (y1 - cr)
            if (hasV) {
                d += " V " + (y + cr)
            }
            d += " A " + cr + " " + cr + " 0 0 1 " + (x + cr) + " " + y + " Z"
            return d
        }

        function capsuleRingPath(w, h, r, thickness) {
            if (w <= thickness * 2 + 0.5 || h <= thickness * 2 + 0.5) {
                return ""
            }
            var outer = roundedRectSubpath(0, 0, w, h, r)
            var inner = roundedRectSubpath(thickness, thickness,
                                           w - 2 * thickness, h - 2 * thickness,
                                           Math.max(0, r - thickness))
            return outer + " " + inner
        }

        function syncThumb(allowAnimate) {
            if (!alive) {
                return
            }

            var idx = root.currentIndex
            var item = idx >= 0 && idx < repeater.count ? repeater.itemAt(idx) : null

            if (!Boolean(item) || item.width <= 0) {
                hasThumb = false
                return
            }

            var targetX = row.x + item.x
            var targetWidth = item.width

            if (!hasThumb || !allowAnimate || !fluidMotion) {
                animateThumb = false
                thumbX = targetX
                thumbWidth = targetWidth
                thumbXSpring.snap(targetX)
                thumbWidthSpring.snap(targetWidth)
                hasThumb = true
                return
            }

            animateThumb = true
            thumbX = targetX
            thumbWidth = targetWidth
        }
    }

    function syncThumbDeferred() {
        if (!prv || !prv.alive || typeof prv.syncThumb !== "function") {
            return
        }
        prv.syncThumb(false)
    }

    onCurrentIndexChanged: {
        var wasValid = prv.prevIndex >= 0 && prv.hasThumb
        prv.prevIndex = root.currentIndex
        prv.syncThumb(wasValid)
    }

    Component.onCompleted: {
        prv.prevIndex = root.currentIndex
        Qt.callLater(root.syncThumbDeferred)
    }

    Component.onDestruction: {
        if (prv) {
            prv.alive = false
        }
    }

    // Whisper-light contact lift in Light mode only (zero heavy shadows; Dark mode stays pure flat lozenge)
    Loader {
        anchors.fill: thumb

        active: thumb.visible && prv.isGpuBackend && !AtStyle.dark && !AtStyle.highContrastEffective
        visible: active

        transform: Scale {
            origin.x: thumb.width * 0.5
            origin.y: thumb.height * 0.5
            xScale: prv.morphScaleX
            yScale: prv.morphScaleY
        }

        sourceComponent: StyledRectangularShadow {
            anchors.fill: parent
            radius: thumb.radius
            offset.x: 0
            offset.y: 1
            blur: 4
            color: Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.06)
        }
    }

    Rectangle {
        id: thumb

        x: thumbXSpring.value
        y: root.trackPadding
        width: thumbWidthSpring.value
        height: root.segmentHeight

        visible: prv.hasThumb && width > 0
        radius: root.pill ? height / 2 : root.segmentRadius

        // Calm borderless Apple lozenge at rest; blooms luminously when pressed or gliding
        color: AtStyle.segmentedThumb
        border.width: AtStyle.highContrastEffective ? 1 : 0
        border.color: AtStyle.segmentedThumbBorder

        transform: Scale {
            origin.x: thumb.width * 0.5
            origin.y: thumb.height * 0.5
            xScale: prv.morphScaleX
            yScale: prv.morphScaleY
        }

        // Dynamic luminous liquid-lens bloom visible during press or high-speed glide
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            visible: prv.useSculptedGlass && prv.morphGlow > 0.005
            color: Qt.rgba(1, 1, 1, (AtStyle.dark ? 0.14 : 0.24) * prv.morphGlow)
        }

        // Opposing dual-angle specular rim emerges strictly during active press/glide (iOS 26 liquid lens)
        Shape {
            id: thumbSpecularRim

            anchors.fill: parent
            anchors.margins: 0.75

            visible: prv.useSculptedGlass && prv.morphGlow > 0.01 && width > 4 && height > 4
            smooth: true
            antialiasing: true
            opacity: prv.morphGlow * 0.92
            preferredRendererType: prv.isGpuBackend ? Shape.CurveRenderer : Shape.GeometryRenderer

            readonly property real diagSpan: (width + height) * 0.5

            ShapePath {
                fillRule: ShapePath.OddEvenFill
                strokeColor: "transparent"
                strokeWidth: -1

                fillGradient: LinearGradient {
                    x1: thumbSpecularRim.width * 0.5 - thumbSpecularRim.diagSpan * 0.5
                    y1: thumbSpecularRim.height * 0.5 - thumbSpecularRim.diagSpan * 0.5
                    x2: thumbSpecularRim.width * 0.5 + thumbSpecularRim.diagSpan * 0.5
                    y2: thumbSpecularRim.height * 0.5 + thumbSpecularRim.diagSpan * 0.5

                    GradientStop {
                        position: 0.0
                        color: AtStyle.dark ? Qt.rgba(1, 1, 1, 0.56) : Qt.rgba(1, 1, 1, 0.98)
                    }
                    GradientStop {
                        position: 0.24
                        color: AtStyle.dark ? Qt.rgba(1, 1, 1, 0.18) : Qt.rgba(1, 1, 1, 0.45)
                    }
                    GradientStop {
                        position: 0.50
                        color: "transparent"
                    }
                    GradientStop {
                        position: 0.76
                        color: AtStyle.dark ? Qt.rgba(1, 1, 1, 0.12) : Qt.rgba(1, 1, 1, 0.36)
                    }
                    GradientStop {
                        position: 1.0
                        color: AtStyle.dark ? Qt.rgba(220 / 255, 234 / 255, 1, 0.34) : Qt.rgba(1, 1, 1, 0.84)
                    }
                }

                PathSvg {
                    path: thumbSpecularRim.visible
                          ? prv.capsuleRingPath(thumbSpecularRim.width,
                                                thumbSpecularRim.height,
                                                Math.max(0, thumb.radius - 0.75),
                                                1.1)
                          : ""
                }
            }
        }
    }

    Row {
        id: row

        x: root.trackPadding
        y: root.trackPadding
        spacing: root.segmentSpacing

        onWidthChanged: prv.syncThumb(false)

        Repeater {
            id: repeater

            model: root.model

            onItemAdded: {
                Qt.callLater(root.syncThumbDeferred)
            }

            onItemRemoved: {
                Qt.callLater(root.syncThumbDeferred)
            }

            delegate: Item {
                id: segment

                readonly property bool isCurrent: modelData.value === root.currentValue
                readonly property bool isEnabled: modelData.enabled === undefined || Boolean(modelData.enabled)
                readonly property bool hasShape: Boolean(modelData.shape)
                readonly property bool hasIcon: !hasShape && Boolean(modelData.icon)
                readonly property real autoWidth: {
                    if (hasShape || hasIcon) {
                        return Math.max(root.minSegmentWidth, root.segmentHeight + 6)
                    }
                    return Math.max(root.minSegmentWidth, textLabel.implicitWidth + 18)
                }

                width: root.segmentWidth > 0 ? root.segmentWidth : autoWidth
                height: root.segmentHeight

                opacity: isEnabled ? 1.0 : ui.theme.itemOpacityDisabled

                onXChanged: {
                    if (isCurrent) {
                        prv.syncThumb(false)
                    }
                }

                onWidthChanged: {
                    if (isCurrent) {
                        prv.syncThumb(false)
                    }
                }

                NavigationControl {
                    id: navCtrl

                    name: root.navigationNamePrefix + "_" + modelData.value
                    panel: root.navigationPanel
                    row: root.navigationRow
                    order: root.navigationOrderStart + model.index
                    enabled: segment.isEnabled && root.enabled && root.visible

                    accessible.role: MUAccessible.RadioButton
                    accessible.name: modelData.title
                    accessible.checked: segment.isCurrent

                    onTriggered: {
                        root.activated(modelData.value)
                    }
                }

                Rectangle {
                    anchors.fill: parent

                    radius: root.pill ? height / 2 : root.segmentRadius
                    color: {
                        if (segment.isCurrent || !segment.isEnabled) {
                            return "transparent"
                        }

                        if (mouseArea.pressed) {
                            return AtStyle.controlPressed
                        }

                        return mouseArea.containsMouse ? AtStyle.controlHover : "transparent"
                    }

                    Behavior on color {
                        enabled: !AtStyle.reduceMotion
                        ColorAnimation {
                            duration: AtStyle.motionFast
                            easing.type: Easing.OutCubic
                        }
                    }

                    NavigationFocusBorder {
                        navigationCtrl: navCtrl
                        border.color: AtStyle.focusRing
                        border.width: AtStyle.highContrastEffective ? 2.5 : 2
                    }
                }

                Item {
                    anchors.fill: parent

                    AtSpring {
                        id: segPressSpring
                        target: (mouseArea.pressed && segment.isEnabled && !AtStyle.reduceMotion)
                                ? (segment.isCurrent ? 1.06 : 1.045)
                                : 1.0
                        preset: mouseArea.pressed ? AtStyle.springPress : AtStyle.springBouncy
                    }

                    scale: segPressSpring.value

                    AtIcon {
                        anchors.centerIn: parent
                        visible: segment.hasShape
                        name: segment.hasShape ? modelData.shape : ""
                        color: segment.isCurrent ? AtStyle.text : AtStyle.text2

                        Behavior on color {
                            enabled: !AtStyle.reduceMotion
                            ColorAnimation { duration: AtStyle.motionFast }
                        }
                    }

                    StyledIconLabel {
                        anchors.centerIn: parent
                        visible: segment.hasIcon
                        iconCode: segment.hasIcon ? modelData.icon : IconCode.NONE
                        color: segment.isCurrent ? AtStyle.text : AtStyle.text2

                        Behavior on color {
                            enabled: !AtStyle.reduceMotion
                            ColorAnimation { duration: AtStyle.motionFast }
                        }
                    }

                    StyledTextLabel {
                        id: textLabel

                        anchors.fill: parent
                        anchors.leftMargin: 4
                        anchors.rightMargin: 4

                        visible: !segment.hasShape && !segment.hasIcon
                        text: modelData.title
                        font: root.tabularNumbers
                              ? AtStyle.tabularFont(root.fontSize, segment.isCurrent ? Font.DemiBold : Font.Medium)
                              : AtStyle.font(root.fontSize, segment.isCurrent ? Font.DemiBold : Font.Medium)
                        color: segment.isCurrent ? AtStyle.text : AtStyle.text2

                        Behavior on color {
                            enabled: !AtStyle.reduceMotion
                            ColorAnimation { duration: AtStyle.motionFast }
                        }
                    }
                }

                MouseArea {
                    id: mouseArea

                    anchors.fill: parent
                    hoverEnabled: true
                    enabled: segment.isEnabled

                    onPressedChanged: {
                        if (segment.isCurrent) {
                            prv.pressedCurrent = pressed
                        } else if (!pressed) {
                            prv.pressedCurrent = false
                        }
                    }

                    onClicked: {
                        navCtrl.requestActiveByInteraction()
                        root.activated(modelData.value)
                    }
                }
            }
        }
    }
}
