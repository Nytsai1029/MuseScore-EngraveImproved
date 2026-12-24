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

    code: "tempo-text"
    legacyCodes: ["tempo-text"]
    title: qsTrc("EditStyleBase", "Tempo text")
    group: qsTrc("notation/engravingoptions", "Text")

    EoSection {
        title: qsTrc("notation/engravingoptions", "Tempo text")
        music: "c''4 \\tempo \"Allegro\" e''4 g''4 e''4"

        EoChoice {
            sid: "tempoPlacement"
            title: qsTrc("EditStyleBase", "Position:")
            hint: qsTrc("notation/engravingoptions", "Those which were flipped by hand stay.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Above") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Below") }
            ]
        }

        EoGrid {
            hint: qsTrc("notation/engravingoptions",
                        "Offset: sideways, and up or down from the nearest staff line; negative is up. Also for " +
                        "rit. and accel.")
            rowTitles: [
                qsTrc("notation/engravingoptions", "Offset")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Above the staff"),
                qsTrc("notation/engravingoptions", "Below the staff")
            ]

            EoOffset {
                sid: "tempoPosAbove"
                musicStyle: ({ tempoPlacement: 0 })
                hint: qsTrc("notation/engravingoptions",
                            "Horizontal shift and height of a tempo marking placed above, measured from the top " +
                            "staff line (negative is up); notes and signs in the way still push it further out.")
            }

            EoOffset {
                sid: "tempoPosBelow"
                musicStyle: ({ tempoPlacement: 1 })
                hint: qsTrc("notation/engravingoptions",
                            "Horizontal shift and depth of a tempo marking placed below, measured from the bottom " +
                            "staff line (positive is down); notes and signs in the way still push it further out.")
            }
        }

        EoNumber {
            sid: "tempoMinDistance"
            music: "a''4 \\tempo \"Allegro\" c'''4 e'''4 c'''4"
            musicStyle: ({ tempoPlacement: 0 })
            title: qsTrc("notation/engravingoptions", "Least gap to notes and signs")
            hint: qsTrc("notation/engravingoptions", "Vertical.")
            min: -100
            step: 0.5
            decimals: 1
        }

        EoNumber {
            sid: "tempoRehearsalMarkPadding"
            music: "c''1 | c''4 \\mark \"B\" \\tempo \"Allegro\" e''4 g''4 e''4"
            title: qsTrc("notation/engravingoptions", "To a rehearsal mark")
            hint: qsTrc("notation/engravingoptions",
                        "A tempo text at the same place moves to its right. Grows with the font.")
            max: 3
        }

        EoToggle {
            sid: "tempoAlignWithTimeSig"
            music: "\\time 4/4 c''4 \\tempo \"Allegro\" e''4 g''4 e''4"
            title: qsTrc("notation/engravingoptions", "Line up with the time signature")
            hint: qsTrc("notation/engravingoptions", "Off: with the first note.")
        }

        EoNumber {
            sid: "tempoTimeSigAboveStavesDistance"
            music: "\\time 4/4 c''4 \\tempo \"Allegro\" e''4 g''4 e''4"
            musicStyle: ({ timeSigPlacement: 1, tempoAlignWithTimeSig: true })
            title: qsTrc("notation/engravingoptions", "To a time signature above the staves")
            hint: qsTrc("notation/engravingoptions", "Only with ‘Line up with the time signature’.")
            max: 5
            step: 0.1
            enabled: Boolean(page.value("tempoAlignWithTimeSig"))
        }

        EoLink {
            title: qsTrc("notation/engravingoptions", "Edit tempo text style")
            target: "tempo"
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Gradual tempo change lines")
        music: "c''4 \\startTempoChange rit e''4 g''4 e''4 \\stopTempoChange | c''1"

        EoNumber {
            sid: "tempoChangeLineSnapDistance"
            music: "c''4 \\startTempoChange rit e''4 g''4 e''4 \\stopTempoChange | c''1 \\tempo \"a tempo\""
            title: qsTrc("notation/engravingoptions", "Line to the next tempo marking")
            hint: qsTrc("notation/engravingoptions", "Grows with the font of that marking.")
            max: 5
            step: 0.1
            decimals: 1
        }

        EoChoice {
            sid: "tempoChangePlacement"
            title: qsTrc("EditStyleBase", "Position:")
            hint: qsTrc("notation/engravingoptions", "Those which were flipped by hand stay.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Above") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Below") }
            ]
        }

        EoOffset {
            sid: "tempoChangePosBelow"
            musicStyle: ({ tempoChangePlacement: 1 })
            title: qsTrc("notation/engravingoptions", "Offset below the staff")
            hint: qsTrc("notation/engravingoptions",
                        "Sideways, and from the bottom staff line. Above the staff, the text style ‘Gradual tempo " +
                        "change’ sets it.")
        }

        EoNumber {
            sid: "tempoChangeMinDistance"
            music: "a''4 \\startTempoChange rit c'''4 e'''4 c'''4 \\stopTempoChange | c''1"
            musicStyle: ({ tempoChangePlacement: 0 })
            title: qsTrc("notation/engravingoptions", "Least gap to notes and signs")
            hint: qsTrc("notation/engravingoptions", "Vertical.")
        }

        EoNumber {
            sid: "tempoChangeLineWidth"
            title: qsTrc("EditStyleBase", "Line thickness:")
            step: 0.01
        }

        EoChoice {
            sid: "tempoChangeLineStyle"
            title: qsTrc("EditStyleBase", "Line style:")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Solid") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Dashed") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Dotted") }
            ]
        }

        EoNumber {
            sid: "tempoChangeDashLineLen"
            musicStyle: ({ tempoChangeLineStyle: 1 })
            title: qsTrc("notation/engravingoptions", "Dash length")
            hint: qsTrc("notation/engravingoptions", "In line thicknesses.")
            min: 0.1
            max: 100
            step: 0.1
            enabled: page.value("tempoChangeLineStyle") === 1
        }

        EoNumber {
            sid: "tempoChangeDashGapLen"
            musicStyle: ({ tempoChangeLineStyle: 1 })
            title: qsTrc("notation/engravingoptions", "Gap length")
            hint: qsTrc("notation/engravingoptions",
                        "In line thicknesses; adjusted a little so that the line ends with a full dash.")
            min: 0.1
            max: 100
            step: 0.1
            enabled: page.value("tempoChangeLineStyle") === 1
        }

        EoLink {
            title: qsTrc("notation/engravingoptions", "Edit gradual tempo change text style")
            target: "tempo-change"
        }
    }
}
