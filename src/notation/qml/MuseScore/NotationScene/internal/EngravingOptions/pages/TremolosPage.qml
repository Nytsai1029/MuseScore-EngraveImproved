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

    code: "tremolos"
    title: qsTrc("notation/engravingoptions", "Tremolos")
    group: qsTrc("notation/engravingoptions", "Notes and rests")

    EoSection {
        title: qsTrc("notation/engravingoptions", "Strokes")
        hint: qsTrc("notation/engravingoptions",
                    "For tremolos on a single note. Those between two notes are drawn like beams.")
        music: "\\stemUp c''8:16 \\noBeam d''8:32 \\noBeam"

        EoNumber {
            sid: "tremoloWidth"
            title: qsTrc("notation/engravingoptions", "Length of a stroke")
        }

        EoNumber {
            sid: "tremoloLineWidth"
            title: qsTrc("notation/engravingoptions", "Thickness of a stroke")
        }

        EoNumber {
            sid: "tremoloDistance"
            title: qsTrc("notation/engravingoptions", "Stroke to stroke")
            hint: qsTrc("notation/engravingoptions", "From top edge to top edge.")
            showsDimension: false
        }

        EoNumber {
            sid: "tremoloNoteSidePadding"
            title: qsTrc("notation/engravingoptions", "Notehead to the nearest stroke")
            hint: qsTrc("notation/engravingoptions", "The stem grows if there is not enough room.")
        }

        EoNumber {
            sid: "tremoloOutSidePadding"
            title: qsTrc("notation/engravingoptions", "Stem end to the nearest stroke")
            hint: qsTrc("notation/engravingoptions", "Flags and beams take their room in addition.")
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Single-note tremolos")
        music: "\\stemUp c''8:16 \\noBeam"

        EoNumber {
            sid: "tremoloFlagOffsetStraight"
            music: "\\stemUp c'8:16"
            musicStyle: ({ useStraightNoteFlags: true })
            title: qsTrc("notation/engravingoptions", "Further from the stem end: straight flag")
            hint: qsTrc("notation/engravingoptions", "Makes room for the flag.")
            max: 3
            enabled: Boolean(page.value("useStraightNoteFlags"))
        }

        EoNumber {
            sid: "tremoloFlagOffsetUp"
            music: "\\stemUp c''8:16 \\noBeam"
            musicStyle: ({ useStraightNoteFlags: false })
            title: qsTrc("notation/engravingoptions", "Further from the stem end: curved flag, stem up")
            hint: qsTrc("notation/engravingoptions", "Makes room for the flag.")
            max: 3
            enabled: !Boolean(page.value("useStraightNoteFlags"))
        }

        EoNumber {
            sid: "tremoloFlagOffsetDown"
            music: "\\stemDown e'8:16 \\noBeam"
            musicStyle: ({ useStraightNoteFlags: false })
            title: qsTrc("notation/engravingoptions", "Further from the stem end: curved flag, stem down")
            hint: qsTrc("notation/engravingoptions", "Makes room for the flag.")
            max: 3
            enabled: !Boolean(page.value("useStraightNoteFlags"))
        }

        EoNumber {
            sid: "tremoloMultiFlagOffsetStraight"
            music: "\\stemUp c'16:8"
            musicStyle: ({ useStraightNoteFlags: true })
            title: qsTrc("notation/engravingoptions", "Further still: two or more straight flags")
            hint: qsTrc("notation/engravingoptions", "For sixteenth notes and shorter.")
            max: 3
            enabled: Boolean(page.value("useStraightNoteFlags"))
        }

        EoNumber {
            sid: "tremoloMultiFlagOffset"
            music: "\\stemUp c'16:8"
            musicStyle: ({ useStraightNoteFlags: false })
            title: qsTrc("notation/engravingoptions", "Further still: two or more curved flags")
            hint: qsTrc("notation/engravingoptions", "For sixteenth notes and shorter.")
            max: 3
            enabled: !Boolean(page.value("useStraightNoteFlags"))
        }

        EoNumber {
            sid: "tremoloBuzzRollOffsetUp"
            music: "\\stemUp c'4:z"
            title: qsTrc("notation/engravingoptions", "Buzz roll: further from the stem end")
            hint: qsTrc("notation/engravingoptions", "For the Z on stems which point up.")
            max: 2
        }

        EoNumber {
            sid: "tremoloSingleNoteSlant"
            music: "\\stemUp c''8:16 \\noBeam d''8:32 \\noBeam"
            title: qsTrc("notation/engravingoptions", "Slant of a stroke")
            hint: qsTrc("notation/engravingoptions",
                        "In stroke thicknesses: 1 raises the right end by one, 0 is level.")
            max: 3
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Two-note tremolos")
        music: "\\tremolo 16 { c''8 d''8 }"

        EoChoice {
            sid: "tremoloStyle"
            music: "\\tremolo 32 { c''2 e''2 }"
            title: qsTrc("notation/engravingoptions", "Strokes between two half notes")
            hint: qsTrc("notation/engravingoptions",
                        "Default: no stroke touches the stems. Traditional: all do, like beams. Traditional " +
                        "alternative: only the outer one does.")
            presentation: "tiles"
            tileWidth: 168
            tileHeight: 84
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Default") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Traditional") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Traditional alternative") }
            ]
        }

        EoNumber {
            sid: "tremoloTwoNoteStemGap"
            music: "\\tremolo 32 { c''2 e''2 }"
            musicStyle: ({ tremoloStyle: 0 })
            title: qsTrc("notation/engravingoptions", "Stroke to stem")
            hint: qsTrc("notation/engravingoptions", "Where the strokes do not touch the stems.")
            max: 3
            enabled: page.value("tremoloStyle") !== 1
        }

        EoNumber {
            sid: "tremoloTwoNoteMinStrokeLength"
            music: "\\tremolo 16 { c''8 d''8 }"
            musicStyle: ({ tremoloStyle: 0 })
            title: qsTrc("notation/engravingoptions", "Shortest stroke")
            hint: qsTrc("notation/engravingoptions",
                        "When the notes stand close, the gap to the stems shrinks before a stroke gets shorter than " +
                        "this.")
            max: 3
            enabled: page.value("tremoloStyle") !== 1
        }

        EoNumber {
            sid: "tremoloTwoNoteMinStemGap"
            music: "\\tremolo 16 { c''8 d''8 }"
            musicStyle: ({ tremoloStyle: 0, tremoloTwoNoteMinStrokeLength: 2.5 })
            title: qsTrc("notation/engravingoptions", "Stroke to stem, at least")
            hint: qsTrc("notation/engravingoptions", "Counts more than the shortest stroke.")
            max: 3
            enabled: page.value("tremoloStyle") !== 1
        }
    }
}
