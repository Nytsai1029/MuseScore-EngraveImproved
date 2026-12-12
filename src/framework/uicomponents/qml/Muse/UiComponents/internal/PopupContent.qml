/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore BVBA and others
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

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import Muse.GraphicalEffects 1.0

FocusScope {
    id: root

    default property alias contentData: contentBody.data

    property int contentWidth: 0
    property int contentHeight: 0
    property int contentBodyHeight: contentBody.childrenRect.height

    property alias background: contentBackground

    property int padding: 0
    property int margins: 12

    property bool showArrow: false
    property int arrowX: 0
    property int arrowY: 0

    property int popupPosition: PopupPosition.Bottom

    property bool isOpened: false
    property bool useDropShadow: true

    property bool animationEnabled: false

    property bool closeOnEscape: true

    property bool nativeGlassActive: false
    property int atelierRadius: 14

    readonly property bool isAtelier: ui.theme.skin === "atelier"
    readonly property bool isAtelierHighContrast: isAtelier && (ui.theme.isHighContrast || ui.theme.increaseContrast)
    readonly property bool isAtelierTinted: isAtelier && ui.theme.glassAppearance === "tinted"
    readonly property bool isAtelierReduceTransparency: isAtelier && ui.theme.reduceTransparency
    readonly property bool useNativeGlass: isAtelier && nativeGlassActive && !isAtelierHighContrast && !isAtelierReduceTransparency
    readonly property bool useAtelierSpring: isAtelier && animationEnabled

    readonly property real springTravelX: {
        if (!useAtelierSpring || ui.theme.reduceMotion) {
            return 0
        }
        if (root.popupPosition & PopupPosition.Left) {
            return 7
        }
        if (root.popupPosition & PopupPosition.Right) {
            return -7
        }
        return 0
    }

    readonly property real springTravelY: {
        if (!useAtelierSpring || ui.theme.reduceMotion) {
            return 0
        }
        if (root.popupPosition & PopupPosition.Bottom) {
            return -7
        }
        if (root.popupPosition & PopupPosition.Top) {
            return 7
        }
        return 0
    }

    QtObject {
        id: atelierSpring

        property real value: 0.0
        property real velocity: 0.0
        property real target: 0.0
        property bool active: false

        function snap(v) {
            value = v
            target = v
            velocity = 0.0
            active = false
        }

        function launch(fromVal, toVal, initialVel) {
            target = toVal
            if (ui.theme.reduceMotion) {
                snap(toVal)
                return
            }
            value = fromVal
            velocity = initialVel !== undefined ? initialVel : 0.0
            active = true
        }

        function step(rawDt) {
            var dt = (rawDt > 0) ? Math.min(rawDt, 0.05) : (1.0 / 60.0)
            var response = 0.27
            var damping = 0.76
            var w = (2.0 * Math.PI) / response
            var k = w * w
            var c = 2.0 * damping * w

            var subSteps = Math.max(1, Math.ceil(dt / 0.004))
            var h = dt / subSteps
            var v = value
            var vel = velocity
            var tgt = target

            for (var i = 0; i < subSteps; ++i) {
                var accel = k * (tgt - v) - c * vel
                vel += accel * h
                v += vel * h
            }

            if (Math.abs(tgt - v) < 0.0005 && Math.abs(vel) < 0.006) {
                value = tgt
                velocity = 0.0
                active = false
                return
            }

            value = v
            velocity = vel
        }
    }

    FrameAnimation {
        running: root.useAtelierSpring && atelierSpring.active && !ui.theme.reduceMotion
        onTriggered: atelierSpring.step(frameTime)
    }

    readonly property color atelierTopColor: {
        if (isAtelierHighContrast) {
            return ui.theme.isDark ? "#111318" : "#FFFFFF"
        }
        if (isAtelierReduceTransparency) {
            return ui.theme.isDark ? "#30333E" : "#FFFFFF"
        }
        if (useNativeGlass) {
            if (ui.theme.isDark) {
                return Qt.rgba(34 / 255, 37 / 255, 46 / 255, isAtelierTinted ? 0.24 : 0.08)
            }
            return Qt.rgba(1, 1, 1, isAtelierTinted ? 0.28 : 0.10)
        }
        if (ui.theme.isDark) {
            return Qt.rgba(40 / 255, 43 / 255, 52 / 255, isAtelierTinted ? 0.95 : 0.90)
        }
        return Qt.rgba(1, 1, 1, isAtelierTinted ? 0.95 : 0.90)
    }

    readonly property color atelierBottomColor: {
        if (isAtelierHighContrast) {
            return ui.theme.isDark ? "#000000" : "#FFFFFF"
        }
        if (isAtelierReduceTransparency) {
            return ui.theme.isDark ? "#24262E" : "#F6F8FC"
        }
        if (useNativeGlass) {
            if (ui.theme.isDark) {
                return Qt.rgba(22 / 255, 24 / 255, 31 / 255, isAtelierTinted ? 0.30 : 0.12)
            }
            return Qt.rgba(244 / 255, 246 / 255, 251 / 255, isAtelierTinted ? 0.22 : 0.06)
        }
        if (ui.theme.isDark) {
            return Qt.rgba(28 / 255, 30 / 255, 37 / 255, isAtelierTinted ? 0.96 : 0.92)
        }
        return Qt.rgba(246 / 255, 248 / 255, 252 / 255, isAtelierTinted ? 0.93 : 0.86)
    }

    readonly property Gradient atelierGradient: Gradient {
        GradientStop { position: 0.0; color: root.atelierTopColor }
        GradientStop { position: 1.0; color: root.atelierBottomColor }
    }

    width: contentContainer.width + padding * 2
    height: contentContainer.height + padding * 2

    implicitWidth: contentContainer.implicitWidth + padding * 2
    implicitHeight: contentContainer.implicitHeight + padding * 2

    focus: true

    signal closeRequested()
    signal nativeGlassRegionChanged(real x, real y, real width, real height, real radius, real opacity)

    function syncNativeGlassRegion() {
        if (!root.isAtelier) {
            return
        }
        if (contentContainer.width <= 0 || contentContainer.height <= 0) {
            return
        }
        var effectiveOpacity = root.isOpened
                               ? contentContainer.opacity
                               : (root.animationEnabled ? 0.0 : 1.0)
        if (!root.useNativeGlass && root.isOpened) {
            effectiveOpacity = 0.0
        }
        var s = contentContainer.scale
        var w = contentContainer.width * s
        var h = contentContainer.height * s
        var origin = contentContainer.transformOrigin
        var ox = 0.5
        var oy = 0.5
        if (origin === Item.TopLeft || origin === Item.Left || origin === Item.BottomLeft) {
            ox = 0.0
        } else if (origin === Item.TopRight || origin === Item.Right || origin === Item.BottomRight) {
            ox = 1.0
        }
        if (origin === Item.TopLeft || origin === Item.Top || origin === Item.TopRight) {
            oy = 0.0
        } else if (origin === Item.BottomLeft || origin === Item.Bottom || origin === Item.BottomRight) {
            oy = 1.0
        }
        var rx = root.x + contentContainer.x + contentContainer.width * ox * (1.0 - s)
        var ry = root.y + contentContainer.y + contentContainer.height * oy * (1.0 - s)
        root.nativeGlassRegionChanged(rx, ry, w, h, contentBackground.radius * s, effectiveOpacity)
    }

    onXChanged: syncNativeGlassRegion()
    onYChanged: syncNativeGlassRegion()
    onIsOpenedChanged: {
        if (root.useAtelierSpring) {
            if (root.isOpened) {
                atelierSpring.launch(0.0, 1.0, 1.35)
            } else {
                atelierSpring.snap(0.0)
            }
        }
        syncNativeGlassRegion()
    }
    onUseNativeGlassChanged: syncNativeGlassRegion()
    Component.onCompleted: {
        if (root.useAtelierSpring) {
            atelierSpring.snap(root.isOpened ? 1.0 : 0.0)
        }
        syncNativeGlassRegion()
    }

    //! NOTE: must to be inside QQuickItem to define a window by parent
    property NavigationSection navigationSection: NavigationSection {
        name: root.objectName !== "" ? root.objectName : "StyledPopupView" // todo
        type: NavigationSection.Exclusive
        enabled: root.isOpened
        order: 1

        onActiveChanged: {
            if (navigationSection.active) {
                root.forceActiveFocus()
            }
        }

        onNavigationEvent: function(event) {
            if (event.type === NavigationEvent.Escape && root.closeOnEscape) {
                root.closeRequested()
            }
        }
    }

    Item {
        id: contentContainer
        x: root.padding + (root.useAtelierSpring ? root.springTravelX * (1.0 - atelierSpring.value) : 0)
        y: root.padding + (root.useAtelierSpring ? root.springTravelY * (1.0 - atelierSpring.value) : 0)
        width: contentBody.width + root.margins * 2
        height: contentBody.height + root.margins * 2

        implicitWidth: contentBody.implicitWidth + root.margins * 2
        implicitHeight: contentBody.implicitHeight + root.margins * 2

        scale: root.useAtelierSpring
               ? (ui.theme.reduceMotion ? 1.0 : (0.88 + 0.12 * atelierSpring.value))
               : (root.animationEnabled ? 0.7 : 1.0)
        opacity: root.useAtelierSpring
                 ? (ui.theme.reduceMotion ? (root.isOpened ? 1.0 : 0.0)
                                          : Math.max(0.0, Math.min(1.0, atelierSpring.value / 0.36)))
                 : (root.animationEnabled ? 0.5 : 1.0)
        transformOrigin: {
            if (!root.isAtelier) {
                return Item.Center
            }
            if (root.popupPosition & PopupPosition.Bottom) {
                return Item.Top
            }
            if (root.popupPosition & PopupPosition.Top) {
                return Item.Bottom
            }
            if (root.popupPosition & PopupPosition.Left) {
                return Item.Right
            }
            if (root.popupPosition & PopupPosition.Right) {
                return Item.Left
            }
            return Item.Center
        }

        onXChanged: root.syncNativeGlassRegion()
        onYChanged: root.syncNativeGlassRegion()
        onWidthChanged: root.syncNativeGlassRegion()
        onHeightChanged: root.syncNativeGlassRegion()
        onScaleChanged: root.syncNativeGlassRegion()
        onOpacityChanged: root.syncNativeGlassRegion()

        StyledRectangularShadow {
            anchors.fill: contentBackground
            visible: root.useDropShadow
                     && !root.useNativeGlass
                     && ui.isEffectsAllowed
                     && GraphicsInfo.api !== GraphicsInfo.Software
                     && (!root.isAtelier || !root.isAtelierHighContrast)

            blur: root.isAtelier ? Math.min(34, root.padding * 1.8) : root.padding
            offset.y: root.isAtelier
                      ? (root.padding > 0 ? Math.min(7, Math.round(root.padding * 0.36)) : 0)
                      : 2
            color: root.isAtelier
                   ? (ui.theme.isDark ? Qt.rgba(0, 0, 0, 0.38) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.12))
                   : Qt.rgba(0.0, 0.0, 0.0, 0.25)
            radius: contentBackground.radius
        }

        Rectangle {
            id: contentBackground
            anchors.fill: parent

            color: root.isAtelier ? root.atelierTopColor : ui.theme.popupBackgroundColor
            gradient: root.isAtelier ? root.atelierGradient : null
            radius: root.isAtelier ? root.atelierRadius : 4

            onRadiusChanged: root.syncNativeGlassRegion()

            Item {
                id: contentBody
                x: root.margins
                y: root.margins
                width: root.contentWidth
                height: root.contentHeight

                implicitWidth: root.contentWidth
                implicitHeight: root.contentHeight
            }

            layer.enabled: ui.isEffectsAllowed && GraphicsInfo.api !== GraphicsInfo.Software
            layer.effect: RoundedCornersEffect {
                radius: contentBackground.radius
            }
        }

        Rectangle {
            anchors.fill: parent
            anchors.margins: 1
            visible: root.isAtelier && !root.isAtelierHighContrast && !root.useNativeGlass

            color: "transparent"
            radius: Math.max(0, contentBackground.radius - 1)
            border.width: 1
            border.color: ui.theme.isDark ? Qt.rgba(1, 1, 1, 0.28) : Qt.rgba(1, 1, 1, 0.92)
        }

        Rectangle {
            id: contentBorder
            anchors.fill: parent
            visible: !root.useNativeGlass

            color: "transparent"
            radius: contentBackground.radius
            border.width: root.isAtelierHighContrast ? 1.5 : 1
            border.color: root.isAtelier
                          ? (root.isAtelierHighContrast
                             ? (ui.theme.isDark ? "#FFFFFF" : "#000000")
                             : (ui.theme.isDark ? Qt.rgba(1, 1, 1, 0.14) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.065)))
                          : ui.theme.strokeColor
        }

        Canvas {
            id: arrow

            height: root.popupPosition & PopupPosition.Vertical
                    ? root.padding
                    : 2 * root.padding;
            width: root.popupPosition & PopupPosition.Vertical
                   ? 2 * root.padding
                   : root.padding;

            visible: root.showArrow && !root.isAtelier && arrow.height > 0
            enabled: root.showArrow && !root.isAtelier

            x: {
                if (root.popupPosition & PopupPosition.Vertical) {
                    return root.arrowX - arrow.width / 2 - root.padding;
                } else if (root.popupPosition & PopupPosition.Left) {
                    return parent.x + parent.width - width - contentBackground.border.width
                } else if (root.popupPosition & PopupPosition.Right)
                    return -width + contentBackground.border.width
            }

            y: {
                if (root.popupPosition & PopupPosition.Top) {
                    return parent.y + parent.height - height - contentBackground.border.width
                } else if (root.popupPosition & PopupPosition.Bottom) {
                    return -height + contentBackground.border.width
                } else if (root.popupPosition & PopupPosition.Horizontal)
                    return root.arrowY - arrow.height / 2 - root.padding;
            }

            onPaint: {
                if (root.isAtelier) {
                    return
                }
                var ctx = getContext("2d");
                ctx.clearRect(0, 0, width, height)

                ctx.lineWidth = 2;
                ctx.fillStyle = contentBackground.color
                ctx.strokeStyle = contentBorder.border.color
                ctx.beginPath();

                if (root.popupPosition & PopupPosition.Top) {
                    ctx.moveTo(0, 0);
                    ctx.lineTo(width / 2, height - 1);
                    ctx.lineTo(width, 0);
                } else if (root.popupPosition & PopupPosition.Bottom) {
                    ctx.moveTo(0, height);
                    ctx.lineTo(width / 2, 1);
                    ctx.lineTo(width, height);
                } else if (root.popupPosition & PopupPosition.Left) {
                    ctx.moveTo(0, 0);
                    ctx.lineTo(width, height / 2);
                    ctx.lineTo(0, height);
                } else if (root.popupPosition & PopupPosition.Right) {
                    ctx.moveTo(width, 0);
                    ctx.lineTo(0, height / 2);
                    ctx.lineTo(width, height);
                }

                ctx.stroke();
                ctx.fill();
            }

            Connections {
                target: root
                function onPopupPositionChanged() { arrow.requestPaint() }
            }

            Connections {
                target: contentBackground
                function onColorChanged() { arrow.requestPaint() }
            }

            Connections {
                target: contentBorder.border
                function onColorChanged() { arrow.requestPaint() }
            }
        }
    }

    states: [
        State {
            name: "OPENED"
            when: !root.useAtelierSpring && root.isOpened
            PropertyChanges { target: contentContainer; scale: 1.0; opacity: 1.0 }
        },

        State {
            name: "CLOSED"
            when: !root.useAtelierSpring && !root.isOpened
            PropertyChanges {
                target: contentContainer
                scale: root.animationEnabled ? 0.7 : 1.0
                opacity: root.animationEnabled ? 0.5 : 1.0
            }
        }
    ]

    transitions: [
        Transition {
            to: "OPENED"
            NumberAnimation {
                properties: "scale, opacity"
                easing.type: Easing.OutQuint
                duration: root.animationEnabled && !root.useAtelierSpring ? 300 : 0
            }
        },
        Transition {
            to: "CLOSED"
            NumberAnimation {
                properties: "scale, opacity"
                easing.type: Easing.OutCubic
                duration: root.animationEnabled && !root.useAtelierSpring ? 300 : 0
            }
        }
    ]
}
