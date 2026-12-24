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

    code: "bend"
    legacyCodes: ["bend"]
    title: qsTrc("notation/engravingoptions", "Bends")
    group: qsTrc("notation/engravingoptions", "Lines")

    EoSection {
        title: qsTrc("notation/engravingoptions", "Guitar bends")

        EoChoice {
            sid: "guitarBendUseFull"
            music: "\\tab a'4 \\bend b'4 r2"
            title: qsTrc("notation/engravingoptions", "Label for full bends")
            hint: qsTrc("notation/engravingoptions", "What a whole-tone bend shows on tablature.")
            choices: [
                { value: false, title: qsTrc("notation/engravingoptions", "1") },
                { value: true, title: qsTrc("notation/engravingoptions", "full") }
            ]
        }

        EoToggle {
            sid: "useCueSizeFretForGraceBends"
            music: "\\tab \\grace g'8 \\bend a'4 r4"
            title: qsTrc("notation/engravingoptions", "Small fret numbers for grace note bends")
            hint: qsTrc("notation/engravingoptions",
                        "Off: a grace note which begins a bend keeps the normal size on tablature.")
        }

        EoNumber {
            sid: "minGuitarBendLength"
            music: "a'16 \\bend b'16 r8 r4 r2"
            title: qsTrc("notation/engravingoptions", "Shortest bend")
            hint: qsTrc("notation/engravingoptions", "The notes move apart for it.")
            max: 10
            step: 0.1
            decimals: 1
        }

        EoLink {
            title: qsTrc("notation/engravingoptions", "Edit bend text style")
            target: "bend"
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "On standard staves")
        music: "a'4 \\bend b'4 r2"

        EoNumber {
            sid: "guitarBendLineWidth"
            title: qsTrc("EditStyleBase", "Line thickness:")
            step: 0.01
        }

        EoNumber {
            sid: "guitarBendNoteVerticalPadding"
            title: qsTrc("notation/engravingoptions", "End to notehead")
            hint: qsTrc("notation/engravingoptions", "Vertical gap.")
            max: 2
        }

        EoNumber {
            sid: "guitarBendNoteHorizontalIndent"
            title: qsTrc("notation/engravingoptions", "Ends move in by")
            hint: qsTrc("notation/engravingoptions",
                        "From the middle of the notehead; inside a chord, from its edge.")
            max: 2
        }

        EoNumber {
            sid: "guitarBendMinVertexHeight"
            title: qsTrc("notation/engravingoptions", "Height of the shortest bends")
            hint: qsTrc("notation/engravingoptions", "Of the peak above the line between both ends.")
            max: 5
        }

        EoNumber {
            sid: "guitarBendMaxVertexHeight"
            music: "a'1 \\bend b'1"
            musicStyle: ({ measureSpacing: 2.2 })
            title: qsTrc("notation/engravingoptions", "Height, at most")
            hint: qsTrc("notation/engravingoptions", "For long bends.")
            max: 8
        }

        EoNumber {
            sid: "guitarBendVertexHeightGrowth"
            title: qsTrc("notation/engravingoptions", "Longer bends rise by")
            hint: qsTrc("notation/engravingoptions", "For each staff space of length beyond the first.")
            max: 1
            step: 0.01
        }

        EoNumber {
            sid: "guitarBendStaffLineClearance"
            title: qsTrc("notation/engravingoptions", "To a staff line")
            hint: qsTrc("notation/engravingoptions", "Ends and peak move until they are this far away.")
            max: 0.5
            step: 0.01
        }

        EoNumber {
            sid: "guitarBendChordPadding"
            music: "<a' e''>4 \\bend <b' e''>4 r2"
            title: qsTrc("notation/engravingoptions", "To a stem or another note of the chord")
            hint: qsTrc("notation/engravingoptions", "Sideways gap; also to dots.")
            max: 2
        }

        EoNumber {
            sid: "guitarBendSlightBendNoteGap"
            music: "a'4 \\slightBend r4"
            title: qsTrc("notation/engravingoptions", "Slight bend: from the notehead")
            hint: qsTrc("notation/engravingoptions", "Sideways gap to the small quarter-tone curve.")
            max: 2
        }

        EoNumber {
            sid: "guitarBendSlightBendRaise"
            music: "a'4 \\slightBend r4"
            title: qsTrc("notation/engravingoptions", "Slight bend: start above the note")
            hint: qsTrc("notation/engravingoptions", "From the middle of the notehead.")
            min: -1
            max: 2
        }

        EoNumber {
            sid: "guitarBendSlightBendWidth"
            music: "a'4 \\slightBend r4"
            title: qsTrc("notation/engravingoptions", "Slight bend: width")
            hint: qsTrc("notation/engravingoptions", "Also on tablature.")
            min: 0.25
            max: 5
        }

        EoNumber {
            sid: "guitarBendSlightBendHeight"
            music: "a'4 \\slightBend r4"
            title: qsTrc("notation/engravingoptions", "Slight bend: height")
            hint: qsTrc("notation/engravingoptions", "From its start to its top.")
            min: 0.25
            max: 5
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "On tablature staves")
        music: "\\tab a'4 \\bend b'4 r2"

        EoNumber {
            sid: "guitarBendLineWidthTab"
            title: qsTrc("EditStyleBase", "Line thickness:")
            hint: qsTrc("notation/engravingoptions", "Also of the dashed hold line.")
            max: 10
            step: 0.01
        }

        EoNumber {
            sid: "guitarBendArrowWidth"
            title: qsTrc("EditStyleBase", "Arrow width:")
            max: 10
            step: 0.1
        }

        EoNumber {
            sid: "guitarBendArrowHeight"
            title: qsTrc("EditStyleBase", "Arrow height:")
            max: 10
            step: 0.1
        }

        EoNumber {
            sid: "guitarBendHeightAboveTABStaff"
            title: qsTrc("notation/engravingoptions", "Height above the staff")
            hint: qsTrc("notation/engravingoptions", "In string distances, without the arrow.")
            step: 0.1
        }

        EoNumber {
            sid: "guitarBendPartialBendHeight"
            music: "\\tab a'4 \\bend b'4 \\bend cis''4 r4"
            title: qsTrc("notation/engravingoptions", "Height of a further bend")
            hint: qsTrc("notation/engravingoptions",
                        "How far a bend rises after another one, or a partial release falls.")
            step: 0.1
        }

        EoNumber {
            sid: "guitarBendTabNoteVerticalPadding"
            music: "\\tab \\grace a'8 \\preBend b'4"
            title: qsTrc("notation/engravingoptions", "To the fret number, vertically")
            hint: qsTrc("notation/engravingoptions", "For pre-bends and full releases.")
            max: 2
        }

        EoNumber {
            sid: "guitarBendTabNoteHorizontalIndent"
            title: qsTrc("notation/engravingoptions", "To the fret number, sideways")
            max: 2
        }

        EoNumber {
            sid: "guitarBendTabTextPadding"
            title: qsTrc("notation/engravingoptions", "Arrow to its text")
            hint: qsTrc("notation/engravingoptions", "As ‘full’ or ‘½’.")
            max: 2
        }

        EoNumber {
            sid: "guitarBendTabMinWidth"
            music: "\\tab a'16 \\bend b'16 r8 r4 r2"
            title: qsTrc("notation/engravingoptions", "Narrowest bend")
            hint: qsTrc("notation/engravingoptions", "However close the notes are.")
            max: 5
        }

        EoNumber {
            sid: "guitarBendHoldLineEndInset"
            music: "\\tab a'4 \\bend b'4~ b'4 c''4"
            title: qsTrc("notation/engravingoptions", "Hold line to the next note")
            hint: qsTrc("notation/engravingoptions", "Also to a barline.")
            max: 5
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Legacy bends")
        music: "a'4 \\oldBend r4"
        hint: qsTrc("notation/engravingoptions", "From older scores and some imported Guitar Pro files.")

        EoNumber {
            sid: "bendArrowWidth"
            title: qsTrc("notation/engravingoptions", "Size of the arrow")
            hint: qsTrc("notation/engravingoptions", "It is as high as it is wide.")
            step: 0.1
        }

        EoNumber {
            sid: "bendLineWidth"
            title: qsTrc("EditStyleBase", "Line thickness:")
            step: 0.01
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Tremolo bar")
        music: "a'4 \\tremoloBar r4"

        EoNumber {
            sid: "tremoloBarYOffset"
            title: qsTrc("notation/engravingoptions", "Height above the staff")
            hint: qsTrc("notation/engravingoptions", "Where the curve begins, from the top line.")
            max: 8
            step: 0.1
            decimals: 1
        }

        EoNumber {
            sid: "tremoloBarHeightScale"
            title: qsTrc("notation/engravingoptions", "Depth of the curve")
            hint: qsTrc("notation/engravingoptions",
                        "Per hundredth of a semitone: 0.02 draws a dip of one semitone 2 sp deep.")
            min: 0.005
            max: 0.1
            step: 0.005
            decimals: 3
        }

        EoNumber {
            sid: "tremoloBarLineWidth"
            title: qsTrc("EditStyleBase", "Line thickness:")
            step: 0.01
        }
    }
}
