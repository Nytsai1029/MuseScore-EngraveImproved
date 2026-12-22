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
        preset: prv.dragging ? AtStyle.springDrag : AtStyle.springSnappy
        epsilon: AtStyle.springPixelEpsilon
        enabled: prv.animateThumb && prv.fluidMotion
    }

    AtSpring {
        id: thumbWidthSpring
        target: prv.thumbWidth
        preset: AtStyle.springSnappy
        epsilon: AtStyle.springPixelEpsilon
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

        //! NOTE: the thumb can be taken and moved to another segment
        property bool canDrag: false
        property bool dragging: false
        property bool wasDragged: false
        property real dragStartX: 0
        property real dragGrabX: 0

        function startDrag(x) {
            canDrag = hasThumb && repeater.count > 1
            wasDragged = false
            dragStartX = x
            dragGrabX = x - thumbXSpring.value
        }

        function nearestEnabledIndex(x) {
            var nearest = -1
            var nearestDistance = 0
            for (var i = 0; i < repeater.count; ++i) {
                var item = repeater.itemAt(i)
                if (!Boolean(item) || !item.isEnabled) {
                    continue
                }
                var distance = Math.abs(row.x + item.x + item.width / 2 - x)
                if (nearest < 0 || distance < nearestDistance) {
                    nearest = i
                    nearestDistance = distance
                }
            }
            return nearest
        }

        function drag(x) {
            if (!canDrag || (!dragging && Math.abs(x - dragStartX) < 4)) {
                return
            }

            dragging = true
            animateThumb = true

            var index = nearestEnabledIndex(x - dragGrabX + thumbWidth / 2)
            if (index >= 0) {
                thumbWidth = repeater.itemAt(index).width
            }
            thumbX = Math.max(row.x, Math.min(row.x + row.width - thumbWidth, x - dragGrabX))
        }

        function endDrag(isAccepted) {
            canDrag = false
            if (!dragging) {
                return
            }

            var index = isAccepted ? nearestEnabledIndex(thumbX + thumbWidth / 2) : -1
            dragging = false
            wasDragged = true

            if (index >= 0 && index !== root.currentIndex) {
                root.activated(root.model[index].value)
            }

            //! NOTE: to the segment which has been chosen, or back if nothing has changed
            Qt.callLater(function() {
                if (prv && prv.alive && !prv.dragging) {
                    prv.syncThumb(true)
                }
            })
        }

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
        //! NOTE: and it gets clear, so that the labels are seen through it
        color: Qt.rgba(AtStyle.segmentedThumb.r, AtStyle.segmentedThumb.g, AtStyle.segmentedThumb.b,
                       AtStyle.segmentedThumb.a * (1.0 - 0.45 * prv.morphGlow * AtStyle.glassBoldness
                                                   * (lens.isLensShown ? 1.0 : 0.0)))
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
        AtCapsuleRim {
            anchors.fill: parent
            anchors.margins: 0.75

            visible: prv.useSculptedGlass && prv.morphGlow > 0.01 && width > 4 && height > 4
            opacity: prv.morphGlow * 0.92

            isGpuBackend: prv.isGpuBackend
            radius: Math.max(0, thumb.radius - 0.75)
            thickness: 1.1
            stops: Qt.vector3d(0.24, 0.50, 0.76)
            colors: AtStyle.dark
                    ? [ Qt.rgba(1, 1, 1, 0.56), Qt.rgba(1, 1, 1, 0.18), Qt.rgba(1, 1, 1, 0),
                        Qt.rgba(1, 1, 1, 0.12), Qt.rgba(220 / 255, 234 / 255, 1, 0.34) ]
                    : [ Qt.rgba(1, 1, 1, 0.98), Qt.rgba(1, 1, 1, 0.45), Qt.rgba(1, 1, 1, 0),
                        Qt.rgba(1, 1, 1, 0.36), Qt.rgba(1, 1, 1, 0.84) ]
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

                    preventStealing: true

                    onPressed: function(mouse) {
                        if (segment.isCurrent) {
                            prv.startDrag(mouseArea.mapToItem(root, mouse.x, mouse.y).x)
                        }
                    }

                    onPositionChanged: function(mouse) {
                        if (mouseArea.pressed && prv.canDrag) {
                            prv.drag(mouseArea.mapToItem(root, mouse.x, mouse.y).x)
                        }
                    }

                    onReleased: prv.endDrag(true)
                    onCanceled: prv.endDrag(false)

                    onPressedChanged: {
                        if (segment.isCurrent) {
                            prv.pressedCurrent = pressed
                        } else if (!pressed) {
                            prv.pressedCurrent = false
                        }
                    }

                    onClicked: {
                        //! NOTE: the button has been released after the thumb was moved, that is not a click
                        if (prv.wasDragged) {
                            prv.wasDragged = false
                            return
                        }

                        navCtrl.requestActiveByInteraction()
                        root.activated(modelData.value)
                    }
                }
            }
        }
    }

    AtThumbLens {
        id: lens

        anchors.fill: parent

        content: row
        thumb: Qt.rect(thumb.x - thumb.width * (prv.morphScaleX - 1) / 2,
                       thumb.y - thumb.height * (prv.morphScaleY - 1) / 2,
                       thumb.width * prv.morphScaleX,
                       thumb.height * prv.morphScaleY)
        radius: thumb.radius * prv.morphScaleY
        strength: thumb.visible ? prv.morphGlow : 0
    }
}
