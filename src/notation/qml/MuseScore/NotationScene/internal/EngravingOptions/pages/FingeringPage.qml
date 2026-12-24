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

    code: "fingering"
    title: qsTrc("notation/engravingoptions", "Fingering")
    group: qsTrc("notation/engravingoptions", "Signs")

    EoSection {
        title: qsTrc("notation/engravingoptions", "Fingering")

        EoToggle {
            sid: "fingeringBelowOnBottomStaff"
            music: "\\staves 2 \\staff 2 c4-5 e4-3 g4-2 c'4-1"
            title: qsTrc("notation/engravingoptions", "Below the notes on the bottom staff")
            hint: qsTrc("notation/engravingoptions",
                        "For a piano and other instruments with several staves. With several voices the stems " +
                        "decide.")
        }

        EoToggle {
            sid: "fingeringVoicesTightPlacement"
            music: "<< { e''4-4 d''4-3 c''4-2 b'4-1 } \\\\ { g'4-1 f'4-2 e'4-3 d'4-4 } >>"
            title: qsTrc("notation/engravingoptions", "Several voices: next to the notehead")
            hint: qsTrc("notation/engravingoptions",
                        "For single notes without a beam. Off: beyond the stem and outside the staff.")
        }

        EoNumber {
            sid: "fingeringVoicesXOffset"
            music: "<< { e''4-4 d''4-3 c''4-2 b'4-1 } \\\\ { g'4-1 f'4-2 e'4-3 d'4-4 } >>"
            musicStyle: ({ fingeringVoicesTightPlacement: true })
            title: qsTrc("notation/engravingoptions", "Several voices: sideways from the notehead")
            hint: qsTrc("notation/engravingoptions", "To clear the stem. Only with the option above.")
            max: 3
            enabled: Boolean(page.value("fingeringVoicesTightPlacement"))
        }

        EoNumber {
            sid: "fingeringVoicesYOffset"
            music: "<< { e''4-4 d''4-3 c''4-2 b'4-1 } \\\\ { g'4-1 f'4-2 e'4-3 d'4-4 } >>"
            musicStyle: ({ fingeringVoicesTightPlacement: true })
            title: qsTrc("notation/engravingoptions", "Several voices: above or below the notehead")
            hint: qsTrc("notation/engravingoptions", "From the middle of the notehead.")
            max: 5
            step: 0.1
            enabled: Boolean(page.value("fingeringVoicesTightPlacement"))
        }

        EoNumber {
            sid: "fingeringSkylineExtraHeightRatio"
            music: "c''4-.-3( d''4-4 e''2-5)"
            title: qsTrc("notation/engravingoptions", "Extra gap when moved out of the way")
            hint: qsTrc("notation/engravingoptions", "In heights of the number: 0.25 is a quarter.")
            max: 2
        }

        EoNumber {
            sid: "fingeringMinDistance"
            music: "c''4-1 e''4-2 g''4-3 b''4-5"
            title: qsTrc("notation/engravingoptions", "Least gap to the staff and the notes")
            hint: qsTrc("notation/engravingoptions",
                        "From the staff, the outer notehead or the end of a beamed stem.")
        }

        EoLink {
            title: qsTrc("notation/engravingoptions", "Edit fingering text style")
            target: "fingering"
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Sticking")
        music: "c''4 \\sticking \"R\" c''4 \\sticking \"L\" c''4 \\sticking \"R\" c''4 \\sticking \"R\""
        hint: qsTrc("notation/engravingoptions", "L and R above or below percussion notes.")

        EoChoice {
            sid: "stickingPlacement"
            title: qsTrc("EditStyleBase", "Position:")
            hint: qsTrc("notation/engravingoptions", "Letters which were flipped by hand stay.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Above") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Below") }
            ]
        }

        EoOffset {
            sid: "stickingPosAbove"
            musicStyle: ({ stickingPlacement: 0 })
            title: qsTrc("notation/engravingoptions", "Offset above the staff")
            hint: qsTrc("notation/engravingoptions",
                        "Sideways, and from the top staff line; negative is up. Notes and signs push it further.")
        }

        EoOffset {
            sid: "stickingPosBelow"
            music: "g'4 \\sticking \"R\" a'4 \\sticking \"L\" g'4 \\sticking \"R\" a'4 \\sticking \"R\""
            musicStyle: ({ stickingPlacement: 1 })
            title: qsTrc("notation/engravingoptions", "Offset below the staff")
            hint: qsTrc("notation/engravingoptions",
                        "Sideways, and from the bottom staff line; positive is down. Notes and signs push it " +
                        "further.")
        }

        EoNumber {
            sid: "stickingMinDistance"
            music: "c'4 \\sticking \"R\" a4 \\sticking \"L\" c'4 \\sticking \"R\" a4 \\sticking \"R\""
            musicStyle: ({ stickingPlacement: 1 })
            title: qsTrc("notation/engravingoptions", "Least gap to notes and signs")
            hint: qsTrc("notation/engravingoptions", "Vertical.")
        }

        EoLink {
            title: qsTrc("notation/engravingoptions", "Edit sticking text style")
            target: "sticking"
        }
    }
}
