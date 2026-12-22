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

//! NOTE: the titles of the panels which share a zone, rendered as an inner pill track
//! with a single gliding active thumb. The model is a list of { "title", "name" }
Item {
    id: root

    property var model: []
    property string currentName: ""
    property bool separatorVisible: true

    property NavigationPanel navigationPanel: null
    property int navigationRow: -1
    property int navigationOrderStart: 0

    signal activated(string name)
    signal closeRequested(string name)

    readonly property int currentIndex: {
        if (!Boolean(root.model)) {
            return -1
        }

        for (var i = 0; i < root.model.length; ++i) {
            if (root.model[i].name === root.currentName) {
                return i
            }
        }

        return -1
    }

    readonly property real availableTrackWidth: Math.max(0, root.width - 10 - closeButton.width - 14)

    implicitHeight: 38

    AtSpring {
        id: tabXSpring
        target: prv.thumbX
        preset: AtStyle.springSnappy
        epsilon: AtStyle.springPixelEpsilon
        enabled: prv.animateThumb && !AtStyle.reduceMotion
    }

    AtSpring {
        id: tabWidthSpring
        target: prv.thumbWidth
        preset: AtStyle.springSnappy
        epsilon: AtStyle.springPixelEpsilon
        enabled: prv.animateThumb && !AtStyle.reduceMotion
    }

    AtSpring {
        id: lensSpring
        target: Math.abs(tabXSpring.velocity) > 65 ? 1.0 : 0.0
        preset: AtStyle.springSmooth
        enabled: !AtStyle.reduceMotion && AtStyle.glassBoldness > 0
    }

    QtObject {
        id: prv

        property int prevIndex: -1
        property bool animateThumb: false
        property bool hasThumb: false
        property real thumbX: 0
        property real thumbWidth: 0
        property real tabScale: 1.0
        property real lastBudget: 0
        readonly property real velocityStretch: !AtStyle.reduceMotion
                                                ? Math.min(0.12, Math.abs(tabXSpring.velocity) * 0.00016)
                                                : 0.0

        function updateLayout() {
            var total = 0
            for (var i = 0; i < repeater.count; ++i) {
                var item = repeater.itemAt(i)
                if (Boolean(item)) {
                    total += item.naturalWidth
                }
            }

            var gaps = Math.max(0, repeater.count - 1) * tabRow.spacing
            var budget = Math.max(0, root.availableTrackWidth - 4 - gaps)
            lastBudget = budget
            tabScale = (total > 0 && budget > 0 && total > budget) ? (budget / total) : 1.0

            syncThumb(false)
        }

        function syncThumb(allowAnimate) {
            var idx = root.currentIndex
            var item = idx >= 0 && idx < repeater.count ? repeater.itemAt(idx) : null

            if (!Boolean(item) || item.width <= 0) {
                hasThumb = false
                return
            }

            var targetX = tabRow.x + item.x
            var targetWidth = item.width

            if (!hasThumb || !allowAnimate || AtStyle.reduceMotion) {
                animateThumb = false
                thumbX = targetX
                thumbWidth = targetWidth
                tabXSpring.snap(targetX)
                tabWidthSpring.snap(targetWidth)
                hasThumb = true
                return
            }

            animateThumb = true
            thumbX = targetX
            thumbWidth = targetWidth
        }
    }

    onAvailableTrackWidthChanged: prv.updateLayout()

    onCurrentIndexChanged: {
        var wasValid = prv.prevIndex >= 0 && prv.hasThumb
        prv.prevIndex = root.currentIndex
        prv.syncThumb(wasValid)
    }

    Component.onCompleted: {
        prv.prevIndex = root.currentIndex
        Qt.callLater(prv.updateLayout)
    }

    Rectangle {
        id: track

        x: 10
        anchors.verticalCenter: parent.verticalCenter
        width: Math.min(root.availableTrackWidth, tabRow.width + 4)
        height: 28

        visible: repeater.count > 0 && width > 4
        radius: height / 2
        color: AtStyle.controlNormal
        border.width: AtStyle.highContrastEffective ? 1 : 0
        border.color: AtStyle.outerHairline
        clip: true

        Loader {
            anchors.fill: thumb

            active: thumb.visible && ui.isEffectsAllowed && !AtStyle.dark && !AtStyle.highContrastEffective
            visible: active

            sourceComponent: StyledRectangularShadow {
                radius: thumb.radius
                offset.x: 0
                offset.y: 1
                blur: 4
                color: Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.06)
            }
        }

        Rectangle {
            id: thumb

            x: tabXSpring.value
            y: 2
            width: tabWidthSpring.value
            height: parent.height - 4

            visible: prv.hasThumb && width > 0
            radius: height / 2

            color: AtStyle.segmentedThumb
            border.width: AtStyle.highContrastEffective ? 1 : 0
            border.color: AtStyle.segmentedThumbBorder

            transform: Scale {
                origin.x: thumb.width * 0.5
                origin.y: thumb.height * 0.5
                xScale: 1.0 + prv.velocityStretch
                yScale: 1.0 / Math.sqrt(1.0 + prv.velocityStretch)
            }

            AtCapsuleRim {
                anchors.fill: parent

                visible: tabLens.isLensShown
                opacity: Math.min(1, lensSpring.value)

                radius: thumb.radius
                colors: [ Qt.rgba(1, 1, 1, AtStyle.dark ? 0.56 : 0.98), Qt.rgba(1, 1, 1, AtStyle.dark ? 0.18 : 0.45),
                          Qt.rgba(1, 1, 1, 0), Qt.rgba(1, 1, 1, AtStyle.dark ? 0.12 : 0.36),
                          Qt.rgba(1, 1, 1, AtStyle.dark ? 0.34 : 0.84) ]
            }
        }

        Row {
            id: tabRow

            x: 2
            y: 2
            height: parent.height - 4
            spacing: 2

            onWidthChanged: prv.syncThumb(false)

            Repeater {
                id: repeater

                model: root.model

                onItemAdded: Qt.callLater(prv.updateLayout)
                onItemRemoved: Qt.callLater(prv.updateLayout)

                delegate: Item {
                    id: tabItem

                    readonly property bool isCurrent: modelData.name === root.currentName
                    readonly property real naturalWidth: Math.max(44, tabLabel.implicitWidth + 18)
                    readonly property real minTabWidth: prv.lastBudget > 0
                                                        ? Math.min(36, Math.max(24, Math.floor(prv.lastBudget / Math.max(1, repeater.count))))
                                                        : 36

                    width: Math.max(minTabWidth, Math.floor(naturalWidth * prv.tabScale))
                    height: tabRow.height

                    onNaturalWidthChanged: Qt.callLater(prv.updateLayout)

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

                        name: "Tab_" + modelData.name
                        panel: root.navigationPanel
                        row: root.navigationRow
                        order: root.navigationOrderStart + model.index
                        enabled: root.enabled && root.visible && Boolean(root.navigationPanel)

                        accessible.role: MUAccessible.RadioButton
                        accessible.name: modelData.title
                        accessible.checked: tabItem.isCurrent

                        onTriggered: {
                            root.activated(modelData.name)
                        }
                    }

                    Rectangle {
                        anchors.fill: parent

                        radius: height / 2
                        color: {
                            if (tabItem.isCurrent) {
                                return "transparent"
                            }

                            if (tabMouseArea.pressed) {
                                return AtStyle.controlPressed
                            }

                            return tabMouseArea.containsMouse ? AtStyle.controlHover : "transparent"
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

                    StyledTextLabel {
                        id: tabLabel

                        anchors.fill: parent
                        anchors.leftMargin: prv.tabScale < 0.85 ? 5 : 8
                        anchors.rightMargin: prv.tabScale < 0.85 ? 5 : 8

                        text: modelData.title
                        elide: Text.ElideRight
                        font: AtStyle.font(12, tabItem.isCurrent ? Font.DemiBold : Font.Medium)
                        color: tabItem.isCurrent ? AtStyle.text : AtStyle.text2

                        scale: tabMouseArea.pressed && !AtStyle.reduceMotion ? 0.965 : 1.0

                        Behavior on scale {
                            enabled: !AtStyle.reduceMotion
                            NumberAnimation {
                                duration: AtStyle.motionFast
                                easing.type: Easing.OutCubic
                            }
                        }

                        Behavior on color {
                            enabled: !AtStyle.reduceMotion
                            ColorAnimation { duration: AtStyle.motionFast }
                        }
                    }

                    MouseArea {
                        id: tabMouseArea

                        anchors.fill: parent
                        hoverEnabled: true

                        onClicked: {
                            navCtrl.requestActiveByInteraction()
                            root.activated(modelData.name)
                        }

                        onContainsMouseChanged: {
                            if (tabLabel.truncated && containsMouse) {
                                ui.tooltip.show(tabItem, modelData.title, "", "")
                            } else {
                                ui.tooltip.hide(tabItem)
                            }
                        }
                    }
                }
            }
        }

        AtThumbLens {
            id: tabLens

            anchors.fill: parent

            content: tabRow
            thumb: Qt.rect(thumb.x - thumb.width * prv.velocityStretch / 2, thumb.y,
                           thumb.width * (1.0 + prv.velocityStretch), thumb.height)
            strength: thumb.visible ? lensSpring.value : 0
        }
    }

    AtToolButton {
        id: closeButton

        anchors.right: parent.right
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter

        width: 26
        height: 26
        pill: true

        shape: "close"
        toolTipTitle: qsTrc("global", "Close")

        onClicked: {
            root.closeRequested(root.currentName)
        }
    }

    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        visible: root.separatorVisible
        color: AtStyle.dividerHairline
    }
}
