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

    code: "lyrics"
    legacyCodes: ["lyrics"]
    title: qsTrc("EditStyleBase", "Lyrics")
    group: qsTrc("notation/engravingoptions", "Signs")
    music: "c''4_\"Glo-\" d''4_\"ri-\" e''2_\"a\""

    EoSection {
        title: qsTrc("notation/engravingoptions", "Lyrics")

        EoChoice {
            sid: "lyricsPlacement"
            title: qsTrc("EditStyleBase", "Position:")
            hint: qsTrc("notation/engravingoptions", "Syllables which were set by hand stay.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Above") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Below") }
            ]
        }

        EoNumber {
            sid: "lyricsLineHeight"
            music: "c''4_\"1. Glo-\"_\"2. Ky-\" d''4_\"ri-\"_\"ri-\" e''2_\"a\"_\"e\""
            title: qsTrc("notation/engravingoptions", "Distance between verses")
            hint: qsTrc("notation/engravingoptions", "100 % is the line height of the font.")
            min: 50
            max: 1000
            step: 1.0
            decimals: 0
            percent: true
        }

        EoNumber {
            sid: "lyricsMinDistance"
            music: "c''8_\"Glo-\" d''8_\"ri-\" e''8_\"a\" f''8_\"in\" g''2_\"excelsis\""
            title: qsTrc("notation/engravingoptions", "Syllable to syllable")
            hint: qsTrc("notation/engravingoptions", "Least gap; the notes move apart to keep it.")
            min: -100
        }

        EoToggle {
            sid: "lyricsAlignVerseNumber"
            music: "c''4_\"1. Glo-\"_\"2. Ky-\" d''4_\"ri-\"_\"ri-\" e''2_\"a\"_\"e\""
            title: qsTrc("notation/engravingoptions", "Verse numbers stand to the left")
            hint: qsTrc("notation/engravingoptions",
                        "The word itself lines up with the note. Off: number and word are centered together.")
        }

        EoToggle {
            sid: "lyricsAvoidBarlines"
            music: "\\staves 2 \\spanBarlines c''2 c''2_\"Hallelujah\" | c''1_\"Amen\""
            title: qsTrc("notation/engravingoptions", "Keep syllables off barlines")
            hint: qsTrc("notation/engravingoptions",
                        "Where a barline joins the staves, the notes move apart instead.")
        }

        EoNumber {
            sid: "lyricsAvoidBarlinesPadding"
            music: "\\staves 2 \\spanBarlines c''2 c''2_\"Hallelujah\" | c''1_\"Amen\""
            musicStyle: ({ lyricsAvoidBarlines: true })
            title: qsTrc("notation/engravingoptions", "To the barline")
            hint: qsTrc("notation/engravingoptions", "In heights of a small x of the lyrics.")
            max: 3
            step: 0.05
            enabled: Boolean(page.value("lyricsAvoidBarlines"))
        }

        EoGrid {
            rowTitles: [
                qsTrc("notation/engravingoptions", "Position")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Above the staff"),
                qsTrc("notation/engravingoptions", "Below the staff")
            ]

            EoNumber {
                sid: "lyricsPosAbove"
                musicStyle: ({ lyricsPlacement: 0 })
                hint: qsTrc("notation/engravingoptions",
                            "Height of the baseline of lyrics above the staff, measured from the top staff line " +
                            "(negative is up); notes in the way push the whole line of lyrics further out.")
                min: -99.99
                step: 0.1
                unit: qsTrc("global", "sp")
                axis: "y"
            }

            EoNumber {
                sid: "lyricsPosBelow"
                musicStyle: ({ lyricsPlacement: 1 })
                hint: qsTrc("notation/engravingoptions",
                            "Depth of the baseline of the first verse below the staff, measured from the bottom " +
                            "staff line (positive is down); notes in the way push the whole line of lyrics further " +
                            "out.")
                min: -99.99
                step: 0.1
                unit: qsTrc("global", "sp")
                axis: "y"
            }
        }

        EoNumber {
            sid: "lyricsMinTopDistance"
            music: "a4_\"Glo-\" g4_\"ri-\" f2_\"a\""
            musicStyle: ({ lyricsPlacement: 1 })
            title: qsTrc("notation/engravingoptions", "To the notes of their own staff")
            hint: qsTrc("notation/engravingoptions", "Least vertical gap, above and below the staff.")
            min: -100
            step: 0.5
            decimals: 1
        }

        EoNumber {
            sid: "lyricsMinBottomDistance"
            music: "\\staves 2 c''4_\"1. Glo-\"_\"2. Ky-\" d''4_\"ri-\"_\"ri-\" e''2_\"a\"_\"e\""
            musicStyle: ({ lyricsPlacement: 1 })
            title: qsTrc("notation/engravingoptions", "To the next staff")
            hint: qsTrc("notation/engravingoptions", "Least vertical gap, on the side away from their own staff.")
            min: -100
            step: 0.5
            decimals: 1
        }

        EoLink {
            title: qsTrc("EditStyleBase", "Edit lyrics text style")
            target: "lyrics-odd-lines"
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Dashes")
        music: "c''2_\"Glo-\" d''2_\"ri-\" | e''1_\"a\""

        EoNumber {
            sid: "lyricsDashMinLength"
            music: "c''8_\"Glo-\" d''8_\"ri-\" e''8_\"a\" f''8 g''2"
            musicStyle: ({ lyricsDashForce: true })
            title: qsTrc("notation/engravingoptions", "Shortest dash")
            hint: qsTrc("notation/engravingoptions",
                        "With less room it is left out, or the notes move apart; see ‘Leave out a dash which does " +
                        "not fit’.")
            max: 9.99
        }

        EoNumber {
            sid: "lyricsDashMaxLength"
            title: qsTrc("notation/engravingoptions", "Longest dash")
            hint: qsTrc("notation/engravingoptions", "Used where there is enough room.")
            min: 0.05
            max: 9.99
        }

        EoNumber {
            sid: "lyricsDashLineThickness"
            title: qsTrc("notation/engravingoptions", "Dash thickness")
            max: 1
            step: 0.01
        }

        EoNumber {
            sid: "lyricsDashYposRatio"
            title: qsTrc("notation/engravingoptions", "Height of the dash")
            hint: qsTrc("notation/engravingoptions", "50 % is half the height of a small x.")
            max: 200
            step: 5
            decimals: 0
            percent: true
        }

        EoNumber {
            sid: "lyricsDashPad"
            music: "c''8_\"Glo-\" d''8_\"ri-\" e''4_\"a\""
            title: qsTrc("notation/engravingoptions", "Dash to syllable")
            hint: qsTrc("notation/engravingoptions", "Least gap.")
            max: 1
            step: 0.01
        }

        EoNumber {
            sid: "lyricsDashMaxDistance"
            music: "c''1_\"Glo-\" | d''1 | e''1_\"ri\""
            musicStyle: ({ lyricsLimitDashCount: false, minMeasureWidth: 11.5 })
            title: qsTrc("notation/engravingoptions", "Dash to dash, at most")
            hint: qsTrc("notation/engravingoptions", "Over a long distance the dash is repeated this often.")
            min: 1
            step: 1
            decimals: 0
        }

        EoToggle {
            sid: "lyricsLimitDashCount"
            musicStyle: ({ lyricsDashMaxDistance: 2 })
            title: qsTrc("notation/engravingoptions", "Limit the number of dashes")
            hint: qsTrc("notation/engravingoptions", "Off: as many as the distance above asks for.")
        }

        EoNumber {
            sid: "lyricsMaxDashCount"
            musicStyle: ({ lyricsLimitDashCount: true, lyricsDashMaxDistance: 2 })
            title: qsTrc("notation/engravingoptions", "At most")
            hint: qsTrc("notation/engravingoptions", "Between two syllables. Only with the option above.")
            min: 1
            max: 99
            step: 1
            decimals: 0
            enabled: Boolean(page.value("lyricsLimitDashCount"))
        }

        EoToggle {
            sid: "lyricsDashForce"
            music: "c''8_\"Glo-\" d''8_\"ri-\" e''8_\"a\" f''8 g''2"
            title: qsTrc("notation/engravingoptions", "Leave out a dash which does not fit")
            hint: qsTrc("notation/engravingoptions",
                        "Off: the notes move apart so that every divided word has its dash.")
            inverted: true
        }

        EoToggle {
            sid: "lyricsCenterDashedSyllables"
            music: "r4 c''4_\"Glo-\" d''4( e''4) f''2_\"ri-\" g''2_\"a\""
            title: qsTrc("notation/engravingoptions", "Center syllables with dashes under their note")
            hint: qsTrc("notation/engravingoptions",
                        "When sung over several notes. Off: aligned like syllables with an extension line.")
        }

        EoToggle {
            sid: "lyricsShowDashIfSyllableOnFirstNote"
            music: "c''1_\"Glo-\" \\break d''1_\"ri\""
            systemWidth: 16
            title: qsTrc("notation/engravingoptions", "Repeat the dash at the start of a system")
            hint: qsTrc("notation/engravingoptions", "When a word goes on with the first note of the new system.")
        }

        EoChoice {
            sid: "lyricsDashPosAtStartOfSystem"
            music: "c''1_\"Glo-\" \\break d''2 e''2_\"ri\""
            systemWidth: 16
            title: qsTrc("notation/engravingoptions", "Dash at the start of a system")
            hint: qsTrc("notation/engravingoptions", "Where that dash stands.")
            presentation: "dropdown"
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Standard") },
                { value: 1, title: qsTrc("notation/engravingoptions", "After the header") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Under the first note") }
            ]
        }

        EoToggle {
            sid: "lyricsDashFirstAndLastGapAreHalf"
            musicStyle: ({ lyricsDashMaxDistance: 2, lyricsLimitDashCount: false })
            title: qsTrc("notation/engravingoptions", "Half gaps next to the syllables")
            hint: qsTrc("notation/engravingoptions", "Off: all gaps are equal.")
            enabled: !Boolean(page.value("lyricsLimitDashCount")) || page.value("lyricsMaxDashCount") > 1
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Extension lines")
        music: "c''4_\"Ah__\" d''4 e''4 f''4 | g''1_\"men\""

        EoChoice {
            sid: "lyricsMelismaAlign"
            title: qsTrc("EditStyleBase", "Alignment of syllables with an extension line:")
            hint: qsTrc("notation/engravingoptions",
                        "How a syllable with an extension line stands at its first note.")
            choices: [
                { value: "left,baseline", title: qsTrc("notation/engravingoptions", "Left") },
                { value: "center,baseline", title: qsTrc("notation/engravingoptions", "Center") },
                { value: "right,baseline", title: qsTrc("notation/engravingoptions", "Right") }
            ]
        }

        EoNumber {
            sid: "lyricsMelismaMinLength"
            music: "c''16_\"Ah__\" d''16 e''8_\"men\" f''4 g''2"
            musicStyle: ({ lyricsMelismaForce: true })
            title: qsTrc("notation/engravingoptions", "Shortest line")
            hint: qsTrc("notation/engravingoptions",
                        "Shorter lines are left out; see ‘Leave out a line which does not fit’.")
            step: 0.1
        }

        EoNumber {
            sid: "lyricsLineThickness"
            title: qsTrc("EditStyleBase", "Line thickness:")
            max: 1
            step: 0.01
        }

        EoNumber {
            sid: "lyricsMelismaPad"
            title: qsTrc("notation/engravingoptions", "Syllable to line")
            max: 1
            step: 0.01
        }

        EoToggle {
            sid: "lyricsMelismaForce"
            music: "c''16_\"Ah__\" d''16 e''8_\"men\" f''4 g''2"
            title: qsTrc("notation/engravingoptions", "Leave out a line which does not fit")
            hint: qsTrc("notation/engravingoptions", "Off: the notes move apart to make room for it.")
            inverted: true
        }

        EoNumber {
            sid: "lyricsMelismaEndNoteheadWidthRatio"
            title: qsTrc("notation/engravingoptions", "Where the line ends on the last note")
            hint: qsTrc("notation/engravingoptions", "1: right edge of the notehead. 0.5: its middle.")
            max: 2
            step: 0.05
        }

        EoNumber {
            sid: "lyricsMelismaYOffset"
            title: qsTrc("notation/engravingoptions", "Raise or lower the line")
            hint: qsTrc("notation/engravingoptions", "From the bottom of the letters; negative is up.")
            min: -2
            max: 2
            step: 0.05
        }
    }
}
