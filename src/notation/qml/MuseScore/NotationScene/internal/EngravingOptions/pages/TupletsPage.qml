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

    code: "tuplets"
    legacyCodes: ["tuplets"]
    title: qsTrc("EditStyleBase", "Tuplets")
    group: qsTrc("notation/engravingoptions", "Notes and rests")

    EoSection {
        title: qsTrc("notation/engravingoptions", "Number")
        music: "\\tuplet 3/2 { c''4 d'' e'' }"

        EoChoice {
            sid: "tupletDirection"
            title: qsTrc("EditStyleBase", "Direction:")
            hint: qsTrc("notation/engravingoptions",
                        "Which side of the notes the number and bracket are on. Automatic: the stem side.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Auto") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Up") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Down") }
            ]
        }

        EoChoice {
            sid: "tupletNumberType"
            title: qsTrc("EditStyleBase", "Number type:")
            hint: qsTrc("notation/engravingoptions", "3, 3:2, or nothing.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Number") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Ratio") },
                { value: 2, title: qsTrc("notation/editstyle", "None", "no tuplet number type") }
            ]
        }

        EoToggle {
            sid: "tupletUseSymbols"
            musicStyle: ({ tupletNumberType: 0 })
            title: qsTrc("notation/engravingoptions", "Numbers from the music font")
            hint: qsTrc("notation/engravingoptions", "Off: the font of the tuplet text style.")
            enabled: page.value("tupletNumberType") !== 2
        }

        EoChoice {
            sid: "tupletNumberRythmicCenter"
            music: "\\tuplet 5/4 { c''16 d''8 e''8 }"
            musicStyle: ({ tupletNumberType: 0 })
            title: qsTrc("notation/editstyle/tupletCentering", "Number alignment")
            hint: qsTrc("notation/engravingoptions",
                        "In the middle of the bracket, or at the middle beat of the tuplet. They differ when the " +
                        "notes have different lengths.")
            presentation: "tiles"
            choices: [
                { value: false, title: qsTrc("notation/engravingoptions", "Graphical center") },
                { value: true, title: qsTrc("notation/engravingoptions", "Rhythmic center") }
            ]
            enabled: page.value("tupletNumberType") !== 2
        }

        EoNumber {
            sid: "tupletNumberRhythmicCenterStemShift"
            music: "\\stemUp \\tuplet 3/2 { c''4 d''4 e''8[ f''8] }"
            musicStyle: ({ tupletNumberType: 0, tupletNumberRythmicCenter: true, tupletDirection: 1 })
            title: qsTrc("notation/engravingoptions", "At a note: shift towards the stem")
            hint: qsTrc("notation/engravingoptions",
                        "In notehead widths: 0.5 stands right over the stem. Only at the rhythmic center.")
            min: -1
            max: 1
            enabled: page.value("tupletNumberType") !== 2 && Boolean(page.value("tupletNumberRythmicCenter"))
        }

        EoNumber {
            sid: "tupletMinDistance"
            title: qsTrc("notation/engravingoptions", "Least gap to notes and signs")
            hint: qsTrc("notation/engravingoptions",
                        "Vertical; to stems, beams, articulations and slurs too. Counts more than the vertical " +
                        "distances below.")
        }

        EoLink {
            title: qsTrc("notation/engravingoptions", "Edit tuplet text style")
            target: "tuplet"
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Bracket", "tuplet bracket")
        music: "\\tuplet 3/2 { c''4 d'' e'' }"

        EoChoice {
            sid: "tupletBracketType"
            music: "\\tuplet 3/2 { c''8[ d'' e''] }"
            title: qsTrc("EditStyleBase", "Bracket type:", "Bracket type for tuplets")
            hint: qsTrc("notation/engravingoptions", "Automatic: no bracket where a beam already shows the tuplet.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Automatic") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Bracket", "tuplet bracket") },
                { value: 2, title: qsTrc("notation/editstyle", "None", "no tuplet bracket type") }
            ]
        }

        EoNumber {
            sid: "tupletBracketWidth"
            musicStyle: ({ tupletBracketType: 1 })
            title: qsTrc("EditStyleBase", "Bracket thickness:", "Tuplet bracket")
            min: 0.05
            max: 1
            enabled: page.value("tupletBracketType") !== 2
        }

        EoNumber {
            sid: "tupletBracketHookHeight"
            musicStyle: ({ tupletBracketType: 1 })
            title: qsTrc("notation/engravingoptions", "Height of the end hooks")
            hint: qsTrc("notation/engravingoptions", "Also moves a number without bracket away by as much.")
            min: 0.05
            max: 10
            showsDimension: false
        }

        EoNumber {
            sid: "tupletBracketNumberGap"
            musicStyle: ({ tupletBracketType: 1, tupletNumberType: 0, tupletBracketWidth: 0.25 })
            title: qsTrc("notation/engravingoptions", "Gap beside the number")
            hint: qsTrc("notation/engravingoptions", "Where the bracket is broken for it.")
            max: 2
            enabled: page.value("tupletBracketType") !== 2 && page.value("tupletNumberType") !== 2
        }

        EoNumber {
            sid: "tupletBracketMinArmLengthRatio"
            music: "\\tuplet 3/2 { c''64 d''64 e''64 }"
            musicStyle: ({ tupletNumberType: 1, tupletBracketType: 1, tupletBracketHookHeight: 1.5 })
            title: qsTrc("notation/engravingoptions", "Shortest line beside the number")
            hint: qsTrc("notation/engravingoptions",
                        "In hook heights. The bracket gets wider if the notes are too close.")
            max: 3
            enabled: page.value("tupletBracketType") !== 2
        }

        EoToggle {
            sid: "tupletBracketOnNoteheadSide"
            music: "\\stemUp \\tuplet 3/2 { c''8[ d''8 e''8] }"
            musicStyle: ({ tupletBracketType: 0, tupletDirection: 2 })
            title: qsTrc("notation/engravingoptions", "Bracket beamed tuplets on the notehead side")
            hint: qsTrc("notation/engravingoptions", "For beamed tuplets with bracket type Automatic.")
            enabled: page.value("tupletBracketType") === 0
        }

        EoToggle {
            sid: "tupletBracketOmitOnBeamSubgroup"
            music: "c''8[ d''8 \\tuplet 3/2 { e''16 f''16 g''16] }"
            musicStyle: ({ tupletBracketType: 0 })
            title: qsTrc("notation/engravingoptions", "No bracket if the beams mark the tuplet")
            hint: qsTrc("notation/engravingoptions",
                        "For a tuplet inside a longer beam, with bracket type Automatic.")
            enabled: page.value("tupletBracketType") === 0
        }

        EoToggle {
            sid: "tupletExtendToEndOfDuration"
            music: "\\tuplet 3/2 { c''4 d''2 } \\tuplet 3/2 { c''4 d''2 }"
            musicStyle: ({ tupletBracketType: 1 })
            title: qsTrc("notation/engravingoptions", "Bracket covers the whole last note")
            hint: qsTrc("notation/engravingoptions", "Off: it ends at the last note.")
            enabled: page.value("tupletBracketType") !== 2
        }

        EoNumber {
            sid: "tupletExtendToEndOfDurationPadding"
            music: "\\tuplet 3/2 { c''4 d''2 } \\tuplet 3/2 { c''4 d''2 }"
            musicStyle: ({ tupletBracketType: 1, tupletExtendToEndOfDuration: true })
            title: qsTrc("notation/engravingoptions", "Its gap before the next note or bracket")
            hint: qsTrc("notation/engravingoptions", "Only while the bracket covers the whole last note.")
            max: 3
            enabled: page.value("tupletBracketType") !== 2 && Boolean(page.value("tupletExtendToEndOfDuration"))
        }

        EoToggle {
            sid: "tupletBracketFixedSlant"
            music: "\\tuplet 3/2 { c'4 g' e'' }"
            musicStyle: ({ tupletBracketType: 1 })
            title: qsTrc("notation/engravingoptions", "Bracket follows the beam or stems")
            hint: qsTrc("notation/engravingoptions", "However steep; the maximum slope does not count.")
            enabled: page.value("tupletBracketType") !== 2
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Vertical distance from the notes")

        EoNumber {
            sid: "tupletMaxSlope"
            music: "\\stemUp \\tuplet 3/2 { f'16 \\noBeam d''16 \\noBeam b''16 \\noBeam }"
            musicStyle: ({ tupletBracketType: 1, tupletBracketFixedSlant: false })
            title: qsTrc("notation/engravingoptions", "Steepest bracket")
            hint: qsTrc("notation/engravingoptions", "0.5 rises one staff space in two.")
            max: 1
            enabled: page.value("tupletBracketType") !== 2 && !Boolean(page.value("tupletBracketFixedSlant"))
        }

        EoNumber {
            sid: "tupletVStemDistance"
            music: "\\tuplet 3/2 { c''4 d''4 e''4 }"
            title: qsTrc("notation/engravingoptions", "Bracket to stem")
            hint: qsTrc("notation/engravingoptions", "From the end of the hook to the tip of the stem.")
            min: -5
            max: 5
        }

        EoNumber {
            sid: "tupletVHeadDistance"
            music: "\\stemDown \\tuplet 3/2 { c''4 d'' e'' }"
            musicStyle: ({ tupletDirection: 1 })
            title: qsTrc("notation/engravingoptions", "Bracket to notehead")
            hint: qsTrc("notation/engravingoptions", "From the end of the hook to the notehead.")
            min: -5
            max: 5
        }

        EoToggle {
            sid: "tupletOutOfStaff"
            music: "\\tuplet 3/2 { c'''4 d''' e''' }"
            title: qsTrc("notation/engravingoptions", "Keep the bracket out of the staff")
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Horizontal distance from the notes")
        music: "\\stemDown \\tuplet 3/2 { c'4 d' e' }"

        EoGrid {
            hint: qsTrc("notation/engravingoptions",
                        "How far the bracket reaches beyond the first and the last note: measured from the stem " +
                        "where the bracket is on the stem side, from the outer edge of the notehead where it is on " +
                        "the notehead side. Negative values pull the end inwards.")
            rowTitles: [
                qsTrc("notation/engravingoptions", "Before the first note"),
                qsTrc("notation/engravingoptions", "After the last note")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "From the stem"),
                qsTrc("notation/engravingoptions", "From the notehead")
            ]

            EoNumber {
                sid: "tupletStemLeftDistance"
                music: "\\stemDown \\tuplet 3/2 { c''4 d'' e'' }"
                min: -5
                max: 5
            }

            EoNumber {
                sid: "tupletNoteLeftDistance"
                music: "\\stemDown \\tuplet 3/2 { c'4 d' e' }"
                musicStyle: ({ tupletDirection: 1 })
                min: -5
                max: 5
            }

            EoNumber {
                sid: "tupletStemRightDistance"
                music: "\\stemUp \\tuplet 3/2 { e'4 g' c'' }"
                min: -5
                max: 5
            }

            EoNumber {
                sid: "tupletNoteRightDistance"
                music: "\\stemDown \\tuplet 3/2 { c'4 d' e' }"
                musicStyle: ({ tupletDirection: 1 })
                min: -5
                max: 5
            }
        }
    }
}
