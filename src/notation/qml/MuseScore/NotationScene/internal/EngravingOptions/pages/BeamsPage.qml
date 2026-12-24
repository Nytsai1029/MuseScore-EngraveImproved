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

    code: "beams"
    legacyCodes: ["beams"]
    title: qsTrc("EditStyleBase", "Beams")
    group: qsTrc("notation/engravingoptions", "Notes and rests")

    EoSection {
        title: qsTrc("notation/engravingoptions", "Beams")
        music: "c'32[ e'32 g'32 e'32 g'32]"

        EoChoice {
            sid: "useWideBeams"
            music: "c'64[ e'64 g'64 e'64]"
            title: qsTrc("notation", "Beam distance")
            hint: qsTrc("notation/engravingoptions", "From one beam to the next: ¾ sp (regular) or 1 sp (wide).")
            presentation: "tiles"
            choices: [
                { value: false, title: qsTrc("notation/engravingoptions", "Regular") },
                { value: true, title: qsTrc("notation/engravingoptions", "Wide") }
            ]
            tileWidth: 200
            tileHeight: 96
        }

        EoNumber {
            sid: "beamWidth"
            title: qsTrc("notation", "Beam thickness")
        }

        EoNumber {
            sid: "beamMinLen"
            music: "c'8.[ c'16 c'8. c'16]"
            title: qsTrc("notation/engravingoptions", "Length of beamlets")
            hint: qsTrc("notation/engravingoptions",
                        "The short stub on a single note, as on the sixteenth after a dotted eighth.")
        }

        EoNumber {
            sid: "beamletPadding"
            music: "c'16[ e'8.]"
            title: qsTrc("notation/engravingoptions", "Gap after a beamlet")
            hint: qsTrc("notation/engravingoptions",
                        "From its free end to the next note. Also kept after tremolo strokes.")
        }

        EoChoice {
            sid: "frenchStyleBeams"
            music: "c'64[ e'64 g'64 e'64]"
            title: qsTrc("notation/engravingoptions", "Inner stems")
            presentation: "tiles"
            choices: [
                { value: false, title: qsTrc("notation/engravingoptions", "Draw inner stems through beams") },
                { value: true, title: qsTrc("notation/engravingoptions",
                                            "Draw inner stems to nearest beam (“French” style)") }
            ]
            tileWidth: 200
            tileHeight: 96
        }

        EoToggle {
            sid: "snapCustomBeamsToGrid"
            music: "\\beamAt 4.4 4.4 c'8[ d'8 e'8 c''8]"
            title: qsTrc("notation/engravingoptions", "Snap beams moved by hand to quarter spaces")
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Beam slant")
        music: "c'8[ g' e' c''8]"

        EoToggle {
            sid: "beamNoSlope"
            title: qsTrc("notation/engravingoptions", "Make all beams horizontal")
            hint: qsTrc("notation/engravingoptions", "A single beam can still be slanted in its own properties.")
        }

        EoToggle {
            sid: "useDefaultBeamSlantRules"
            musicStyle: ({ beamNoSlope: false })
            title: qsTrc("notation/engravingoptions", "Use the built-in slant rules")
            hint: qsTrc("notation/engravingoptions",
                        "On: ‘Slant: default rules’ below, which also keep beams off the staff lines. Off: the " +
                        "tables of ‘Slant: custom rules’.")
            enabled: !Boolean(page.value("beamNoSlope"))
        }

        EoToggle {
            sid: "beamFlattenConcave"
            music: "\\stemUp d'8[ a'8 f'8]"
            musicStyle: ({ beamNoSlope: false })
            title: qsTrc("notation/engravingoptions", "Horizontal when a middle note is nearest")
            hint: qsTrc("notation/engravingoptions", "Off: the beam follows its first and last note.")
            enabled: !Boolean(page.value("beamNoSlope"))
        }

        EoToggle {
            sid: "beamTwoPitchSlantRule"
            music: "\\stemUp g'8[ e'8 e'8 e'8] e'8[ g'8 g'8 g'8] e'8[ g'8 e'8 g'8]"
            musicStyle: ({ beamNoSlope: false })
            title: qsTrc("notation/engravingoptions", "Own rule for groups on two pitches")
            hint: qsTrc("notation/engravingoptions",
                        "If one end note differs from all others, the beam slants only when that note is the one " +
                        "near the beam.")
            enabled: !Boolean(page.value("beamNoSlope"))
        }

        EoNumber {
            sid: "beamCrossStaffLevelNotesSlant"
            music: "\\staves 2 \\beamMove -1 c''8[ \\crossStaff down e'8 f'8 a''8]"
            musicStyle: ({ beamNoSlope: false })
            title: qsTrc("notation/engravingoptions", "Cross-staff beam over level notes")
            hint: qsTrc("notation/engravingoptions",
                        "Slant towards the other staff, for a beam above or below both staves.")
            max: 2
            step: 0.25
            decimals: 2
            unitScale: 0.25
            unit: qsTrc("global", "sp")
            enabled: !Boolean(page.value("beamNoSlope"))
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Slant: default rules")
        hint: qsTrc("notation/engravingoptions",
                    "Used while ‘Use the built-in slant rules’ is on. The slant is the height difference between " +
                    "both ends.")
        music: "\\stemDown c'''32[ a''']"
        musicStyle: ({ beamNoSlope: false, useDefaultBeamSlantRules: true })

        EoGrid {
            title: qsTrc("notation/engravingoptions", "Maximum slant")
            hint: qsTrc("notation/engravingoptions",
                        "The interval between the first and last note sets the most a beam may slant; a short beam " +
                        "is limited further by the first row whose length it stays under.")
            cornerTitle: qsTrc("notation/engravingoptions", "Interval between first and last note")
            rowTitles: [
                qsTrc("notation/engravingoptions", "2nd"),
                qsTrc("notation/engravingoptions", "3rd"),
                qsTrc("notation/engravingoptions", "4th"),
                qsTrc("notation/engravingoptions", "5th"),
                qsTrc("notation/engravingoptions", "6th"),
                qsTrc("notation/engravingoptions", "7th"),
                qsTrc("notation/engravingoptions", "Octave and more")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Maximum slant (sp)"),
                qsTrc("notation/engravingoptions", "Also for beams shorter than (sp)")
            ]

            EoNumber {
                sid: "beamDefaultMaxSlantSecondInterval"
                music: "c''8[ d''] c''8[ e'']"
                max: 3
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && Boolean(page.value("useDefaultBeamSlantRules"))
            }

            EoNumber {
                sid: "beamDefaultSlantSecondMaxWidth"
                music: "\\stemDown c'16[ d' e']"
                max: 40
                step: 0.5
                enabled: !Boolean(page.value("beamNoSlope")) && Boolean(page.value("useDefaultBeamSlantRules"))
                showsDimension: false
            }

            EoNumber {
                sid: "beamDefaultMaxSlantThirdInterval"
                music: "\\stemDown c'8[ d' e']"
                max: 3
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && Boolean(page.value("useDefaultBeamSlantRules"))
            }

            EoNumber {
                sid: "beamDefaultSlantThirdMaxWidth"
                music: "b'8[ d'' e'' f'']"
                musicStyle: ({ measureSpacing: 2.05 })
                max: 40
                step: 0.5
                enabled: !Boolean(page.value("beamNoSlope")) && Boolean(page.value("useDefaultBeamSlantRules"))
                showsDimension: false
            }

            EoNumber {
                sid: "beamDefaultMaxSlantFourthInterval"
                music: "\\stemUp f'8[ g'8 a'8 b'8]"
                max: 3
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && Boolean(page.value("useDefaultBeamSlantRules"))
            }

            EoNumber {
                sid: "beamDefaultSlantFourthMaxWidth"
                music: "d''8[ f'' a'' b'']"
                musicStyle: ({ measureSpacing: 1.35 })
                max: 40
                step: 0.5
                enabled: !Boolean(page.value("beamNoSlope")) && Boolean(page.value("useDefaultBeamSlantRules"))
                showsDimension: false
            }

            EoNumber {
                sid: "beamDefaultMaxSlantFifthInterval"
                music: "\\stemUp f'8[ g'8 a'8 b'8 c''8]"
                max: 3
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && Boolean(page.value("useDefaultBeamSlantRules"))
            }

            EoNumber {
                sid: "beamDefaultSlantFifthMaxWidth"
                music: "c'8[ e' f' g' a']"
                musicStyle: ({ measureSpacing: 1.36 })
                max: 40
                step: 0.5
                enabled: !Boolean(page.value("beamNoSlope")) && Boolean(page.value("useDefaultBeamSlantRules"))
                showsDimension: false
            }

            EoNumber {
                sid: "beamDefaultMaxSlantSixthInterval"
                music: "\\stemUp c'8[ d'8 e'8 f'8 g'8 a'8]"
                max: 3
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && Boolean(page.value("useDefaultBeamSlantRules"))
            }

            EoNumber {
                sid: "beamDefaultSlantSixthMaxWidth"
                music: "c''8[ d'' e'' f'' g'' a'' b'']"
                musicStyle: ({ measureSpacing: 1.37 })
                max: 40
                step: 0.5
                enabled: !Boolean(page.value("beamNoSlope")) && Boolean(page.value("useDefaultBeamSlantRules"))
                showsDimension: false
            }

            EoNumber {
                sid: "beamDefaultMaxSlantSeventhInterval"
                music: "\\stemDown c'8[ d' e' f' g' a' b' c'']"
                max: 3
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && Boolean(page.value("useDefaultBeamSlantRules"))
            }

            EoNumber {
                sid: "beamDefaultSlantSeventhMaxWidth"
                music: "b'8[ c'' d'' e'' f'' g'' a'' b'']"
                musicStyle: ({ measureSpacing: 1.21 })
                max: 40
                step: 0.5
                enabled: !Boolean(page.value("beamNoSlope")) && Boolean(page.value("useDefaultBeamSlantRules"))
                showsDimension: false
            }

            EoNumber {
                sid: "beamDefaultMaxSlantOctave"
                music: "d''8[ e'' f'' g'' a'' b'' c''' d''']"
                musicStyle: ({ measureSpacing: 1.15 })
                max: 3
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && Boolean(page.value("useDefaultBeamSlantRules"))
            }

            EoGap {
            }
        }

        EoNumber {
            sid: "beamDefaultRepeatedEndNoteSlant"
            music: "\\stemUp a'8[ a'8 f'8 d'8]"
            title: qsTrc("notation/engravingoptions", "When the end note is repeated")
            hint: qsTrc("notation/engravingoptions", "The beam gets this small slant instead of lying level.")
            max: 3
            step: 0.25
            decimals: 2
            unitScale: 0.25
            unit: qsTrc("global", "sp")
            enabled: !Boolean(page.value("beamNoSlope")) && Boolean(page.value("useDefaultBeamSlantRules"))
        }

        EoNumber {
            sid: "beamMiddleLineSlant"
            music: "\\stemDown e'''8[ a'''8]"
            title: qsTrc("notation/engravingoptions", "Beams of notes far outside the staff")
            hint: qsTrc("notation/engravingoptions",
                        "Their stems reach the middle of the staff; the beam slants by this instead of lying level " +
                        "on a line.")
            max: 2
            step: 0.25
            decimals: 2
            unitScale: 0.25
            unit: qsTrc("global", "sp")
            enabled: !Boolean(page.value("beamNoSlope")) && Boolean(page.value("useDefaultBeamSlantRules"))
        }

        EoNumber {
            sid: "beamMiddleLineSlantSmall"
            music: "\\stemDown c'''8[ d''']"
            title: qsTrc("notation/engravingoptions", "The same for a second or two beams")
            hint: qsTrc("notation/engravingoptions", "A smaller slant.")
            max: 2
            step: 0.25
            decimals: 2
            unitScale: 0.25
            unit: qsTrc("global", "sp")
            enabled: !Boolean(page.value("beamNoSlope")) && Boolean(page.value("useDefaultBeamSlantRules"))
        }

        EoNumber {
            sid: "beamEighthSpaceSlant"
            music: "\\stemDown c'''32[ a''']"
            musicStyle: ({ useWideBeams: false })
            title: qsTrc("notation/engravingoptions", "Level groups with three beams")
            hint: qsTrc("notation/engravingoptions",
                        "One end moves by this much, too little to leave wedges at the staff lines. 0 keeps it " +
                        "level. Not with wide beams.")
            max: 0.5
            step: 0.0125
            decimals: 4
            enabled: !Boolean(page.value("beamNoSlope")) && Boolean(page.value("useDefaultBeamSlantRules"))
                     && !Boolean(page.value("useWideBeams"))
            showsDimension: false
        }

        EoNumber {
            sid: "beamEighthSpaceSlantExtraDistance"
            music: "\\stemDown c'''32[ a''']"
            musicStyle: ({ useWideBeams: false })
            title: qsTrc("notation/engravingoptions", "Extra distance between those three beams")
            hint: qsTrc("notation/engravingoptions", "So that they still meet the staff lines cleanly.")
            max: 0.25
            step: 0.0125
            decimals: 4
            enabled: !Boolean(page.value("beamNoSlope")) && Boolean(page.value("useDefaultBeamSlantRules"))
                     && !Boolean(page.value("useWideBeams"))
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Slant: custom rules")
        hint: qsTrc("notation/engravingoptions",
                    "Used while ‘Use the built-in slant rules’ is off. The slant is the height difference between " +
                    "both ends.")
        musicStyle: ({ beamNoSlope: false, useDefaultBeamSlantRules: false })

        EoToggle {
            sid: "beamCustomPositioningRules"
            music: "\\stemUp d'8[ f'8 a'8]"
            title: qsTrc("notation/engravingoptions", "Move beams to a good place on the staff")
            hint: qsTrc("notation/engravingoptions",
                        "On: no beam end hangs between two lines, groups on ledger lines have their own slant and " +
                        "no stem gets too short. Off: the slant of the table is kept as it is.")
            enabled: !Boolean(page.value("beamNoSlope")) && !Boolean(page.value("useDefaultBeamSlantRules"))
        }

        EoGrid {
            title: qsTrc("notation/engravingoptions", "Slant by interval (sp)")
            hint: qsTrc("notation/engravingoptions",
                        "The slant a beam takes for the interval between its first and last notes; beams of only two " +
                        "notes have a column of their own. A group whose inner notes call for a horizontal beam " +
                        "stays horizontal.")
            cornerTitle: qsTrc("notation/engravingoptions", "Interval between first and last note")
            rowTitles: [
                qsTrc("notation/engravingoptions", "2nd"),
                qsTrc("notation/engravingoptions", "3rd"),
                qsTrc("notation/engravingoptions", "4th"),
                qsTrc("notation/engravingoptions", "5th"),
                qsTrc("notation/engravingoptions", "6th"),
                qsTrc("notation/engravingoptions", "7th"),
                qsTrc("notation/engravingoptions", "8th"),
                qsTrc("notation/engravingoptions", "9th"),
                qsTrc("notation/engravingoptions", "10th"),
                qsTrc("notation/engravingoptions", "Greater than 10th")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Two notes"),
                qsTrc("notation/engravingoptions", "More than two notes")
            ]

            EoNumber {
                sid: "beamCustomTwoNoteMaxSlantSecondInterval"
                music: "\\stemUp c'8[ d'8]"
                max: 4
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && !Boolean(page.value("useDefaultBeamSlantRules"))
            }

            EoNumber {
                sid: "beamCustomMaxSlantSecondInterval"
                music: "\\stemUp c'8[ c'8 d'8]"
                max: 4
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && !Boolean(page.value("useDefaultBeamSlantRules"))
            }

            EoNumber {
                sid: "beamCustomTwoNoteMaxSlantThirdInterval"
                music: "\\stemUp c'8[ e'8]"
                max: 4
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && !Boolean(page.value("useDefaultBeamSlantRules"))
            }

            EoNumber {
                sid: "beamCustomMaxSlantThirdInterval"
                music: "\\stemUp c'8[ a,8 e'8]"
                max: 4
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && !Boolean(page.value("useDefaultBeamSlantRules"))
            }

            EoNumber {
                sid: "beamCustomTwoNoteMaxSlantFourthInterval"
                music: "\\stemUp e'8[ a'8]"
                max: 4
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && !Boolean(page.value("useDefaultBeamSlantRules"))
            }

            EoNumber {
                sid: "beamCustomMaxSlantFourthInterval"
                music: "\\stemUp c'8[ a,8 f'8]"
                musicStyle: ({ beamCustomPositioningRules: false })
                max: 4
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && !Boolean(page.value("useDefaultBeamSlantRules"))
            }

            EoNumber {
                sid: "beamCustomTwoNoteMaxSlantFifthInterval"
                music: "\\stemUp c'8[ g'8]"
                max: 4
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && !Boolean(page.value("useDefaultBeamSlantRules"))
            }

            EoNumber {
                sid: "beamCustomMaxSlantFifthInterval"
                music: "\\stemUp c'8[ a,8 g'8]"
                musicStyle: ({ beamCustomPositioningRules: false })
                max: 4
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && !Boolean(page.value("useDefaultBeamSlantRules"))
            }

            EoNumber {
                sid: "beamCustomTwoNoteMaxSlantSixthInterval"
                music: "\\stemUp c'8[ a'8]"
                max: 4
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && !Boolean(page.value("useDefaultBeamSlantRules"))
            }

            EoNumber {
                sid: "beamCustomMaxSlantSixthInterval"
                music: "\\stemUp c'8[ a,8 a'8]"
                musicStyle: ({ beamCustomPositioningRules: false })
                max: 4
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && !Boolean(page.value("useDefaultBeamSlantRules"))
            }

            EoNumber {
                sid: "beamCustomTwoNoteMaxSlantSeventhInterval"
                music: "\\stemUp c'8[ b'8]"
                max: 4
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && !Boolean(page.value("useDefaultBeamSlantRules"))
            }

            EoNumber {
                sid: "beamCustomMaxSlantSeventhInterval"
                music: "\\stemUp c'8[ a,8 b'8]"
                max: 4
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && !Boolean(page.value("useDefaultBeamSlantRules"))
            }

            EoNumber {
                sid: "beamCustomTwoNoteMaxSlantOctaveInterval"
                music: "\\stemUp c'8[ c''8]"
                max: 4
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && !Boolean(page.value("useDefaultBeamSlantRules"))
            }

            EoNumber {
                sid: "beamCustomMaxSlantOctave"
                music: "\\stemUp c'8[ e'8 g'8 c''8]"
                max: 4
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && !Boolean(page.value("useDefaultBeamSlantRules"))
            }

            EoNumber {
                sid: "beamCustomTwoNoteMaxSlantNinthInterval"
                music: "\\stemUp c'8[ d''8]"
                max: 4
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && !Boolean(page.value("useDefaultBeamSlantRules"))
            }

            EoNumber {
                sid: "beamCustomMaxSlantNinthInterval"
                music: "\\stemUp c'8[ a'8 d''8]"
                max: 4
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && !Boolean(page.value("useDefaultBeamSlantRules"))
            }

            EoNumber {
                sid: "beamCustomTwoNoteMaxSlantTenthInterval"
                music: "\\stemUp c'8[ e''8]"
                max: 4
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && !Boolean(page.value("useDefaultBeamSlantRules"))
            }

            EoNumber {
                sid: "beamCustomMaxSlantTenthInterval"
                music: "\\stemUp c'8[ b'8 e''8]"
                max: 4
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && !Boolean(page.value("useDefaultBeamSlantRules"))
            }

            EoNumber {
                sid: "beamCustomTwoNoteMaxSlantGreaterThanTenthInterval"
                music: "\\stemUp c'8[ g''8]"
                max: 4
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && !Boolean(page.value("useDefaultBeamSlantRules"))
            }

            EoNumber {
                sid: "beamCustomMaxSlantGreaterThanTenthInterval"
                music: "\\stemUp c'8[ e'8 g''8]"
                max: 4
                step: 0.25
                decimals: 2
                unitScale: 0.25
                unit: qsTrc("global", "sp")
                enabled: !Boolean(page.value("beamNoSlope")) && !Boolean(page.value("useDefaultBeamSlantRules"))
            }
        }

        EoNumber {
            sid: "beamCustomRepeatedEndNoteSlant"
            music: "\\stemUp a'8[ a'8 f'8 d'8]"
            musicStyle: ({ useDefaultBeamSlantRules: false, beamCustomPositioningRules: false })
            title: qsTrc("notation/engravingoptions", "When the end note is repeated (custom rules)")
            hint: qsTrc("notation/engravingoptions", "The beam gets this small slant instead of lying level.")
            max: 3
            step: 0.25
            decimals: 2
            unitScale: 0.25
            unit: qsTrc("global", "sp")
            enabled: !Boolean(page.value("beamNoSlope")) && !Boolean(page.value("useDefaultBeamSlantRules"))
        }

        EoNumber {
            sid: "beamCustomEndStemMaxShortening"
            music: "\\stemUp c'8[ f'8]"
            musicStyle: ({
                beamNoSlope: false,
                useDefaultBeamSlantRules: false,
                beamCustomPositioningRules: true,
                beamCustomTwoNoteMaxSlantFourthInterval: 2
            })
            title: qsTrc("notation/engravingoptions", "End stems may be shorter by")
            hint: qsTrc("notation/engravingoptions",
                        "Past this, the beam slants less or moves away from the notes. Only with ‘Move beams to a " +
                        "good place on the staff’.")
            max: 2
            step: 0.125
            decimals: 3
            enabled: !Boolean(page.value("beamNoSlope")) && !Boolean(page.value("useDefaultBeamSlantRules"))
                     && Boolean(page.value("beamCustomPositioningRules"))
        }

        EoNumber {
            sid: "beamCustomLedgerGroupMaxShortening"
            music: "c'''8[ a''8 b''8]"
            musicStyle: ({ beamNoSlope: false, useDefaultBeamSlantRules: false, beamCustomPositioningRules: true })
            title: qsTrc("notation/engravingoptions", "Groups on ledger lines: stems may be shorter by")
            hint: qsTrc("notation/engravingoptions",
                        "Past this, the whole beam moves towards the staff by a space. Only with ‘Move beams to a " +
                        "good place on the staff’.")
            max: 3
            step: 0.25
            enabled: !Boolean(page.value("beamNoSlope")) && !Boolean(page.value("useDefaultBeamSlantRules"))
                     && Boolean(page.value("beamCustomPositioningRules"))
            showsDimension: false
        }

        EoNumber {
            sid: "beamCustomLedgerGroupSlant"
            music: "\\stemDown a'''8[ c''''8]"
            musicStyle: ({ beamNoSlope: false, useDefaultBeamSlantRules: false, beamCustomPositioningRules: true })
            title: qsTrc("notation/engravingoptions", "Groups on ledger lines: slant")
            hint: qsTrc("notation/engravingoptions",
                        "Slant of every beam whose notes all lie on ledger lines and are not level, whatever their " +
                        "interval; 0 keeps such beams horizontal. Only with ‘Apply positioning rules for staff " +
                        "lines, ledger lines and stem length’ on.")
            max: 2
            step: 0.25
            decimals: 2
            unitScale: 0.25
            unit: qsTrc("global", "sp")
            enabled: !Boolean(page.value("beamNoSlope")) && !Boolean(page.value("useDefaultBeamSlantRules"))
                     && Boolean(page.value("beamCustomPositioningRules"))
        }

        EoNumber {
            sid: "beamCustomLedgerGroupSnapShortening"
            music: "\\stemUp c'8[ c'8]"
            musicStyle: ({ beamNoSlope: false, useDefaultBeamSlantRules: false, beamCustomPositioningRules: true })
            title: qsTrc("notation/engravingoptions", "Groups on ledger lines: shorter to sit on a line")
            hint: qsTrc("notation/engravingoptions",
                        "In a ledger-line group the edge of the beam which faces the staff is set on a line; to get " +
                        "there the stem at the end nearer the notes may be shortened by at most this much, otherwise " +
                        "the beam moves the other way and the stem gets longer. Only with ‘Apply positioning rules " +
                        "for staff lines, ledger lines and stem length’ on.")
            max: 0.25
            step: 0.25
            decimals: 2
            unitScale: 0.25
            unit: qsTrc("global", "sp")
            enabled: !Boolean(page.value("beamNoSlope")) && !Boolean(page.value("useDefaultBeamSlantRules"))
                     && Boolean(page.value("beamCustomPositioningRules"))
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Stems of beamed notes")
        musicStyle: ({ beamNoSlope: false, useDefaultBeamSlantRules: true })

        EoGrid {
            title: qsTrc("notation/engravingoptions", "Shortest stem under a beam")
            hint: qsTrc("notation/engravingoptions",
                        "However the beam is slanted, it is moved away from the notes until every stem between its " +
                        "ends is at least this long (from the notehead to the stem tip, rounded to quarter spaces), " +
                        "and the default rules do not shorten the end stems below it. Not used where ‘Apply " +
                        "positioning rules for staff lines, ledger lines and stem length’ places the beam.")
            cornerTitle: qsTrc("notation/engravingoptions", "Number of beams")
            rowTitles: [
                qsTrc("notation/engravingoptions", "1 beam"),
                qsTrc("notation/engravingoptions", "2 beams"),
                qsTrc("notation/engravingoptions", "3 beams"),
                qsTrc("notation/engravingoptions", "4 beams"),
                qsTrc("notation/engravingoptions", "5 beams"),
                qsTrc("notation/engravingoptions", "6 beams"),
                qsTrc("notation/engravingoptions", "7 beams"),
                qsTrc("notation/engravingoptions", "8 beams")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Shortest stem")
            ]

            EoNumber {
                sid: "beamMinStemLengthOneBeam"
                music: "\\stemDown c''8[ a' c''' g']"
                min: 1
                max: 12
                step: 0.25
                enabled: Boolean(page.value("useDefaultBeamSlantRules"))
                         || !Boolean(page.value("beamCustomPositioningRules"))
            }

            EoNumber {
                sid: "beamMinStemLengthTwoBeams"
                music: "\\stemUp c'16[ g' e']"
                min: 1
                max: 12
                step: 0.25
                enabled: Boolean(page.value("useDefaultBeamSlantRules"))
                         || !Boolean(page.value("beamCustomPositioningRules"))
            }

            EoNumber {
                sid: "beamMinStemLengthThreeBeams"
                music: "\\stemUp c''32[ g'' e'']"
                min: 1
                max: 12
                step: 0.25
                enabled: Boolean(page.value("useDefaultBeamSlantRules"))
                         || !Boolean(page.value("beamCustomPositioningRules"))
            }

            EoNumber {
                sid: "beamMinStemLengthFourBeams"
                music: "\\stemUp c''64[ g'' e'']"
                min: 1
                max: 12
                step: 0.25
                enabled: Boolean(page.value("useDefaultBeamSlantRules"))
                         || !Boolean(page.value("beamCustomPositioningRules"))
            }

            EoNumber {
                sid: "beamMinStemLengthFiveBeams"
                music: "\\stemUp c''128[ g''128 e''128]"
                min: 1
                max: 12
                step: 0.25
                enabled: Boolean(page.value("useDefaultBeamSlantRules"))
                         || !Boolean(page.value("beamCustomPositioningRules"))
            }

            EoNumber {
                sid: "beamMinStemLengthSixBeams"
                music: "\\stemUp c''256[ g''256 e''256]"
                min: 1
                max: 12
                step: 0.25
                enabled: Boolean(page.value("useDefaultBeamSlantRules"))
                         || !Boolean(page.value("beamCustomPositioningRules"))
            }

            EoNumber {
                sid: "beamMinStemLengthSevenBeams"
                music: "\\stemUp c''512[ g''512 e''512]"
                min: 1
                max: 12
                step: 0.25
                enabled: Boolean(page.value("useDefaultBeamSlantRules"))
                         || !Boolean(page.value("beamCustomPositioningRules"))
            }

            EoNumber {
                sid: "beamMinStemLengthEightBeams"
                music: "\\stemUp c''1024[ g''1024 e''1024]"
                min: 1
                max: 12
                step: 0.25
                enabled: Boolean(page.value("useDefaultBeamSlantRules"))
                         || !Boolean(page.value("beamCustomPositioningRules"))
            }
        }

        EoGrid {
            title: qsTrc("notation/engravingoptions", "Stems under a slanted beam")
            hint: qsTrc("notation/engravingoptions",
                        "A slanted beam may cut this much off the normal stem length of the notes between its ends; " +
                        "if it would cut more, the whole beam is moved away from the notes. Not used where ‘Apply " +
                        "positioning rules for staff lines, ledger lines and stem length’ places the beam.")
            cornerTitle: qsTrc("notation/engravingoptions", "Slant of the beam")
            rowTitles: [
                qsTrc("notation/engravingoptions", "Small slant (up to ¾ sp)"),
                qsTrc("notation/engravingoptions", "Medium slant (1 to 1½ sp)"),
                qsTrc("notation/engravingoptions", "Large slant (more than 1½ sp)")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Stems between the ends may be shortened by")
            ]

            EoNumber {
                sid: "beamInnerStemShorteningSmallSlant"
                music: "\\stemUp c'8[ e'8 f'8 f'8]"
                max: 2
                enabled: !Boolean(page.value("beamNoSlope"))
                         && (Boolean(page.value("useDefaultBeamSlantRules"))
                             || !Boolean(page.value("beamCustomPositioningRules")))
            }

            EoNumber {
                sid: "beamInnerStemShorteningMediumSlant"
                music: "\\stemUp c'8[ d'8 f'8]"
                musicStyle: ({
                    beamNoSlope: false,
                    useDefaultBeamSlantRules: true,
                    beamDefaultMaxSlantSecondInterval: 6,
                    beamDefaultMaxSlantThirdInterval: 6,
                    beamDefaultMaxSlantFourthInterval: 6,
                    beamDefaultMaxSlantFifthInterval: 6,
                    beamDefaultMaxSlantSixthInterval: 6,
                    beamDefaultMaxSlantSeventhInterval: 6,
                    beamDefaultMaxSlantOctave: 6,
                    beamDefaultSlantSecondMaxWidth: 0,
                    beamDefaultSlantThirdMaxWidth: 0,
                    beamDefaultSlantFourthMaxWidth: 0,
                    beamDefaultSlantFifthMaxWidth: 0,
                    beamDefaultSlantSixthMaxWidth: 0,
                    beamDefaultSlantSeventhMaxWidth: 0
                })
                max: 2
                enabled: !Boolean(page.value("beamNoSlope"))
                         && (Boolean(page.value("useDefaultBeamSlantRules"))
                             || !Boolean(page.value("beamCustomPositioningRules")))
            }

            EoNumber {
                sid: "beamInnerStemShorteningLargeSlant"
                music: "\\stemUp e'8[ f'8 g'8 b'8]"
                musicStyle: ({
                    beamNoSlope: false,
                    useDefaultBeamSlantRules: true,
                    beamDefaultMaxSlantSecondInterval: 8,
                    beamDefaultMaxSlantThirdInterval: 8,
                    beamDefaultMaxSlantFourthInterval: 8,
                    beamDefaultMaxSlantFifthInterval: 8,
                    beamDefaultMaxSlantSixthInterval: 8,
                    beamDefaultMaxSlantSeventhInterval: 8,
                    beamDefaultMaxSlantOctave: 8,
                    beamDefaultSlantSecondMaxWidth: 0,
                    beamDefaultSlantThirdMaxWidth: 0,
                    beamDefaultSlantFourthMaxWidth: 0,
                    beamDefaultSlantFifthMaxWidth: 0,
                    beamDefaultSlantSixthMaxWidth: 0,
                    beamDefaultSlantSeventhMaxWidth: 0
                })
                max: 2
                enabled: !Boolean(page.value("beamNoSlope"))
                         && (Boolean(page.value("useDefaultBeamSlantRules"))
                             || !Boolean(page.value("beamCustomPositioningRules")))
            }
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Rests under beams")

        EoNumber {
            sid: "beamRestPadding"
            music: "\\beamAt 1.6 1.6 \\stemUp e'8[ r8 e'8]"
            title: qsTrc("notation/engravingoptions", "Rest to beam")
            hint: qsTrc("notation/engravingoptions",
                        "Least vertical gap; a rest inside the group moves away by whole spaces.")
            max: 2
        }

        EoNumber {
            sid: "beamRestPaddingShortRests"
            music: "\\beamAt 1.8 1.8 \\stemUp e'16[ r32 e'16]"
            title: qsTrc("notation/engravingoptions", "Rest to beam: 32nd rests and shorter")
            hint: qsTrc("notation/engravingoptions", "These tall rests may stand closer.")
            max: 2
        }
    }
}
