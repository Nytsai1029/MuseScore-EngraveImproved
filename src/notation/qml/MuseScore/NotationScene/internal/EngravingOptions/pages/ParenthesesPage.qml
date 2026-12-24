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

    code: "parentheses"
    title: qsTrc("notation/engravingoptions", "Parentheses")
    group: qsTrc("notation/engravingoptions", "Signs")

    EoSection {
        title: qsTrc("notation/engravingoptions", "Shape")
        music: "\\parenthesize c''2 \\parenthesizeChord <e' g' c''>2"

        EoNumber {
            sid: "parenthesisMaxMidThickness"
            music: "\\parenthesizeChord <c' e' g' c'' e''>1"
            musicStyle: ({ parenthesisChordHeightToThicknessRatio: 20 })
            title: qsTrc("notation/engravingoptions", "Thickest in the middle")
            hint: qsTrc("notation/engravingoptions", "However tall.")
            min: 0.02
            max: 1
            step: 0.01
        }

        EoNumber {
            sid: "parenthesisShoulderHeightRatio"
            music: "\\parenthesizeChord <e' g' c'' e''>1"
            title: qsTrc("notation/engravingoptions", "Where the curve bends")
            hint: qsTrc("notation/engravingoptions", "Smaller: round ends and a flat middle. Larger: pointed.")
            max: 0.5
            step: 0.01
        }

        EoNumber {
            sid: "parenthesisShoulderWidthFactor"
            title: qsTrc("notation/engravingoptions", "How far it bulges")
            hint: qsTrc("notation/engravingoptions", "As a part of its height. Chord symbols have their own value.")
            min: 0.05
            max: 0.6
            step: 0.01
        }

        EoNumber {
            sid: "parenthesisMinShoulderWidth"
            title: qsTrc("notation/engravingoptions", "Bulge, at least")
            hint: qsTrc("notation/engravingoptions", "Keeps short parentheses curved.")
            max: 1
        }

        EoNumber {
            sid: "parenthesesMinInnerWidth"
            music: "\\key -1 f'2 | \\key 0 c''2 \\bar \":|.\" c''2"
            musicStyle: ({ smallParens: false })
            title: qsTrc("notation/engravingoptions", "Room between left and right")
            hint: qsTrc("notation/engravingoptions", "At least this much; a narrower sign is centered in it.")
            max: 5
            step: 0.05
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Around notes, chords and chord symbols")
        music: "c''1 \\chordSymbol \"(C7)\""

        EoGrid {
            hint: qsTrc("notation/engravingoptions",
                        "‘Notes’ are parentheses around a single notehead, ‘Chords’ those around a whole chord " +
                        "(which share end thickness with notes), ‘Chord symbols’ those inside or around a chord " +
                        "symbol.")
            rowTitles: [
                qsTrc("notation/engravingoptions", "Extension above and below"),
                qsTrc("notation/engravingoptions", "Height ÷ thickness in the middle"),
                qsTrc("notation/engravingoptions", "Thickness at the ends")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Notes"),
                qsTrc("notation/engravingoptions", "Chords"),
                qsTrc("notation/engravingoptions", "Chord symbols")
            ]
            compact: true

            EoNumber {
                sid: "parenthesisNoteExtension"
                music: "\\parenthesize c''2 \\parenthesize e''2"
                hint: qsTrc("notation/engravingoptions",
                            "How far the parentheses around a single note reach beyond the top and the bottom of the " +
                            "notehead.")
                max: 2
            }

            EoNumber {
                sid: "parenthesisChordExtension"
                music: "\\parenthesizeChord <e' g' c''>2 \\parenthesizeChord <f' a' d''>2"
                hint: qsTrc("notation/engravingoptions",
                            "How far the parentheses around a whole chord reach beyond its top and bottom noteheads.")
                max: 2
            }

            EoNumber {
                sid: "parenthesisChordSymbolExtension"
                hint: qsTrc("notation/engravingoptions",
                            "How far parentheses in chord symbols reach above the capital letters and below the " +
                            "baseline; given for 10 pt text and growing with the text size.")
                max: 1
                step: 0.01
            }

            EoNumber {
                sid: "parenthesisNoteHeightToThicknessRatio"
                music: "\\parenthesize c''2 \\parenthesize e''2"
                hint: qsTrc("notation/engravingoptions",
                            "Larger is thinner: the thickness is the height divided by this.")
                min: 5
                max: 200
                step: 1
                decimals: 0
            }

            EoNumber {
                sid: "parenthesisChordHeightToThicknessRatio"
                music: "\\parenthesizeChord <e' g' c''>2 \\parenthesizeChord <f' a' d''>2"
                hint: qsTrc("notation/engravingoptions",
                            "Larger is thinner: the thickness is the height divided by this.")
                min: 5
                max: 200
                step: 1
                decimals: 0
            }

            EoNumber {
                sid: "parenthesisChordSymbolHeightToThicknessRatio"
                hint: qsTrc("notation/engravingoptions",
                            "Larger is thinner: the thickness is the height divided by this.")
                min: 5
                max: 200
                step: 1
                decimals: 0
            }

            EoNumber {
                sid: "parenthesisNoteEndThickness"
                music: "\\parenthesize c''2 \\parenthesize e''2"
                hint: qsTrc("notation/engravingoptions",
                            "Thickness of the two tips of the parentheses around notes and around whole chords.")
                max: 0.5
                step: 0.01
            }

            EoGap {
            }

            EoNumber {
                sid: "parenthesisChordSymbolEndThickness"
                hint: qsTrc("notation/engravingoptions",
                            "Thickness of the two tips of the parentheses in chord symbols.")
                max: 0.5
                step: 0.01
            }
        }

        EoNumber {
            sid: "parenthesisChordPadding"
            music: "\\parenthesizeChord <e' gis' c''>2 \\parenthesizeChord <f' aes' d''>2"
            title: qsTrc("notation/engravingoptions", "Chord: to its notes and accidentals")
            hint: qsTrc("notation/engravingoptions", "Sideways gap from the outermost one.")
            max: 2
        }

        EoNumber {
            sid: "parenthesisChordSymbolShoulderWidthFactor"
            title: qsTrc("notation/engravingoptions", "Chord symbol: how far it bulges")
            hint: qsTrc("notation/engravingoptions", "As a part of its height.")
            min: 0.05
            max: 0.6
            step: 0.01
        }

        EoNumber {
            sid: "parenthesisChordSymbolInnerPadding"
            music: "c''1 \\chordSymbol \"C7(b9)\""
            title: qsTrc("notation/engravingoptions", "Chord symbol: to the text inside")
            hint: qsTrc("notation/engravingoptions", "As a part of the mean height of both.")
            max: 0.5
            step: 0.01
        }

        EoNumber {
            sid: "parenthesisChordSymbolOuterPadding"
            music: "c''1 \\chordSymbol \"C7(b9)/E\""
            title: qsTrc("notation/engravingoptions", "Chord symbol: to the text outside")
            hint: qsTrc("notation/engravingoptions", "As a part of the mean height of both.")
            max: 0.5
            step: 0.01
        }

        EoNumber {
            sid: "parenthesisChordSymbolTallOpeningWidthScale"
            music: "c''1 \\chordSymbol \"C7(b9#11)\""
            musicStyle: ({ verticallyStackModifiers: true })
            title: qsTrc("notation/engravingoptions", "Chord symbol: tuck text into a tall parenthesis")
            hint: qsTrc("notation/engravingoptions",
                        "For stacked alterations. Smaller moves the text further into the curve.")
            max: 2
            step: 0.05
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Around courtesy signatures at repeats")
        hint: qsTrc("notation/engravingoptions",
                    "Turned on under ‘Clefs, key & time signatures’; ‘Small parentheses’ there chooses between " +
                    "small and tall.")
        music: "\\time 2/4 c''2 | \\time 3/4 c''2. \\bar \":|.\" c''2."
        musicStyle: ({ genCourtesyTimesig: true, showCourtesiesRepeats: true, useParensRepeatCourtesies: true })

        EoNumber {
            sid: "parenthesisCourtesySmallInset"
            musicStyle: ({ smallParens: true })
            title: qsTrc("notation/engravingoptions", "Small: shorter than the sign by")
            hint: qsTrc("notation/engravingoptions", "At the top and at the bottom. Negative makes them taller.")
            min: -2
            max: 2
            step: 0.05
            enabled: Boolean(page.value("smallParens"))
        }

        EoNumber {
            sid: "parenthesisCourtesyOvershoot"
            musicStyle: ({ smallParens: false })
            title: qsTrc("notation/engravingoptions", "Tall: beyond the staff by")
            hint: qsTrc("notation/engravingoptions", "At the top and at the bottom.")
            max: 4
            step: 0.05
            enabled: !Boolean(page.value("smallParens"))
        }

        EoNumber {
            sid: "parenthesisCourtesyBigTimeSigExtension"
            musicStyle: ({ smallParens: false, timeSigPlacement: 1 })
            title: qsTrc("notation/engravingoptions", "Tall, around large time signatures: beyond the numbers by")
            hint: qsTrc("notation/engravingoptions", "For time signatures above or across the staves.")
            max: 5
            step: 0.05
            enabled: !Boolean(page.value("smallParens")) && page.value("timeSigPlacement") !== 0
        }

        EoNumber {
            sid: "parenthesisCourtesyHeightToThicknessRatio"
            music: "\\time 2/4 c''2 | \\time 3/4 c''2. \\bar \":|.\""
            title: qsTrc("notation/engravingoptions", "Height ÷ thickness in the middle")
            hint: qsTrc("notation/engravingoptions",
                        "Larger is thinner: the thickness is the height divided by this.")
            min: 5
            max: 200
            step: 1
            decimals: 0
        }

        EoNumber {
            sid: "parenthesisCourtesyEndThickness"
            title: qsTrc("notation/engravingoptions", "Thickness at the ends")
            max: 0.5
            step: 0.01
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Gap between a parenthesis and …")
        music: "\\key 2 a'2 | \\key 0 c''2 \\bar \":|.\" c''2"
        musicStyle: ({
            genCourtesyKeysig: true,
            genCourtesyTimesig: true,
            genCourtesyClef: true,
            showCourtesiesRepeats: true,
            useParensRepeatCourtesies: true
        })

        EoNumber {
            sid: "parenthesisDefaultPadding"
            music: "\\parenthesize c''2 \\handBracket left \\parenthesize e''2"
            title: qsTrc("notation/engravingoptions", "Anything not listed here")
            max: 2
        }

        EoNumber {
            sid: "parenthesisNotePadding"
            music: "\\parenthesize c''2 \\parenthesize e''2"
            title: qsTrc("notation/engravingoptions", "Notehead")
            hint: qsTrc("notation/engravingoptions", "Tablature has its own value.")
            max: 2
        }

        EoNumber {
            sid: "parenthesisAccidentalPadding"
            music: "\\parenthesize cis''2 \\parenthesize ees''2"
            title: qsTrc("notation/engravingoptions", "Accidental")
            max: 2
        }

        EoNumber {
            sid: "parenthesisDotPadding"
            music: "\\parenthesize c''2. \\parenthesize e''4"
            title: qsTrc("notation/engravingoptions", "Dot")
            max: 2
        }

        EoNumber {
            sid: "parenthesisLedgerLinePadding"
            music: "\\parenthesize c'''2 \\parenthesize a2"
            title: qsTrc("notation/engravingoptions", "Ledger line")
            max: 2
        }

        EoNumber {
            sid: "parenthesisChordSymbolPadding"
            music: "c''1 \\chordSymbol \"(C7)\""
            title: qsTrc("notation/engravingoptions", "Chord symbol")
            hint: qsTrc("notation/engravingoptions", "For parentheses around the whole symbol.")
            max: 2
        }

        EoGrid {
            title: qsTrc("notation/engravingoptions", "Signatures in parentheses")
            hint: qsTrc("notation/engravingoptions",
                        "Gap between a clef, key or time signature and the parenthesis on each side of it.")
            rowTitles: [
                qsTrc("notation/engravingoptions", "Key signature"),
                qsTrc("notation/engravingoptions", "Time signature"),
                qsTrc("notation/engravingoptions", "Clef")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "On the left"),
                qsTrc("notation/engravingoptions", "On the right")
            ]

            EoNumber {
                sid: "parenthesisKeySigPaddingLeft"
                hint: qsTrc("notation/engravingoptions",
                            "Gap between the opening parenthesis and the key signature it encloses.")
                max: 2
            }

            EoNumber {
                sid: "parenthesisKeySigPaddingRight"
                hint: qsTrc("notation/engravingoptions", "Gap between the key signature and the closing parenthesis.")
                max: 2
            }

            EoNumber {
                sid: "parenthesisTimeSigPaddingLeft"
                music: "\\time 2/4 c''2 | \\time 3/4 c''2. \\bar \":|.\" c''2."
                hint: qsTrc("notation/engravingoptions",
                            "Gap between the opening parenthesis and the time signature it encloses.")
                max: 2
            }

            EoNumber {
                sid: "parenthesisTimeSigPaddingRight"
                music: "\\time 2/4 c''2 | \\time 3/4 c''2. \\bar \":|.\" c''2."
                hint: qsTrc("notation/engravingoptions", "Gap between the time signature and the closing parenthesis.")
                max: 2
            }

            EoNumber {
                sid: "parenthesisClefPaddingLeft"
                music: "c''2 | \\clef bass c2 \\bar \":|.\" c2"
                hint: qsTrc("notation/engravingoptions",
                            "Gap between the opening parenthesis and the clef it encloses.")
                max: 2
            }

            EoNumber {
                sid: "parenthesisClefPaddingRight"
                music: "c''2 | \\clef bass c2 \\bar \":|.\" c2"
                hint: qsTrc("notation/engravingoptions", "Gap between the clef and the closing parenthesis.")
                max: 2
            }
        }
    }
}
