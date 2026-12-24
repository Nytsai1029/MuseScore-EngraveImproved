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

    code: "lines"
    title: qsTrc("notation/engravingoptions", "Lines in general")
    group: qsTrc("notation/engravingoptions", "Lines")
    music: "c''4 \\startTextLine \"sul pont.\" \\hooks none 45 d''4 e''4 f''4 | e''4 d''4 \\stopTextLine c''2"

    EoSection {
        title: qsTrc("notation/engravingoptions", "All lines")

        EoNumber {
            sid: "lineEndInset"
            title: qsTrc("notation/engravingoptions", "End of a line to the next note")
            hint: qsTrc("notation/engravingoptions",
                        "For text lines, let ring, palm mute and tempo changes. Other lines have a value of their " +
                        "own.")
            max: 5
        }

        EoNumber {
            sid: "lineAngledHookWidthRatio"
            music: "e'4 \\startTextLine \"sul pont.\" \\hooks none 45 f'4 g'4 a'4 | g'4 f'4 \\stopTextLine e'2"
            title: qsTrc("notation/engravingoptions", "Slant of an angled hook")
            hint: qsTrc("notation/engravingoptions", "1 is 45°; smaller is steeper.")
            max: 2
        }

        EoNumber {
            sid: "lineDottedGapLen"
            title: qsTrc("notation/engravingoptions", "Dot to dot in dotted lines")
            hint: qsTrc("notation/engravingoptions",
                        "In line thicknesses, from middle to middle: with 2, gap and dot are equal.")
            min: 0.5
            max: 10
            step: 0.01
            musicStyle: ({ textLineLineStyle: 2 })
        }
    }
}
