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

    code: "dynamics-hairpins"
    legacyCodes: ["dynamics-hairpins"]
    title: qsTrc("EditStyleBase", "Dynamics & hairpins")
    group: qsTrc("notation/engravingoptions", "Signs")

    EoSection {
        title: qsTrc("notation/engravingoptions", "Default positions")
        hint: qsTrc("notation/engravingoptions", "These three settings act on dynamics and hairpins alike.")

        EoChoice {
            sid: "dynamicsHairpinVoiceBasedPlacement"
            music: "c''2 \\p \\< d''2 | e''1 \\! \\f"
            title: qsTrc("EditStyleBase", "Position:")
            hint: qsTrc("notation/engravingoptions",
                        "By voice: below the staff; with several voices, 1 and 3 above, 2 and 4 below.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Based on voice") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Above") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Below") }
            ]
        }

        EoToggle {
            sid: "dynamicsHairpinsAboveForVocalStaves"
            music: "\\instrument voice c''2 \\p \\< d''2 | e''1 \\! \\f"
            musicStyle: ({ dynamicsHairpinVoiceBasedPlacement: 0 })
            title: qsTrc("notation/engravingoptions", "Above the staff for singers")
            hint: qsTrc("notation/engravingoptions", "Leaves room for the lyrics. Only with placement by voice.")
            enabled: page.value("dynamicsHairpinVoiceBasedPlacement") === 0
        }

        EoToggle {
            sid: "dynamicsHairpinsAutoCenterOnGrandStaff"
            music: "\\staves 2 c''2 \\p \\< d''2 | e''1 \\! \\f"
            musicStyle: ({ dynamicsHairpinVoiceBasedPlacement: 0 })
            title: qsTrc("notation/engravingoptions", "Centered between the staves of a piano")
            hint: qsTrc("notation/engravingoptions", "Those which apply to the whole instrument.")
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Dynamics")
        music: "c''2 \\p e''2 \\sfz"

        EoToggle {
            sid: "dynamicsOverrideFont"
            music: "c''2 \\p e''2 \\sfz"
            musicStyle: ({ dynamicsFont: "Petaluma" })
            title: qsTrc("notation/engravingoptions", "Own font for dynamics")
            hint: qsTrc("notation/engravingoptions", "Off: the music font of the score.")
        }

        EoChoice {
            sid: "dynamicsFont"
            music: "c''2 \\p e''2 \\sfz"
            musicStyle: ({ dynamicsOverrideFont: true })
            title: qsTrc("EditStyleBase", "Font:")
            hint: qsTrc("notation/engravingoptions", "Only with ‘Own font for dynamics’.")
            presentation: "dropdown"
            choices: page.model.choices("musicFonts")
            enabled: Boolean(page.value("dynamicsOverrideFont"))
        }

        EoNumber {
            sid: "dynamicsSize"
            music: "c''2 \\p e''2 \\sfz"
            title: qsTrc("EditStyleBase", "Scale:")
            hint: qsTrc("notation/engravingoptions", "100 % is normal.")
            max: 1000
            step: 1.0
            decimals: 0
            percent: true
        }

        EoToggle {
            sid: "avoidBarLines"
            music: "\\staves 2 \\spanBarlines c''4 c''4 c''4 c''4 | c''4 \\fff c''4 c''4 c''4"
            title: qsTrc("notation/engravingoptions", "Keep dynamics off barlines")
            hint: qsTrc("notation/engravingoptions", "Between staves joined by a barline, a dynamic moves aside.")
        }

        EoGrid {
            rowTitles: [
                qsTrc("notation/engravingoptions", "Position")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Above the staff"),
                qsTrc("notation/engravingoptions", "Below the staff")
            ]

            EoOffset {
                sid: "dynamicsPosAbove"
                music: "c''2 \\p e''2 \\sfz"
                musicStyle: ({ dynamicsHairpinVoiceBasedPlacement: 1 })
                hint: qsTrc("notation/engravingoptions",
                            "Sideways, and from the top staff line; negative is up. Notes and signs push it " +
                            "further.")
            }

            EoOffset {
                sid: "dynamicsPosBelow"
                music: "c''2 \\p e''2 \\sfz"
                musicStyle: ({ dynamicsHairpinVoiceBasedPlacement: 2 })
                hint: qsTrc("notation/engravingoptions",
                            "Sideways, and from the bottom staff line; positive is down. Notes and signs push it " +
                            "further.")
            }
        }

        EoNumber {
            sid: "dynamicsMinDistance"
            music: "c'2 \\p a2 \\f"
            title: qsTrc("notation/engravingoptions", "Least gap to notes and signs")
            hint: qsTrc("notation/engravingoptions", "Vertical.")
            max: 1000
            step: 0.2
            decimals: 1
        }

        EoNumber {
            sid: "dynamicsEndOfPreviousDistance"
            music: "c''2 c''2 | c''2 \\p \\atEndOfPrevious c''2"
            title: qsTrc("notation/engravingoptions", "Dynamic placed before its beat: gap after it")
            hint: qsTrc("notation/engravingoptions", "To the barline, clef or note where the beat begins.")
            max: 3
        }

        EoNumber {
            sid: "dynamicsMinBarlineDistance"
            music: "\\staves 2 \\spanBarlines c''2 | c''4 \\fff c''4"
            musicStyle: ({ avoidBarLines: true })
            title: qsTrc("notation/engravingoptions", "To the barline")
            hint: qsTrc("notation/engravingoptions", "When a dynamic has moved aside for one.")
            max: 2
            enabled: Boolean(page.value("avoidBarLines"))
        }

        EoNumber {
            sid: "expressionDynamicDistance"
            music: "c''2 \\p \\expression \"dolce\" c''2"
            title: qsTrc("notation/engravingoptions", "Dynamic to expression text")
            hint: qsTrc("notation/engravingoptions", "As in p dolce. Grows with their size.")
            max: 3
        }

        EoNumber {
            sid: "expressionDynamicForteDistance"
            music: "c''2 \\f \\expression \"espress.\" c''2"
            title: qsTrc("notation/engravingoptions", "The same after an f")
            hint: qsTrc("notation/engravingoptions", "The top of an f leans over, so less room is needed.")
            max: 3
        }

        EoToggle {
            sid: "centerOnNotehead"
            music: "c''2 \\p e''2 \\sfz"
            title: qsTrc("notation/engravingoptions", "Center on the notehead")
            hint: qsTrc("notation/engravingoptions", "Off: start at its left edge.")
        }

        EoToggle {
            sid: "dynamicsUseOpticalCenter"
            music: "a'2 \\f a'2 \\sfz"
            musicStyle: ({ centerOnNotehead: true })
            title: qsTrc("notation/engravingoptions", "Center by eye")
            hint: qsTrc("notation/engravingoptions",
                        "Uses the center the font gives, so that a slanted f looks centered. Only with the option " +
                        "above.")
            enabled: Boolean(page.value("centerOnNotehead"))
        }

        EoLink {
            title: qsTrc("notation/engravingoptions", "Edit expression text style")
            target: "expression"
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Hairpins")
        music: "c''2 \\< d''2 | e''1 \\!"

        EoGrid {
            rowTitles: [
                qsTrc("notation/engravingoptions", "Position")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Above the staff"),
                qsTrc("notation/engravingoptions", "Below the staff")
            ]

            EoOffset {
                sid: "hairpinPosAbove"
                music: "c''2 \\< d''2 | e''1 \\!"
                musicStyle: ({ dynamicsHairpinVoiceBasedPlacement: 1 })
                hint: qsTrc("notation/engravingoptions",
                            "Sideways, and from the top staff line to the middle of the hairpin; negative is up.")
            }

            EoOffset {
                sid: "hairpinPosBelow"
                music: "c''2 \\< d''2 | e''1 \\!"
                musicStyle: ({ dynamicsHairpinVoiceBasedPlacement: 2 })
                hint: qsTrc("notation/engravingoptions",
                            "Sideways, and from the bottom staff line to the middle of the hairpin; positive is " +
                            "down.")
            }
        }

        EoNumber {
            sid: "hairpinHeight"
            music: "c''2 \\< d''2 | e''1 \\!"
            title: qsTrc("notation/engravingoptions", "Opening at the wide end")
            step: 0.1
        }

        EoNumber {
            sid: "hairpinContHeight"
            music: "c''1 \\< \\break d''2 e''2 \\!"
            systemWidth: 16
            title: qsTrc("notation/engravingoptions", "Opening at a system break")
            hint: qsTrc("notation/engravingoptions", "The narrow end where a hairpin is cut in two.")
            step: 0.1
        }

        EoNumber {
            sid: "hairpinLineWidth"
            music: "c''2 \\< d''2 | e''1 \\!"
            title: qsTrc("EditStyleBase", "Line thickness:")
            step: 0.01
        }

        EoToggle {
            sid: "hairpinVerticalEnds"
            music: "c''2 \\< \\diagonal -2 d''2 | e''1 \\!"
            title: qsTrc("notation/engravingoptions", "Upright ends when slanted")
            hint: qsTrc("notation/engravingoptions", "Off: the ends are square to the hairpin.")
        }

        EoNumber {
            sid: "hairpinCircledTipDiameter"
            music: "c''2 \\< \\niente d''2 | e''1 \\!"
            title: qsTrc("notation/engravingoptions", "Niente circle: diameter")
            hint: qsTrc("notation/engravingoptions", "The circle where the sound begins from or fades to nothing.")
            min: 0.2
            max: 2
        }

        EoNumber {
            sid: "hairpinMinLength"
            music: "c''16 \\< d''16 \\! e''8 f''4 g''2"
            title: qsTrc("notation/engravingoptions", "Shortest hairpin")
            hint: qsTrc("notation/engravingoptions", "Also of a part on one system.")
            max: 5
            step: 0.1
            showsDimension: false
        }

        EoNumber {
            sid: "hairpinTextDistance"
            music: "c''2 \\< d''2 | e''1 \\!"
            musicStyle: ({ hairpinText: "più" })
            title: qsTrc("notation/engravingoptions", "To its own text")
            hint: qsTrc("notation/engravingoptions", "Text at its start or end.")
            max: 3
        }

        EoNumber {
            sid: "autoplaceHairpinDynamicsDistance"
            music: "c''2 \\p \\< d''2 | e''1 \\! \\f"
            title: qsTrc("notation/engravingoptions", "To a dynamic")
            hint: qsTrc("notation/engravingoptions", "Sideways gap at both ends; also to expression text.")
            step: 0.1
        }

        EoNumber {
            sid: "hairpinSnapExtendThreshold"
            music: "c''2 \\p \\< d''2 | e''1 \\! \\f"
            musicStyle: ({ hairpinEndInset: 2.75 })
            title: qsTrc("notation/engravingoptions", "Extend to the next dynamic if the gap is over")
            hint: qsTrc("notation/engravingoptions", "Smaller gaps stay.")
            max: 10
            step: 0.1
        }

        EoNumber {
            sid: "hairpinEndInset"
            music: "c''2 \\< d''2 | e''1 \\!"
            title: qsTrc("notation/engravingoptions", "End before the next note or barline")
            hint: qsTrc("notation/engravingoptions", "If a dynamic stands there, that decides.")
            max: 5
        }

        EoNumber {
            sid: "hairpinMinDistance"
            music: "c'2 \\< a2 \\! | c'1"
            title: qsTrc("notation/engravingoptions", "Least gap to notes and signs")
            hint: qsTrc("notation/engravingoptions", "Vertical. Also for cresc. and dim. lines.")
        }

        EoText {
            sid: "hairpinText"
            music: "c''2 \\< d''2 | e''1 \\!"
            title: qsTrc("notation/engravingoptions", "Text on every hairpin")
            hint: qsTrc("notation/engravingoptions",
                        "Usually empty. Repeated on each system. Not the cresc. and dim. lines below.")
        }

        EoChoice {
            sid: "hairpinLineStyle"
            music: "c''2 \\< d''2 | e''1 \\!"
            title: qsTrc("EditStyleBase", "Line style:")
            hint: qsTrc("notation/engravingoptions", "The two lines of a hairpin drawn solid, dashed or dotted.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Solid") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Dashed") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Dotted") }
            ]
        }

        EoNumber {
            sid: "hairpinDashLineLen"
            music: "c''2 \\< d''2 | e''1 \\!"
            musicStyle: ({ hairpinLineStyle: 1 })
            title: qsTrc("notation/engravingoptions", "Dash length")
            hint: qsTrc("notation/engravingoptions", "In line thicknesses.")
            min: 0.1
            max: 100
            step: 0.1
            visible: page.value("hairpinLineStyle") === 1
        }

        EoNumber {
            sid: "hairpinDashGapLen"
            music: "c''2 \\< d''2 | e''1 \\!"
            musicStyle: ({ hairpinLineStyle: 1 })
            title: qsTrc("notation/engravingoptions", "Gap length")
            hint: qsTrc("notation/engravingoptions",
                        "In line thicknesses; adjusted a little so that the line ends with a full dash.")
            min: 0.1
            max: 100
            step: 0.1
            visible: page.value("hairpinLineStyle") === 1
        }

        EoLink {
            title: qsTrc("notation/engravingoptions", "Edit hairpin text style")
            target: "hairpin"
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Cresc. and dim. lines")
        hint: qsTrc("notation/engravingoptions", "Text followed by a line, instead of a hairpin.")
        music: "c''2 \\cresc d''2 | e''1 \\!"

        EoText {
            sid: "hairpinCrescText"
            music: "c''2 \\cresc d''2 | e''1 \\!"
            title: qsTrc("notation/engravingoptions", "Cresc.: text")
        }

        EoText {
            sid: "hairpinCrescContText"
            music: "c''1 \\cresc \\break d''2 e''2 \\!"
            systemWidth: 16
            title: qsTrc("notation/engravingoptions", "Cresc.: text on the next systems")
        }

        EoText {
            sid: "hairpinDecrescText"
            music: "c''2 \\dim d''2 | e''1 \\!"
            title: qsTrc("notation/engravingoptions", "Dim.: text")
        }

        EoText {
            sid: "hairpinDecrescContText"
            music: "c''1 \\dim \\break d''2 e''2 \\!"
            systemWidth: 16
            title: qsTrc("notation/engravingoptions", "Dim.: text on the next systems")
        }

        EoGrid {
            rowTitles: [
                qsTrc("notation/engravingoptions", "Position")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Above the staff"),
                qsTrc("notation/engravingoptions", "Below the staff")
            ]

            EoOffset {
                sid: "hairpinLinePosAbove"
                music: "c''2 \\cresc d''2 | e''1 \\!"
                musicStyle: ({ dynamicsHairpinVoiceBasedPlacement: 1 })
                hint: qsTrc("notation/engravingoptions",
                            "Sideways, and from the top staff line; negative is up. Notes and signs push it " +
                            "further.")
            }

            EoOffset {
                sid: "hairpinLinePosBelow"
                music: "c''2 \\cresc d''2 | e''1 \\!"
                musicStyle: ({ dynamicsHairpinVoiceBasedPlacement: 2 })
                hint: qsTrc("notation/engravingoptions",
                            "Sideways, and from the bottom staff line; positive is down. Notes and signs push it " +
                            "further.")
            }
        }

        EoChoice {
            sid: "hairpinLineLineStyle"
            music: "c''2 \\cresc d''2 | e''1 \\!"
            title: qsTrc("EditStyleBase", "Line style:")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Solid") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Dashed") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Dotted") }
            ]
        }

        EoNumber {
            sid: "hairpinLineDashLineLen"
            music: "c''1 \\cresc | d''1 | e''1 \\!"
            musicStyle: ({ hairpinLineLineStyle: 1 })
            title: qsTrc("notation/engravingoptions", "Dash length")
            hint: qsTrc("notation/engravingoptions", "In line thicknesses.")
            min: 0.1
            max: 100
            step: 0.1
            visible: page.value("hairpinLineLineStyle") === 1
        }

        EoNumber {
            sid: "hairpinLineDashGapLen"
            music: "c''1 \\cresc | d''1 | e''1 \\!"
            musicStyle: ({ hairpinLineLineStyle: 1, hairpinLineDashLineLen: 4 })
            title: qsTrc("notation/engravingoptions", "Gap length")
            hint: qsTrc("notation/engravingoptions",
                        "In line thicknesses; adjusted a little so that the line ends with a full dash.")
            min: 0.1
            max: 100
            step: 0.1
            visible: page.value("hairpinLineLineStyle") === 1
        }
    }
}
