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

    code: "measure-number"
    legacyCodes: ["measure-number"]
    title: qsTrc("EditStyleBase", "Measure numbers")
    group: qsTrc("notation/engravingoptions", "Layout")

    EoSection {
        title: qsTrc("notation/engravingoptions", "Measure numbers")
        music: "c''2 c''2 | c''1 | c''1 | c''1"

        EoToggle {
            sid: "showMeasureNumber"
            music: "c''4 c''4 | c''2 | c''2"
            musicStyle: ({ measureNumberSystem: false, measureNumberInterval: 1 })
            title: qsTrc("notation/editstyle/voltas", "Show measure numbers")
        }

        EoToggle {
            sid: "showMeasureNumberOne"
            music: "c''4 c''4 | c''2 | c''2"
            musicStyle: ({ showMeasureNumber: true })
            title: qsTrc("notation/engravingoptions", "Number the first measure too")
            hint: qsTrc("notation/engravingoptions",
                        "Also the first measure of every section. With a regular interval, the numbers become 1, 6, " +
                        "11… instead of 5, 10, 15…")
            enabled: Boolean(page.value("showMeasureNumber"))
        }

        EoChoice {
            sid: "measureNumberSystem"
            music: "c''4 c''4 | c''2 \\break c''2 | c''2"
            systemWidth: 32
            musicStyle: ({ showMeasureNumber: true, measureNumberInterval: 1 })
            title: qsTrc("notation/editstyle/voltas", "Frequency")
            hint: qsTrc("notation/engravingoptions",
                        "Once at the start of every system, or every few measures wherever they fall.")
            choices: [
                { value: true, title: qsTrc("notation/editstyle/voltas", "Start of each system") },
                { value: false, title: qsTrc("notation/engravingoptions", "At a regular interval") }
            ]
            enabled: Boolean(page.value("showMeasureNumber"))
        }

        EoNumber {
            sid: "measureNumberInterval"
            music: "c''4 | c''4 | c''4 | c''4 | c''4 | c''4 | c''4"
            musicStyle: ({ showMeasureNumber: true, measureNumberSystem: false })
            title: qsTrc("notation/engravingoptions", "Interval")
            hint: qsTrc("notation/engravingoptions",
                        "5 numbers the measures 5, 10, 15… Only with ‘At a regular interval’.")
            min: 1
            max: 99
            step: 1
            decimals: 0
            unit: ""
            enabled: Boolean(page.value("showMeasureNumber")) && !Boolean(page.value("measureNumberSystem"))
        }

        EoChoice {
            sid: "measureNumberPlacementMode"
            music: "\\staves 2 c''1 | c''1"
            musicStyle: ({ showMeasureNumber: true, measureNumberSystem: false, measureNumberInterval: 1 })
            title: qsTrc("notation/engravingoptions", "Placement in the system")
            hint: qsTrc("notation/engravingoptions",
                        "Above the top staff, below the bottom staff, at the staves which also show tempo and " +
                        "rehearsal marks, or at every staff.")
            presentation: "dropdown"
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Above system") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Below system") },
                { value: 2, title: qsTrc("notation/engravingoptions", "At system marking positions") },
                { value: 3, title: qsTrc("notation/engravingoptions", "On all staves") }
            ]
            enabled: Boolean(page.value("showMeasureNumber"))
        }

        EoChoice {
            sid: "measureNumberTextStyle"
            music: "c''4 c''4 | c''2 | c''2"
            musicStyle: ({ showMeasureNumber: true, measureNumberSystem: false, measureNumberInterval: 1 })
            title: qsTrc("notation/editstyle/voltas", "Text style")
            hint: qsTrc("notation/engravingoptions",
                        "Sets font, size and frame. ‘Measure number (alternate)’ is a second, bold and framed one.")
            presentation: "dropdown"
            choices: page.model.choices("textStyles")
            enabled: Boolean(page.value("showMeasureNumber"))
        }

        EoLink {
            title: qsTrc("notation/engravingoptions", "Edit measure number text style")
            target: "measure-number"
        }

        EoLink {
            title: qsTrc("notation/engravingoptions", "Edit alternate measure number text style")
            target: "measure-number-alternate"
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Position")
        music: "c''2 c''2 | c''1 | c''1 | c''1"
        musicStyle: ({ showMeasureNumber: true, measureNumberSystem: false, measureNumberInterval: 1 })

        EoChoice {
            sid: "measureNumberVPlacement"
            music: "c''4 c''4 | c''2 | c''2"
            musicStyle: ({
                showMeasureNumber: true,
                measureNumberSystem: false,
                measureNumberInterval: 1,
                measureNumberPlacementMode: 3
            })
            title: qsTrc("notation/engravingoptions", "Above or below the staff")
            hint: qsTrc("notation/engravingoptions", "Only with ‘On all staves’.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Above") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Below") }
            ]
            enabled: Boolean(page.value("showMeasureNumber")) && page.value("measureNumberPlacementMode") === 3
        }

        EoChoice {
            sid: "measureNumberHPlacement"
            music: "c''4 c''4 | c''2 | c''2"
            musicStyle: ({ showMeasureNumber: true, measureNumberSystem: false, measureNumberInterval: 1 })
            title: qsTrc("notation/editstyle/voltas", "Alignment")
            hint: qsTrc("notation/engravingoptions", "Which side of the number stands at the barline or measure.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Left") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Center") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Right") }
            ]
            enabled: Boolean(page.value("showMeasureNumber"))
        }

        EoChoice {
            sid: "measureNumberAlignToBarline"
            music: "c''4 c''4 | c''2 | c''2"
            musicStyle: ({
                showMeasureNumber: true,
                measureNumberSystem: false,
                measureNumberInterval: 1,
                measureNumberHPlacement: 2
            })
            title: qsTrc("notation/editstyle/voltas", "Align")
            hint: qsTrc("notation/engravingoptions",
                        "To the barline, or into the measure after its clef and signatures.")
            choices: [
                { value: true, title: qsTrc("notation/editstyle/voltas", "To the barline") },
                { value: false, title: qsTrc("notation/editstyle/voltas", "To the measure") }
            ]
            enabled: Boolean(page.value("showMeasureNumber"))
        }

        EoGrid {
            rowTitles: [
                qsTrc("notation/engravingoptions", "Offset"),
                qsTrc("notation/engravingoptions", "Offset with the alternate text style")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Above the staff"),
                qsTrc("notation/engravingoptions", "Below the staff")
            ]

            EoOffset {
                sid: "measureNumberPosAbove"
                music: "c''4 c''4 | c''2 | c''2"
                musicStyle: ({ showMeasureNumber: true, measureNumberSystem: false, measureNumberInterval: 1 })
                hint: qsTrc("notation/engravingoptions", "Sideways and up or down; negative goes up.")
                enabled: Boolean(page.value("showMeasureNumber"))
            }

            EoOffset {
                sid: "measureNumberPosBelow"
                music: "c''4 c''4 | c''2 | c''2"
                musicStyle: ({
                    showMeasureNumber: true,
                    measureNumberSystem: false,
                    measureNumberInterval: 1,
                    measureNumberPlacementMode: 1
                })
                hint: qsTrc("notation/engravingoptions", "Sideways and up or down; positive goes down.")
                enabled: Boolean(page.value("showMeasureNumber"))
            }

            EoOffset {
                sid: "measureNumberAlternatePosAbove"
                music: "c''4 c''4 | c''2 | c''2"
                musicStyle: ({
                    showMeasureNumber: true,
                    measureNumberSystem: false,
                    measureNumberInterval: 1,
                    measureNumberTextStyle: 16
                })
                title: qsTrc("notation/engravingoptions", "Offset above the staff with the alternate text style")
                hint: qsTrc("notation/engravingoptions", "Used with ‘Measure number (alternate)’; negative goes up.")
                enabled: Boolean(page.value("showMeasureNumber"))
            }

            EoOffset {
                sid: "measureNumberAlternatePosBelow"
                music: "c''4 c''4 | c''2 | c''2"
                musicStyle: ({
                    showMeasureNumber: true,
                    measureNumberSystem: false,
                    measureNumberInterval: 1,
                    measureNumberTextStyle: 16,
                    measureNumberPlacementMode: 1
                })
                title: qsTrc("notation/engravingoptions", "Offset below the staff with the alternate text style")
                hint: qsTrc("notation/engravingoptions",
                            "Used with ‘Measure number (alternate)’; positive goes down.")
                enabled: Boolean(page.value("showMeasureNumber"))
            }
        }

        EoNumber {
            sid: "measureNumberOneLineStaffOffset"
            music: "\\lines 1 f''1 | f''1 | f''1"
            musicStyle: ({ showMeasureNumber: true, measureNumberSystem: false, measureNumberInterval: 1 })
            title: qsTrc("notation/engravingoptions", "Extra distance on a one-line staff")
            hint: qsTrc("notation/engravingoptions",
                        "There the barlines reach beyond the line, so the numbers start further out.")
            max: 6
            step: 0.1
            enabled: Boolean(page.value("showMeasureNumber"))
        }

        EoNumber {
            sid: "measureNumberMinBarlineDistance"
            music: "\\staves 2 \\spanBarlines c''1 | c''1 | c''1"
            musicStyle: ({
                showMeasureNumber: true,
                measureNumberSystem: false,
                measureNumberInterval: 1,
                measureNumberPlacementMode: 3,
                measureNumberVPlacement: 0,
                measureNumberHPlacement: 0
            })
            title: qsTrc("notation/engravingoptions", "Least gap to a barline between staves")
            hint: qsTrc("notation/engravingoptions",
                        "A number which would touch the barline moves sideways. Centred numbers stay.")
            max: 2
            enabled: Boolean(page.value("showMeasureNumber")) && page.value("measureNumberHPlacement") !== 2
        }

        EoNumber {
            sid: "measureNumberMinDistance"
            music: "c''2 | a'''8 a''' a''' a''' | c''2"
            musicStyle: ({
                showMeasureNumber: true,
                measureNumberSystem: false,
                measureNumberInterval: 1,
                measureNumberAlignToBarline: false,
                measureNumberHPlacement: 2
            })
            title: qsTrc("notation/engravingoptions", "Least gap to notes and signs")
            hint: qsTrc("notation/engravingoptions", "Between the number and what stands between it and the staff.")
            enabled: Boolean(page.value("showMeasureNumber"))
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Measure number ranges at multimeasure rests")
        music: "c''1 | R1 | R1 | R1 | c''1"
        musicStyle: ({ createMultiMeasureRests: true })

        EoToggle {
            sid: "mmRestShowMeasureNumberRange"
            music: "c''1 | R1 | R1 | R1 | c''1"
            musicStyle: ({ createMultiMeasureRests: true })
            title: qsTrc("notation/engravingoptions", "Show the measures a multimeasure rest covers")
            hint: qsTrc("notation/engravingoptions", "As 12–19.")
        }

        EoChoice {
            sid: "mmRestRangeBracketType"
            music: "c''1 | R1 | R1 | R1 | c''1"
            musicStyle: ({ createMultiMeasureRests: true, mmRestShowMeasureNumberRange: true })
            title: qsTrc("notation/editstyle/voltas", "Bracket type")
            hint: qsTrc("notation/engravingoptions", "[12–19], (12–19) or 12–19.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Square brackets") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Parentheses") },
                { value: 2, title: qsTrc("notation/engravingoptions", "None") }
            ]
            enabled: Boolean(page.value("mmRestShowMeasureNumberRange"))
        }

        EoChoice {
            sid: "mmRestRangeTextStyle"
            music: "c''1 | R1 | R1 | R1 | c''1"
            musicStyle: ({ createMultiMeasureRests: true, mmRestShowMeasureNumberRange: true })
            title: qsTrc("notation/editstyle/voltas", "Text style")
            hint: qsTrc("notation/engravingoptions", "Sets font and size.")
            presentation: "dropdown"
            choices: page.model.choices("textStyles")
            enabled: Boolean(page.value("mmRestShowMeasureNumberRange"))
        }

        EoChoice {
            sid: "mmRestRangeVPlacement"
            music: "c''1 | R1 | R1 | R1 | c''1"
            musicStyle: ({ createMultiMeasureRests: true, mmRestShowMeasureNumberRange: true })
            title: qsTrc("notation/engravingoptions", "Above or below the staff")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Above") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Below") }
            ]
            enabled: Boolean(page.value("mmRestShowMeasureNumberRange"))
        }

        EoChoice {
            sid: "mmRestRangeHPlacement"
            music: "c''1 | R1 | R1 | R1 | c''1"
            musicStyle: ({ createMultiMeasureRests: true, mmRestShowMeasureNumberRange: true })
            title: qsTrc("notation/editstyle/voltas", "Alignment")
            hint: qsTrc("notation/engravingoptions",
                        "At the left end, in the middle or at the right end of the measure.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Left") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Center") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Right") }
            ]
            enabled: Boolean(page.value("mmRestShowMeasureNumberRange"))
        }

        EoGrid {
            rowTitles: [
                qsTrc("notation/engravingoptions", "Offset")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Above the staff"),
                qsTrc("notation/engravingoptions", "Below the staff")
            ]

            EoOffset {
                sid: "mmRestRangePosAbove"
                music: "c''1 | R1 | R1 | R1 | c''1"
                musicStyle: ({
                    createMultiMeasureRests: true,
                    mmRestShowMeasureNumberRange: true,
                    mmRestRangeVPlacement: 0
                })
                hint: qsTrc("notation/engravingoptions", "Sideways and up or down; negative goes up.")
                enabled: Boolean(page.value("mmRestShowMeasureNumberRange"))
                         && page.value("mmRestRangeVPlacement") === 0
            }

            EoOffset {
                sid: "mmRestRangePosBelow"
                music: "c''1 | R1 | R1 | R1 | c''1"
                musicStyle: ({
                    createMultiMeasureRests: true,
                    mmRestShowMeasureNumberRange: true,
                    mmRestRangeVPlacement: 1
                })
                hint: qsTrc("notation/engravingoptions", "Sideways and up or down; positive goes down.")
                enabled: Boolean(page.value("mmRestShowMeasureNumberRange"))
                         && page.value("mmRestRangeVPlacement") === 1
            }
        }

        EoText {
            sid: "mmRestRangeSeparator"
            music: "c''1 | R1 | R1 | R1 | c''1"
            musicStyle: ({ createMultiMeasureRests: true, mmRestShowMeasureNumberRange: true })
            title: qsTrc("notation/engravingoptions", "Separator")
            hint: qsTrc("notation/engravingoptions", "Between the first and the last number, as the dash in 12–19.")
            enabled: Boolean(page.value("mmRestShowMeasureNumberRange"))
        }

        EoNumber {
            sid: "mmRestRangeMinDistance"
            music: "c''1 | R1 | R1 | R1 | c''1"
            musicStyle: ({
                createMultiMeasureRests: true,
                mmRestShowMeasureNumberRange: true,
                mmRestRangeVPlacement: 0,
                mmRestNumberPos: -2.0
            })
            title: qsTrc("notation/engravingoptions", "Least gap to notes and signs")
            hint: qsTrc("notation/engravingoptions", "Between the range and what stands between it and the staff.")
            enabled: Boolean(page.value("mmRestShowMeasureNumberRange"))
        }

        EoLink {
            title: qsTrc("notation/engravingoptions", "Edit measure number range text style")
            target: "multimeasure-rest-range"
        }
    }
}
