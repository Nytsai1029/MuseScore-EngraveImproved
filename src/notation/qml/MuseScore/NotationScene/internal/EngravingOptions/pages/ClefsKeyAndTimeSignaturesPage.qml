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

    code: "clefs-key-and-time-signatures"
    legacyCodes: ["clefs-key-and-time-signatures"]
    title: qsTrc("EditStyleBase", "Clefs, key & time signatures")
    group: qsTrc("notation/engravingoptions", "Signs")

    EoSection {
        title: qsTrc("notation/engravingoptions", "Clefs")

        EoToggle {
            sid: "genClef"
            music: "c''1 \\break c''1"
            systemWidth: 16
            title: qsTrc("notation/engravingoptions", "Clef at the start of every system")
            hint: qsTrc("notation/engravingoptions",
                        "Off: only where it first appears or changes, as in jazz and studio parts.")
        }

        EoToggle {
            sid: "hideTabClefAfterFirst"
            music: "\\tab c'1 \\break c'1"
            systemWidth: 16
            title: qsTrc("notation/engravingoptions", "Tablature clef only on the first system")
            hint: qsTrc("notation/engravingoptions", "Tablature follows this switch alone.")
        }

        EoToggle {
            sid: "genCourtesyClef"
            music: "c''1 \\break \\clef bass c1"
            systemWidth: 16
            title: qsTrc("notation/engravingoptions", "Announce a clef change at the end of the system")
            hint: qsTrc("notation/engravingoptions",
                        "A small clef after which the next system begins with the new one. Off: also none at " +
                        "repeats and jumps.")
        }

        EoChoice {
            sid: "placeClefsBeforeRepeats"
            music: "c''1 \\bar \":|.\" \\clef bass c1"
            title: qsTrc("notation/engravingoptions", "Clef change at an end repeat")
            hint: qsTrc("notation/engravingoptions", "Where the clef changes exactly at an end-repeat barline.")
            choices: [
                { value: true, title: qsTrc("notation/engravingoptions", "Before the repeat barline") },
                { value: false, title: qsTrc("notation/engravingoptions", "After the repeat barline") }
            ]
        }

        EoChoice {
            sid: "tabClef"
            music: "\\tab c'1"
            title: qsTrc("notation/editstyle/timesignatures", "Default TAB clef")
            hint: qsTrc("notation/engravingoptions", "For new tablature staves.")
            presentation: "tiles"
            choices: [
                { value: 31, title: qsTrc("notation/engravingoptions", "Standard TAB clef") },
                { value: 33, title: qsTrc("notation/engravingoptions", "Serif TAB clef") }
            ]
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Key signatures")

        EoToggle {
            sid: "genKeysig"
            music: "\\key 3 a'1 \\break a'1"
            systemWidth: 18
            title: qsTrc("notation/engravingoptions", "Key signature at the start of every system")
            hint: qsTrc("notation/engravingoptions", "Off: only where it first appears or changes.")
        }

        EoToggle {
            sid: "genCourtesyKeysig"
            music: "c''1 \\break \\key 3 a'1"
            systemWidth: 18
            title: qsTrc("notation/engravingoptions", "Announce a key change at the end of the system")
            hint: qsTrc("notation/engravingoptions", "Off: also none at repeats and jumps.")
        }

        EoChoice {
            sid: "keySigCourtesyBarlineMode"
            music: "c''4 | \\key 1 g'4 \\break \\key 3 a'2"
            systemWidth: 24
            musicStyle: ({ genCourtesyKeysig: true })
            title: qsTrc("EditStyleBase", "Use double barlines before key signatures")
            hint: qsTrc("notation/engravingoptions", "Which barlines before a change of key become double.")
            presentation: "dropdown"
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Never") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Always") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Only before courtesy key signatures") }
            ]
        }

        EoChoice {
            sid: "keySigNaturals"
            music: "\\key 3 a'1 | \\key 1 b'1"
            title: qsTrc("notation/engravingoptions", "Naturals at a change of key")
            hint: qsTrc("notation/engravingoptions",
                        "Naturals which cancel the old key: none, before or after the new one.")
            presentation: "list"
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Only for a change to C major / A minor") },
                { value: 1, title: qsTrc("notation/engravingoptions",
                                         "Before the new key signature when it has fewer ♯ or ♭") },
                { value: 2, title: qsTrc("notation/engravingoptions",
                                         "After the new key signature when it has fewer ♯ or ♭; before it when " +
                                         "changing between ♯ and ♭") }
            ]
        }

        EoGrid {
            rowTitles: [
                qsTrc("notation/engravingoptions", "Distance between")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Sharps"),
                qsTrc("notation/engravingoptions", "Flats"),
                qsTrc("notation/engravingoptions", "Naturals")
            ]
            compact: true

            EoNumber {
                sid: "keysigSharpAccidentalDistance"
                music: "\\key 4 b'1"
                title: qsTrc("notation/editstyle/accidentals", "Distance between sharps:")
                hint: qsTrc("notation/engravingoptions", "Gap from one to the next; negative is tighter.")
                min: -10
                max: 10
                step: 0.1
                decimals: 3
            }

            EoNumber {
                sid: "keysigFlatAccidentalDistance"
                music: "\\key -4 c''1"
                title: qsTrc("notation/editstyle/accidentals", "Distance between flats:")
                hint: qsTrc("notation/engravingoptions", "Gap from one to the next; negative is tighter.")
                min: -10
                max: 10
                step: 0.1
                decimals: 3
            }

            EoNumber {
                sid: "keysigNaturalDistance"
                music: "\\key 4 b'1 | \\key 0 b'1"
                title: qsTrc("notation/editstyle/accidentals", "Distance between naturals:")
                hint: qsTrc("notation/engravingoptions", "Gap from one to the next.")
                min: -10
                max: 10
                step: 0.1
                decimals: 3
            }
        }

        EoNumber {
            sid: "keysigMixedAccidentalDistanceScale"
            music: "\\key 4 b'1 | \\key 1 b'1"
            musicStyle: ({ keySigNaturals: 1 })
            title: qsTrc("notation/engravingoptions", "Wider where naturals meet the new key")
            hint: qsTrc("notation/engravingoptions", "Multiplies the gap there; 1 leaves it as it is.")
            max: 5
            step: 0.1
        }

        EoToggle {
            sid: "keysigAccidentalsUseCutouts"
            music: "\\key 4 b'1"
            title: qsTrc("notation/engravingoptions", "Let the accidentals interlock")
            hint: qsTrc("notation/engravingoptions",
                        "Sharps and naturals fit into each other’s outline. Off: they stand side by side at full " +
                        "width.")
        }

        EoNumber {
            sid: "keysigAccidentalDistance"
            music: "\\key 4 b'1 | \\key 1 b'1"
            musicStyle: ({ keySigNaturals: 2 })
            title: qsTrc("notation/engravingoptions", "Natural after sharps or flats")
            hint: qsTrc("notation/engravingoptions",
                        "The gap before it. Also used for other signs in custom key signatures.")
            min: -10
            max: 10
            step: 0.1
            decimals: 3
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Time signatures")
        music: "\\time 3/4 c''2."

        EoToggle {
            sid: "genCourtesyTimesig"
            music: "\\time 4/4 c''1 \\break \\time 3/4 c''2."
            systemWidth: 16
            title: qsTrc("notation/engravingoptions", "Announce a time change at the end of the system")
            hint: qsTrc("notation/engravingoptions", "Off: also none at repeats and jumps.")
        }

        EoChoice {
            sid: "timeSigCourtesyBarlineMode"
            music: "\\time 2/4 c''2 | \\time 3/4 c''2. \\break \\time 2/4 c''2"
            systemWidth: 32
            musicStyle: ({ genCourtesyTimesig: true })
            title: qsTrc("EditStyleBase", "Use double barlines before time signatures")
            hint: qsTrc("notation/engravingoptions", "Which barlines before a change of time become double.")
            presentation: "dropdown"
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Never") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Always") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Only before courtesy time signatures") }
            ]
        }

        EoChoice {
            sid: "timeSigPlacement"
            music: "\\instruments 2 \\time 3/4 c''2. | c''2."
            title: qsTrc("notation/editstyle/timesignatures", "Position:")
            hint: qsTrc("notation/engravingoptions",
                        "Above or across: one large time signature for a group of staves. Choose the staves in the " +
                        "Layout panel.")
            presentation: "tiles"
            tileWidth: 180
            tileHeight: 124
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "On all staves") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Above the staves") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Across the staves") }
            ]
        }

        EoGrid {
            title: qsTrc("notation/engravingoptions", "Style and size")
            hint: qsTrc("notation/engravingoptions",
                        "Each position has its own settings; only the column of the chosen ‘Position’ shows in the " +
                        "score.")
            cornerTitle: qsTrc("notation/engravingoptions", "Position")
            rowTitles: [
                qsTrc("notation/engravingoptions", "Numeral style"),
                qsTrc("notation/engravingoptions", "Scale"),
                qsTrc("notation/engravingoptions", "Gap between the numbers"),
                qsTrc("notation/engravingoptions", "Vertical position")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "On all staves"),
                qsTrc("notation/engravingoptions", "Above the staves"),
                qsTrc("notation/engravingoptions", "Across the staves")
            ]

            EoChoice {
                sid: "timeSigNormalStyle"
                choices: [
                    { value: 0, title: qsTrc("notation/engravingoptions", "Standard") },
                    { value: 1, title: qsTrc("notation/engravingoptions", "Narrow") },
                    { value: 2, title: qsTrc("notation/engravingoptions", "Large sans-serif") }
                ]
            }

            EoChoice {
                sid: "timeSigAboveStyle"
                musicStyle: ({ timeSigPlacement: 1 })
                choices: [
                    { value: 0, title: qsTrc("notation/engravingoptions", "Standard") },
                    { value: 1, title: qsTrc("notation/engravingoptions", "Narrow") },
                    { value: 2, title: qsTrc("notation/engravingoptions", "Large sans-serif") }
                ]
            }

            EoChoice {
                sid: "timeSigAcrossStyle"
                music: "\\instruments 2 \\time 3/4 c''2."
                musicStyle: ({ timeSigPlacement: 2 })
                choices: [
                    { value: 0, title: qsTrc("notation/engravingoptions", "Standard") },
                    { value: 1, title: qsTrc("notation/engravingoptions", "Narrow") },
                    { value: 2, title: qsTrc("notation/engravingoptions", "Large sans-serif") }
                ]
            }

            EoScale {
                sid: "timeSigNormalScale"
                lockSid: "timeSigNormalScaleLock"
                hint: qsTrc("notation/engravingoptions", "Width and height, 1 is normal. The lock keeps them equal.")
            }

            EoScale {
                sid: "timeSigAboveScale"
                musicStyle: ({ timeSigPlacement: 1 })
                lockSid: "timeSigAboveScaleLock"
                hint: qsTrc("notation/engravingoptions", "Width and height, 1 is normal. The lock keeps them equal.")
            }

            EoScale {
                sid: "timeSigAcrossScale"
                music: "\\instruments 2 \\time 3/4 c''2."
                musicStyle: ({ timeSigPlacement: 2 })
                lockSid: "timeSigAcrossScaleLock"
                hint: qsTrc("notation/engravingoptions", "Width and height, 1 is normal. The lock keeps them equal.")
            }

            EoNumber {
                sid: "timeSigNormalNumDist"
                hint: qsTrc("notation/engravingoptions", "Extra gap between the two numbers.")
                min: -10
                max: 10
                step: 0.1
            }

            EoNumber {
                sid: "timeSigAboveNumDist"
                musicStyle: ({ timeSigPlacement: 1 })
                hint: qsTrc("notation/engravingoptions", "Extra gap between the two numbers.")
                min: -10
                max: 10
                step: 0.1
            }

            EoNumber {
                sid: "timeSigAcrossNumDist"
                music: "\\instruments 2 \\time 3/4 c''2."
                musicStyle: ({ timeSigPlacement: 2 })
                hint: qsTrc("notation/engravingoptions", "Extra gap between the two numbers.")
                min: -10
                max: 10
                step: 0.1
            }

            EoNumber {
                sid: "timeSigNormalY"
                hint: qsTrc("notation/engravingoptions", "Positive moves it down from the middle of the staff.")
                min: -20
                max: 20
                step: 0.25
            }

            EoNumber {
                sid: "timeSigAboveY"
                musicStyle: ({ timeSigPlacement: 1 })
                hint: qsTrc("notation/engravingoptions", "Negative moves it away from the staff; 0 touches it.")
                min: -20
                max: 20
                step: 0.25
            }

            EoNumber {
                sid: "timeSigAcrossY"
                music: "\\instruments 2 \\time 3/4 c''2."
                musicStyle: ({ timeSigPlacement: 2 })
                hint: qsTrc("notation/engravingoptions",
                            "Positive moves it down from the top line of the group. No effect when it is centered.")
                min: -20
                max: 20
                step: 0.25
                enabled: !page.value("timeSigCenterAcrossStaveGroup")
            }
        }

        EoChoice {
            sid: "timeSigCenterOnBarline"
            music: "\\time 4/4 c''1 | \\time 3/4 c''2."
            musicStyle: ({ timeSigPlacement: 1 })
            title: qsTrc("notation/engravingoptions", "Above the staves: alignment at barlines")
            hint: qsTrc("notation/engravingoptions",
                        "For time signatures above the staves: centered over the barline, or starting right after " +
                        "it.")
            choices: [
                { value: false, title: qsTrc("notation/engravingoptions", "Starts after the barline") },
                { value: true, title: qsTrc("notation/engravingoptions", "Centred on the barline") }
            ]
            enabled: page.value("timeSigPlacement") === 1
        }

        EoChoice {
            sid: "timeSigCenterAcrossStaveGroup"
            music: "\\instruments 2 \\group bracket \\time 3/4 c''2."
            musicStyle: ({ timeSigPlacement: 2 })
            title: qsTrc("notation/engravingoptions", "Across the staves: vertical alignment")
            hint: qsTrc("notation/engravingoptions",
                        "For time signatures across the staves: from the top of the group, or in its middle.")
            choices: [
                { value: false, title: qsTrc("notation/engravingoptions", "From the top staff down") },
                { value: true, title: qsTrc("notation/engravingoptions", "Centred on the group") }
            ]
            enabled: page.value("timeSigPlacement") === 2
        }

        EoChoice {
            sid: "timeSigVSMarginCentered"
            music: "\\time 4/4 c''1 \\break \\time 3/4 c''2."
            systemWidth: 16
            musicStyle: ({ timeSigPlacement: 1 })
            title: qsTrc("notation/engravingoptions", "Above the staves: courtesy at the end of the system, centred")
            hint: qsTrc("notation/engravingoptions",
                        "A courtesy time signature centered over the last barline: let it reach into the margin, " +
                        "align it with the margin, or move the barline in.")
            presentation: "dropdown"
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Hang into the page margin") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Inset the time signature") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Inset the barline") }
            ]
            enabled: page.value("timeSigPlacement") === 1 && Boolean(page.value("genCourtesyTimesig"))
                     && Boolean(page.value("timeSigCenterOnBarline"))
        }

        EoChoice {
            sid: "timeSigVSMarginNonCentered"
            music: "\\time 4/4 c''1 \\break \\time 3/4 c''2."
            systemWidth: 22
            musicStyle: ({ timeSigPlacement: 1, timeSigCenterOnBarline: false })
            title: qsTrc("notation/engravingoptions",
                         "Above the staves: courtesy at the end of the system, not centred")
            hint: qsTrc("notation/engravingoptions",
                        "A courtesy time signature after the last barline: align it with the margin, or move the " +
                        "barline in.")
            presentation: "dropdown"
            choices: [
                { value: 1, title: qsTrc("notation/engravingoptions", "Inset the time signature") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Inset the barline") }
            ]
            enabled: page.value("timeSigPlacement") === 1 && Boolean(page.value("genCourtesyTimesig"))
                     && !page.value("timeSigCenterOnBarline")
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Courtesies at repeats and jumps")
        music: "\\key 2 a'2 | \\key 0 c''2 \\bar \":|.\" c''2"
        musicStyle: ({ genCourtesyKeysig: true })
        hint: qsTrc("notation/engravingoptions",
                    "When the music goes back to a place with another clef, key or time. Each needs its ‘Announce…’ " +
                    "switch above.")

        EoGrid {
            rowTitles: [
                qsTrc("notation/engravingoptions", "At repeats"),
                qsTrc("notation/engravingoptions", "At all other jumps")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Show"),
                qsTrc("notation/engravingoptions", "Cancel after"),
                qsTrc("notation/engravingoptions", "In parens"),
                qsTrc("notation/engravingoptions", "Cancel in parens"),
                qsTrc("notation/engravingoptions", "Before barline only")
            ]

            EoToggle {
                sid: "showCourtesiesRepeats"
                hint: qsTrc("notation/engravingoptions",
                            "Before the repeat barline, show what applies where the music goes back to.")
            }

            EoToggle {
                sid: "showCourtesiesAfterCancellingRepeats"
                musicStyle: ({ showCourtesiesRepeats: true })
                hint: qsTrc("notation/engravingoptions", "After the barline, show again what applies from here on.")
                enabled: Boolean(page.value("showCourtesiesRepeats"))
            }

            EoToggle {
                sid: "useParensRepeatCourtesies"
                musicStyle: ({ showCourtesiesRepeats: true })
                hint: qsTrc("notation/engravingoptions", "Parentheses around those before the barline.")
                enabled: Boolean(page.value("showCourtesiesRepeats"))
            }

            EoToggle {
                sid: "useParensRepeatCourtesiesAfterCancelling"
                musicStyle: ({ showCourtesiesRepeats: true, showCourtesiesAfterCancellingRepeats: true })
                hint: qsTrc("notation/engravingoptions", "Parentheses around those after the barline.")
                enabled: Boolean(page.value("showCourtesiesRepeats"))
                         && Boolean(page.value("showCourtesiesAfterCancellingRepeats"))
            }

            EoToggle {
                sid: "changesBeforeBarlineRepeats"
                music: "\\key 2 a'2 | \\key 0 c''2 \\bar \":|.\" \\key 2 a'2"
                hint: qsTrc("notation/engravingoptions",
                            "If the same change applies to both, show it only before the barline.")
            }

            EoToggle {
                sid: "showCourtesiesOtherJumps"
                music: "\\key 2 a'2 | \\key 0 c''2 \\jump \"D.C.\" | c''2"
                hint: qsTrc("notation/engravingoptions",
                            "At D.C., D.S. and similar, show what applies where the music jumps to.")
            }

            EoToggle {
                sid: "showCourtesiesAfterCancellingOtherJumps"
                music: "\\key 2 a'2 | \\key 0 c''2 \\jump \"D.C.\" | c''2"
                musicStyle: ({ showCourtesiesOtherJumps: true })
                hint: qsTrc("notation/engravingoptions", "After the barline, show again what applies from here on.")
                enabled: Boolean(page.value("showCourtesiesOtherJumps"))
            }

            EoToggle {
                sid: "useParensOtherJumpCourtesies"
                music: "\\key 2 a'2 | \\key 0 c''2 \\jump \"D.C.\" | c''2"
                musicStyle: ({ showCourtesiesOtherJumps: true })
                hint: qsTrc("notation/engravingoptions", "Parentheses around those before the barline.")
                enabled: Boolean(page.value("showCourtesiesOtherJumps"))
            }

            EoToggle {
                sid: "useParensOtherJumpCourtesiesAfterCancelling"
                music: "\\key 2 a'2 | \\key 0 c''2 \\jump \"D.C.\" | c''2"
                musicStyle: ({ showCourtesiesOtherJumps: true, showCourtesiesAfterCancellingOtherJumps: true })
                hint: qsTrc("notation/engravingoptions", "Parentheses around those after the barline.")
                enabled: Boolean(page.value("showCourtesiesOtherJumps"))
                         && Boolean(page.value("showCourtesiesAfterCancellingOtherJumps"))
            }

            EoToggle {
                sid: "changesBeforeBarlineOtherJumps"
                music: "\\key 2 a'2 | \\key 0 c''2 \\jump \"D.C.\" | \\key 2 a'2"
                hint: qsTrc("notation/engravingoptions",
                            "If the same change applies to both, show it only before the barline.")
            }
        }

        EoToggle {
            sid: "changesBetweenEndStartRepeat"
            music: "c''2 \\bar \":|.|:\" \\key 2 a'2 \\bar \":|.\""
            title: qsTrc("notation/engravingoptions", "Between end-repeat and start-repeat barlines")
            hint: qsTrc("notation/engravingoptions",
                        "Clef, key and time changes. Off: after the start-repeat barline.")
        }

        EoToggle {
            sid: "smallParens"
            title: qsTrc("notation/engravingoptions", "Small parentheses")
            hint: qsTrc("notation/engravingoptions", "Only as high as the sign. Off: as high as the staff.")
        }
    }
}
