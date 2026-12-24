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

    code: "spacing"
    legacyCodes: ["spacing"]
    title: qsTrc("EditStyleBase", "Horizontal spacing")
    group: qsTrc("notation/engravingoptions", "Layout")

    EoSection {
        title: qsTrc("notation/engravingoptions", "Note spacing")

        EoNumber {
            sid: "spacingDensity"
            music: "c''2 c''4 c''8 c''16 c''16"
            title: qsTrc("notation/engravingoptions", "Tightness of the music")
            hint: qsTrc("notation/engravingoptions",
                        "Higher: notes stand closer and more measures fit on a system. Lower: fewer measures, more " +
                        "room.")
            min: 10
            max: 1000
            step: 1.0
            decimals: 1
            percent: true
        }

        EoNumber {
            sid: "measureSpacing"
            music: "c''2 c''4 c''8 c''16 c''16"
            title: qsTrc("notation/engravingoptions", "Width when the note value doubles")
            hint: qsTrc("notation/engravingoptions",
                        "1.5: a half note gets 1.5 times the width of a quarter note. 2: twice the width.")
            min: 1
            max: 2
            step: 0.1
            decimals: 3
            enabled: !Boolean(page.value("useAdaptiveSpacingRatio"))
        }

        EoNumber {
            sid: "spacingQuarterNoteSpace"
            music: "c''4 d'' e'' f''"
            title: qsTrc("notation/engravingoptions", "Width of a quarter note")
            hint: qsTrc("notation/engravingoptions",
                        "Before the system is stretched or squeezed to the margins. All other note values follow " +
                        "from it.")
            min: 0.5
            max: 10
            step: 0.1
        }

        EoNumber {
            sid: "minNoteDistance"
            music: "c''32[ c'' c'' c''] c''32[ c'' c'' c'']"
            title: qsTrc("notation/engravingoptions", "Least gap between notes")
            hint: qsTrc("notation/engravingoptions", "Keeps very short notes apart in a crowded system.")
            step: 0.1
        }

        EoNumber {
            sid: "minMeasureWidth"
            music: "\\time 1/4 c''4 | c''4 | c''4"
            title: qsTrc("notation/engravingoptions", "Narrowest measure")
            hint: qsTrc("notation/engravingoptions",
                        "However few notes it has. A pickup measure gets a share of it.")
            min: 2
            step: 1.0
        }

        EoNumber {
            sid: "lastSystemFillLimit"
            music: "c''4 d''4 e''4"
            systemWidth: 38
            title: qsTrc("notation/engravingoptions", "Stretch the last system when it is this full")
            hint: qsTrc("notation/engravingoptions",
                        "The last system goes to the right margin only if its music fills at least this much of the " +
                        "width. Otherwise it ends where the music ends.")
            max: 100
            step: 1
            decimals: 0
            percent: true
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Japanese-style spacing")

        EoToggle {
            sid: "useAdaptiveSpacingRatio"
            music: "c''1 | c''2 c''4 c''4"
            title: qsTrc("notation/engravingoptions", "Adjust spacing to how crowded each system is")
            hint: qsTrc("notation/engravingoptions",
                        "Crowded systems use the dense ratio below, which gives short notes more room; open systems " +
                        "use the sparse ratio.")
        }

        EoNumber {
            sid: "spacingRatioDense"
            music: "c''16 c'' c'' c'' c''8 c'' c''4 c''2"
            systemWidth: 30
            musicStyle: ({ useAdaptiveSpacingRatio: true })
            title: qsTrc("notation/engravingoptions", "Dense systems: width when the value doubles")
            hint: qsTrc("notation/engravingoptions", "Smaller: short notes get more of the line.")
            min: 1
            max: 2
            step: 0.1
            decimals: 3
            enabled: Boolean(page.value("useAdaptiveSpacingRatio"))
        }

        EoNumber {
            sid: "spacingRatioDenseThreshold"
            music: "c''2 c''4 c''8 c''8"
            systemWidth: 24
            musicStyle: ({ useAdaptiveSpacingRatio: true })
            title: qsTrc("notation/engravingoptions", "Dense from this many notes per staff space")
            hint: qsTrc("notation/engravingoptions",
                        "0.4 is one note every 2.5 staff spaces. Notes played together count once.")
            min: 0.31
            max: 2
            step: 0.01
            enabled: Boolean(page.value("useAdaptiveSpacingRatio"))
        }

        EoNumber {
            sid: "spacingRatioSparse"
            music: "c''1 | c''2 c''4 c''4"
            musicStyle: ({ useAdaptiveSpacingRatio: true })
            title: qsTrc("notation/engravingoptions", "Sparse systems: width when the value doubles")
            hint: qsTrc("notation/engravingoptions", "Larger: long notes get more of the line.")
            min: 1
            max: 2
            step: 0.1
            decimals: 3
            enabled: Boolean(page.value("useAdaptiveSpacingRatio"))
        }

        EoNumber {
            sid: "spacingRatioSparseThreshold"
            music: "c''2 c''4 c''8 c''8"
            systemWidth: 24
            musicStyle: ({ useAdaptiveSpacingRatio: true })
            title: qsTrc("notation/engravingoptions", "Sparse up to this many notes per staff space")
            hint: qsTrc("notation/engravingoptions",
                        "0.1 is one note every ten staff spaces. In between, the ratio changes gradually.")
            min: 0.01
            max: 0.3
            step: 0.01
            enabled: Boolean(page.value("useAdaptiveSpacingRatio"))
        }

        EoToggle {
            sid: "keepEqualDurationSpacing"
            music: "<< { c''4. d''8 c''4. d''8 } \\\\ { e'4 f'4 e'4 f'4 } >>"
            title: qsTrc("notation/engravingoptions", "Same note value, same width")
            hint: qsTrc("notation/engravingoptions",
                        "Everywhere in a system, also when another voice moves in a different rhythm.")
        }

        EoToggle {
            sid: "crossStaffBeamSpacingOffset"
            music: "\\staves 2 c''8[ \\crossStaff down e'8 \\crossStaff off c''8 \\crossStaff down e'8]"
            title: qsTrc("notation/engravingoptions", "Shift notes under a cross-staff beam by a notehead")
            hint: qsTrc("notation/engravingoptions",
                        "Widens the step from stem-up to stem-down and narrows the way back, so that the stems look " +
                        "even.")
            enabled: !Boolean(page.value("crossStaffBeamEvenStems"))
        }

        EoToggle {
            sid: "crossStaffBeamEvenStems"
            music: "\\staves 2 << { \\staff 2 c'16[ \\crossStaff up g'16 \\crossStaff off c'16 \\crossStaff up g'16] } " +
                   "\\\\ { \\staff 2 g16 r8. } >>"
            title: qsTrc("notation/engravingoptions", "Equal distances between the stems of a cross-staff beam")
            hint: qsTrc("notation/engravingoptions",
                        "Whatever the other voices do. Only an accidental or a clef in between widens its own gap.")
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Start of the system")

        EoNumber {
            sid: "systemHeaderDistance"
            music: "c''4 d''4"
            title: qsTrc("notation/engravingoptions", "Clef or key signature to first note")
            hint: qsTrc("notation/engravingoptions",
                        "An accidental before the note takes its room from this distance.")
            step: 0.1
        }

        EoNumber {
            sid: "systemHeaderTimeSigDistance"
            music: "\\time 2/4 c''4 d''4"
            title: qsTrc("notation/engravingoptions", "Time signature to first note")
            hint: qsTrc("notation/engravingoptions",
                        "An accidental before the note takes its room from this distance.")
            step: 0.1
        }

        EoNumber {
            sid: "systemHeaderMinStartOfSystemDistance"
            music: "c''1 \\break c''4 d''4 e''4 f''4"
            systemWidth: 16
            musicStyle: ({ genClef: false })
            title: qsTrc("notation/engravingoptions", "Start of the staff to first note")
            hint: qsTrc("notation/engravingoptions", "For systems which begin without clef and key signature.")
            step: 0.05
        }

        EoNumber {
            sid: "systemHeaderMinClearDistance"
            music: "\\key 3 <ceses'' eses''>4 d''4"
            title: qsTrc("notation/engravingoptions", "Least gap after the clef, key or time signature")
            hint: qsTrc("notation/engravingoptions",
                        "Kept free before the first accidental or a start-repeat barline.")
            max: 5
        }

        EoNumber {
            sid: "headerToLineStartDistance"
            music: "c''2~ | \\break c''2"
            systemWidth: 16
            title: qsTrc("notation/engravingoptions", "Clef or signatures to a continued tie or line")
            hint: qsTrc("notation/engravingoptions",
                        "Where a tie, slur or line begins which comes from the system before.")
            step: 0.1
        }

        EoNumber {
            sid: "barlineToLineStartDistance"
            music: "c''2~ | \\volta \"1.\" 1 c''2 \\bar \":|.\" \\volta \"2.\" 1 c''2 \\partialTie"
            title: qsTrc("notation/engravingoptions", "Barline to a tie or line which begins there")
            hint: qsTrc("notation/engravingoptions", "As the tie into a second ending or after a repeat barline.")
            step: 0.1
        }

        EoNumber {
            sid: "clefLeftMargin"
            music: "c''4 d''4"
            title: qsTrc("notation/engravingoptions", "Start of the staff to clef")
            hint: qsTrc("notation/engravingoptions", "Also the gap before a clef which follows a barline.")
            step: 0.1
        }

        EoNumber {
            sid: "keysigLeftMargin"
            music: "c''4 | \\key 2 d''4"
            title: qsTrc("notation/engravingoptions", "Barline to key signature")
            hint: qsTrc("notation/engravingoptions", "At a change of key and at a courtesy key signature.")
            step: 0.1
        }

        EoNumber {
            sid: "timesigLeftMargin"
            music: "c''4 | \\time 3/4 d''4"
            title: qsTrc("notation/engravingoptions", "Barline to time signature")
            hint: qsTrc("notation/engravingoptions", "At a change of time and at a courtesy time signature.")
            step: 0.1
        }

        EoNumber {
            sid: "clefKeyRightMargin"
            music: "c''8 \\clef bass e8 d8 c8"
            title: qsTrc("notation/engravingoptions", "Clef change to note")
            hint: qsTrc("notation/engravingoptions",
                        "At the start of a system the larger ‘Clef or key signature to first note’ counts instead.")
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "End of the system")

        EoNumber {
            sid: "lineEndToBarlineDistance"
            music: "c''2 \\startOttava 8va c''2 | \\break c''2 \\stopOttava c''2"
            systemWidth: 16
            title: qsTrc("notation/engravingoptions", "Line which goes on in the next system to barline")
            hint: qsTrc("notation/engravingoptions",
                        "A tie, slur or other line stops this far before the last barline.")
            step: 0.1
        }

        EoNumber {
            sid: "systemTrailerRightMargin"
            music: "c''2 | \\break \\key 2 d''2"
            systemWidth: 16
            title: qsTrc("notation/engravingoptions", "Courtesy signature to end of the staff")
            hint: qsTrc("notation/engravingoptions", "At the end of a system.")
            step: 0.1
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Least gap between two neighbours")
        hint: qsTrc("notation/engravingoptions",
                    "Rows: what stands on the left. Columns: what follows on the right. In staff spaces; between " +
                    "small notes and in a squeezed system it shrinks in proportion.")

        EoGrid {
            hint: qsTrc("notation/engravingoptions",
                        "The ‘Accidental’ column also applies to a fingering which stands before its note.")
            cornerTitle: qsTrc("notation/engravingoptions", "From ↓ to →")
            rowTitles: [
                qsTrc("notation/engravingoptions", "Note"),
                qsTrc("notation/engravingoptions", "Flag"),
                qsTrc("notation/engravingoptions", "Dot", "augmentation dot"),
                qsTrc("notation/engravingoptions", "Rest"),
                qsTrc("notation/engravingoptions", "Stem"),
                qsTrc("notation/engravingoptions", "Clef"),
                qsTrc("notation/engravingoptions", "Barline"),
                qsTrc("notation/engravingoptions", "Key signature"),
                qsTrc("notation/engravingoptions", "Time signature")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Note"),
                qsTrc("notation/engravingoptions", "Accidental"),
                qsTrc("notation/engravingoptions", "Rest"),
                qsTrc("notation/engravingoptions", "Stem"),
                qsTrc("notation/engravingoptions", "Clef"),
                qsTrc("notation/engravingoptions", "Key signature"),
                qsTrc("notation/engravingoptions", "Time signature"),
                qsTrc("notation/engravingoptions", "Barline"),
                qsTrc("notation/engravingoptions", "Arpeggio")
            ]
            compact: true

            EoGap {
            }

            EoNumber {
                sid: "noteAccidentalDistance"
                music: "\\stemDown c''16 cis''16"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Note to accidental")
                hint: qsTrc("notation/engravingoptions",
                            "If the distance of an accidental to its own note is set larger, that one counts.")
                max: 5
            }

            EoNumber {
                sid: "noteRestDistance"
                music: "\\stemDown c''16 r16"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Note to rest")
                hint: qsTrc("notation/engravingoptions", "Also from rest to note and from rest to rest.")
                max: 5
            }

            EoGap {
            }

            EoNumber {
                sid: "noteClefDistance"
                music: "\\stemDown c''16 \\clef bass e16"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Note to clef")
                hint: qsTrc("notation/engravingoptions", "Also used from a rest to a clef.")
                max: 5
            }

            EoNumber {
                sid: "noteKeyDistance"
                music: "\\key 2 a'4 | \\key 0 c''16 c''16 \\bar \":|.\" c''4"
                musicStyle: ({ useParensRepeatCourtesies: false, showCourtesiesAfterCancellingRepeats: false })
                title: qsTrc("notation/engravingoptions", "Note to key signature")
                hint: qsTrc("notation/engravingoptions",
                            "Where no barline stands between them, as before a repeat barline.")
                max: 5
            }

            EoNumber {
                sid: "noteTimesigDistance"
                music: "\\time 3/4 c''2. | \\time 1/4 c''16[ c''16 c''16 c''16] \\bar \":|.\" c''4"
                musicStyle: ({ useParensRepeatCourtesies: false, showCourtesiesAfterCancellingRepeats: false })
                title: qsTrc("notation/engravingoptions", "Note to time signature")
                hint: qsTrc("notation/engravingoptions",
                            "Where no barline stands between them, as before a repeat barline.")
                max: 5
            }

            EoNumber {
                sid: "noteBarDistance"
                music: "\\stemDown c''16 | c''4"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("EditStyleBase", "Note to barline:")
                hint: qsTrc("notation/engravingoptions", "Room after the last note of a measure.")
                step: 0.1
            }

            EoNumber {
                sid: "noteArpeggioDistance"
                music: "\\stemDown c''16 <c'' e''>16 \\arpeggio"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Note to arpeggio")
                max: 5
            }

            EoNumber {
                sid: "flagNoteDistance"
                music: "\\stemUp \\noBeam g'8 c''16"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Flag to note")
                hint: qsTrc("notation/engravingoptions", "Also used from a flag to a rest.")
                max: 5
            }

            EoNumber {
                sid: "flagAccidentalDistance"
                music: "\\stemUp \\noBeam g'8 cis''16"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Flag to accidental")
                max: 5
            }

            EoGap {
            }

            EoGap {
            }

            EoNumber {
                sid: "flagClefDistance"
                music: "\\stemUp \\noBeam g'8 \\clef bass e16"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Flag to clef")
                max: 5
            }

            EoNumber {
                sid: "flagKeyDistance"
                music: "\\key 2 a'4 | \\key 0 \\stemUp \\noBeam g'8 \\bar \":|.\" c''4"
                musicStyle: ({ useParensRepeatCourtesies: false, showCourtesiesAfterCancellingRepeats: false })
                title: qsTrc("notation/engravingoptions", "Flag to key signature")
                max: 5
            }

            EoNumber {
                sid: "flagTimesigDistance"
                music: "\\time 3/4 c''2. | \\time 1/4 \\stemUp \\noBeam g'8 \\bar \":|.\" c''4"
                musicStyle: ({ useParensRepeatCourtesies: false, showCourtesiesAfterCancellingRepeats: false })
                title: qsTrc("notation/engravingoptions", "Flag to time signature")
                max: 5
            }

            EoNumber {
                sid: "flagBarlineDistance"
                music: "\\stemUp \\noBeam g'8 | c''4"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Flag to barline")
                max: 5
            }

            EoNumber {
                sid: "flagArpeggioDistance"
                music: "\\stemUp \\noBeam g'8 <c'' e''>16 \\arpeggio"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Flag to arpeggio")
                max: 5
            }

            EoGap {
            }

            EoNumber {
                sid: "dotAccidentalDistance"
                music: "c''8. cis''16"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Augmentation dot to accidental")
                max: 5
            }

            EoGap {
            }

            EoGap {
            }

            EoNumber {
                sid: "dotClefDistance"
                music: "c''8. \\clef bass e16"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Augmentation dot to clef")
                max: 5
            }

            EoNumber {
                sid: "dotKeyDistance"
                music: "\\key 2 a'4 | \\key 0 c''8. \\bar \":|.\" c''4"
                musicStyle: ({ useParensRepeatCourtesies: false, showCourtesiesAfterCancellingRepeats: false })
                title: qsTrc("notation/engravingoptions", "Augmentation dot to key signature")
                max: 5
            }

            EoNumber {
                sid: "dotTimesigDistance"
                music: "\\time 3/4 c''2. | \\time 1/4 c''8. \\bar \":|.\" c''4"
                musicStyle: ({ useParensRepeatCourtesies: false, showCourtesiesAfterCancellingRepeats: false })
                title: qsTrc("notation/engravingoptions", "Augmentation dot to time signature")
                max: 5
            }

            EoNumber {
                sid: "dotBarlineDistance"
                music: "c''8. | c''4"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Augmentation dot to barline")
                max: 5
            }

            EoNumber {
                sid: "dotArpeggioDistance"
                music: "c''8. <c'' e''>16 \\arpeggio"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Augmentation dot to arpeggio")
                max: 5
            }

            EoGap {
            }

            EoNumber {
                sid: "restAccidentalDistance"
                music: "r16 cis''16"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Rest to accidental")
                max: 5
            }

            EoGap {
            }

            EoGap {
            }

            EoGap {
            }

            EoNumber {
                sid: "restKeyDistance"
                music: "\\key 2 a'4 | \\key 0 r8 \\bar \":|.\" c''4"
                musicStyle: ({ useParensRepeatCourtesies: false, showCourtesiesAfterCancellingRepeats: false })
                title: qsTrc("notation/engravingoptions", "Rest to key signature")
                max: 5
            }

            EoNumber {
                sid: "restTimesigDistance"
                music: "\\time 3/4 c''2. | \\time 1/4 r8 \\bar \":|.\" c''4"
                musicStyle: ({ useParensRepeatCourtesies: false, showCourtesiesAfterCancellingRepeats: false })
                title: qsTrc("notation/engravingoptions", "Rest to time signature")
                max: 5
            }

            EoNumber {
                sid: "restBarlineDistance"
                music: "r16 | c''4"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Rest to barline")
                max: 5
            }

            EoGap {
            }

            EoGap {
            }

            EoNumber {
                sid: "stemAccidentalDistance"
                music: "\\stemUp a'16[ cis''16]"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Stem to accidental")
                max: 5
            }

            EoGap {
            }

            EoNumber {
                sid: "stemStemDistance"
                music: "\\stemUp e'4 \\stemDown f''4 \\stemUp e'4 \\stemDown f''4"
                musicStyle: ({ spacingQuarterNoteSpace: 1.0 })
                title: qsTrc("notation/engravingoptions", "Stem to stem")
                hint: qsTrc("notation/engravingoptions", "Mostly seen under cross-staff beams.")
                max: 5
            }

            EoGap {
            }

            EoGap {
            }

            EoGap {
            }

            EoGap {
            }

            EoGap {
            }

            EoGap {
            }

            EoNumber {
                sid: "clefAccidentalDistance"
                music: "c''16 \\clef bass fis16"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Clef to accidental")
                max: 5
            }

            EoGap {
            }

            EoNumber {
                sid: "clefStemDistance"
                music: "c''16 \\clef bass \\stemDown g16"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Clef to stem")
                max: 5
            }

            EoNumber {
                sid: "clefClefDistance"
                music: "\\clef bass e2 | \\clef treble c''2 \\jump \"D.C.\" | c''2"
                musicStyle: ({
                    useParensOtherJumpCourtesies: false,
                    useParensOtherJumpCourtesiesAfterCancelling: false,
                    clefBarlineDistance: 0.0,
                    clefLeftMargin: 0.0
                })
                title: qsTrc("notation/engravingoptions", "Clef to clef")
                max: 5
            }

            EoNumber {
                sid: "clefKeyDistance"
                music: "c''4 | \\clef bass \\key 2 e4"
                musicStyle: ({ clefBarlineDistance: 0.0, keysigLeftMargin: 0.0 })
                title: qsTrc("EditStyleBase", "Clef to key signature:")
                step: 0.01
            }

            EoNumber {
                sid: "clefTimesigDistance"
                music: "c''4 | \\clef bass \\time 3/4 e4"
                musicStyle: ({ clefBarlineDistance: 0.0, timesigLeftMargin: 0.0 })
                title: qsTrc("EditStyleBase", "Clef to time signature:")
                step: 0.01
            }

            EoNumber {
                sid: "clefBarlineDistance"
                music: "c''16 \\clef bass | e4"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("EditStyleBase", "Clef to barline:")
                hint: qsTrc("notation/engravingoptions", "At a clef change at the end of a measure.")
                step: 0.01
            }

            EoNumber {
                sid: "clefArpeggioDistance"
                music: "c''4 \\clef bass <e g>4 \\arpeggio"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Clef to arpeggio")
                max: 5
            }

            EoNumber {
                sid: "barNoteDistance"
                music: "c''16 | c''16"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("EditStyleBase", "Barline to note:")
                hint: qsTrc("notation/engravingoptions",
                            "Room before the first note of a measure. Also before a rest.")
                step: 0.1
            }

            EoNumber {
                sid: "barAccidentalDistance"
                music: "c''16 | cis''16"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Barline to accidental")
                hint: qsTrc("notation/engravingoptions", "Before the accidental of the first note of a measure.")
                step: 0.1
            }

            EoGap {
            }

            EoGap {
            }

            EoGap {
            }

            EoGap {
            }

            EoGap {
            }

            EoNumber {
                sid: "barBarlineDistance"
                music: "c''4 | \\small r32 | c''4"
                musicStyle: ({
                    minMeasureWidth: 0.5,
                    barNoteDistance: 0.0,
                    restBarlineDistance: 0.0,
                    spacingQuarterNoteSpace: 0.5
                })
                title: qsTrc("notation/engravingoptions", "Barline to barline")
                hint: qsTrc("notation/engravingoptions", "The inside of an empty measure.")
                max: 5
            }

            EoNumber {
                sid: "barArpeggioDistance"
                music: "c''16 | <c'' e''>16 \\arpeggio"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Barline to arpeggio")
                max: 5
            }

            EoNumber {
                sid: "keyNoteDistance"
                music: "c''16 | \\key 2 e''16"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Key signature to note")
                hint: qsTrc("notation/engravingoptions",
                            "Also before a rest. At the start of a system the larger ‘Clef or key signature to " +
                            "first note’ counts.")
                max: 5
            }

            EoNumber {
                sid: "keyNoteAccidentalDistance"
                music: "c''16 | \\key 2 bes'16"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Key signature to accidental")
                hint: qsTrc("notation/engravingoptions",
                            "Before the accidental of the first note after a key signature.")
                max: 5
            }

            EoGap {
            }

            EoGap {
            }

            EoNumber {
                sid: "keyClefDistance"
                music: "c''4 \\bar \":|.\" \\key 2 \\clef bass e4"
                musicStyle: ({ placeClefsBeforeRepeats: false })
                title: qsTrc("notation/engravingoptions", "Key signature to clef")
                max: 5
            }

            EoNumber {
                sid: "keyKeyDistance"
                music: "\\key 2 a'2 | \\key 0 c''2 \\jump \"D.C.\" | c''2"
                musicStyle: ({
                    useParensOtherJumpCourtesies: false,
                    useParensOtherJumpCourtesiesAfterCancelling: false,
                    keyBarlineDistance: 0.0,
                    keysigLeftMargin: 0.0
                })
                title: qsTrc("notation/engravingoptions", "Key signature to key signature")
                max: 5
            }

            EoNumber {
                sid: "keyTimesigDistance"
                music: "c''4 | \\key 2 \\time 3/4 c''4"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("EditStyleBase", "Key signature to time signature:")
                hint: qsTrc("notation/engravingoptions", "Also used from a time signature to a key signature.")
                step: 0.01
            }

            EoNumber {
                sid: "keyBarlineDistance"
                music: "\\key 2 a'2 | \\key 0 c''2 \\bar \":|.\" c''2"
                musicStyle: ({ useParensRepeatCourtesies: false, showCourtesiesAfterCancellingRepeats: false })
                title: qsTrc("EditStyleBase", "Key signature to barline:")
                hint: qsTrc("notation/engravingoptions",
                            "At a start-repeat barline after a change of key, or an end-repeat barline after a " +
                            "courtesy key signature.")
                step: 0.01
            }

            EoNumber {
                sid: "keyArpeggioDistance"
                music: "c''16 | \\key 2 <c'' e''>16 \\arpeggio"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Key signature to arpeggio")
                max: 5
            }

            EoNumber {
                sid: "timesigNoteDistance"
                music: "c''16 | \\time 3/4 c''16"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Time signature to note")
                hint: qsTrc("notation/engravingoptions",
                            "Also before a rest. At the start of a system the larger ‘Time signature to first note’ " +
                            "counts.")
                max: 5
            }

            EoNumber {
                sid: "timesigAccidentalDistance"
                music: "c''16 | \\time 3/4 cis''16"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Time signature to accidental")
                max: 5
            }

            EoGap {
            }

            EoGap {
            }

            EoNumber {
                sid: "timesigClefDistance"
                music: "c''4 \\bar \":|.\" \\time 3/4 \\clef bass e2."
                musicStyle: ({ placeClefsBeforeRepeats: false })
                title: qsTrc("notation/engravingoptions", "Time signature to clef")
                max: 5
            }

            EoGap {
            }

            EoNumber {
                sid: "timesigTimesigDistance"
                music: "\\time 3/4 c''2. | \\time 2/4 c''2 \\jump \"D.C.\" | c''2"
                musicStyle: ({
                    useParensOtherJumpCourtesies: false,
                    useParensOtherJumpCourtesiesAfterCancelling: false,
                    timesigBarlineDistance: 0.0,
                    timesigLeftMargin: 0.0
                })
                title: qsTrc("notation/engravingoptions", "Time signature to time signature")
                max: 5
            }

            EoNumber {
                sid: "timesigBarlineDistance"
                music: "\\time 3/4 c''2. | \\time 2/4 c''2 \\bar \":|.\" c''2"
                musicStyle: ({ useParensRepeatCourtesies: false, showCourtesiesAfterCancellingRepeats: false })
                title: qsTrc("EditStyleBase", "Time signature to barline:")
                hint: qsTrc("notation/engravingoptions",
                            "At a start-repeat barline after a change of time, or an end-repeat barline after a " +
                            "courtesy time signature.")
                step: 0.1
            }

            EoNumber {
                sid: "timesigArpeggioDistance"
                music: "c''16 | \\time 3/4 <c'' e''>16 \\arpeggio"
                musicStyle: ({ spacingDensity: 1.0 })
                title: qsTrc("notation/engravingoptions", "Time signature to arpeggio")
                max: 5
            }
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "When neighbours may come closer")

        EoNumber {
            sid: "spacingDefaultPadding"
            music: "\\stemDown e'4 \\stemUp f''4 \\stemDown e'4 \\stemUp f''4"
            musicStyle: ({ spacingQuarterNoteSpace: 1.0 })
            title: qsTrc("notation/engravingoptions", "Gap where the table has no value")
            hint: qsTrc("notation/engravingoptions", "Also between notes of different voices.")
            max: 2
        }

        EoNumber {
            sid: "spacingAbsoluteMinPadding"
            music: "a'16 r16 a'16 r16"
            musicStyle: ({ noteRestDistance: 0.0, spacingDensity: 1.0 })
            title: qsTrc("notation/engravingoptions", "Never closer than this")
            hint: qsTrc("notation/engravingoptions", "Whatever the other values say.")
            max: 2
        }

        EoNumber {
            sid: "kerningVerticalClearance"
            music: "\\stemUp \\noBeam g'8 \\stemDown f'16 \\stemUp \\noBeam g'8 \\stemDown f'16"
            musicStyle: ({ spacingDensity: 3.0 })
            title: qsTrc("notation/engravingoptions", "Vertical gap at which neighbours may overlap sideways")
            hint: qsTrc("notation/engravingoptions",
                        "A low note may slide under the flag of a high one if this much stays free between them.")
            max: 2
        }

        EoNumber {
            sid: "kerningVerticalClearanceAccidental"
            music: "\\stemUp c''16 \\stemDown ees'16 \\stemUp c''16 \\stemDown ees'16"
            title: qsTrc("notation/engravingoptions", "The same for an accidental")
            hint: qsTrc("notation/engravingoptions",
                        "It may slide above or below the note before it if this much stays free.")
            max: 2
        }

        EoNumber {
            sid: "kerningVerticalClearanceParenthesis"
            music: "\\stemUp c''16 \\parenthesize \\stemDown a'16 \\stemUp c''16 \\parenthesize \\stemDown a'16"
            musicStyle: ({ spacingDensity: 2.0 })
            title: qsTrc("notation/engravingoptions", "The same for a parenthesis")
            hint: qsTrc("notation/engravingoptions",
                        "It may slide above or below its neighbour if this much stays free.")
            max: 2
        }
    }
}
