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

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0

//! NOTE: Pure GPU-batched stereo level meter with falling peak-hold tick and latchable clip LED.
//! Uses a static calibrated vertical gradient revealed by an unclipped top well shutter so Qt's
//! SceneGraph batches all channels together with zero Canvas repaints, zero texture uploads,
//! zero idle CPU, and identical sharpness on Retina GPU and Software backends.
Item {
    id: root

    property real leftPressure: -60.0
    property real rightPressure: -60.0
    property real minDb: -60.0
    property real maxDb: 0.0

    property bool muted: false
    property bool showScale: false

    property int barWidth: 5
    property int barGap: 2

    readonly property bool isClipping: leftBar.clipped || rightBar.clipped

    readonly property int clipLedHeight: 4
    readonly property int clipLedGap: 2
    readonly property int wellTopOffset: clipLedHeight + clipLedGap
    readonly property int scaleWidth: showScale ? 22 : 0
    readonly property int scaleGap: showScale ? 4 : 0

    implicitWidth: (barWidth * 2) + barGap + scaleGap + scaleWidth
    implicitHeight: 132

    readonly property color wellColor: {
        if (AtStyle.highContrastEffective) {
            return AtStyle.dark ? "#0A0B0E" : "#C4CAD6"
        }
        return AtStyle.dark ? "#13151B" : "#D5DAE5"
    }

    readonly property color wellBorderColor: {
        if (AtStyle.highContrastEffective) {
            return AtStyle.outerHairline
        }
        return AtStyle.dark ? Qt.rgba(1, 1, 1, 0.08) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.14)
    }

    readonly property color clipIdleColor: AtStyle.dark ? "#1D2029" : "#C7CDD9"

    function resetPeaks() {
        leftBar.resetPeak()
        rightBar.resetPeak()
    }

    component MeterColumn: Item {
        id: bar

        property real pressure: -60.0
        property bool clipped: false
        property real animatedNorm: 0.0
        property real peakNorm: 0.0

        readonly property real dbRange: Math.max(1.0, root.maxDb - root.minDb)
        readonly property real targetNorm: root.muted
                                           ? 0.0
                                           : Math.max(0.0, Math.min(1.0, (bar.pressure - root.minDb) / bar.dbRange))

        function resetPeak() {
            bar.clipped = false
            peakHoldTimer.stop()
            peakFallAnim.stop()
            bar.peakNorm = bar.targetNorm
        }

        onTargetNormChanged: {
            if (!root.muted && bar.pressure >= root.maxDb - 0.1) {
                bar.clipped = true
            }

            if (AtStyle.reduceMotion || bar.targetNorm >= bar.animatedNorm) {
                decayAnim.stop()
                bar.animatedNorm = bar.targetNorm
            } else {
                decayAnim.stop()
                decayAnim.to = bar.targetNorm
                decayAnim.duration = Math.max(60, Math.round((bar.animatedNorm - bar.targetNorm) * 260))
                decayAnim.start()
            }

            if (root.muted) {
                peakHoldTimer.stop()
                peakFallAnim.stop()
                bar.peakNorm = 0.0
            } else if (bar.targetNorm >= bar.peakNorm) {
                peakFallAnim.stop()
                bar.peakNorm = bar.targetNorm
                if (bar.peakNorm > 0.01) {
                    peakHoldTimer.restart()
                }
            } else if (bar.peakNorm > bar.targetNorm && !peakHoldTimer.running && !peakFallAnim.running) {
                peakHoldTimer.restart()
            }
        }

        Connections {
            target: root

            function onMutedChanged() {
                if (root.muted) {
                    decayAnim.stop()
                    peakHoldTimer.stop()
                    peakFallAnim.stop()
                    bar.animatedNorm = 0.0
                    bar.peakNorm = 0.0
                }
            }
        }

        NumberAnimation {
            id: decayAnim
            target: bar
            property: "animatedNorm"
            easing.type: Easing.OutQuad
        }

        Timer {
            id: peakHoldTimer
            interval: 900
            repeat: false
            onTriggered: {
                if (bar.peakNorm > bar.targetNorm) {
                    if (AtStyle.reduceMotion) {
                        bar.peakNorm = bar.targetNorm
                    } else {
                        peakFallAnim.to = bar.targetNorm
                        peakFallAnim.duration = Math.max(120, Math.round((bar.peakNorm - bar.targetNorm) * 420))
                        peakFallAnim.start()
                    }
                }
            }
        }

        NumberAnimation {
            id: peakFallAnim
            target: bar
            property: "peakNorm"
            easing.type: Easing.InQuad
        }

        Rectangle {
            id: clipLed

            x: 0
            y: 0
            width: parent.width
            height: root.clipLedHeight
            radius: 1.5
            color: bar.clipped ? "#FF3B30" : root.clipIdleColor
        }

        Item {
            id: well

            x: 0
            y: root.wellTopOffset
            width: parent.width
            height: Math.max(1, parent.height - root.wellTopOffset)

            // Static calibrated full-height studio gradient (physically anchored dB zones)
            Rectangle {
                anchors.fill: parent
                radius: 2
                gradient: Gradient {
                    GradientStop { position: 0.00; color: "#FF3B30" } //   0 dBFS
                    GradientStop { position: 0.12; color: "#FF9F0A" } //  -7 dBFS
                    GradientStop { position: 0.28; color: "#FFCC00" } // -17 dBFS
                    GradientStop { position: 0.55; color: "#34C759" } // -33 dBFS
                    GradientStop { position: 1.00; color: "#24A847" } // -60 dBFS
                }
            }

            // Unclipped top well shutter (preserves SceneGraph batching across all strips)
            Rectangle {
                x: 0
                y: 0
                width: parent.width
                height: Math.max(0, Math.min(parent.height, Math.round((1.0 - bar.animatedNorm) * parent.height)))
                radius: bar.animatedNorm < 0.02 ? 2 : 0
                color: root.wellColor
            }

            // Subtle hardware micro-tick divisions at -6, -12, -24, -36 dBFS
            Repeater {
                model: [0.10, 0.20, 0.40, 0.60]

                delegate: Rectangle {
                    required property real modelData
                    x: 0
                    y: Math.round(well.height * modelData)
                    width: well.width
                    height: 1
                    color: root.wellColor
                    opacity: 0.45
                }
            }

            // Falling peak-hold tick colored by transient zone
            Rectangle {
                x: 0
                width: parent.width
                height: 2
                radius: 1
                visible: bar.peakNorm > 0.01 && !root.muted
                y: Math.round((1.0 - bar.peakNorm) * Math.max(0, parent.height - height))
                color: bar.peakNorm >= 0.90 ? "#FF3B30"
                                            : (bar.peakNorm >= 0.70 ? "#FFCC00" : "#34C759")
            }

            // Crisp outer well rim
            Rectangle {
                anchors.fill: parent
                radius: 2
                color: "transparent"
                border.width: 1
                border.color: root.wellBorderColor
            }
        }
    }

    MeterColumn {
        id: leftBar
        x: 0
        y: 0
        width: root.barWidth
        height: root.height
        pressure: root.leftPressure
        opacity: root.muted ? 0.50 : 1.0
    }

    MeterColumn {
        id: rightBar
        x: root.barWidth + root.barGap
        y: 0
        width: root.barWidth
        height: root.height
        pressure: root.rightPressure
        opacity: root.muted ? 0.50 : 1.0
    }

    // Calibrated dB scale (shown on Master strip)
    Item {
        id: scaleColumn

        visible: root.showScale
        x: (root.barWidth * 2) + root.barGap + root.scaleGap
        y: root.wellTopOffset
        width: root.scaleWidth
        height: Math.max(1, root.height - root.wellTopOffset)

        Repeater {
            model: root.showScale ? [0, -6, -12, -24, -36, -48] : []

            delegate: StyledTextLabel {
                required property int modelData

                readonly property real norm: Math.max(0.0, Math.min(1.0, (modelData - root.minDb) / Math.max(1.0, root.maxDb - root.minDb)))
                readonly property real rawY: Math.round((1.0 - norm) * scaleColumn.height - implicitHeight / 2)

                x: 0
                y: Math.max(-2, Math.min(scaleColumn.height - implicitHeight + 2, rawY))
                width: scaleColumn.width

                horizontalAlignment: Text.AlignLeft
                font: AtStyle.tabularFont(8, Font.Medium)
                color: modelData === 0 && root.isClipping ? "#FF3B30" : AtStyle.text3
                text: String(modelData)
            }
        }
    }

    MouseArea {
        anchors.fill: parent
        cursorShape: root.isClipping ? Qt.PointingHandCursor : Qt.ArrowCursor

        onClicked: {
            root.resetPeaks()
        }
    }
}
