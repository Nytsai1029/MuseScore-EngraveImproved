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

    QtObject {
        id: prv

        property bool alive: true
        property int prevIndex: -1
        property bool animateThumb: false
        property bool hasThumb: false
        property real thumbX: 0
        property real thumbWidth: 0
        property real morphScaleX: 1.0
        property real morphScaleY: 1.0
        property real morphGlow: 0.0

        readonly property bool fluidMotion: !AtStyle.reduceMotion && ui.isEffectsAllowed
        readonly property bool useSculptedGlass: !AtStyle.highContrastEffective && !AtStyle.reduceTransparency
        readonly property bool isGpuBackend: ui.isEffectsAllowed && root.GraphicsInfo.api !== GraphicsInfo.Software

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
            var didMove = Math.abs(targetX - thumbX) > 1.0

            if (!hasThumb || !allowAnimate || !fluidMotion) {
                morphPulse.stop()
                morphScaleX = 1.0
                morphScaleY = 1.0
                morphGlow = 0.0
                animateThumb = false
                thumbX = targetX
                thumbWidth = targetWidth
                hasThumb = true
                return
            }

            animateThumb = true
            thumbX = targetX
            thumbWidth = targetWidth
            if (didMove) {
                morphPulse.restart()
            }
        }
    }

    SequentialAnimation {
        id: morphPulse

        ParallelAnimation {
            NumberAnimation {
                target: prv
                property: "morphScaleX"
                to: 1.065
                duration: 85
                easing.type: Easing.OutQuad
            }
            NumberAnimation {
                target: prv
                property: "morphScaleY"
                to: 0.955
                duration: 85
                easing.type: Easing.OutQuad
            }
            NumberAnimation {
                target: prv
                property: "morphGlow"
                to: 1.0
                duration: 85
                easing.type: Easing.OutQuad
            }
        }

        ParallelAnimation {
            NumberAnimation {
                target: prv
                property: "morphScaleX"
                to: 1.0
                duration: 175
                easing.type: Easing.OutBack
                easing.overshoot: 0.8
            }
            NumberAnimation {
                target: prv
                property: "morphScaleY"
                to: 1.0
                duration: 175
                easing.type: Easing.OutBack
                easing.overshoot: 0.8
            }
            NumberAnimation {
                target: prv
                property: "morphGlow"
                to: 0.0
                duration: 175
                easing.type: Easing.OutCubic
            }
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
        morphPulse.stop()
        if (prv) {
            prv.alive = false
        }
    }

    // Subtle dual-layer contact + ambient shadow so the glass lozenge physically floats inside the track
    Loader {
        anchors.fill: thumb

        active: thumb.visible && prv.isGpuBackend && !AtStyle.highContrastEffective
        visible: active

        transform: Scale {
            origin.x: thumb.width * 0.5
            origin.y: thumb.height * 0.5
            xScale: prv.morphScaleX
            yScale: prv.morphScaleY
        }

        sourceComponent: Item {
            anchors.fill: parent

            StyledRectangularShadow {
                anchors.fill: parent
                radius: thumb.radius
                offset.x: 0
                offset.y: 2
                blur: AtStyle.dark ? 7 : 8
                color: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.34)
                                    : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.13)
            }

            StyledRectangularShadow {
                anchors.fill: parent
                radius: thumb.radius
                offset.x: 0
                offset.y: 0.75
                blur: AtStyle.dark ? 2.5 : 3
                color: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.42)
                                    : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.12)
            }
        }
    }

    // Software-backend contact shadow rim
    Rectangle {
        visible: thumb.visible && !prv.isGpuBackend && !AtStyle.highContrastEffective
        x: thumb.x
        y: thumb.y + 1
        width: thumb.width
        height: thumb.height + 0.5
        radius: thumb.radius
        color: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.28)
                            : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.10)
    }

    Rectangle {
        id: thumb

        x: prv.thumbX
        y: root.trackPadding
        width: prv.thumbWidth
        height: root.segmentHeight

        visible: prv.hasThumb && width > 0
        radius: root.pill ? height / 2 : root.segmentRadius

        // Solid fallback color when high contrast or reduce transparency is active
        color: prv.useSculptedGlass ? "transparent" : AtStyle.segmentedThumb
        border.width: 1
        border.color: AtStyle.highContrastEffective
                      ? AtStyle.segmentedThumbBorder
                      : (AtStyle.dark ? Qt.rgba(0, 0, 0, 0.26)
                                      : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.09))

        transform: Scale {
            origin.x: thumb.width * 0.5
            origin.y: thumb.height * 0.5
            xScale: prv.morphScaleX
            yScale: prv.morphScaleY
        }

        Behavior on x {
            enabled: prv.animateThumb && prv.fluidMotion
            NumberAnimation {
                duration: 240
                easing.type: Easing.OutBack
                easing.overshoot: 0.65
            }
        }

        Behavior on width {
            enabled: prv.animateThumb && prv.fluidMotion
            NumberAnimation {
                duration: AtStyle.motionMorph
                easing.type: Easing.OutCubic
            }
        }

        // Sculpted multi-stop luminous liquid glass fill (top sheen -> clear waist -> cool inner bounce)
        Rectangle {
            anchors.fill: parent
            anchors.margins: 0.5
            radius: Math.max(0, parent.radius - 0.5)
            visible: prv.useSculptedGlass

            gradient: Gradient {
                GradientStop {
                    position: 0.0
                    color: AtStyle.dark
                           ? Qt.rgba(1, 1, 1, AtStyle.isTinted ? 0.30 : 0.26)
                           : Qt.rgba(1, 1, 1, 0.98)
                }
                GradientStop {
                    position: 0.28
                    color: AtStyle.dark
                           ? Qt.rgba(1, 1, 1, AtStyle.isTinted ? 0.20 : 0.16)
                           : Qt.rgba(252 / 255, 253 / 255, 1, AtStyle.isTinted ? 0.94 : 0.88)
                }
                GradientStop {
                    position: 0.70
                    color: AtStyle.dark
                           ? Qt.rgba(1, 1, 1, AtStyle.isTinted ? 0.13 : 0.10)
                           : Qt.rgba(239 / 255, 243 / 255, 251 / 255, AtStyle.isTinted ? 0.90 : 0.82)
                }
                GradientStop {
                    position: 1.0
                    color: AtStyle.dark
                           ? Qt.rgba(215 / 255, 230 / 255, 1, AtStyle.isTinted ? 0.19 : 0.16)
                           : Qt.rgba(1, 1, 1, 0.92)
                }
            }
        }

        // Dynamic in-flight luminous bloom while the liquid droplet glides across tabs
        Rectangle {
            anchors.fill: parent
            anchors.margins: 1
            radius: Math.max(0, parent.radius - 1)
            visible: prv.useSculptedGlass && prv.morphGlow > 0.001
            color: Qt.rgba(1, 1, 1, (AtStyle.dark ? 0.10 : 0.20) * prv.morphGlow)
        }

        // Continuous 360-degree opposing dual-angle specular rim (45-deg top-left primary + bottom-right bounce)
        Shape {
            id: thumbSpecularRim

            anchors.fill: parent
            anchors.margins: 0.75

            visible: !AtStyle.highContrastEffective && width > 4 && height > 4
            smooth: true
            antialiasing: true
            opacity: Math.min(1.0, 0.90 + prv.morphGlow * 0.10)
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
                        position: 0.22
                        color: AtStyle.dark ? Qt.rgba(1, 1, 1, 0.22) : Qt.rgba(1, 1, 1, 0.58)
                    }
                    GradientStop {
                        position: 0.50
                        color: AtStyle.dark ? Qt.rgba(1, 1, 1, 0.05) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.04)
                    }
                    GradientStop {
                        position: 0.78
                        color: AtStyle.dark ? Qt.rgba(1, 1, 1, 0.15) : Qt.rgba(1, 1, 1, 0.46)
                    }
                    GradientStop {
                        position: 1.0
                        color: AtStyle.dark ? Qt.rgba(220 / 255, 234 / 255, 1, 0.36) : Qt.rgba(1, 1, 1, 0.88)
                    }
                }

                PathSvg {
                    path: thumbSpecularRim.visible
                          ? prv.capsuleRingPath(thumbSpecularRim.width,
                                                thumbSpecularRim.height,
                                                Math.max(0, thumb.radius - 0.75),
                                                1.15)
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

                    scale: mouseArea.pressed && segment.isEnabled && !AtStyle.reduceMotion ? 0.965 : 1.0

                    Behavior on scale {
                        enabled: !AtStyle.reduceMotion
                        NumberAnimation {
                            duration: AtStyle.motionFast
                            easing.type: Easing.OutCubic
                        }
                    }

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

                    onClicked: {
                        navCtrl.requestActiveByInteraction()
                        root.activated(modelData.value)
                    }
                }
            }
        }
    }
}
