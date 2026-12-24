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

    code: "voltas"
    legacyCodes: ["volta"]
    title: qsTrc("notation/engravingoptions", "Voltas")
    group: qsTrc("notation/engravingoptions", "Signs")
    music: "c''2 c''2 | \\volta \"1.\" 1 c''2 c''2 \\bar \":|.\" \\volta \"2.\" 1 c''2 c''2 \\bar \"|.\""

    EoSection {
        title: qsTrc("notation/engravingoptions", "Voltas")

        EoNumber {
            sid: "voltaPosAbove"
            musicStyle: ({ voltaMinDistance: 0.5 })
            title: qsTrc("notation/editstyle/voltas", "Vertical position:")
            hint: qsTrc("notation/engravingoptions",
                        "Height of the volta line above the top staff line (negative numbers are above the staff); " +
                        "notes and signs in the way still push the volta higher.")
            min: -100
            max: 0
            step: 0.25
            decimals: 2
            unit: qsTrc("global", "sp")
            axis: "y"
        }

        EoNumber {
            sid: "voltaHook"
            title: qsTrc("notation/editstyle/voltas", "Hook height:")
            hint: qsTrc("notation/engravingoptions", "Of the short lines at both ends.")
            step: 0.1
        }

        EoNumber {
            sid: "voltaLineWidth"
            title: qsTrc("notation", "Line thickness:")
            step: 0.01
            showsDimension: false
        }

        EoChoice {
            sid: "voltaLineStyle"
            title: qsTrc("notation", "Line style:")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Solid") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Dashed") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Dotted") }
            ]
        }

        EoNumber {
            sid: "voltaDashLineLen"
            music: "\\volta \"1.\" 2 c''1 | c''1"
            musicStyle: ({ voltaLineStyle: 1 })
            title: qsTrc("notation/engravingoptions", "Dash length")
            hint: qsTrc("notation/engravingoptions", "In line thicknesses.")
            min: 0.1
            max: 100
            step: 0.1
            visible: page.value("voltaLineStyle") === 1
        }

        EoNumber {
            sid: "voltaDashGapLen"
            music: "\\volta \"1.\" 2 c''1 | c''1"
            musicStyle: ({ voltaLineStyle: 1, voltaDashLineLen: 3 })
            title: qsTrc("notation/engravingoptions", "Gap length")
            hint: qsTrc("notation/engravingoptions", "In line thicknesses.")
            min: 0.1
            max: 100
            step: 0.1
            visible: page.value("voltaLineStyle") === 1
        }

        EoNumber {
            sid: "voltaMinDistance"
            music: "c''2 c''2 | \\volta \"1.\" 1 c'''2 c''2"
            title: qsTrc("notation/engravingoptions", "Least gap to notes and signs")
            hint: qsTrc("notation/engravingoptions", "Vertical.")
            step: 0.1
        }

        EoLink {
            title: qsTrc("notation/engravingoptions", "Edit volta text style")
            target: "volta"
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Alignment")

        EoChoice {
            sid: "voltaAlignStartBeforeKeySig"
            music: "\\key 3 \\volta \"1.\" 1 a'1 | a'1"
            title: qsTrc("notation/engravingoptions", "Start at the beginning of a system")
            hint: qsTrc("notation/engravingoptions",
                        "At the start of a system: above the key signature, or after it.")
            choices: [
                { value: false, title: qsTrc("notation/editstyle/voltas", "After key signature") },
                { value: true, title: qsTrc("notation/editstyle/voltas", "On key signature") }
            ]
        }

        EoChoice {
            sid: "voltaAlignEndLeftOfBarline"
            music: "c''2 | \\volta \"1.\" 1 c''2 \\bar \":|.\" \\volta \"2.\" 1 c''2"
            title: qsTrc("notation/engravingoptions", "End hook at an end repeat")
            hint: qsTrc("notation/engravingoptions",
                        "Which side of the thick line of a repeat barline the hook meets.")
            choices: [
                { value: false, title: qsTrc("notation/editstyle/voltas", "To right side of barlines") },
                { value: true, title: qsTrc("notation/editstyle/voltas", "To left side of barlines") }
            ]
        }
    }
}
