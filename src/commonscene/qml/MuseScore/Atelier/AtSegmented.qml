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
import QtQuick 2.15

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

            if (!hasThumb || !allowAnimate || AtStyle.reduceMotion) {
                animateThumb = false
                thumbX = targetX
                thumbWidth = targetWidth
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

    Loader {
        anchors.fill: thumb

        active: thumb.visible && ui.isEffectsAllowed && !AtStyle.highContrastEffective
        visible: active

        sourceComponent: StyledRectangularShadow {
            radius: thumb.radius
            offset.x: 0
            offset.y: 1
            blur: AtStyle.dark ? 4 : 6
            color: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.28) : Qt.rgba(0.06, 0.09, 0.16, 0.12)
        }
    }

    Rectangle {
        id: thumb

        x: prv.thumbX
        y: root.trackPadding
        width: prv.thumbWidth
        height: root.segmentHeight

        visible: prv.hasThumb && width > 0
        radius: root.pill ? height / 2 : root.segmentRadius

        color: AtStyle.segmentedThumb
        border.width: 1
        border.color: AtStyle.segmentedThumbBorder

        Behavior on x {
            enabled: prv.animateThumb && !AtStyle.reduceMotion
            NumberAnimation {
                duration: AtStyle.motionMorph
                easing.type: Easing.OutCubic
            }
        }

        Behavior on width {
            enabled: prv.animateThumb && !AtStyle.reduceMotion
            NumberAnimation {
                duration: AtStyle.motionMorph
                easing.type: Easing.OutCubic
            }
        }

        Rectangle {
            anchors.top: parent.top
            anchors.topMargin: 1
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: Math.max(4, parent.radius * 0.5)
            anchors.rightMargin: Math.max(4, parent.radius * 0.5)

            height: 1
            visible: !AtStyle.highContrastEffective
            color: AtStyle.specularTop
            opacity: AtStyle.dark ? 0.55 : 0.72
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
