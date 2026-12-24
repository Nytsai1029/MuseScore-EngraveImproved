/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited and others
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

import ".."

EoPage {
    id: page

    code: "pedal"
    legacyCodes: ["pedal"]
    title: qsTrc("EditStyleBase", "Pedal lines")
    group: qsTrc("notation/engravingoptions", "Lines")
    music: "c'4 \\startPedal \\hooks none 90 e'4 g'4 c''4 | e''2 \\stopPedal c''2"

    EoSection {
        title: qsTrc("notation/engravingoptions", "Pedal lines")

        EoChoice {
            sid: "pedalPlacement"
            title: qsTrc("EditStyleBase", "Position:")
            hint: qsTrc("notation/engravingoptions", "Lines which were flipped by hand stay.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Above") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Below") }
            ]
        }

        EoGrid {
            hint: qsTrc("notation/engravingoptions",
                        "Offset: sideways, and up or down from the nearest staff line; negative is up.")
            rowTitles: [
                qsTrc("notation/engravingoptions", "Offset")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Above the staff"),
                qsTrc("notation/engravingoptions", "Below the staff")
            ]

            EoOffset {
                sid: "pedalPosAbove"
                musicStyle: ({ pedalPlacement: 0 })
                hint: qsTrc("notation/engravingoptions",
                            "Horizontal shift and height of a pedal line placed above, measured from the top staff " +
                            "line (negative is up); notes and signs in the way still push it further out.")
            }

            EoOffset {
                sid: "pedalPosBelow"
                musicStyle: ({ pedalPlacement: 1 })
                hint: qsTrc("notation/engravingoptions",
                            "Horizontal shift and depth of a pedal line placed below, measured from the bottom staff " +
                            "line (positive is down); notes and signs in the way still push it further out.")
            }
        }

        EoNumber {
            sid: "pedalLineWidth"
            title: qsTrc("EditStyleBase", "Line thickness:")
            step: 0.01
        }

        EoChoice {
            sid: "pedalLineStyle"
            title: qsTrc("EditStyleBase", "Line style:")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Solid") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Dashed") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Dotted") }
            ]
        }

        EoNumber {
            sid: "pedalDashLineLen"
            musicStyle: ({ pedalLineStyle: 1 })
            title: qsTrc("notation/engravingoptions", "Dash length")
            hint: qsTrc("notation/engravingoptions", "In line thicknesses.")
            min: 0.1
            max: 100
            step: 0.1
            visible: page.value("pedalLineStyle") === 1
        }

        EoNumber {
            sid: "pedalDashGapLen"
            musicStyle: ({ pedalLineStyle: 1 })
            title: qsTrc("notation/engravingoptions", "Gap length")
            hint: qsTrc("notation/engravingoptions",
                        "In line thicknesses; adjusted a little so that the line ends with a full dash.")
            min: 0.1
            max: 100
            step: 0.1
            visible: page.value("pedalLineStyle") === 1
        }

        EoNumber {
            sid: "pedalSymbolLeftShift"
            title: qsTrc("notation/engravingoptions", "Ped. sign: left of its note by")
            hint: qsTrc("notation/engravingoptions",
                        "How far to the left of its note a pedal line which begins with the Ped. symbol starts.")
            min: -2
            max: 3
        }

        EoNumber {
            sid: "pedalEndInset"
            music: "c'4 \\startPedal \\hooks none 90 e'4 g'4 \\stopPedal c''4"
            title: qsTrc("notation/engravingoptions", "End to the next note")
            hint: qsTrc("notation/engravingoptions", "Also for the release sign, and to a barline.")
            max: 5
        }

        EoNumber {
            sid: "pedalEndInsetBeforeNextPedal"
            music: "c'4 \\startPedal \\hooks none 90 e'4 \\stopPedal g'4 \\startPedal \\hooks none 90 c''4 | e''2 " +
                   "\\stopPedal c''2"
            title: qsTrc("notation/engravingoptions", "End to a pedal line which follows at once")
            hint: qsTrc("notation/engravingoptions", "Makes room for its Ped. sign.")
            max: 5
        }

        EoNumber {
            sid: "pedalHookHeight"
            music: "c'4 \\startPedal \\hooks 90 90 e'4 g'4 \\stopPedal c''4"
            title: qsTrc("notation/engravingoptions", "Hook height")
            hint: qsTrc("notation/engravingoptions", "Positive points to the staff, negative away from it.")
            min: -99
            step: 0.1
        }

        EoNumber {
            sid: "pedalMinDistance"
            music: "c'4 \\startPedal \\hooks none 90 a4 f4 a4 \\stopPedal | c'1"
            title: qsTrc("notation/engravingoptions", "Least gap to notes and signs")
            hint: qsTrc("notation/engravingoptions", "Vertical.")
        }

        EoLink {
            title: qsTrc("notation/engravingoptions", "Edit pedal text style")
            target: "pedal"
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Texts")
        hint: qsTrc("notation/engravingoptions",
                    "For signs of the music font write <sym>name</sym>: <sym>keyboardPedalPed</sym> is Ped., " +
                    "<sym>keyboardPedalUp</sym> the release sign.")

        EoText {
            sid: "pedalText"
            title: qsTrc("notation/engravingoptions", "Start")
            hint: qsTrc("notation/engravingoptions", "For lines which begin without a hook.")
        }

        EoText {
            sid: "pedalHookText"
            music: "c'4 \\startPedal \\hooks 90 90 e'4 g'4 c''4 | e''2 \\stopPedal c''2"
            title: qsTrc("notation/engravingoptions", "Start, with a hook")
            hint: qsTrc("notation/engravingoptions", "Usually empty: only the hook is drawn.")
        }

        EoText {
            sid: "pedalContinueText"
            music: "c'4 \\startPedal \\hooks none 90 e'4 g'4 c''4 \\break e''2 \\stopPedal c''2"
            systemWidth: 16
            title: qsTrc("notation/engravingoptions", "Start of the next systems")
            hint: qsTrc("notation/engravingoptions", "For lines which begin without a hook.")
        }

        EoText {
            sid: "pedalContinueHookText"
            music: "c'4 \\startPedal \\hooks 90 90 e'4 g'4 c''4 \\break e''2 \\stopPedal c''2"
            systemWidth: 16
            title: qsTrc("notation/engravingoptions", "Start of the next systems, with a hook")
            hint: qsTrc("notation/engravingoptions", "Usually empty: only the line goes on.")
        }

        EoText {
            sid: "pedalEndText"
            title: qsTrc("notation/engravingoptions", "End, line shown")
            hint: qsTrc("notation/engravingoptions", "Usually empty: the line ends with a hook.")
        }

        EoText {
            sid: "pedalRosetteEndText"
            music: "c'4 \\startPedal \\noLine e'4 g'4 c''4 | e''2 \\stopPedal c''2"
            title: qsTrc("notation/engravingoptions", "End, line hidden")
            hint: qsTrc("notation/engravingoptions", "The release sign in Ped. … ✱.")
        }
    }
}
