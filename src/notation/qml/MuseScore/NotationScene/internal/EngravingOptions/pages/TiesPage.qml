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

    code: "ties"
    legacyCodes: ["slurs-and-ties"]
    title: qsTrc("notation/engravingoptions", "Ties")
    group: qsTrc("notation/engravingoptions", "Notes and rests")

    EoSection {
        title: qsTrc("notation/engravingoptions", "Thickness and ends")
        music: "c''2~ c''2"

        EoNumber {
            sid: "tieEndWidth"
            title: qsTrc("notation/editstyle/slursandties", "Line thickness at end:")
            step: 0.01
        }

        EoNumber {
            sid: "tieMidWidth"
            title: qsTrc("notation/editstyle/slursandties", "Line thickness middle:")
            hint: qsTrc("notation/engravingoptions",
                        "Short ties are thinner; see ‘Slurs and ties shorter than this are thinner’ on the Slurs " +
                        "page.")
            step: 0.01
        }

        EoNumber {
            sid: "tieDottedWidth"
            music: "\\tieDotted c''2~ c''2"
            title: qsTrc("notation/engravingoptions", "Thickness of dotted and dashed ties")
            step: 0.01
        }

        EoChoice {
            sid: "tieEndStyle"
            music: "c''4~ c''4"
            musicStyle: ({ tieEndWidth: 0.35, tieMidWidth: 0.35 })
            title: qsTrc("notation/engravingoptions", "End style")
            hint: qsTrc("notation/engravingoptions", "Flat: cut off straight. Rounded: half-round. For solid ties.")
            presentation: "segmented"
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Flat-cut") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Rounded") }
            ]
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Placement")

        EoChoice {
            sid: "tiePlacementSingleNote"
            title: qsTrc("notation", "Placement on single notes:")
            presentation: "tiles"
            music: "a'2~ a'2 | e''2~ e''2"
            hint: qsTrc("notation/engravingoptions", "Outside: above or below the noteheads. Inside: between them.")
            choices: [
                { value: 1, title: qsTrc("notation/engravingoptions", "Inside") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Outside") }
            ]
            tileWidth: 200
            tileHeight: 96
        }

        EoChoice {
            sid: "tiePlacementChord"
            title: qsTrc("notation/engravingoptions", "Placement on chords")
            presentation: "tiles"
            music: "<c'' e'' g''>2~ <c'' e'' g''>2"
            hint: qsTrc("notation/engravingoptions",
                        "The same for chords. Outside: only the top and bottom ties leave the chord; inner ones may " +
                        "still start beside their notehead.")
            choices: [
                { value: 1, title: qsTrc("notation/engravingoptions", "Inside") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Outside") }
            ]
            tileWidth: 200
            tileHeight: 120
        }

        EoChoice {
            sid: "tieDotsPlacement"
            title: qsTrc("notation", "Placement of inner ties with respect to augmentation dots:")
            presentation: "tiles"
            music: "<a' c'' e''>4.~ <a' c'' e''>4."
            hint: qsTrc("notation/engravingoptions",
                        "For ties which start beside a dotted note. Automatic: after the dot only if it is in the " +
                        "way.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Auto") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Always before dots") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Always after dots") }
            ]
            tileWidth: 200
            tileHeight: 96
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Connection and end points")
        music: situation.value === "inner"
               ? (notePos.value === "space"
                  ? "$startStem $tieDir <a' c''~ e''>2 $endStem <a' c'' e''>2"
                  : "$startStem $tieDir <g' b'~ d''>2 $endStem <g' b' d''>2")
               : situation.value === "second"
               ? (notePos.value === "space"
                  ? "$startStem $tieDir <f' a'~ b'~ c''~ e''>2 $endStem <f' a' b' c'' e''>2"
                  : "$startStem $tieDir <e' g'~ a'~ b'~ d''>2 $endStem <e' g' a' b' d''>2")
               : (notePos.value === "space"
                  ? "$startStem $tieDir c''2~ $endStem c''2"
                  : "$startStem $tieDir b'2~ $endStem b'2")

        EoContext {
            id: situation

            title: qsTrc("notation/engravingoptions", "Show the option on")
            value: "single"
            choices: [
                { value: "single", title: qsTrc("notation/engravingoptions", "Single note / outer note of a chord") },
                { value: "inner", title: qsTrc("notation/engravingoptions", "Inner note of a chord") },
                { value: "second", title: qsTrc("notation/engravingoptions", "Inner second") }
            ]
        }

        EoContext {
            id: notePos

            title: qsTrc("notation/engravingoptions", "Note position")
            value: "line"
            choices: [
                { value: "line", title: qsTrc("notation/engravingoptions", "Line note") },
                { value: "space", title: qsTrc("notation/engravingoptions", "Space note") }
            ]
        }

        EoContext {
            id: startStem

            variable: "startStem"
            title: qsTrc("notation/engravingoptions", "Start stem")
            value: "auto"
            choices: [
                { value: "auto", title: qsTrc("notation/engravingoptions", "Auto"), music: "\\stemNeutral" },
                { value: "up", title: qsTrc("notation/engravingoptions", "Up"), music: "\\stemUp" },
                { value: "down", title: qsTrc("notation/engravingoptions", "Down"), music: "\\stemDown" }
            ]
        }

        EoContext {
            id: tieDir

            variable: "tieDir"
            title: qsTrc("notation/engravingoptions", "Tie direction")
            value: "auto"
            choices: [
                { value: "auto", title: qsTrc("notation/engravingoptions", "Auto"), music: "\\tieAuto" },
                { value: "up", title: qsTrc("notation/engravingoptions", "Up"), music: "\\tieUp" },
                { value: "down", title: qsTrc("notation/engravingoptions", "Down"), music: "\\tieDown" }
            ]
        }

        EoContext {
            id: endStem

            variable: "endStem"
            title: qsTrc("notation/engravingoptions", "End stem")
            value: "auto"
            choices: [
                { value: "auto", title: qsTrc("notation/engravingoptions", "Auto"), music: "\\stemNeutral" },
                { value: "up", title: qsTrc("notation/engravingoptions", "Up"), music: "\\stemUp" },
                { value: "down", title: qsTrc("notation/engravingoptions", "Down"), music: "\\stemDown" }
            ]
        }

        EoNumber {
            sid: "tieEndpointYOffset"
            title: qsTrc("notation/engravingoptions", "End to notehead, vertically")
            hint: qsTrc("notation/engravingoptions",
                        "Outside ties: from the top or bottom of the notehead. Inside ties: from its middle.")
            max: 1
        }

        EoNumber {
            sid: "tieOutsideInset"
            title: qsTrc("notation/engravingoptions", "Outside tie: ends move in by")
            hint: qsTrc("notation/engravingoptions", "From the middle of the notehead towards the other note.")
            max: 1
        }

        EoNumber {
            sid: "tieOutsideInsetChord"
            music: "<c' g' c''>1~ <c' g' c''>1"
            musicStyle: ({ tiePlacementChord: 2 })
            title: qsTrc("notation/engravingoptions", "Outside tie: ends move in past another note")
            hint: qsTrc("notation/engravingoptions",
                        "Used in a chord when another notehead is right above or below.")
            max: 1.5
        }

        EoNumber {
            sid: "tieInsideInset"
            music: "$startStem $tieDir c''2~ $endStem c''2"
            musicStyle: ({ tiePlacementSingleNote: 1 })
            title: qsTrc("notation/engravingoptions", "Inside tie to notehead")
            hint: qsTrc("notation/engravingoptions", "Sideways gap.")
            max: 1
        }

        EoGrid {
            title: qsTrc("notation/engravingoptions", "Horizontal end-point offset")
            hint: qsTrc("notation/engravingoptions",
                        "Moves both ends towards the middle of the tie; negative moves them out. Not on tablature.")
            rowTitles: [
                qsTrc("notation/engravingoptions", "Single note / outer note of a chord"),
                qsTrc("notation/engravingoptions", "Inner note of a chord"),
                qsTrc("notation/engravingoptions", "Inner second")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Line note"),
                qsTrc("notation/engravingoptions", "Space note")
            ]

            EoNumber {
                sid: "tieOuterLineNoteOffsetX"
                music: "$startStem $tieDir b'2~ $endStem b'2"
                min: -1
                max: 1
            }

            EoNumber {
                sid: "tieOuterSpaceNoteOffsetX"
                music: "$startStem $tieDir c''2~ $endStem c''2"
                min: -1
                max: 1
            }

            EoNumber {
                sid: "tieInnerLineNoteOffsetX"
                music: "$startStem $tieDir <g' b'~ d''>2 $endStem <g' b' d''>2"
                min: -1
                max: 1
            }

            EoNumber {
                sid: "tieInnerSpaceNoteOffsetX"
                music: "$startStem $tieDir <a' c''~ e''>2 $endStem <a' c'' e''>2"
                min: -1
                max: 1
            }

            EoNumber {
                sid: "tieSecondLineNoteOffsetX"
                music: "$startStem $tieDir <e' g'~ a'~ b'~ d''>2 $endStem <e' g' a' b' d''>2"
                min: -1
                max: 1
            }

            EoNumber {
                sid: "tieSecondSpaceNoteOffsetX"
                music: "$startStem $tieDir <f' a'~ b'~ c''~ e''>2 $endStem <f' a' b' c'' e''>2"
                min: -1
                max: 1
            }
        }

        EoGrid {
            title: qsTrc("notation/engravingoptions", "Vertical end-point offset")
            hint: qsTrc("notation/engravingoptions",
                        "Moves both ends away from the notehead; negative moves them closer. Added to ‘End to " +
                        "notehead’. Not on tablature.")
            rowTitles: [
                qsTrc("notation/engravingoptions", "Single note / outer note of a chord"),
                qsTrc("notation/engravingoptions", "Inner note of a chord"),
                qsTrc("notation/engravingoptions", "Inner second")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Line note"),
                qsTrc("notation/engravingoptions", "Space note")
            ]

            EoNumber {
                sid: "tieOuterLineNoteOffsetY"
                music: "$startStem $tieDir b'2~ $endStem b'2"
                min: -1
                max: 1
            }

            EoNumber {
                sid: "tieOuterSpaceNoteOffsetY"
                music: "$startStem $tieDir c''2~ $endStem c''2"
                min: -1
                max: 1
            }

            EoNumber {
                sid: "tieInnerLineNoteOffsetY"
                music: "$startStem $tieDir <g' b'~ d''>2 $endStem <g' b' d''>2"
                min: -1
                max: 1
            }

            EoNumber {
                sid: "tieInnerSpaceNoteOffsetY"
                music: "$startStem $tieDir <a' c''~ e''>2 $endStem <a' c'' e''>2"
                min: -1
                max: 1
            }

            EoNumber {
                sid: "tieSecondLineNoteOffsetY"
                music: "$startStem $tieDir <e' g'~ a'~ b'~ d''>2 $endStem <e' g' a' b' d''>2"
                min: -1
                max: 1
            }

            EoNumber {
                sid: "tieSecondSpaceNoteOffsetY"
                music: "$startStem $tieDir <f' a'~ b'~ c''~ e''>2 $endStem <f' a' b' c'' e''>2"
                min: -1
                max: 1
            }
        }

        EoNumber {
            sid: "tieSlashNoteheadCenterOffset"
            music: "\\slash b'4~ \\slash b'4 \\slash b'4~ \\slash b'4"
            title: qsTrc("notation/engravingoptions", "Slash noteheads: end to the tip of the slash")
            hint: qsTrc("notation/engravingoptions", "Measured inwards from the tip.")
            min: -1
            max: 1
            step: 0.05
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "What the ends keep clear of")

        EoNumber {
            sid: "tieItemPadding"
            music: "<c' e'>4~ <c' e'>4"
            title: qsTrc("notation/engravingoptions", "End to a dot, accidental or stem")
            hint: qsTrc("notation/engravingoptions", "Sideways gap when one of them is in the way.")
            max: 1
        }

        EoNumber {
            sid: "tieAdjacentTieInset"
            music: "c''4~ c''4~ c''4"
            title: qsTrc("notation/engravingoptions", "Two ties meeting on a note")
            hint: qsTrc("notation/engravingoptions",
                        "Each end moves this much further from the middle of the notehead. For outside ties.")
            max: 1
        }

        EoNumber {
            sid: "tieLedgerLineMargin"
            music: "<a, b, c'>2~ <a, b, c'>2"
            title: qsTrc("notation/engravingoptions", "End to ledger line")
            hint: qsTrc("notation/engravingoptions", "A closer end moves back.")
            max: 1
        }

        EoNumber {
            sid: "tieEndpointStaffLineMargin"
            music: "d''2~ d''2"
            title: qsTrc("notation/engravingoptions", "End to staff line")
            hint: qsTrc("notation/engravingoptions", "A closer end moves to the other side of the line.")
            max: 0.45
            step: 0.025
            decimals: 3
        }

        EoNumber {
            sid: "tieItemDetectionMarginArcSide"
            music: "<e'~ g'~ b'>2 <e' g' bes'>2"
            musicStyle: ({ tiePlacementChord: 1, tieEndpointYOffset: -0.25 })
            title: qsTrc("notation/engravingoptions", "Avoid signs this far on the curved side")
            hint: qsTrc("notation/engravingoptions", "Signs within this height of the end make it stop earlier.")
            max: 2
            step: 0.05
        }

        EoNumber {
            sid: "tieItemDetectionMarginOppositeSide"
            music: "<e' g'~ c''>2 <e' g' ces''>2"
            musicStyle: ({ tiePlacementChord: 1, tieEndpointYOffset: -0.5 })
            title: qsTrc("notation/engravingoptions", "Avoid signs this far on the other side")
            hint: qsTrc("notation/engravingoptions", "The same on the side the tie curves away from.")
            max: 2
            step: 0.05
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Curve shape")
        showsControlPoints: true
        music: curveSpan.value === "short" ? "c''8~ c''8 r4"
               : curveSpan.value === "medium" ? "c''2~ c''2"
               : "c''1~ | c''1"

        EoContext {
            id: curveSpan

            title: qsTrc("notation/engravingoptions", "Reference length")
            value: "medium"
            choices: [
                { value: "short", title: qsTrc("notation/engravingoptions", "Short") },
                { value: "medium", title: qsTrc("notation/engravingoptions", "Medium") },
                { value: "long", title: qsTrc("notation/engravingoptions", "Long") }
            ]
        }

        EoToggle {
            sid: "tieCurveByReferenceSpans"
            music: "c''16~ c''16 c''4~ c''4 c''2~ c''2"
            title: qsTrc("notation/engravingoptions", "Set the curve by three examples")
            hint: qsTrc("notation/engravingoptions",
                        "On: draw a short, a medium and a long tie below; all others are in between. Off: the " +
                        "values further down.")
        }

        EoCurveSet {
            title: qsTrc("notation/engravingoptions", "Reference spans")
            hint: qsTrc("notation/engravingoptions", "Length, height and distance of the two control points.")
            curvesEnabled: Boolean(page.value("tieCurveByReferenceSpans"))
            previewContext: curveSpan
            curves: [
                {
                    title: qsTrc("notation/engravingoptions", "Short"),
                    spanSid: "tieShortSpan",
                    heightSid: "tieShortHeight",
                    distanceSid: "tieShortControlDistance"
                },
                {
                    title: qsTrc("notation/engravingoptions", "Medium"),
                    spanSid: "tieMediumSpan",
                    heightSid: "tieMediumHeight",
                    distanceSid: "tieMediumControlDistance"
                },
                {
                    title: qsTrc("notation/engravingoptions", "Long"),
                    spanSid: "tieLongSpan",
                    heightSid: "tieLongHeight",
                    distanceSid: "tieLongControlDistance"
                }
            ]
        }

        EoNumber {
            sid: "tieShoulderHeightFactor"
            enabled: !Boolean(page.value("tieCurveByReferenceSpans"))
            title: qsTrc("notation/engravingoptions", "Longer ties rise by")
            hint: qsTrc("notation/engravingoptions", "0 keeps all ties equally high.")
            max: 2
        }

        EoNumber {
            sid: "tieShoulderHeightReferenceLength"
            music: "a''2~ a''2"
            enabled: !Boolean(page.value("tieCurveByReferenceSpans"))
            title: qsTrc("notation/engravingoptions", "Start to rise from this length")
            hint: qsTrc("notation/engravingoptions", "Shorter ties have the smallest height.")
            max: 5
            step: 0.1
            decimals: 1
        }

        EoNumber {
            sid: "tieShoulderWidth"
            enabled: !Boolean(page.value("tieCurveByReferenceSpans"))
            title: qsTrc("notation/engravingoptions", "Fullness")
            hint: qsTrc("notation/engravingoptions", "Larger: steep ends and a flat middle. Smaller: pointed.")
            max: 1
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Gaps at signatures")
        music: "c''2~ | \\key 2 c''2"

        EoToggle {
            sid: "tieGapAtKeySig"
            music: "c''2~ | \\key 2 c''2"
            title: qsTrc("notation/engravingoptions", "Break the tie at a key signature")
            hint: qsTrc("notation/engravingoptions", "So that the tie does not cross its accidentals.")
        }

        EoNumber {
            sid: "tieGapAtKeySigPadding"
            music: "c''2~ | \\key 2 c''2"
            musicStyle: ({ tieGapAtKeySig: true })
            enabled: Boolean(page.value("tieGapAtKeySig"))
            title: qsTrc("notation/engravingoptions", "Free space around the key signature")
            min: 0
            max: 1
            step: 0.01
            decimals: 2
        }

        EoToggle {
            sid: "tieGapAtTimeSig"
            music: "b'2~ | \\time 3/4 b'2 r4"
            title: qsTrc("notation/engravingoptions", "Break the tie at a time signature")
            hint: qsTrc("notation/engravingoptions", "So that the tie does not cross its numbers.")
        }

        EoNumber {
            sid: "tieGapAtTimeSigPadding"
            music: "b'2~ | \\time 3/4 b'2 r4"
            musicStyle: ({ tieGapAtTimeSig: true })
            enabled: Boolean(page.value("tieGapAtTimeSig"))
            title: qsTrc("notation/engravingoptions", "Free space around the time signature")
            min: 0
            max: 1
            step: 0.01
            decimals: 2
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Length and limits")
        music: "c''2~ c''2 | c'4 \\laissezVibrer"

        EoNumber {
            sid: "minTieLength"
            music: "<c'' e'' g''>16~ <c'' e'' g''>16 r8 r2"
            title: qsTrc("notation/engravingoptions", "Shortest tie")
            hint: qsTrc("notation/engravingoptions", "Tied notes move apart until the tie is this long.")
            step: 0.1
        }

        EoNumber {
            sid: "minHangingTieLength"
            music: "c''16~ \\break c''16 r8 r2"
            systemWidth: 14
            title: qsTrc("notation/engravingoptions", "Shortest half tie")
            hint: qsTrc("notation/engravingoptions", "At a system break, and into or out of a repeat or volta.")
            step: 0.1
        }

        EoNumber {
            sid: "tieMinShoulderHeight"
            title: qsTrc("notation/engravingoptions", "Smallest height")
            hint: qsTrc("notation/engravingoptions",
                        "Measured at the control points; the arc itself rises three quarters of it.")
        }

        EoNumber {
            sid: "tieMaxShoulderHeight"
            music: "c''1~ | c''1"
            musicStyle: ({ tieCurveByReferenceSpans: false, tieShoulderHeightFactor: 1.5 })
            title: qsTrc("notation/engravingoptions", "Greatest height")
            hint: qsTrc("notation/engravingoptions", "However long the tie is.")
        }

        EoNumber {
            sid: "tieStackedClearance"
            music: "<c'' d'' e'' f''>2~ <c'' d'' e'' f''>2"
            title: qsTrc("notation/engravingoptions", "Gap between ties of a chord")
            hint: qsTrc("notation/engravingoptions", "Neighbouring arcs which curve the same way are pushed apart.")
            max: 1
            step: 0.025
            decimals: 3
        }

        EoNumber {
            sid: "tieArcStaffLineMargin"
            music: "c''2~ c''2"
            title: qsTrc("notation/engravingoptions", "Arc to staff line")
            hint: qsTrc("notation/engravingoptions", "The tie gets a little higher or flatter to keep it.")
            max: 0.45
            step: 0.025
            decimals: 3
            showsDimension: false
        }

        EoNumber {
            sid: "tieArcStaffLineMarginShort"
            music: "a'8~ a'8 c''8~ c''8"
            title: qsTrc("notation/engravingoptions", "Arc to staff line, short ties")
            max: 0.45
            step: 0.025
            decimals: 3
        }

        EoNumber {
            sid: "tieArcStaffLineShortLength"
            music: "b'4~ b'4"
            musicStyle: ({
                spacingQuarterNoteSpace: 4.0,
                tieArcStaffLineMargin: 0.35,
                tieArcStaffLineMarginShort: 0.05
            })
            title: qsTrc("notation/engravingoptions", "Short means shorter than")
            hint: qsTrc("notation/engravingoptions", "For the value above.")
            max: 20
            step: 0.5
        }

        EoNumber {
            sid: "tieSmallMaxLength"
            music: "<d' g'~ b'>16 <d' g' b'>16 r8 r4"
            musicStyle: ({ measureSpacing: 0.96 })
            title: qsTrc("notation/engravingoptions", "Small tie: shorter than")
            hint: qsTrc("notation/engravingoptions",
                        "A small tie moves into the staff space instead of changing its shape.")
            max: 6
            step: 0.1
            decimals: 1
        }

        EoNumber {
            sid: "tieSmallMaxHeight"
            music: "<d' g' b'>8~ <d' g' b'>8"
            musicStyle: ({
                tieMinShoulderHeight: 0.6,
                spacingQuarterNoteSpace: 2.0,
                minTieLength: 2.0,
                tiePlacementChord: 1
            })
            title: qsTrc("notation/engravingoptions", "Small tie: and lower than")
            hint: qsTrc("notation/engravingoptions", "Both limits must be met. Height includes the thickness.")
            max: 2
            step: 0.05
        }

        EoNumber {
            sid: "tieMaxArcCorrectionRatio"
            music: "b'2~ b'2"
            musicStyle: ({ tieArcStaffLineMargin: 0.8 })
            title: qsTrc("notation/engravingoptions", "Most change of height near a staff line")
            hint: qsTrc("notation/engravingoptions",
                        "As a part of the tie’s height. What is missing is made up by moving the whole tie.")
            max: 2
            step: 0.05
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Laissez vibrer")
        music: "c''2 \\laissezVibrer"

        EoToggle {
            sid: "laissezVibUseSmuflSym"
            music: "c''2 \\laissezVibrer"
            title: qsTrc("notation/engravingoptions", "Use the font’s sign")
            hint: qsTrc("notation/engravingoptions", "Fixed length and shape instead of a drawn curve.")
        }

        EoNumber {
            sid: "minLaissezVibLength"
            music: "c''2 \\laissezVibrer"
            musicStyle: ({ laissezVibUseSmuflSym: false })
            title: qsTrc("notation/engravingoptions", "Length")
            hint: qsTrc("notation/engravingoptions",
                        "In a chord all signs end at the same place, so some are longer.")
            step: 0.1
            enabled: !Boolean(page.value("laissezVibUseSmuflSym"))
        }

        EoNumber {
            sid: "laissezVibParenthesisPadding"
            music: "\\parenthesize <c'' e'' g''>2 \\laissezVibrer"
            title: qsTrc("notation/engravingoptions", "Start to a parenthesis")
            hint: qsTrc("notation/engravingoptions", "Vertical gap for notes in parentheses.")
            max: 1
        }

        EoNumber {
            sid: "laissezVibNoteDistance"
            music: "e'16 \\laissezVibrer e'16 r8 r4"
            title: qsTrc("notation/engravingoptions", "End to the next note")
            hint: qsTrc("notation/engravingoptions", "Also to a rest. The music gets wider if needed.")
            max: 5
        }

        EoNumber {
            sid: "laissezVibAccidentalDistance"
            music: "c''16 \\laissezVibrer cis''16 r8 r4"
            title: qsTrc("notation/engravingoptions", "End to the next accidental")
            max: 5
        }

        EoNumber {
            sid: "laissezVibStemDistance"
            music: "c''16 \\laissezVibrer \\stemUp e'16 r8 r4"
            title: qsTrc("notation/engravingoptions", "End to the next stem")
            max: 5
        }

        EoNumber {
            sid: "laissezVibBarlineDistance"
            music: "r8. c''16 \\laissezVibrer | c''4"
            title: qsTrc("notation/engravingoptions", "End to the barline")
            max: 5
        }
    }
}
