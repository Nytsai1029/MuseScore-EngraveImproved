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

    code: "glissando-note-line"
    legacyCodes: ["glissando-note-line"]
    title: qsTrc("notation/engravingoptions", "Glissandos and note-anchored lines")
    group: qsTrc("notation/engravingoptions", "Lines")

    EoSection {
        title: qsTrc("notation/engravingoptions", "Glissandos")
        music: "c'2 \\glissando c''2"

        EoChoice {
            sid: "glissandoType"
            title: qsTrc("notation", "Line type:")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Straight") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Wavy") }
            ]
        }

        EoChoice {
            sid: "glissandoLineStyle"
            musicStyle: ({ glissandoType: 0 })
            title: qsTrc("EditStyleBase", "Line style:")
            hint: qsTrc("notation/engravingoptions", "For straight glissandos.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Solid") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Dashed") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Dotted") }
            ]
            enabled: page.value("glissandoType") === 0
        }

        EoNumber {
            sid: "glissandoLineWidth"
            musicStyle: ({ glissandoType: 0 })
            title: qsTrc("EditStyleBase", "Line thickness:")
            hint: qsTrc("notation/engravingoptions",
                        "For straight glissandos; the wavy line comes from the music font.")
            step: 0.01
            enabled: page.value("glissandoType") === 0
        }

        EoNumber {
            sid: "glissandoDashLineLen"
            music: "c'2 \\glissando g''2"
            musicStyle: ({ glissandoType: 0, glissandoLineStyle: 1 })
            title: qsTrc("notation/engravingoptions", "Dash length")
            hint: qsTrc("notation/engravingoptions", "In line thicknesses.")
            min: 0.1
            max: 100
            step: 0.1
            enabled: page.value("glissandoType") === 0
            visible: page.value("glissandoLineStyle") === 1
        }

        EoNumber {
            sid: "glissandoDashGapLen"
            music: "c'2 \\glissando g''2"
            musicStyle: ({ glissandoType: 0, glissandoLineStyle: 1 })
            title: qsTrc("notation/engravingoptions", "Gap length")
            hint: qsTrc("notation/engravingoptions",
                        "In line thicknesses; adjusted a little so that the line ends with a full dash.")
            min: 0.1
            max: 100
            step: 0.1
            enabled: page.value("glissandoType") === 0
            visible: page.value("glissandoLineStyle") === 1
        }

        EoToggle {
            sid: "glissandoShowText"
            music: "c'2 \\glissando g''2"
            musicStyle: ({ minStraightGlissandoLength: 5 })
            title: qsTrc("notation/engravingoptions", "Write text along the line")
            hint: qsTrc("notation/engravingoptions", "Left out where the line is shorter than the text.")
        }

        EoText {
            sid: "glissandoText"
            music: "c'2 \\glissando g''2"
            musicStyle: ({ glissandoShowText: true, minStraightGlissandoLength: 5 })
            title: qsTrc("notation/engravingoptions", "Text")
            hint: qsTrc("notation/engravingoptions", "Only with the option above.")
            enabled: page.value("glissandoShowText") === true
        }

        EoNumber {
            sid: "glissandoTextDistance"
            music: "c'2 \\glissando g''2"
            musicStyle: ({ glissandoType: 0, glissandoShowText: true, minStraightGlissandoLength: 5 })
            title: qsTrc("notation/engravingoptions", "Text above a straight line")
            max: 2
            enabled: Boolean(page.value("glissandoShowText")) && page.value("glissandoType") === 0
        }

        EoNumber {
            sid: "glissandoTextDistanceWavy"
            music: "c'2 \\glissando g''2"
            musicStyle: ({ glissandoType: 1, glissandoShowText: true, minWigglyGlissandoLength: 5 })
            title: qsTrc("notation/engravingoptions", "Text above a wavy line")
            hint: qsTrc("notation/engravingoptions", "From the middle of the wave.")
            max: 2
            enabled: Boolean(page.value("glissandoShowText")) && page.value("glissandoType") === 1
        }

        EoNumber {
            sid: "minStraightGlissandoLength"
            music: "c'16 \\glissando g'16 r8 r4 r2"
            musicStyle: ({ glissandoType: 0 })
            title: qsTrc("notation/engravingoptions", "Shortest straight line")
            hint: qsTrc("notation/engravingoptions", "The notes move apart for it. Also for note-anchored lines.")
            step: 0.1
            enabled: page.value("glissandoType") === 0
        }

        EoNumber {
            sid: "minWigglyGlissandoLength"
            music: "c'16 \\glissando g'16 r8 r4 r2"
            musicStyle: ({ glissandoType: 1 })
            title: qsTrc("notation/engravingoptions", "Shortest wavy line")
            hint: qsTrc("notation/engravingoptions", "The notes move apart for it.")
            step: 0.1
            enabled: page.value("glissandoType") === 1
        }

        EoLink {
            title: qsTrc("notation", "Edit glissando text style")
            target: "glissando"
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Glissando playback")
        hint: qsTrc("notation/engravingoptions", "How glissandos sound in playback; nothing changes on the page.")

        EoChoice {
            sid: "glissandoStyle"
            playbackOnly: true
            presentation: "dropdown"
            title: qsTrc("notation/engravingoptions", "Playback")
            hint: qsTrc("notation/engravingoptions", "The notes which are heard between both ends.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Chromatic") },
                { value: 1, title: qsTrc("notation/engravingoptions", "White keys") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Black keys") },
                { value: 3, title: qsTrc("notation/engravingoptions", "Diatonic") },
                { value: 4, title: qsTrc("notation/engravingoptions", "Portamento") }
            ]
        }

        EoChoice {
            sid: "glissandoStyleHarp"
            playbackOnly: true
            title: qsTrc("notation/engravingoptions", "Playback on harp staves")
            hint: qsTrc("notation/engravingoptions",
                        "Diatonic: the strings as the harp pedals are set. Chromatic: every semitone.")
            choices: [
                { value: 3, title: qsTrc("notation/engravingoptions", "Diatonic") },
                { value: 0, title: qsTrc("notation/engravingoptions", "Chromatic") }
            ]
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Note-anchored lines")
        music: "c'2 \\noteLine g''2"

        EoChoice {
            sid: "noteLineStyle"
            title: qsTrc("EditStyleBase", "Line style:")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Solid") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Dashed") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Dotted") }
            ]
        }

        EoNumber {
            sid: "noteLineWidth"
            title: qsTrc("EditStyleBase", "Line thickness:")
            step: 0.01
        }

        EoNumber {
            sid: "noteLineDashLineLen"
            musicStyle: ({ noteLineStyle: 1 })
            title: qsTrc("notation/engravingoptions", "Dash length")
            hint: qsTrc("notation/engravingoptions", "In line thicknesses.")
            min: 0.1
            max: 100
            step: 0.1
            visible: page.value("noteLineStyle") === 1
        }

        EoNumber {
            sid: "noteLineDashGapLen"
            musicStyle: ({ noteLineStyle: 1 })
            title: qsTrc("notation/engravingoptions", "Gap length")
            hint: qsTrc("notation/engravingoptions",
                        "In line thicknesses; adjusted a little so that the line ends with a full dash.")
            min: 0.1
            max: 100
            step: 0.1
            visible: page.value("noteLineStyle") === 1
        }

        EoNumber {
            sid: "noteAnchoredLineNoteDistance"
            title: qsTrc("notation/engravingoptions", "Line to its notes")
            hint: qsTrc("notation/engravingoptions", "Also to an accidental or dot. Also for glissandos.")
            max: 2
        }

        EoNumber {
            sid: "noteAnchoredLineSameLineSlant"
            music: "c''4 \\noteLine cis''4 r2"
            title: qsTrc("notation/engravingoptions", "Slant between notes on the same line")
            hint: qsTrc("notation/engravingoptions",
                        "One end goes down and the other up by this much. Also for glissandos.")
            max: 1
        }

        EoNumber {
            sid: "noteAnchoredLineTabSlant"
            music: "\\tab c'4 \\noteLine d'4 r2"
            title: qsTrc("notation/engravingoptions", "Slant on tablature")
            hint: qsTrc("notation/engravingoptions",
                        "As a part of the distance between two strings. Also for glissandos.")
            max: 1
        }

        EoLink {
            title: qsTrc("notation", "Edit note-anchored line text style")
            target: "note-line"
        }
    }
}
