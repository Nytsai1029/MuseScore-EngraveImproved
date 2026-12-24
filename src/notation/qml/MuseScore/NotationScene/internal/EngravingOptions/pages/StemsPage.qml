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

    code: "stems"
    title: qsTrc("notation/engravingoptions", "Stems and flags")
    group: qsTrc("notation/engravingoptions", "Notes and rests")

    EoSection {
        title: qsTrc("notation/engravingoptions", "Stems")

        EoNumber {
            sid: "stemWidth"
            music: "c'4"
            title: qsTrc("EditStyleBase", "Stem thickness:")
            step: 0.01
        }

        EoNumber {
            sid: "stemLength"
            music: "g''4"
            title: qsTrc("EditStyleBase", "Standard stem length:")
            hint: qsTrc("notation/engravingoptions",
                        "Length of the stem of a note inside the staff, from the notehead to the stem tip (3.5 sp is " +
                        "an octave), before any shortening outside the staff or lengthening for beams and tremolos.")
            min: 1
            max: 10
            step: 0.25
            unit: qsTrc("global", "sp")
        }

        EoToggle {
            sid: "stemUpOnMiddleLine"
            music: "b'4 r4 r2"
            title: qsTrc("notation/engravingoptions", "Stem up on the middle line")
            hint: qsTrc("notation/engravingoptions",
                        "Also for chords and beamed groups balanced around it. Off: stem down.")
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Stem shortening outside the staff")
        music: "\\stemUp f''4"

        EoToggle {
            sid: "useDefaultStemShorteningRules"
            music: "\\stemUp f''4 e''4"
            musicStyle: ({ stemCustomLengthFirstLine: 4.0, stemCustomLengthFirstSpace: 4.0 })
            title: qsTrc("notation/engravingoptions", "Shorten stems by rule")
            hint: qsTrc("notation/engravingoptions",
                        "On: the four settings below. Off: the table of stem lengths further down.")
        }

        EoToggle {
            sid: "shortenStem"
            music: "\\stemUp f''4 a''4"
            musicStyle: ({ useDefaultStemShorteningRules: true })
            title: qsTrc("notation/engravingoptions", "Shorten stems which leave the staff")
            hint: qsTrc("notation/engravingoptions", "The further out, the shorter.")
            enabled: Boolean(page.value("useDefaultStemShorteningRules"))
        }

        EoNumber {
            sid: "shortestStem"
            music: "\\stemUp a''4"
            musicStyle: ({ useDefaultStemShorteningRules: true, shortenStem: true })
            title: qsTrc("EditStyleBase", "Shortest stem:")
            hint: qsTrc("notation/engravingoptions",
                        "The shortening never makes a stem shorter than this. Only with ‘Shorten stems’ on.")
            min: 1
            step: 0.25
            unit: qsTrc("global", "sp")
            enabled: Boolean(page.value("useDefaultStemShorteningRules")) && Boolean(page.value("shortenStem"))
        }

        EoNumber {
            sid: "shortStemStartLocation"
            music: "\\stemUp g'4 a'4 b'4 c''4"
            musicStyle: ({ useDefaultStemShorteningRules: true, shortenStem: true })
            title: qsTrc("notation/engravingoptions", "Start shortening this far outside (half spaces)")
            hint: qsTrc("notation/engravingoptions",
                        "2: once the stem reaches one staff space beyond the outer line.")
            max: 8
            step: 1
            decimals: 0
            enabled: Boolean(page.value("useDefaultStemShorteningRules")) && Boolean(page.value("shortenStem"))
        }

        EoNumber {
            sid: "shortestStemWideBeams"
            music: "\\stemUp a''4"
            musicStyle: ({ useDefaultStemShorteningRules: true, shortenStem: true, useWideBeams: true })
            title: qsTrc("notation/engravingoptions", "Shortest stem with wide beam distance")
            hint: qsTrc("notation/engravingoptions", "Used when ‘Beam distance’ on the Beams page is ‘Wide’.")
            min: 1
            max: 6
            step: 0.25
            enabled: Boolean(page.value("useDefaultStemShorteningRules")) && Boolean(page.value("shortenStem"))
                     && Boolean(page.value("useWideBeams"))
        }

        EoGrid {
            title: qsTrc("notation/engravingoptions", "Custom stem length by notehead position")
            hint: qsTrc("notation/engravingoptions",
                        "Used when ‘Apply default stem shortening rules’ is off. Positions are shown for stems " +
                        "pointing up on a five-line staff; stems pointing down mirror them. On other staves they are " +
                        "counted from the staff line nearest the stem tip. Noteheads beyond the opposite staff line " +
                        "keep the default rules. Flagged notes always use the standard stem length. Stems still " +
                        "lengthen for beams and flags that would otherwise collide.")
            cornerTitle: qsTrc("notation/engravingoptions", "Notehead position")
            rowTitles: [
                qsTrc("notation/engravingoptions", "Top line and above"),
                qsTrc("notation/engravingoptions", "4th space"),
                qsTrc("notation/engravingoptions", "4th line"),
                qsTrc("notation/engravingoptions", "3rd space"),
                qsTrc("notation/engravingoptions", "Middle line"),
                qsTrc("notation/engravingoptions", "2nd space"),
                qsTrc("notation/engravingoptions", "2nd line"),
                qsTrc("notation/engravingoptions", "1st space"),
                qsTrc("notation/engravingoptions", "Bottom line")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Stem length")
            ]

            EoNumber {
                sid: "stemCustomLengthFirstLine"
                music: "\\stemUp f''4"
                musicStyle: ({ useDefaultStemShorteningRules: false })
                min: 0.5
                max: 12
                step: 0.25
                decimals: 2
                unit: qsTrc("global", "sp")
                enabled: Boolean(!page.value("useDefaultStemShorteningRules"))
            }

            EoNumber {
                sid: "stemCustomLengthFirstSpace"
                music: "\\stemUp e''4"
                musicStyle: ({ useDefaultStemShorteningRules: false })
                min: 0.5
                max: 12
                step: 0.25
                decimals: 2
                unit: qsTrc("global", "sp")
                enabled: Boolean(!page.value("useDefaultStemShorteningRules"))
            }

            EoNumber {
                sid: "stemCustomLengthSecondLine"
                music: "\\stemUp d''4"
                musicStyle: ({ useDefaultStemShorteningRules: false })
                min: 0.5
                max: 12
                step: 0.25
                decimals: 2
                unit: qsTrc("global", "sp")
                enabled: Boolean(!page.value("useDefaultStemShorteningRules"))
            }

            EoNumber {
                sid: "stemCustomLengthSecondSpace"
                music: "\\stemUp c''4"
                musicStyle: ({ useDefaultStemShorteningRules: false })
                min: 0.5
                max: 12
                step: 0.25
                decimals: 2
                unit: qsTrc("global", "sp")
                enabled: Boolean(!page.value("useDefaultStemShorteningRules"))
            }

            EoNumber {
                sid: "stemCustomLengthThirdLine"
                music: "\\stemUp b'4"
                musicStyle: ({ useDefaultStemShorteningRules: false })
                min: 0.5
                max: 12
                step: 0.25
                decimals: 2
                unit: qsTrc("global", "sp")
                enabled: Boolean(!page.value("useDefaultStemShorteningRules"))
            }

            EoNumber {
                sid: "stemCustomLengthThirdSpace"
                music: "\\stemUp a'4"
                musicStyle: ({ useDefaultStemShorteningRules: false })
                min: 0.5
                max: 12
                step: 0.25
                decimals: 2
                unit: qsTrc("global", "sp")
                enabled: Boolean(!page.value("useDefaultStemShorteningRules"))
            }

            EoNumber {
                sid: "stemCustomLengthFourthLine"
                music: "\\stemUp g'4"
                musicStyle: ({ useDefaultStemShorteningRules: false })
                min: 0.5
                max: 12
                step: 0.25
                decimals: 2
                unit: qsTrc("global", "sp")
                enabled: Boolean(!page.value("useDefaultStemShorteningRules"))
            }

            EoNumber {
                sid: "stemCustomLengthFourthSpace"
                music: "\\stemUp f'4"
                musicStyle: ({ useDefaultStemShorteningRules: false })
                min: 0.5
                max: 12
                step: 0.25
                decimals: 2
                unit: qsTrc("global", "sp")
                enabled: Boolean(!page.value("useDefaultStemShorteningRules"))
            }

            EoNumber {
                sid: "stemCustomLengthFifthLine"
                music: "\\stemUp e'4"
                musicStyle: ({ useDefaultStemShorteningRules: false })
                min: 0.5
                max: 12
                step: 0.25
                decimals: 2
                unit: qsTrc("global", "sp")
                enabled: Boolean(!page.value("useDefaultStemShorteningRules"))
            }
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Stem length with flags and beams")
        hint: qsTrc("notation/engravingoptions", "All values here are rounded to quarter staff spaces.")
        music: "c'8[ e'' c'] c'16[ e'' e'' c'] c'32[ e'' e'' e'' c']"

        EoNumber {
            sid: "stemLengthThreeBeamsAddition"
            title: qsTrc("notation/engravingoptions", "Longer by, with three beams")
            hint: qsTrc("notation/engravingoptions",
                        "From the fourth beam on, a stem grows by one beam distance per beam.")
            max: 2
            step: 0.25
            showsDimension: false
        }

        EoNumber {
            sid: "stemOpticalAdjustment"
            music: "g'8[ g'8] b'8[ b'8] a'8[ a'8] c''8[ c''8]"
            title: qsTrc("notation/engravingoptions", "Shorter by, when a beam would end between two lines")
            hint: qsTrc("notation/engravingoptions",
                        "With 0.25 the beam sits on a staff line. For one or two beams; 0 turns it off.")
            max: 0.5
            step: 0.25
            showsDimension: false
        }

        EoGrid {
            title: qsTrc("notation/engravingoptions", "Free stem under the beams")
            hint: qsTrc("notation/engravingoptions",
                        "A note in a beamed group, or in a two-note tremolo, keeps at least this much stem between " +
                        "its notehead and the nearest beam before the beam is positioned; the height of the beams " +
                        "comes on top.")
            cornerTitle: qsTrc("notation/engravingoptions", "Number of beams")
            rowTitles: [
                qsTrc("notation/engravingoptions", "One beam"),
                qsTrc("notation/engravingoptions", "Two beams"),
                qsTrc("notation/engravingoptions", "Three or more beams")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Shortest stem between notehead and beam")
            ]

            EoNumber {
                sid: "stemMinInnerLengthOneBeam"
                min: 0.5
                max: 6
                step: 0.25
            }

            EoNumber {
                sid: "stemMinInnerLengthTwoBeams"
                min: 0.5
                max: 6
                step: 0.25
            }

            EoNumber {
                sid: "stemMinInnerLengthThreeBeams"
                min: 0.5
                max: 6
                step: 0.25
            }
        }

        EoGrid {
            title: qsTrc("notation/engravingoptions", "Notes far outside the staff")
            hint: qsTrc("notation/engravingoptions",
                        "The stem of a note on ledger lines is lengthened until its tip is this far inside the " +
                        "staff, measured from the staff line nearest the notehead; 2 sp is the middle line of a " +
                        "five-line staff. Unbeamed and flagged notes, and small notes, use the first row.")
            cornerTitle: qsTrc("notation/engravingoptions", "Number of beams")
            rowTitles: [
                qsTrc("notation/engravingoptions", "Up to two beams"),
                qsTrc("notation/engravingoptions", "Three beams"),
                qsTrc("notation/engravingoptions", "Four beams"),
                qsTrc("notation/engravingoptions", "Four beams (wide beam distance)")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Stem reaches into the staff by")
            ]

            EoNumber {
                sid: "stemMinStaffOverlap"
                music: "\\stemDown e'''8[ e'''8]"
                max: 6
                step: 0.25
            }

            EoNumber {
                sid: "stemMinStaffOverlapThreeBeams"
                music: "\\stemUp c'32[ c']"
                max: 6
                step: 0.25
            }

            EoNumber {
                sid: "stemMinStaffOverlapFourBeams"
                music: "\\stemDown c'''64[ e''' c''' e''']"
                max: 6
                step: 0.25
            }

            EoNumber {
                sid: "stemMinStaffOverlapFourBeamsWide"
                music: "\\stemDown c'''64[ d''' c''' d''']"
                musicStyle: ({ useWideBeams: true })
                max: 4
                step: 0.25
                enabled: Boolean(page.value("useWideBeams"))
            }
        }

        EoGrid {
            title: qsTrc("notation/engravingoptions", "Four beams just outside the staff")
            hint: qsTrc("notation/engravingoptions",
                        "For a note with four beams which sits just outside the staff with its stem pointing towards " +
                        "the staff: on the first ledger line, or one or two steps beyond it.")
            cornerTitle: qsTrc("notation/engravingoptions", "Notehead position")
            rowTitles: [
                qsTrc("notation/engravingoptions", "First ledger line"),
                qsTrc("notation/engravingoptions", "Beyond the first ledger line")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Shortest stem with four beams")
            ]

            EoNumber {
                sid: "stemFourBeamsMinLengthFirstLedger"
                music: "\\stemUp c'64[ c' c' c']"
                min: 2.5
                max: 8
                step: 0.25
            }

            EoNumber {
                sid: "stemFourBeamsMinLengthSecondLedger"
                music: "\\stemUp a64[ a a a]"
                min: 2.5
                max: 8
                step: 0.25
            }
        }

        EoNumber {
            sid: "stemFourBeamsMinLengthInStaffAddition"
            music: "\\stemUp a'64[ a' a' a']"
            title: qsTrc("notation/engravingoptions", "Longer by, with four beams inside the staff")
            hint: qsTrc("notation/engravingoptions",
                        "Added to the shortest stem of a note with four or more beams whose notehead lies inside the " +
                        "staff (rounded to quarter spaces).")
            max: 1
            step: 0.25
            decimals: 2
            unitScale: 0.25
            unit: qsTrc("global", "sp")
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Flags")

        EoChoice {
            sid: "useStraightNoteFlags"
            music: "\\stemUp g'8 r8 \\stemDown c''16 r16 r8"
            title: qsTrc("EditStyleBase", "Flag style")
            presentation: "tiles"
            choices: [
                { value: false, title: qsTrc("notation/engravingoptions", "Traditional") },
                { value: true, title: qsTrc("notation/engravingoptions", "Straight", "flag style") }
            ]
        }

        EoNumber {
            sid: "flagStemCutoutUp"
            music: "\\stemUp c'8:32 \\noBeam"
            musicStyle: ({ useStraightNoteFlags: false })
            title: qsTrc("notation/engravingoptions", "Curl of the flag, stem up")
            hint: qsTrc("notation/engravingoptions",
                        "This much of the flag needs no stem, so larger values allow shorter stems. Mostly seen " +
                        "with tremolo strokes.")
            max: 3
            step: 0.25
            enabled: !Boolean(page.value("useStraightNoteFlags"))
            showsDimension: false
        }

        EoNumber {
            sid: "flagStemCutoutDown"
            music: "\\stemDown c''8:32 \\noBeam"
            musicStyle: ({ useStraightNoteFlags: false })
            title: qsTrc("notation/engravingoptions", "Curl of the flag, stem down")
            hint: qsTrc("notation/engravingoptions", "The same for stems down, whose flags have another shape.")
            max: 3
            step: 0.25
            enabled: !Boolean(page.value("useStraightNoteFlags"))
            showsDimension: false
        }

        EoNumber {
            sid: "flagStemMaxHeight"
            music: "\\stemUp a'32:32 \\noBeam"
            musicStyle: ({ musicalSymbolFont: "Petaluma", useStraightNoteFlags: false })
            title: qsTrc("notation/engravingoptions", "Tallest flag a stem makes room for")
            hint: qsTrc("notation/engravingoptions",
                        "Keeps the stems of fonts with very long flags from growing too long.")
            min: 1
            max: 8
            step: 0.25
        }
    }
}
