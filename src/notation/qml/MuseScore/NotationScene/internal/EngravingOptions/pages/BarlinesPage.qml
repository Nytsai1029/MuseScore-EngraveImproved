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

    code: "barlines"
    legacyCodes: ["barlines"]
    title: qsTrc("EditStyleBase", "Barlines")
    group: qsTrc("notation/engravingoptions", "Signs")
    music: "c''4 | c''4 \\bar \"||\" c''4 \\bar \":|.\" c''4 \\bar \"|.\""

    EoSection {
        title: qsTrc("notation/engravingoptions", "Barlines")

        EoNumber {
            sid: "barWidth"
            title: qsTrc("EditStyleBase", "Thin barline thickness:")
            hint: qsTrc("notation/engravingoptions", "Also the thin lines of final and repeat barlines.")
            step: 0.01
        }

        EoGrid {
            rowTitles: [
                qsTrc("notation/engravingoptions", "Double barline"),
                qsTrc("notation/engravingoptions", "Final and repeat barlines")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Thickness"),
                qsTrc("notation/engravingoptions", "Distance between the lines")
            ]

            EoNumber {
                sid: "doubleBarWidth"
                title: qsTrc("EditStyleBase", "Double barline thickness:")
                hint: qsTrc("notation/engravingoptions", "Each of the two lines.")
                step: 0.01
            }

            EoNumber {
                sid: "doubleBarDistance"
                title: qsTrc("EditStyleBase", "Double barline distance:")
                hint: qsTrc("notation/engravingoptions", "Free space between the two lines.")
                step: 0.01
            }

            EoNumber {
                sid: "endBarWidth"
                title: qsTrc("EditStyleBase", "Thick barline thickness:")
                hint: qsTrc("notation/engravingoptions", "The thick line of final, repeat and heavy barlines.")
                step: 0.01
            }

            EoNumber {
                sid: "endBarDistance"
                title: qsTrc("EditStyleBase", "Thick barline distance:")
                hint: qsTrc("notation/engravingoptions", "Free space between the thick and the thin line.")
                step: 0.01
            }
        }

        EoNumber {
            sid: "repeatBarlineDotSeparation"
            title: qsTrc("notation/engravingoptions", "Dots to the thin line of a repeat")
            step: 0.01
        }

        EoToggle {
            sid: "repeatBarTips"
            title: qsTrc("notation/engravingoptions", "Winged repeat barlines")
        }

        EoToggle {
            sid: "scaleBarlines"
            music: "\\smallStaff c''1 | c''1"
            title: qsTrc("notation/engravingoptions", "Thinner barlines on small staves")
            hint: qsTrc("notation/engravingoptions", "Off: the same thickness on all staves.")
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "At the start of the system")
        music: "\\staves 2 c''1 | c''1"

        EoToggle {
            sid: "startBarlineSingle"
            music: "c''1 | c''1"
            title: qsTrc("notation/engravingoptions", "Single staff: line at the start")
            hint: qsTrc("notation/engravingoptions", "Systems with a bracket have it anyway.")
        }

        EoToggle {
            sid: "startBarlineMultiple"
            title: qsTrc("notation/engravingoptions", "Several staves: line at the start")
            hint: qsTrc("notation/engravingoptions", "It joins all staves at the left.")
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Before a start repeat with a new key or time signature")
        hint: qsTrc("notation/engravingoptions",
                    "Only at start-repeat barlines. For other changes, see ‘Clefs, key & time signatures’.")
        music: "c''2 c''2 \\bar \".|:\" \\key 2 \\time 3/4 c''2. | c''2."

        EoToggle {
            sid: "barlineBeforeSigChange"
            title: qsTrc("notation/engravingoptions", "Close the measure with a barline first")
            hint: qsTrc("notation/engravingoptions", "Off: the new key or time follows the last note directly.")
        }

        EoToggle {
            sid: "doubleBarlineBeforeKeySig"
            music: "c''2 \\bar \".|:\" \\key 2 c''2"
            musicStyle: ({ barlineBeforeSigChange: true })
            title: qsTrc("notation/engravingoptions", "Double before a key signature")
            hint: qsTrc("notation/engravingoptions", "Only with the option above.")
            enabled: Boolean(page.value("barlineBeforeSigChange"))
        }

        EoToggle {
            sid: "doubleBarlineBeforeTimeSig"
            music: "c''2 \\bar \".|:\" \\time 3/4 c''2."
            musicStyle: ({ barlineBeforeSigChange: true })
            title: qsTrc("notation/engravingoptions", "Double before a time signature")
            hint: qsTrc("notation/engravingoptions", "Only with ‘Close the measure with a barline first’.")
            enabled: Boolean(page.value("barlineBeforeSigChange"))
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "One-line staves")
        music: "\\lines 1 f''1 | f''1"

        EoNumber {
            sid: "barlineOneLineStaffSpanFrom"
            title: qsTrc("notation/engravingoptions", "Top end of the barline")
            hint: qsTrc("notation/engravingoptions",
                        "How far barlines reach above the line of a one-line staff; negative numbers are above the " +
                        "line (−2 = 2 sp above it).")
            min: -8
            max: 0
            step: 0.5
            decimals: 1
            unit: qsTrc("global", "sp")
            unitScale: 0.5
        }

        EoNumber {
            sid: "barlineOneLineStaffSpanTo"
            title: qsTrc("notation/engravingoptions", "Bottom end of the barline")
            hint: qsTrc("notation/engravingoptions",
                        "How far barlines reach below the line of a one-line staff (2 = 2 sp below it).")
            max: 8
            step: 0.5
            decimals: 1
            unit: qsTrc("global", "sp")
            unitScale: 0.5
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Barlines which cross text")
        music: "\\staves 2 \\spanBarlines \\staff 2 g2^\"espressivo\" \\bar \"||\" g2"

        EoToggle {
            sid: "maskBarlinesForText"
            title: qsTrc("notation/engravingoptions", "Break barlines at text")
            hint: qsTrc("notation/engravingoptions",
                        "Where a barline between two staves would run through a dynamic, lyrics or other text. Off: " +
                        "only for text which asks for it itself.")
        }

        EoNumber {
            sid: "maskBarlinesCollisionPadding"
            music: "\\staves 2 \\spanBarlines \\staff 2 g2 g2^\"dolce\" \\bar \"||\" g2"
            musicStyle: ({ maskBarlinesForText: true, measureSpacing: 1.4 })
            title: qsTrc("notation/engravingoptions", "Break when text is closer than")
            hint: qsTrc("notation/engravingoptions", "At a font size of 10 pt; grows with the font.")
            max: 2
        }

        EoNumber {
            sid: "maskBarlinesPadding"
            musicStyle: ({ maskBarlinesForText: true })
            title: qsTrc("notation/engravingoptions", "Gap above and below the text")
            hint: qsTrc("notation/engravingoptions",
                        "At a font size of 10 pt; grows with the font. None around framed text.")
            max: 3
        }

        EoNumber {
            sid: "maskBarlinesPaddingMin"
            musicStyle: ({ maskBarlinesForText: true, maskBarlinesPadding: 0.0 })
            title: qsTrc("notation/engravingoptions", "Gap, at least")
            hint: qsTrc("notation/engravingoptions", "However small the font.")
            max: 3
        }

        EoNumber {
            sid: "maskBarlinesPaddingMax"
            musicStyle: ({ maskBarlinesForText: true, maskBarlinesPadding: 1.5 })
            title: qsTrc("notation/engravingoptions", "Gap, at most")
            hint: qsTrc("notation/engravingoptions", "However large the font.")
            max: 5
        }

        EoNumber {
            sid: "maskBarlinesMinFragmentLength"
            musicStyle: ({ maskBarlinesForText: true, maskBarlinesPadding: 0.25 })
            title: qsTrc("notation/engravingoptions", "Drop pieces shorter than")
            hint: qsTrc("notation/engravingoptions", "Pieces of barline left between two texts or at the end.")
            max: 3
        }
    }
}
