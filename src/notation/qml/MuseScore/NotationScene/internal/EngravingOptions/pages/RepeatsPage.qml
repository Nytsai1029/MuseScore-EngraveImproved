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

    code: "repeats"
    legacyCodes: ["repeats"]
    title: qsTrc("EditStyleBase", "Repeats")
    group: qsTrc("notation/engravingoptions", "Signs")

    EoSection {
        title: qsTrc("notation/engravingoptions", "Measure repeats")
        music: "c''2 | c''2 | \\measureRepeat 2"

        EoNumber {
            sid: "measureRepeatNumberPos"
            title: qsTrc("notation", "Number position:")
            hint: qsTrc("notation/engravingoptions",
                        "Height of the number over a measure repeat sign, measured from the top staff line; negative " +
                        "values move it up.")
            min: -99
            step: 0.5
            unit: qsTrc("global", "sp")
        }

        EoToggle {
            sid: "oneMeasureRepeatShow1"
            music: "c''4 c''4 c''4 c''4 | \\measureRepeat 1"
            musicStyle: ({ mrNumberSeries: false })
            title: qsTrc("notation/engravingoptions", "‘1’ above 1-measure repeats")
            hint: qsTrc("notation/engravingoptions", "Not while consecutive repeats are numbered.")
            enabled: !Boolean(page.value("mrNumberSeries"))
        }

        EoToggle {
            sid: "fourMeasureRepeatShowExtenders"
            music: "c''4 | c''4 | c''4 | c''4 | \\measureRepeat 4"
            title: qsTrc("notation/engravingoptions", "Lines beside a 4-measure repeat")
            hint: qsTrc("notation/engravingoptions", "They cover all four measures, which must be on one system.")
        }

        EoToggle {
            sid: "mrNumberSeries"
            music: "c''4 | \\measureRepeat 1 \\measureRepeat 1 \\measureRepeat 1 \\measureRepeat 1 \\measureRepeat 1"
            title: qsTrc("notation/engravingoptions", "Number consecutive repeats")
            hint: qsTrc("notation/engravingoptions",
                        "For runs of 1-measure repeats, so that players can count along.")
        }

        EoNumber {
            sid: "mrNumberEveryXMeasures"
            music: "c''4 | \\measureRepeat 1 \\measureRepeat 1 \\measureRepeat 1 \\measureRepeat 1 \\measureRepeat 1"
            musicStyle: ({ mrNumberSeries: true })
            title: qsTrc("notation/engravingoptions", "Show the count every … measures")
            hint: qsTrc("notation/engravingoptions", "4 marks the 4th, 8th, 12th…")
            min: 1
            max: 99
            step: 1
            decimals: 0
            enabled: Boolean(page.value("mrNumberSeries"))
        }

        EoToggle {
            sid: "mrNumberSeriesWithParentheses"
            music: "c''4 | \\measureRepeat 1 \\measureRepeat 1 \\measureRepeat 1 \\measureRepeat 1 \\measureRepeat 1"
            musicStyle: ({ mrNumberSeries: true })
            title: qsTrc("notation/engravingoptions", "Count in parentheses")
            hint: qsTrc("notation/engravingoptions", "As (4), (8), (12).")
            enabled: Boolean(page.value("mrNumberSeries"))
        }

        EoChoice {
            sid: "mrNumberSeriesFirstNumber"
            music: "c''4 | \\measureRepeat 1 \\measureRepeat 1 \\measureRepeat 1 \\measureRepeat 1 \\measureRepeat 1"
            musicStyle: ({ mrNumberSeries: true })
            title: qsTrc("notation/engravingoptions", "Count starts with")
            hint: qsTrc("notation/engravingoptions",
                        "Whether the written-out measure is number 1, or the first repeat sign.")
            choices: [
                { value: 1, title: "1" },
                { value: 2, title: "2" }
            ]
            enabled: Boolean(page.value("mrNumberSeries"))
        }

        EoToggle {
            sid: "twoMeasureRepeatShowNumber"
            title: qsTrc("notation/engravingoptions", "‘2’ above 2-measure repeats")
        }

        EoToggle {
            sid: "fourMeasureRepeatShowNumber"
            music: "c''4 | c''4 | c''4 | c''4 | \\measureRepeat 4"
            title: qsTrc("notation/engravingoptions", "‘4’ above 4-measure repeats")
        }

        EoNumber {
            sid: "measureRepeatExtenderGap"
            music: "c''4 | c''4 | c''4 | c''4 | \\measureRepeat 4"
            musicStyle: ({ fourMeasureRepeatShowExtenders: true })
            title: qsTrc("notation/engravingoptions", "Sign to the lines beside it")
            max: 4
            step: 0.05
            enabled: Boolean(page.value("fourMeasureRepeatShowExtenders"))
        }

        EoNumber {
            sid: "measureRepeatNumberOneLineStaffOffset"
            music: "\\lines 1 f''2 | f''2 | \\measureRepeat 2"
            title: qsTrc("notation/engravingoptions", "Number higher on a one-line staff")
            hint: qsTrc("notation/engravingoptions", "Clears the barlines, which reach beyond the line.")
            max: 6
            step: 0.1
            decimals: 1
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Repeat play count")
        music: "\\bar \".|:\" c''2 c''2 \\bar \":|.\" \\playCount 3 c''2 c''2"

        EoToggle {
            sid: "repeatPlayCountShow"
            title: qsTrc("notation/engravingoptions", "Write the number of times at repeats")
            hint: qsTrc("notation/engravingoptions",
                        "As ‘3×’, above end-repeat barlines played three times or more.")
        }

        EoToggle {
            sid: "repeatPlayCountShowSingleRepeats"
            music: "\\bar \".|:\" c''2 c''2 \\bar \":|.\" c''2 c''2"
            musicStyle: ({ repeatPlayCountShow: true })
            title: qsTrc("notation/engravingoptions", "Also at simple repeats")
            hint: qsTrc("notation/engravingoptions", "As ‘2×’.")
            enabled: Boolean(page.value("repeatPlayCountShow"))
        }

        EoChoice {
            sid: "repeatPlayCountPreset"
            musicStyle: ({ repeatPlayCountShow: true })
            title: qsTrc("notation", "Preset")
            hint: qsTrc("notation/engravingoptions", "Shown here for three times.")
            choices: [
                { value: 0, title: qsTrc("notation/editstyle/repeatplaycount", "x3") },
                { value: 1, title: qsTrc("notation/editstyle/repeatplaycount", "3x") },
                { value: 2, title: qsTrc("notation/editstyle/repeatplaycount", "Play 3 times") },
                { value: 3, title: qsTrc("notation/editstyle/repeatplaycount", "3 repeats") }
            ]
            enabled: Boolean(page.value("repeatPlayCountShow"))
        }

        EoChoice {
            sid: "repeatPlayCountPlacement"
            musicStyle: ({ repeatPlayCountShow: true })
            title: qsTrc("EditStyleBase", "Position:")
            hint: qsTrc("notation/engravingoptions", "Text which was flipped by hand stays.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Above") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Below") }
            ]
            enabled: Boolean(page.value("repeatPlayCountShow"))
        }

        EoNumber {
            sid: "repeatPlayCountMinDistance"
            music: "\\bar \".|:\" c''2 a'''2 \\bar \":|.\" \\playCount 3 c''2 c''2"
            musicStyle: ({ repeatPlayCountShow: true, repeatPlayCountPreset: 2 })
            title: qsTrc("notation/engravingoptions", "Least gap to notes and signs")
            hint: qsTrc("notation/engravingoptions", "Vertical.")
            step: 0.1
            enabled: Boolean(page.value("repeatPlayCountShow"))
        }

        EoLink {
            title: qsTrc("notation", "Edit text style")
            target: "repeat-play-count"
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Jumps and markers")
        music: "\\segno c''2 c''2 \\toCoda | c''1 | \\coda c''4 c''4 c''2 \\jump \"D.S. al Coda\""

        EoNumber {
            sid: "repeatTextBarlinePadding"
            music: "\\instruments 2 \\spanBarlines \\systemObjects 2 c''4 | c''4 \\jump \"D.C.\""
            musicStyle: ({ enableVerticalSpread: false, staffDistance: 3.5, minVerticalDistance: 0.5 })
            title: qsTrc("notation/engravingoptions", "To the barline, on lower staves")
            hint: qsTrc("notation/engravingoptions",
                        "Where the barline comes down from the staff above. At 10 pt; grows with the font.")
            max: 3
        }

        EoChoice {
            sid: "repeatLeftPlacement"
            title: qsTrc("notation/engravingoptions", "Markers: position")
            hint: qsTrc("notation/engravingoptions", "Segno, Coda, Fine, To Coda. Those flipped by hand stay.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Above") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Below") }
            ]
        }

        EoChoice {
            sid: "repeatRightPlacement"
            title: qsTrc("notation/engravingoptions", "Jumps: position")
            hint: qsTrc("notation/engravingoptions", "D.C., D.S. al Coda and so on. Those flipped by hand stay.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Above") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Below") }
            ]
        }

        EoNumber {
            sid: "repeatMinDistance"
            music: "\\segno a'''2 a'''2 | a'''2 \\jump \"D.S.\""
            title: qsTrc("notation/engravingoptions", "Least gap to notes and signs")
            hint: qsTrc("notation/engravingoptions", "Vertical.")
            step: 0.1
        }
    }
}
