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

    code: "articulations-and-ornaments"
    legacyCodes: ["articulations-and-ornaments"]
    title: qsTrc("EditStyleBase", "Articulations & ornaments")
    group: qsTrc("notation/engravingoptions", "Signs")
    music: "b'4-. e'4-> a'4-- c''4-^"

    EoSection {
        title: qsTrc("notation/engravingoptions", "Articulations")

        EoNumber {
            sid: "articulationMag"
            title: qsTrc("EditStyleBase", "Articulation size:")
            hint: qsTrc("notation/engravingoptions", "Also ornaments and fermatas. 100 % is normal.")
            max: 300
            step: 1
            decimals: 0
            percent: true
        }

        EoNumber {
            sid: "articulationMinDistance"
            music: "a'4->-! b'4->-!"
            title: qsTrc("notation/engravingoptions", "Articulation to articulation")
            hint: qsTrc("notation/engravingoptions", "Vertical gap on the same note; also to slurs.")
            step: 0.1
            showsDimension: false
        }

        EoNumber {
            sid: "propertyDistanceHead"
            music: "a''4-> b''4->"
            title: qsTrc("notation/engravingoptions", "To the notehead")
            hint: qsTrc("notation/engravingoptions",
                        "Outside the staff. Inside it, dots and dashes sit in the middle of the next space.")
            step: 0.1
        }

        EoNumber {
            sid: "propertyDistanceStem"
            music: "<< { e''2-> c''2-> } \\\\ { g'2 e'2 } >>"
            title: qsTrc("notation/engravingoptions", "To the stem end")
            hint: qsTrc("notation/engravingoptions", "On the stem side; from the flag if there is one.")
            step: 0.1
        }

        EoNumber {
            sid: "propertyDistance"
            music: "b'4-> c''4->"
            title: qsTrc("notation/engravingoptions", "To the staff")
            hint: qsTrc("notation/engravingoptions", "For signs which stand outside the staff, such as accents.")
            step: 0.1
        }

        EoChoice {
            sid: "articulationStemHAlign"
            music: "<< { e''4-. c''4-. } \\\\ { g'4 e'4 } >>"
            title: qsTrc("EditStyleBase", "Articulation alignment when positioned at the stem")
            hint: qsTrc("notation/engravingoptions",
                        "At the stem end, a dot or dash stands over the stem, over the notehead, or in between.")
            presentation: "list"
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Align with stem") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Align with notehead") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Center between stem and notehead") }
            ]
        }

        EoChoice {
            sid: "articulationKeepTogether"
            music: "e''8-.->[ e'8] d''8-.->[ f'8]"
            musicStyle: ({ articulationStaccatoCloseToNote: true })
            title: qsTrc("notation/engravingoptions", "Keep combined articulations together")
            hint: qsTrc("notation/engravingoptions",
                        "A dot or dash with an accent on the same note: next to the accent, or next to the " +
                        "notehead.")
            presentation: "list"
            choices: [
                { value: true, title: qsTrc("notation/engravingoptions", "Always keep together") },
                { value: false, title: qsTrc("notation/engravingoptions", "Prefer closeness to notehead") }
            ]
            enabled: Boolean(page.value("articulationStaccatoCloseToNote"))
                     || Boolean(page.value("articulationTenutoCloseToNote"))
        }

        EoNumber {
            sid: "articulationHorizontalPadding"
            music: "c''16-> d''16-> e''16-> f''16-> c''4"
            title: qsTrc("notation/engravingoptions", "Sideways gap to neighbours")
            hint: qsTrc("notation/engravingoptions", "Kept when the notes are spaced.")
            max: 5
            step: 0.05
        }

        EoNumber {
            sid: "articulationSkylineMinHorizontalClearance"
            music: "c''16->[ a''16-> c''16-> a''16->] c''4"
            title: qsTrc("notation/engravingoptions", "Also avoid signs this far to the side")
            hint: qsTrc("notation/engravingoptions", "0: only what is right above or below.")
            max: 2
        }

        EoChoice {
            sid: "articulationAnchorDefault"
            music: "e'4-. g'4-> a'4 \\turn"
            title: qsTrc("notation/engravingoptions", "Position of articulations and ornaments")
            hint: qsTrc("notation/engravingoptions",
                        "Automatic: on the notehead side, with several voices on the stem side; ornaments above, " +
                        "for voices 2 and 4 below.")
            choices: [
                { value: 2, title: qsTrc("notation/engravingoptions", "Auto") },
                { value: 0, title: qsTrc("notation/engravingoptions", "Above") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Below") }
            ]
        }

        EoChoice {
            sid: "articulationAnchorLuteFingering"
            music: "c''4 \\luteFinger thumb b'4 \\luteFinger 1 d''4 \\luteFinger 2 c''4 \\luteFinger 3"
            musicStyle: ({ articulationMag: 1.4 })
            title: qsTrc("notation/engravingoptions", "Position of lute right-hand fingering")
            hint: qsTrc("notation/engravingoptions", "Dots and strokes for the right hand in lute music.")
            choices: [
                { value: 2, title: qsTrc("notation/engravingoptions", "Auto") },
                { value: 0, title: qsTrc("notation/engravingoptions", "Above") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Below") }
            ]
        }

        EoChoice {
            sid: "articulationAnchorOther"
            music: "c''4 \\downbow d''4 \\upbow"
            title: qsTrc("notation/engravingoptions", "Position of bowings and other playing marks")
            hint: qsTrc("notation/engravingoptions", "Up and down bow, harmonics, open and stopped, snap pizzicato…")
            choices: [
                { value: 2, title: qsTrc("notation/engravingoptions", "Auto") },
                { value: 0, title: qsTrc("notation/engravingoptions", "Above") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Below") }
            ]
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Kinds of articulation")

        EoToggle {
            sid: "articulationMarcatoAbove"
            music: "e'4-^ g'4-^"
            musicStyle: ({ articulationAnchorDefault: 2 })
            title: qsTrc("notation/engravingoptions", "Marcato always above the staff")
            hint: qsTrc("notation/engravingoptions", "Off: on the notehead side like the others.")
            enabled: page.value("articulationAnchorDefault") === 2
        }

        EoToggle {
            sid: "articulationStaccatoCloseToNote"
            music: "b'4-. a'4-."
            title: qsTrc("notation/engravingoptions", "Staccato next to the notehead")
            hint: qsTrc("notation/engravingoptions",
                        "Inside the staff and inside slurs. Off: outside, like accents.")
        }

        EoToggle {
            sid: "articulationTenutoCloseToNote"
            music: "b'4-- a'4--"
            title: qsTrc("notation/engravingoptions", "Tenuto next to the notehead")
            hint: qsTrc("notation/engravingoptions",
                        "Inside the staff and inside slurs. Off: outside, like accents.")
        }

        EoNumber {
            sid: "articulationStaccatoAccentKern"
            music: "a''4-.-> b''4-.->"
            title: qsTrc("notation/engravingoptions", "Accent closer to a staccato dot")
            hint: qsTrc("notation/engravingoptions", "So that both read as one sign. Outside the staff.")
            max: 1
        }

        EoNumber {
            sid: "articulationTenutoTieClearance"
            music: "a''2--~ a''2"
            musicStyle: ({ articulationTenutoCloseToNote: true })
            title: qsTrc("notation/engravingoptions", "Tenuto beside a tie: further from the notehead")
            hint: qsTrc("notation/engravingoptions", "The tie passes between them.")
            max: 3
            enabled: Boolean(page.value("articulationTenutoCloseToNote"))
        }

        EoNumber {
            sid: "articulationStaccatoTieClearance"
            music: "a''2-.~ a''2"
            musicStyle: ({ articulationStaccatoCloseToNote: true })
            title: qsTrc("notation/engravingoptions", "Staccato beside a tie: further from the notehead")
            hint: qsTrc("notation/engravingoptions", "The tie passes between them.")
            max: 3
            enabled: Boolean(page.value("articulationStaccatoCloseToNote"))
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Ornaments")
        music: "\\key 2 b'2 \\trill! e''2 \\turn!"

        EoNumber {
            sid: "ornamentAccidentalDistance"
            title: qsTrc("notation/engravingoptions", "Accidental to the ornament")
            hint: qsTrc("notation/engravingoptions", "Vertical gap to a trill or turn.")
            max: 2
        }

        EoNumber {
            sid: "ornamentAccidentalMag"
            title: qsTrc("notation/engravingoptions", "Accidental: size")
            hint: qsTrc("notation/engravingoptions", "0.6 is 60 % of a normal accidental.")
            min: 0.3
            max: 1.5
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Falls, doits, plops and scoops")
        music: "c''2 \\fall c''2 \\doit"

        EoNumber {
            sid: "chordlineThickness"
            title: qsTrc("notation", "Line thickness:")
            hint: qsTrc("notation/engravingoptions", "Not for wavy ones, which come from the music font.")
            step: 0.01
        }

        EoNumber {
            sid: "chordlineHeight"
            title: qsTrc("notation/engravingoptions", "Rise or fall")
            hint: qsTrc("notation/engravingoptions", "For straight and curved ones.")
            min: 0.25
            max: 4
            step: 0.05
        }

        EoNumber {
            sid: "chordlineWidthRatio"
            title: qsTrc("notation/engravingoptions", "Width")
            hint: qsTrc("notation/engravingoptions", "In heights: 1.2 is a little wider than high.")
            min: 0.25
            max: 4
            step: 0.05
        }

        EoNumber {
            sid: "chordlineNoteDistance"
            title: qsTrc("notation/engravingoptions", "To the note")
            hint: qsTrc("notation/engravingoptions", "Sideways, from the notehead, dot or accidental.")
            max: 2
            step: 0.01
        }

        EoNumber {
            sid: "chordlineVerticalOffset"
            title: qsTrc("notation/engravingoptions", "Height at the note")
            hint: qsTrc("notation/engravingoptions",
                        "Falls and scoops meet the note this much below its middle, doits and plops this much " +
                        "above.")
            max: 1
            step: 0.05
        }

        EoNumber {
            sid: "chordlineWavyOffsetAbove"
            music: "c''2 \\doitWavy c''2 \\plopWavy"
            title: qsTrc("notation/engravingoptions", "Wavy doits and plops: lower by")
            hint: qsTrc("notation/engravingoptions", "To fit the chosen music font.")
            min: -1
            max: 1
            step: 0.005
            decimals: 3
        }

        EoNumber {
            sid: "chordlineWavyOffsetBelow"
            music: "c''2 \\fallWavy c''2 \\scoopWavy"
            title: qsTrc("notation/engravingoptions", "Wavy falls and scoops: raise by")
            hint: qsTrc("notation/engravingoptions", "To fit the chosen music font.")
            min: -1
            max: 1
            step: 0.005
            decimals: 3
        }

        EoNumber {
            sid: "chordlineHorizontalPadding"
            music: "c''8[ c''8] \\fall c''8[ c''8] \\fall c''2"
            title: qsTrc("notation/engravingoptions", "Sideways gap to neighbours")
            hint: qsTrc("notation/engravingoptions", "Kept when the notes are spaced.")
            max: 5
            step: 0.05
        }

        EoNumber {
            sid: "chordlineBarlinePadding"
            music: "c''2 c''2 \\fall | c''2 \\scoop c''2"
            title: qsTrc("notation/engravingoptions", "To a barline")
            hint: qsTrc("notation/engravingoptions", "Least gap.")
            max: 5
            step: 0.05
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Breath marks and caesuras")

        EoNumber {
            sid: "breathMarkYOffset"
            music: "c''2 \\breathe c''2"
            title: qsTrc("notation/engravingoptions", "Breath mark: vertical position")
            hint: qsTrc("notation/engravingoptions", "From the nearest staff line; negative is above it.")
            min: -5
            max: 5
            step: 0.1
        }

        EoNumber {
            sid: "caesuraYOffset"
            music: "c''2 \\caesura c''2"
            title: qsTrc("notation/engravingoptions", "Caesura: vertical position")
            hint: qsTrc("notation/engravingoptions",
                        "From the nearest staff line to its lower end; positive is below the line.")
            min: -5
            max: 5
            step: 0.1
        }

        EoNumber {
            sid: "breathHorizontalPadding"
            music: "c''8[ c''8] \\breathe c''8[ c''8] \\breathe c''2"
            title: qsTrc("notation/engravingoptions", "Sideways gap to neighbours")
            hint: qsTrc("notation/engravingoptions", "Kept when the notes are spaced.")
            max: 5
            step: 0.05
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Keyboard hand brackets")
        music: "<e' g' c''>2 \\handBracket right <e' g' c''>2 \\handBracket left"
        hint: qsTrc("notation/engravingoptions", "The angled brackets which show the left or right hand.")

        EoNumber {
            sid: "keyboardHandBracketShortSide"
            music: "<e' g' c''>2 \\handBracket right"
            musicStyle: ({ keyboardHandBracketLineWidth: 0.25 })
            title: qsTrc("inspector", "Short side")
            hint: qsTrc("notation/engravingoptions", "Length of the horizontal stroke of the bracket.")
            decimals: 3
        }

        EoNumber {
            sid: "keyboardHandBracketLongSide"
            title: qsTrc("inspector", "Long side")
            hint: qsTrc("notation/engravingoptions", "Length of the vertical stroke of the bracket.")
            decimals: 3
        }

        EoNumber {
            sid: "keyboardHandBracketLineWidth"
            title: qsTrc("EditStyleBase", "Line thickness:")
            max: 2
            step: 0.01
        }
    }
}
