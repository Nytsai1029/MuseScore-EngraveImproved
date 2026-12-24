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

    code: "arpeggios"
    legacyCodes: ["arpeggios"]
    title: qsTrc("EditStyleBase", "Arpeggios")
    group: qsTrc("notation/engravingoptions", "Notes and rests")

    EoSection {
        title: qsTrc("notation/engravingoptions", "Arpeggios")
        music: "c''4 <f' a' c''>4 \\arpeggio"

        EoNumber {
            sid: "arpeggioNoteDistance"
            music: "c''4 <f' a' c''>4 \\arpeggio"
            title: qsTrc("notation/engravingoptions", "Arpeggio to notehead")
            hint: qsTrc("notation/engravingoptions", "For chords without accidentals.")
            max: 10
            step: 0.2
        }

        EoNumber {
            sid: "arpeggioAccidentalDistance"
            music: "<c' e' gis'>4 \\arpeggio r2."
            title: qsTrc("notation/engravingoptions", "Arpeggio to accidental")
            hint: qsTrc("notation/engravingoptions", "Measured from the line itself.")
            step: 0.1
        }

        EoNumber {
            sid: "arpeggioAccidentalDistanceMin"
            music: "<c' e' g' cis''>2 \\arpeggioUp"
            title: qsTrc("notation/engravingoptions", "Arrowhead or hook to accidental")
            hint: qsTrc("notation/engravingoptions",
                        "Where the accidental is at their height and cannot stand closer.")
            step: 0.1
        }

        EoNumber {
            sid: "arpeggioLedgerLineDistance"
            music: "<a c' e' g'>4 \\arpeggio"
            title: qsTrc("notation/engravingoptions", "Arpeggio to ledger line")
            max: 2
        }

        EoNumber {
            sid: "arpeggioLineWidth"
            music: "c''4 <f' a' c''>4 \\arpeggioBracket"
            title: qsTrc("EditStyleBase", "Line thickness:")
            hint: qsTrc("notation/engravingoptions",
                        "For straight arpeggios and brackets. The wavy line comes from the music font.")
            max: 2
            step: 0.01
        }

        EoNumber {
            sid: "arpeggioHookLen"
            music: "c''4 <f' a' c''>4 \\arpeggioBracket"
            title: qsTrc("notation/engravingoptions", "Length of the bracket’s hooks")
            max: 5
            step: 0.1
        }

        EoToggle {
            sid: "arpeggioHiddenInStdIfTab"
            music: "\\linkedTab <c' e' g'>4 \\arpeggio r2."
            musicStyle: ({ enableVerticalSpread: false, akkoladeDistance: 5.0 })
            title: qsTrc("notation/engravingoptions", "Only in the tablature if there is one")
            hint: qsTrc("notation/engravingoptions", "For a staff linked to a visible tablature staff.")
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Extent")
        hint: qsTrc("notation/engravingoptions", "How far an arpeggio reaches beyond the outer notes of its chord.")

        EoNumber {
            sid: "arpeggioTopExtensionInSpace"
            music: "<b' e''>2 \\arpeggioUp"
            title: qsTrc("notation/engravingoptions", "Wavy line above a top note in a space")
            hint: qsTrc("notation/engravingoptions",
                        "Inside the staff. Over a note on a line it ends level with the notehead.")
            max: 1
        }

        EoNumber {
            sid: "arpeggioTopExtensionBothInSpaces"
            music: "<f' a' c''>2 \\arpeggio"
            title: qsTrc("notation/engravingoptions", "The same when the lowest note is in a space too")
            hint: qsTrc("notation/engravingoptions", "Used instead of the value above.")
            max: 1
        }

        EoNumber {
            sid: "arpeggioStraightExtension"
            music: "<f' a' c''>2 \\arpeggioUpStraight"
            title: qsTrc("notation/engravingoptions", "Straight line beyond the outer notes")
            hint: qsTrc("notation/engravingoptions", "At the top and at the bottom.")
            max: 2
        }
    }
}
