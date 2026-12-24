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

    code: "rests"
    legacyCodes: ["rests"]
    title: qsTrc("EditStyleBase", "Rests")
    group: qsTrc("notation/engravingoptions", "Notes and rests")

    EoSection {
        title: qsTrc("notation/engravingoptions", "Rests in voices")
        music: "<< { R1 } \\\\ { c'4 e'4 c'''4 e'4 } >>"

        EoChoice {
            sid: "multiVoiceRestTwoSpaceOffset"
            music: "<< { r4 r4 r2 } \\\\ { c'4 d'4 e'2 } >>"
            title: qsTrc("EditStyleBase", "Default vertical offset:")
            hint: qsTrc("notation/engravingoptions",
                        "How far a rest moves up (voices 1 and 3) or down (voices 2 and 4) when several voices " +
                        "share the staff.")
            presentation: "tiles"
            choices: [
                { value: false, title: qsTrc("notation/engravingoptions", "1 space") },
                { value: true, title: qsTrc("notation/engravingoptions", "2 spaces") }
            ]
        }

        EoToggle {
            sid: "mergeMatchingRests"
            music: "<< { r4 c''4 r2 } \\\\ { r4 g'4 r2 } >>"
            title: qsTrc("notation/engravingoptions", "One rest when all voices rest")
            hint: qsTrc("notation/engravingoptions", "For rests of equal length at the same moment.")
        }

        EoNumber {
            sid: "restChordMinClearance"
            music: "<< { r8 r8 r4 r2 } \\\\ { b'4 r4 r2 } >>"
            title: qsTrc("notation/engravingoptions", "Rest to a note of another voice")
            hint: qsTrc("notation/engravingoptions",
                        "Vertical gap; with less, the rest moves further away. For all rests except whole and half.")
            max: 2
        }

        EoNumber {
            sid: "restChordMinClearanceWholeHalf"
            music: "<< { r2 r2 } \\\\ { \\small b'2 r2 } >>"
            musicStyle: ({ smallNoteMag: 0.6 })
            title: qsTrc("notation/engravingoptions", "Whole or half rest to a note of another voice")
            hint: qsTrc("notation/engravingoptions",
                        "Vertical gap. They hang on a staff line, so they move by whole spaces.")
            max: 2
        }

        EoNumber {
            sid: "restRestMinClearance"
            music: "<< { r4 r4 r4 r4 } \\\\ { r1 } >>"
            title: qsTrc("notation/engravingoptions", "Rest to a rest of another voice")
            hint: qsTrc("notation/engravingoptions", "Vertical gap; with less, both move apart.")
            max: 2
        }

        EoNumber {
            sid: "fullMeasureRestMinHorizontalClearance"
            music: "<< { R1 } \\\\ { c'''4 c'4 c'4 c'4 } >>"
            musicStyle: ({ spacingQuarterNoteSpace: 4.0 })
            title: qsTrc("notation/engravingoptions", "Full-measure rest: notes this near count")
            hint: qsTrc("notation/engravingoptions",
                        "Notes of other voices further away sideways do not push the rest up or down.")
            max: 10
            step: 0.25
        }

        EoNumber {
            sid: "fullMeasureRestMinVerticalClearance"
            music: "<< { R1 } \\\\ { c'4 e'4 c'''4 e'4 } >>"
            title: qsTrc("notation/engravingoptions", "Full-measure rest to those notes")
            hint: qsTrc("notation/engravingoptions", "Vertical gap; the rest moves by whole spaces to keep it.")
            max: 3
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Multimeasure rests")

        EoToggle {
            sid: "createMultiMeasureRests"
            music: "R1 | R1 | R1 | R1"
            title: qsTrc("notation/engravingoptions", "Join empty measures into one rest")
            hint: qsTrc("notation/engravingoptions", "With the number of measures above it.")
        }

        EoNumber {
            sid: "minEmptyMeasures"
            music: "R1"
            musicStyle: ({ createMultiMeasureRests: true })
            title: qsTrc("notation/engravingoptions", "From this many empty measures")
            hint: qsTrc("notation/engravingoptions", "Fewer stay single measures.")
            min: 1
            max: 99
            step: 1
            decimals: 0
            enabled: Boolean(page.value("createMultiMeasureRests"))
        }

        EoChoice {
            sid: "singleMeasureMMRestUseNormalRest"
            music: "R1 | c''1"
            musicStyle: ({ createMultiMeasureRests: true, minEmptyMeasures: 1 })
            title: qsTrc("EditStyleBase", "On single empty measure")
            hint: qsTrc("notation/engravingoptions",
                        "How a multimeasure rest of one measure looks. Only when the number above is 1.")
            presentation: "tiles"
            choices: [
                { value: true, title: qsTrc("notation/engravingoptions", "Use normal rest") },
                { value: false, title: qsTrc("notation/engravingoptions", "Use H-bar") }
            ]
            enabled: Boolean(page.value("createMultiMeasureRests")) && page.value("minEmptyMeasures") === 1
                     && !Boolean(page.value("oldStyleMultiMeasureRests"))
        }

        EoToggle {
            sid: "singleMeasureMMRestShowNumber"
            music: "R1 | c''1"
            musicStyle: ({ createMultiMeasureRests: true, minEmptyMeasures: 1, singleMeasureMMRestUseNormalRest: true })
            title: qsTrc("notation/engravingoptions", "Print ‘1’ above it")
            hint: qsTrc("notation/engravingoptions", "An H-bar always has its number.")
            enabled: Boolean(page.value("createMultiMeasureRests")) && page.value("minEmptyMeasures") === 1
                     && (Boolean(page.value("singleMeasureMMRestUseNormalRest"))
                         || Boolean(page.value("oldStyleMultiMeasureRests")))
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Width of multimeasure rests")
        music: "R1 | R1 | R1 | R1 | c''1"

        EoChoice {
            sid: "mmRestConstantWidth"
            music: "\\time 3/4 R2. | R2. | R2. | c''2."
            musicStyle: ({ createMultiMeasureRests: true })
            title: qsTrc("notation/engravingoptions", "Basic width")
            hint: qsTrc("notation/engravingoptions",
                        "As wide as one measure of the current time signature, or equally wide everywhere.")
            choices: [
                { value: false, title: qsTrc("notation/engravingoptions", "Proportional to time signature") },
                { value: true, title: qsTrc("notation/engravingoptions", "The same in every time signature") }
            ]
            enabled: Boolean(page.value("createMultiMeasureRests"))
        }

        EoNumber {
            sid: "mmRestReferenceWidth"
            music: "\\time 3/4 R2. | R2. | R2. | c''2."
            musicStyle: ({ createMultiMeasureRests: true, mmRestConstantWidth: true })
            title: qsTrc("notation/engravingoptions", "Fixed width, in quarter notes")
            hint: qsTrc("notation/engravingoptions",
                        "2 is as wide as a half note. Only with ‘The same in every time signature’.")
            min: 2
            max: 8
            step: 1
            decimals: 0
            unit: ""
            enabled: Boolean(page.value("createMultiMeasureRests")) && Boolean(page.value("mmRestConstantWidth"))
        }

        EoNumber {
            sid: "minMMRestWidth"
            music: "\\time 1/4 R4 | R4 | c''4"
            musicStyle: ({ createMultiMeasureRests: true, spacingQuarterNoteSpace: 0.5, minMeasureWidth: 2.0 })
            title: qsTrc("notation/engravingoptions", "Never narrower than")
            hint: qsTrc("notation/engravingoptions", "However tight the system is.")
            min: 2
            step: 1.0
            enabled: Boolean(page.value("createMultiMeasureRests"))
        }

        EoNumber {
            sid: "mmRestBaseWidthMeasures"
            music: "R1 | R1 | R1 | c''1"
            musicStyle: ({ createMultiMeasureRests: true })
            title: qsTrc("notation/engravingoptions", "Basic width up to this many measures")
            hint: qsTrc("notation/engravingoptions", "Longer rests get wider.")
            min: 1
            max: 20
            step: 1
            decimals: 0
            enabled: Boolean(page.value("createMultiMeasureRests"))
        }

        EoNumber {
            sid: "mmRestMaxWidthIncrease"
            music: "R1 | R1 | R1 | R1 | R1 | R1 | R1 | R1 | R1 | R1 | R1 | R1"
            musicStyle: ({ createMultiMeasureRests: true })
            title: qsTrc("notation/engravingoptions", "Stop widening after this many more")
            hint: qsTrc("notation/engravingoptions", "Each further measure adds one beat of width until then.")
            max: 99
            step: 1
            decimals: 0
            enabled: Boolean(page.value("createMultiMeasureRests"))
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Number", "multimeasure rest number")
        music: "R1 | R1 | R1 | R1"
        musicStyle: ({ createMultiMeasureRests: true })

        EoNumber {
            sid: "mmRestNumberPos"
            music: "R1 | R1 | R1 | R1"
            musicStyle: ({ createMultiMeasureRests: true })
            title: qsTrc("EditStyleBase", "Vertical position:")
            hint: qsTrc("notation/engravingoptions",
                        "From the top staff line to the bottom of the number; negative is above.")
            min: -99.99
            step: 0.5
            enabled: Boolean(page.value("createMultiMeasureRests"))
        }

        EoNumber {
            sid: "mmRestNumberPosOneLineStaff"
            music: "\\lines 1 R1 | R1 | R1 | R1"
            musicStyle: ({ createMultiMeasureRests: true })
            title: qsTrc("notation/engravingoptions", "Lowest position on a one-line staff")
            hint: qsTrc("notation/engravingoptions", "Negative is above the line.")
            min: -6
            max: 2
            step: 0.1
            decimals: 1
            enabled: Boolean(page.value("createMultiMeasureRests"))
        }

        EoToggle {
            sid: "mmRestNumberMaskHBar"
            music: "R1 | R1 | R1 | R1"
            musicStyle: ({ createMultiMeasureRests: true, mmRestNumberPos: 2 })
            title: qsTrc("notation/engravingoptions", "Break the bar where the number stands on it")
            enabled: Boolean(page.value("createMultiMeasureRests"))
        }

        EoNumber {
            sid: "mmRestNumberMaskHBarPadding"
            music: "R1 | R1 | R1 | R1"
            musicStyle: ({ createMultiMeasureRests: true, mmRestNumberMaskHBar: true, mmRestNumberPos: 2 })
            title: qsTrc("notation/engravingoptions", "Free space around the number")
            hint: qsTrc("notation/engravingoptions", "Both sides together. Only where the bar is broken.")
            max: 4
            step: 0.1
            decimals: 1
            enabled: Boolean(page.value("createMultiMeasureRests")) && Boolean(page.value("mmRestNumberMaskHBar"))
        }

        EoToggle {
            sid: "mmRestBetweenStaves"
            music: "\\staves 2 R1 | R1 | R1"
            musicStyle: ({ createMultiMeasureRests: true })
            title: qsTrc("notation/engravingoptions", "One number between the staves of a piano")
            hint: qsTrc("notation/engravingoptions", "Off: a number above every staff.")
            enabled: Boolean(page.value("createMultiMeasureRests"))
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "H-bar")
        hint: qsTrc("notation/engravingoptions", "The thick horizontal bar with a short vertical stroke at each end.")
        music: "R1 | R1 | R1 | R1"
        musicStyle: ({ createMultiMeasureRests: true })

        EoNumber {
            sid: "mmRestHBarThickness"
            music: "R1 | R1 | R1 | R1"
            musicStyle: ({ createMultiMeasureRests: true })
            title: qsTrc("notation/engravingoptions", "Thickness of the bar")
            max: 4
            step: 0.1
            enabled: Boolean(page.value("createMultiMeasureRests"))
        }

        EoNumber {
            sid: "mmRestHBarVStrokeThickness"
            music: "R1 | R1 | R1 | R1"
            musicStyle: ({ createMultiMeasureRests: true })
            title: qsTrc("notation/engravingoptions", "Thickness of the end strokes")
            max: 4
            enabled: Boolean(page.value("createMultiMeasureRests"))
        }

        EoNumber {
            sid: "mmRestHBarVStrokeHeight"
            music: "R1 | R1 | R1 | R1"
            musicStyle: ({ createMultiMeasureRests: true, mmRestHBarVStrokeThickness: 0.35 })
            title: qsTrc("notation/engravingoptions", "Height of the end strokes")
            hint: qsTrc("notation/engravingoptions", "2 reaches from the second to the fourth line.")
            max: 10
            step: 0.5
            enabled: Boolean(page.value("createMultiMeasureRests"))
        }

        EoNumber {
            sid: "multiMeasureRestMargin"
            music: "R1 | R1 | R1 | R1"
            musicStyle: ({ createMultiMeasureRests: true })
            title: qsTrc("notation/engravingoptions", "Bar to barline")
            hint: qsTrc("notation/engravingoptions", "On both sides; larger makes the bar shorter.")
            step: 0.1
            enabled: Boolean(page.value("createMultiMeasureRests"))
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Old-style multimeasure rests")
        musicStyle: ({ createMultiMeasureRests: true })

        EoToggle {
            sid: "oldStyleMultiMeasureRests"
            music: "R1 | R1 | R1 | R1 | c''1"
            musicStyle: ({ createMultiMeasureRests: true })
            title: qsTrc("notation/engravingoptions", "Old-style signs instead of the bar")
            hint: qsTrc("notation/engravingoptions", "Short rests are made of whole, double-whole and longer rests.")
            enabled: Boolean(page.value("createMultiMeasureRests"))
        }

        EoNumber {
            sid: "mmRestOldStyleMaxMeasures"
            music: "R1 | R1 | R1 | R1 | R1 | R1 | R1 | R1 | R1 | R1"
            musicStyle: ({ createMultiMeasureRests: true, oldStyleMultiMeasureRests: true })
            title: qsTrc("notation/engravingoptions", "Up to this many measures")
            hint: qsTrc("notation/engravingoptions", "Longer rests use the bar.")
            max: 99
            step: 1
            decimals: 0
            enabled: Boolean(page.value("createMultiMeasureRests")) && Boolean(page.value("oldStyleMultiMeasureRests"))
        }

        EoNumber {
            sid: "mmRestOldStyleSpacing"
            music: "R1 | R1 | R1 | R1 | R1 | R1 | R1 | R1"
            musicStyle: ({ createMultiMeasureRests: true, oldStyleMultiMeasureRests: true })
            title: qsTrc("notation/engravingoptions", "Gap between the signs")
            max: 4
            step: 0.01
            enabled: Boolean(page.value("createMultiMeasureRests")) && Boolean(page.value("oldStyleMultiMeasureRests"))
        }
    }
}
