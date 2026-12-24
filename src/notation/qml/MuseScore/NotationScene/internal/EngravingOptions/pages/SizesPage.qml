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

    code: "sizes"
    legacyCodes: ["sizes"]
    title: qsTrc("EditStyleBase", "Sizes")
    group: qsTrc("notation/engravingoptions", "Layout")

    EoSection {
        title: qsTrc("notation/engravingoptions", "Small and grace sizes")

        EoNumber {
            sid: "smallStaffMag"
            music: "\\smallStaff c''4 d''4"
            title: qsTrc("notation/engravingoptions", "Small staff")
            hint: qsTrc("notation/engravingoptions",
                        "Staves marked as small, such as an ossia. 100 % is a normal staff.")
            min: 10
            max: 200
            step: 1
            decimals: 0
            percent: true
        }

        EoNumber {
            sid: "smallClefMag"
            music: "c''4 \\clef bass d4"
            title: qsTrc("notation/engravingoptions", "Clef changes")
            hint: qsTrc("notation/engravingoptions",
                        "Clefs inside a system and courtesy clefs. 100 % is the clef at the start of a system.")
            min: 10
            max: 200
            step: 1
            decimals: 0
            percent: true
        }

        EoNumber {
            sid: "smallNoteMag"
            music: "\\small c''4 \\small d''4 e''2"
            title: qsTrc("notation/engravingoptions", "Small notes")
            hint: qsTrc("notation/engravingoptions", "Notes and rests marked as small, such as cue notes.")
            min: 10
            max: 200
            step: 1
            decimals: 0
            percent: true
        }

        EoNumber {
            sid: "graceNoteMag"
            music: "\\acciaccatura e''8 d''4"
            title: qsTrc("notation/engravingoptions", "Grace notes")
            hint: qsTrc("notation/engravingoptions", "A grace note which is also marked as small is reduced twice.")
            min: 10
            max: 200
            step: 1
            decimals: 0
            percent: true
        }

        EoToggle {
            sid: "scaleRythmicSpacingForSmallNotes"
            music: "\\small c''8 \\small d''8 \\small e''8 \\small f''8 g''2"
            title: qsTrc("notation/engravingoptions", "Set small notes closer together")
            hint: qsTrc("notation/engravingoptions",
                        "Where only small notes play, as in a cue passage, the spacing shrinks as much as the " +
                        "notes.")
        }
    }
}
