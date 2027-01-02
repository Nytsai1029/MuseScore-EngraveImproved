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

    code: "slurs"
    title: qsTrc("notation/engravingoptions", "Slurs")
    group: qsTrc("notation/engravingoptions", "Notes and rests")

    EoSection {
        title: qsTrc("notation/engravingoptions", "Thickness")
        music: "c''4( d'' e'' f'')"

        EoNumber {
            sid: "slurEndWidth"
            title: qsTrc("notation/editstyle/slursandties", "Line thickness at end:")
            step: 0.01
        }

        EoNumber {
            sid: "slurMidWidth"
            title: qsTrc("notation/editstyle/slursandties", "Line thickness middle:")
            hint: qsTrc("notation/engravingoptions", "Short slurs are thinner; see below.")
            step: 0.01
        }

        EoNumber {
            sid: "slurDottedWidth"
            music: "\\slurDotted c''4( d'' e'' f'')"
            title: qsTrc("notation/engravingoptions", "Thickness of dotted and dashed slurs")
            step: 0.01
        }

        EoChoice {
            sid: "slurEndStyle"
            music: "c''4( d''4)"
            musicStyle: ({ slurEndWidth: 0.35, slurMidWidth: 0.35 })
            title: qsTrc("notation/engravingoptions", "End style")
            hint: qsTrc("notation/engravingoptions", "Flat: cut off straight. Rounded: half-round. For solid slurs.")
            presentation: "segmented"
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Flat-cut") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Rounded") }
            ]
        }

        EoNumber {
            sid: "slurTieShortLengthLimit"
            music: "c''4~ c''4"
            musicStyle: ({ slurTieShortMidWidth: 0.05, tieMidWidth: 0.4 })
            title: qsTrc("notation/engravingoptions", "Slurs and ties shorter than this are thinner")
            hint: qsTrc("notation/engravingoptions", "For slurs and ties; the shorter, the thinner.")
            min: 1
            max: 20
            step: 0.5
        }

        EoNumber {
            sid: "slurTieShortMidWidth"
            music: "c''16~ c''16"
            title: qsTrc("notation/engravingoptions", "Thickness of the shortest ones")
            hint: qsTrc("notation/engravingoptions", "Reached at ‘Shortest tie’ of the Ties page.")
            min: 0.05
            max: 0.5
            step: 0.01
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Dashed and dotted slurs and ties")
        hint: qsTrc("notation/engravingoptions",
                    "All lengths are in line thicknesses, so the pattern grows with the line.")
        music: "\\slurDashed c''4( d'' e'' f'')"

        EoNumber {
            sid: "slurTieDottedGap"
            music: "\\slurDotted c''4( d'' e'' f'')"
            title: qsTrc("notation/engravingoptions", "Dot to dot")
            hint: qsTrc("notation/engravingoptions", "From middle to middle: with 2, gap and dot are equal.")
            min: 0.5
            max: 10
            step: 0.1
        }

        EoGrid {
            hint: qsTrc("notation/engravingoptions",
                        "Length of the dashes and of the gaps between them. The dashes have square ends, which make " +
                        "each printed dash one line thickness longer and each gap one thickness shorter than the " +
                        "numbers say.")
            rowTitles: [
                qsTrc("notation/engravingoptions", "Dashed"),
                qsTrc("notation/engravingoptions", "Wide dashed")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Dash"),
                qsTrc("notation/engravingoptions", "Gap")
            ]

            EoNumber {
                sid: "slurTieDashLength"
                music: "\\slurDashed c''4( d'' e'' f'')"
                min: 0.5
                max: 20
                step: 0.25
            }

            EoNumber {
                sid: "slurTieDashGap"
                music: "\\slurDashed c''4( d'' e'' f'')"
                min: 0.5
                max: 20
                step: 0.25
            }

            EoNumber {
                sid: "slurTieWideDashLength"
                music: "\\slurWideDashed c''4( d'' e'' f'')"
                min: 0.5
                max: 30
                step: 0.25
            }

            EoNumber {
                sid: "slurTieWideDashGap"
                music: "\\slurWideDashed c''4( d'' e'' f'')"
                min: 0.5
                max: 30
                step: 0.25
            }
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "End points")
        music: "\\slurUp \\stemUp c'8[( e'8 g'8 c''8])"

        EoNumber {
            sid: "slurEndpointNoteDistance"
            music: "c''4( d'' e'' f'')"
            title: qsTrc("notation/engravingoptions", "End to notehead")
            hint: qsTrc("notation/engravingoptions",
                        "Vertical, from the middle of the notehead, on the notehead side.")
            max: 3
        }

        EoNumber {
            sid: "slurEndpointNoteDistanceTab"
            music: "\\tab c'4( d'4)"
            title: qsTrc("notation/engravingoptions", "End to fret number")
            hint: qsTrc("notation/engravingoptions", "On tablature, from the middle of the number.")
            max: 3
        }

        EoNumber {
            sid: "slurStemSideInset"
            music: "\\slurUp \\stemUp c'4( d'4)"
            title: qsTrc("notation/engravingoptions", "End below the stem tip")
            hint: qsTrc("notation/engravingoptions", "On the stem side, beside the stem. 0 is level with the tip.")
            max: 2
        }

        EoNumber {
            sid: "slurStemOffsetX"
            music: "\\slurUp \\stemUp c'4( d'4)"
            title: qsTrc("notation/engravingoptions", "End to stem")
            hint: qsTrc("notation/engravingoptions", "Sideways gap.")
            max: 2
        }

        EoNumber {
            sid: "slurBeamClearance"
            music: "\\slurUp \\stemUp c'8[( e'8 g'8 c''8])"
            title: qsTrc("notation/engravingoptions", "End to beam")
            hint: qsTrc("notation/engravingoptions", "Vertical gap on the outer side of the beam.")
            max: 2
        }

        EoNumber {
            sid: "slurBeamAnchorInset"
            music: "\\slurUp \\stemUp c'8[( e'8 g'8 c''8])"
            title: qsTrc("notation/engravingoptions", "Over a beam: end moves in by")
            hint: qsTrc("notation/engravingoptions", "From the stem towards the middle of the slur.")
            max: 1
        }

        EoNumber {
            sid: "slurMinStemBeamOffset"
            music: "\\slurUp \\stemUp \\small c'8[( \\small e'8 \\small g'8 \\small c''8])"
            title: qsTrc("notation/engravingoptions", "Small notes: least gap to stem and beam")
            hint: qsTrc("notation/engravingoptions", "Both gaps shrink with the note size, but not below this.")
            max: 1
        }

        EoNumber {
            sid: "slurStemFloatRatio"
            music: "\\stemUp e'4( \\stemDown b''4)"
            title: qsTrc("notation/engravingoptions", "Opposite stems: end slides along the stem")
            hint: qsTrc("notation/engravingoptions",
                        "As a part of the height between the two notes. 0 keeps it at the notehead.")
            max: 1
        }

        EoNumber {
            sid: "slurStemFloatMaxOvershoot"
            music: "\\stemUp c'4( \\stemDown c''''4)"
            title: qsTrc("notation/engravingoptions", "Opposite stems: beyond the stem tip at most")
            max: 4
            step: 0.05
        }

        EoNumber {
            sid: "slurArticulationDistance"
            music: "\\stemUp c'4-.( d'4-.)"
            title: qsTrc("notation/engravingoptions", "End to an articulation")
            hint: qsTrc("notation/engravingoptions",
                        "Vertical gap when a dot or dash is on the slur’s side of the note.")
            max: 2
        }

        EoNumber {
            sid: "slurArticulationInset"
            music: "\\stemUp c''4-.( d''4)"
            title: qsTrc("notation/engravingoptions", "At an articulation: end moves in by")
            hint: qsTrc("notation/engravingoptions", "From the middle of the sign towards the middle of the slur.")
            max: 1
        }

        EoNumber {
            sid: "slurEndpointStaffLineMargin"
            music: "c''4( d'' e'' f'')"
            title: qsTrc("notation/engravingoptions", "End to staff line")
            hint: qsTrc("notation/engravingoptions", "A closer end moves outwards.")
            max: 0.45
            step: 0.025
            decimals: 3
        }

        EoNumber {
            sid: "slurEndpointTieClearance"
            music: "c'4~( c'4 d'4 e'4)"
            title: qsTrc("notation/engravingoptions", "End to a tie on the same note")
            hint: qsTrc("notation/engravingoptions", "Vertical gap.")
            max: 2
        }

        EoNumber {
            sid: "slurEndpointTieShiftX"
            music: "c''4~ c''4( d''4)"
            title: qsTrc("notation/engravingoptions", "Next to a tie which ends there: move away by")
            hint: qsTrc("notation/engravingoptions", "Sideways, when both ends are at a similar height.")
            max: 2
        }

        EoNumber {
            sid: "slurOverlapOffsetY"
            music: "c''4(( d''4) e''4 f''4)"
            title: qsTrc("notation/engravingoptions", "Two slurs with a common end: lift the outer one")
            hint: qsTrc("notation/engravingoptions", "The longer slur moves outwards.")
            max: 2
        }

        EoNumber {
            sid: "slurOverlapOffsetX"
            music: "c''4( d''4)( e''4)"
            title: qsTrc("notation/engravingoptions", "Two slurs meeting on a note: pull back each end")
            hint: qsTrc("notation/engravingoptions", "So that a gap stays between them.")
            max: 1
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Shape")
        showsControlPoints: true
        music: "c''4( d'' e'' f'')"

        EoGrid {
            hint: qsTrc("notation/engravingoptions",
                        "Larger shoulder width: steep ends and a flat middle. Smaller: pointed. Set for four " +
                        "lengths.")
            rowTitles: [
                qsTrc("notation/engravingoptions", "Short slurs"),
                qsTrc("notation/engravingoptions", "Medium slurs"),
                qsTrc("notation/engravingoptions", "Long slurs"),
                qsTrc("notation/engravingoptions", "Very long slurs")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Up to a length of"),
                qsTrc("notation/engravingoptions", "Shoulder width")
            ]

            EoNumber {
                sid: "slurShoulderLengthShort"
                music: "c''16( d''16)"
                musicStyle: ({ minNoteDistance: 1.0 })
                max: 50
                step: 0.5
            }

            EoNumber {
                sid: "slurShoulderWidthShort"
                music: "c''16( d''16)"
                max: 1
            }

            EoNumber {
                sid: "slurShoulderLengthMedium"
                music: "c''4( d'' e'' f'')"
                musicStyle: ({ spacingQuarterNoteSpace: 3.0 })
                max: 100
                step: 0.5
            }

            EoNumber {
                sid: "slurShoulderWidthMedium"
                music: "c''8( e''8)"
                max: 1
            }

            EoNumber {
                sid: "slurShoulderLengthLong"
                music: "c''4( d'' e'' f'' g'' a'')"
                musicStyle: ({
                    spacingQuarterNoteSpace: 3.2,
                    slurShoulderWidthLong: 0.5,
                    slurShoulderWidthVeryLong: 0.9
                })
                max: 200
                step: 0.5
            }

            EoNumber {
                sid: "slurShoulderWidthLong"
                music: "c''4( d'' e'' f'')"
                max: 1
            }

            EoGap {
            }

            EoNumber {
                sid: "slurShoulderWidthVeryLong"
                music: "c''1( | d''1 | e''1 | f''1)"
                max: 1
            }
        }

        EoNumber {
            sid: "slurShoulderHeightFactor"
            music: "c''4( d'' e'' f'')"
            title: qsTrc("notation/engravingoptions", "Height")
            hint: qsTrc("notation/engravingoptions",
                        "Times the square root of the length: with 0.5, a slur 16 sp long is 2 sp high.")
            min: 0.05
            max: 2
        }

        EoNumber {
            sid: "slurOverBeamsHeightFactor"
            music: "\\slurUp \\stemUp c'8[( e'8 g'8 c''8])"
            title: qsTrc("notation/engravingoptions", "Flatter along a beam")
            hint: qsTrc("notation/engravingoptions",
                        "Multiplies the height when all notes are beamed on the slur’s side.")
            min: 0.1
            max: 1.5
        }

        EoNumber {
            sid: "slurFlatCurveHandleRatio"
            music: "\\slurFlat c''8( c'' c'' c'' c'' c'' c'' c'')"
            title: qsTrc("notation/engravingoptions", "Flat slurs: roundness of the corners")
            hint: qsTrc("notation/engravingoptions", "For the flat type of slur. Larger is rounder.")
            min: 0.05
            max: 1
        }

        EoNumber {
            sid: "slurMaxHeightToLengthRatio"
            music: "g'16( g''' g') r16"
            musicStyle: ({
                slurCollisionBalanceFree: 0.0,
                slurCollisionBalanceConstrained: 0.0,
                slurCollisionStep: 1.0,
                measureSpacing: 1.2
            })
            title: qsTrc("notation/engravingoptions", "Never higher than")
            hint: qsTrc("notation/engravingoptions", "In slur lengths: with 1, never higher than long.")
            min: 0.1
            max: 3
            step: 0.05
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Keeping clear of the music")

        EoNumber {
            sid: "slurNoteClearance"
            music: "c''4( e''4 g''4 c''4)"
            title: qsTrc("notation/engravingoptions", "Slur to notehead")
            hint: qsTrc("notation/engravingoptions",
                        "Vertical gap to the notes under the slur, not to its first and last note.")
            max: 2
        }

        EoNumber {
            sid: "slurArticulationClearance"
            music: "\\stemUp c''4( d''4-. e''4)"
            title: qsTrc("notation/engravingoptions", "Slur to articulation")
            hint: qsTrc("notation/engravingoptions", "Also to ornaments and tapping signs under the slur.")
            max: 2
        }

        EoNumber {
            sid: "slurItemClearance"
            music: "\\stemDown c''4( \\stemUp d''4 \\stemDown c''4)"
            title: qsTrc("notation/engravingoptions", "Slur to anything else")
            hint: qsTrc("notation/engravingoptions", "Stems, beams, flags, accidentals, rests…")
            max: 2
        }

        EoNumber {
            sid: "slurArcClearanceLengthRatio"
            music: "c''4( d'' a'' d'' c'')"
            musicStyle: ({ slurArcClearanceMax: 2.0 })
            title: qsTrc("notation/engravingoptions", "Extra gap in the middle: grows with length")
            hint: qsTrc("notation/engravingoptions",
                        "By this much for every staff space of length; less for slanted slurs.")
            max: 0.2
            step: 0.005
            decimals: 3
        }

        EoNumber {
            sid: "slurArcClearanceMin"
            music: "c''8( e''8 c''8)"
            musicStyle: ({ slurArcClearanceLengthRatio: 0.0 })
            title: qsTrc("notation/engravingoptions", "Extra gap in the middle: at least")
            max: 2
        }

        EoNumber {
            sid: "slurArcClearanceMax"
            music: "c''1( | d''1 | g'''1 | d''1)"
            title: qsTrc("notation/engravingoptions", "Extra gap in the middle: at most")
            max: 3
        }

        EoGrid {
            title: qsTrc("notation/engravingoptions", "Moving the end point or reshaping the curve")
            hint: qsTrc("notation/engravingoptions",
                        "A slur which runs into notes can lift its end points or bend its curve further out. 0 = the " +
                        "end point stays and only the curve changes; 1 = only the end point moves. Constrained: an " +
                        "end with an accent, ornament or similar mark outside it, the end on the note of a slur " +
                        "which goes on to another system, and the ends of a slur between two staves. Free: the open " +
                        "end at a system break and an end which was slid along a stem. Normal: every other end.")
            rowTitles: [
                qsTrc("notation/engravingoptions", "Constrained end"),
                qsTrc("notation/engravingoptions", "Normal end"),
                qsTrc("notation/engravingoptions", "Free end")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Share of end-point movement")
            ]

            EoNumber {
                sid: "slurCollisionBalanceConstrained"
                music: "c'4( b''4 \\break d'4) c'4"
                systemWidth: 26
                max: 1
            }

            EoNumber {
                sid: "slurCollisionBalanceNormal"
                music: "c''4( g'''4 c''4 c''4)"
                max: 1
            }

            EoNumber {
                sid: "slurCollisionBalanceFree"
                music: "c'4( b''4 \\break d'4) c'4"
                systemWidth: 26
                max: 1
            }
        }

        EoNumber {
            sid: "slurCollisionStep"
            music: "c''8( c'' c'' g'''8 c''8 c''8 c''8 c''8)"
            title: qsTrc("notation/engravingoptions", "Size of an avoiding step")
            hint: qsTrc("notation/engravingoptions",
                        "Small: stays close to the notes but may not clear very high ones. Large: clears more, may " +
                        "stand further off.")
            min: 0.05
            max: 1
        }

        EoNumber {
            sid: "slurCollisionLongSlurLength"
            music: "c''1( | c''1 | g'''1 | c''1)"
            title: qsTrc("notation/engravingoptions", "Larger steps for slurs longer than")
            hint: qsTrc("notation/engravingoptions", "The steps grow with the length.")
            min: 4
            max: 100
            step: 1
        }

        EoNumber {
            sid: "slurCollisionMaxStep"
            music: "c''1( | g'''1 | c''1)"
            musicStyle: ({ slurCollisionLongSlurLength: 2, slurCollisionStep: 0.4 })
            title: qsTrc("notation/engravingoptions", "Largest step")
            min: 0.1
            max: 5
            step: 0.1
        }

        EoNumber {
            sid: "slurSteepAngleLimit"
            music: "\\stemDown c'16[( d' e' b'' c''')] r16 r4"
            musicStyle: ({ measureSpacing: 1.45 })
            title: qsTrc("notation/engravingoptions", "Steep slurs: move the far end too")
            hint: qsTrc("notation/engravingoptions", "From this angle on, so that the slur gets less steep.")
            max: 90
            step: 1
            decimals: 0
            unit: "°"
        }

        EoNumber {
            sid: "slurSlantReductionAngle"
            music: "\\stemDown c''4( d'' e''' e'' f'' g'')"
            title: qsTrc("notation/engravingoptions", "Level a slur which meets a note in its middle")
            hint: qsTrc("notation/engravingoptions",
                        "When it slants by more than this. Its lower end moves out further than the other.")
            min: 0.5
            max: 45
            step: 0.5
            decimals: 1
            unit: "°"
        }

        EoNumber {
            sid: "slurSlantReductionMinLength"
            music: "c''4( e''4 f'''4 g''4 b''4)"
            musicStyle: ({ spacingQuarterNoteSpace: 2.0, slurSlantReductionAngle: 5 })
            title: qsTrc("notation/engravingoptions", "Only for slurs longer than")
            hint: qsTrc("notation/engravingoptions", "For the value above. Shorter slurs keep their slant.")
            max: 40
            step: 0.5
            decimals: 1
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Across systems")
        hint: qsTrc("notation/engravingoptions",
                    "The open end is where a slur breaks off at the end of a system or goes on in the next.")
        music: "c'4( d'4 \\break e'4) f'4"
        systemWidth: 26

        EoNumber {
            sid: "slurContinuedEndOffset"
            music: "c'4( d'4 \\break e'4) f'4"
            systemWidth: 26
            title: qsTrc("notation/engravingoptions", "Open end to the chord beside it")
            hint: qsTrc("notation/engravingoptions", "Vertical gap on the notehead side.")
            max: 2
        }

        EoNumber {
            sid: "slurContinuedMaxHeightDiff"
            music: "c'''4( d'4 \\break e'4) f'4"
            systemWidth: 26
            title: qsTrc("notation/engravingoptions", "Open end at the end of a system: drop at most")
            hint: qsTrc("notation/engravingoptions",
                        "It follows the last chord towards the staff, up to this much below the start of the slur.")
            max: 10
            step: 0.25
        }

        EoNumber {
            sid: "slurContinuedSingleChordRise"
            music: "c'4( \\break e'4) f'4 r4"
            systemWidth: 26
            title: qsTrc("notation/engravingoptions", "Open end with a single chord: rise")
            hint: qsTrc("notation/engravingoptions",
                        "When the slur begins on the last chord of a system or ends on the first of the next.")
            max: 2
        }

        EoToggle {
            sid: "angleHangingSlursAwayFromStaff"
            music: "c'4( d'4 \\break e'4) f'4"
            systemWidth: 26
            title: qsTrc("notation/engravingoptions", "Open ends point away from the staff")
            hint: qsTrc("notation/engravingoptions", "At system breaks, repeats and voltas.")
        }

        EoNumber {
            sid: "slurHangingEndHeight"
            musicStyle: ({ angleHangingSlursAwayFromStaff: true })
            title: qsTrc("notation/engravingoptions", "By at least")
            hint: qsTrc("notation/engravingoptions", "Only with ‘Open ends point away from the staff’.")
            max: 4
            step: 0.1
            enabled: Boolean(page.value("angleHangingSlursAwayFromStaff"))
        }

        EoToggle {
            sid: "slurTieExtendToSystemEndBarline"
            music: "c'4( d'4 \\break e'4 f'4)"
            systemWidth: 26
            title: qsTrc("notation/engravingoptions", "Draw slurs and ties up to the last barline")
            hint: qsTrc("notation/engravingoptions", "Off: they stop a little before it.")
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Tapping half slurs")
        music: "c'4 \\tapping left"

        EoNumber {
            sid: "tappingHalfSlurLength"
            music: "c'4 \\tapping left"
            title: qsTrc("notation/engravingoptions", "Length")
            hint: qsTrc("notation/engravingoptions", "Of the half slur before a left-hand tapped note.")
            min: 0.5
            max: 10
            step: 0.1
        }

        EoNumber {
            sid: "tappingHalfSlurHeight"
            music: "c'4 \\tapping left"
            title: qsTrc("notation/engravingoptions", "Height", "slur height")
            hint: qsTrc("notation/engravingoptions", "On the standard staff.")
            min: 0.1
            max: 3
        }

        EoNumber {
            sid: "tappingHalfSlurHeightTab"
            music: "\\tab c'4 \\tapping left"
            title: qsTrc("notation/engravingoptions", "Height (tablature)")
            hint: qsTrc("notation/engravingoptions", "On tablature.")
            min: 0.1
            max: 3
        }
    }
}
