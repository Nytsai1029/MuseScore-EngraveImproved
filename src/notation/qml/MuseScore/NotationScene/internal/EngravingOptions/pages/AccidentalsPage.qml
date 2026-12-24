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

    code: "accidentals"
    legacyCodes: ["accidentals"]
    title: qsTrc("EditStyleBase", "Accidentals")
    group: qsTrc("notation/engravingoptions", "Notes and rests")

    EoSection {
        title: qsTrc("notation/engravingoptions", "Distances")

        EoNumber {
            sid: "accidentalNoteDistance"
            music: "fis'4"
            title: qsTrc("notation/engravingoptions", "Accidental to its note")
            hint: qsTrc("notation/engravingoptions", "Gap to the notehead on its right.")
            min: -10
            step: 0.01
            decimals: 3
        }

        EoNumber {
            sid: "accidentalDistance"
            music: "<cis' dis'>4 <ees' fes'>4"
            title: qsTrc("notation/engravingoptions", "Accidental to accidental")
            hint: qsTrc("notation/engravingoptions", "Sideways gap between two columns in a chord.")
            min: -10
            step: 0.01
            decimals: 3
        }

        EoNumber {
            sid: "accidentalVerticalClearance"
            music: "<cis' e' gis'>4 <des' fes' bes'>4 <c' eis' g' bis'>4 <fis' ais' cis'' fis''>4"
            title: qsTrc("notation/engravingoptions", "Vertical gap needed to share a column")
            hint: qsTrc("notation/engravingoptions", "With less room, one of the two moves to the next column.")
            max: 1
            step: 0.01
        }

        EoNumber {
            sid: "accidentalSharpVerticalClearance"
            music: "<fis' eis''>4"
            musicStyle: ({ musicalSymbolFont: "Bravura" })
            title: qsTrc("notation/engravingoptions", "The same for two sharps")
            hint: qsTrc("notation/engravingoptions", "Sharps may stand closer than other accidentals.")
            max: 1
            step: 0.01
        }

        EoNumber {
            sid: "accidentalChordVerticalClearance"
            music: "\\stemDown <c'' d'' gis''>4"
            title: qsTrc("notation/engravingoptions", "Vertical gap needed to pass a notehead or stem")
            hint: qsTrc("notation/engravingoptions",
                        "With this much room the accidental may stand above or below it instead of to its left.")
            max: 1
            step: 0.01
        }

        EoNumber {
            sid: "accidentalNaturalExtraPadding"
            music: "<fis' a' cis''>4 c''4 bis'4"
            title: qsTrc("notation/engravingoptions", "Extra gap beside a natural")
            hint: qsTrc("notation/engravingoptions",
                        "Keeps its strokes from merging with a stem or a neighbouring natural or flat.")
            max: 1
            step: 0.01
        }

        EoNumber {
            sid: "accidentalFlatLowerNotePadding"
            music: "\\stemUp <c'' des''>4"
            title: qsTrc("notation/engravingoptions", "Flat to a lower notehead")
            hint: qsTrc("notation/engravingoptions", "A flat may come this close to a notehead below its own note.")
            max: 1
            step: 0.01
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Accidentals and ledger lines")

        EoToggle {
            sid: "accidentalFlushToLedgerLine"
            music: "ais''4 <c''' eis'''>4"
            title: qsTrc("notation/engravingoptions", "Accidental touches the ledger line")
            hint: qsTrc("notation/engravingoptions", "Off: the gaps below are kept.")
        }

        EoNumber {
            sid: "accidentalFlushToLedgerLineInset"
            music: "ais''4"
            musicStyle: ({ accidentalFlushToLedgerLine: true })
            title: qsTrc("notation/engravingoptions", "How far it reaches into the ledger line")
            hint: qsTrc("notation/engravingoptions", "Closes the hairline between them.")
            min: -0.5
            max: 0.5
            step: 0.01
            enabled: Boolean(page.value("accidentalFlushToLedgerLine"))
        }

        EoNumber {
            sid: "accidentalLedgerLinePadding"
            music: "fis'''4"
            musicStyle: ({ accidentalFlushToLedgerLine: false })
            title: qsTrc("notation/engravingoptions", "Sharp or natural to any ledger line, at least")
            hint: qsTrc("notation/engravingoptions",
                        "Also where the outline of the sign would leave room. Flats may pass ledger lines.")
            min: -0.5
            max: 1
            step: 0.01
            enabled: !Boolean(page.value("accidentalFlushToLedgerLine"))
        }

        EoNumber {
            sid: "accidentalLedgerLineDistance"
            music: "<cis''' e'''>4"
            title: qsTrc("notation/engravingoptions", "Accidental to the ledger line beside it")
            hint: qsTrc("notation/engravingoptions", "A flat keeps no gap to the lines below its note.")
            max: 2
            step: 0.01
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Stacking in chords")

        EoToggle {
            sid: "keepAccidentalSecondsTogether"
            music: "<cis' dis' fis' ais'>4"
            title: qsTrc("notation/engravingoptions", "Keep the accidentals of a second side by side")
            hint: qsTrc("notation/engravingoptions", "They stand in neighbouring columns whatever the usual order.")
        }

        EoToggle {
            sid: "alignAccidentalOctavesAcrossSubChords"
            music: "<dis' fis' gis' fis''>4"
            title: qsTrc("notation/engravingoptions", "Align octaves in wide chords")
            hint: qsTrc("notation/engravingoptions",
                        "Equal accidentals an octave apart share a column even when the chord is split into several " +
                        "stacks.")
        }

        EoToggle {
            sid: "alignOffsetOctaveAccidentals"
            music: "<fis' g' fis''>4"
            title: qsTrc("notation/engravingoptions", "Align octaves when a notehead is displaced")
            hint: qsTrc("notation/engravingoptions",
                        "Although one of the two notes stands on the other side of the stem.")
        }

        EoToggle {
            sid: "accidentalOrderFollowsNoteDisplacement"
            music: "<cis' dis' fis' gis'>4"
            title: qsTrc("notation/engravingoptions", "Keep each accidental near its own notehead")
            hint: qsTrc("notation/engravingoptions",
                        "With noteheads on both sides of the stem, those on the right are placed first.")
        }

        EoNumber {
            sid: "accidentalStackSplitInterval"
            music: "<cis' eis' dis'' fis''>4"
            title: qsTrc("notation/engravingoptions", "Interval which starts a new stack")
            hint: qsTrc("notation/engravingoptions",
                        "In scale steps: 6 is a seventh. Accidentals further apart begin close to the notes again.")
            min: 1
            max: 20
            step: 1
            decimals: 0
        }

        EoNumber {
            sid: "accidentalSmallGroupLimit"
            music: "<eis' gis' dis'' fis''>4"
            title: qsTrc("notation/engravingoptions", "Zigzag order up to this many accidentals")
            hint: qsTrc("notation/engravingoptions", "Top, bottom, second from the top, and so on.")
            max: 12
            step: 1
            decimals: 0
        }

        EoNumber {
            sid: "accidentalLargeGroupLimit"
            music: "<bis eis' gis' bis' dis'' fis'' ais''>4"
            title: qsTrc("notation/engravingoptions", "Compact order from more than this many")
            hint: qsTrc("notation/engravingoptions",
                        "Every column is filled as far as possible. In between, the order with fewer columns is " +
                        "taken.")
            max: 20
            step: 1
            decimals: 0
        }

        EoNumber {
            sid: "accidentalDisplacementSplitThreshold"
            music: "<dis'' fis'' ais'' cis'''>4"
            musicStyle: ({ ledgerLineLength: 0.65 })
            title: qsTrc("notation/engravingoptions", "Difference in reach which splits a stack")
            hint: qsTrc("notation/engravingoptions",
                        "If some accidentals can stand closer to the notes than the rest by more than this, they " +
                        "are placed first.")
            max: 3
        }

        EoNumber {
            sid: "accidentalColumnAlignThreshold"
            music: "<fis' cis'''>4"
            musicStyle: ({
                ledgerLineLength: 0.85,
                accidentalStackSplitInterval: 8,
                accidentalDisplacementSplitThreshold: 2.0
            })
            title: qsTrc("notation/engravingoptions", "Align accidentals which are nearly in line")
            hint: qsTrc("notation/engravingoptions",
                        "Equal accidentals of a column line up when they differ sideways by less than this.")
            max: 3
        }

        EoNumber {
            sid: "accidentalOffsetOctaveAlignMaxDistance"
            music: "\\stemDown <cis' d' e'! cis''>4"
            musicStyle: ({ alignOffsetOctaveAccidentals: true })
            title: qsTrc("notation/engravingoptions", "Align displaced octaves up to this difference")
            hint: qsTrc("notation/engravingoptions", "Only with ‘Align octaves when a notehead is displaced’.")
            max: 6
            step: 0.1
            enabled: Boolean(page.value("alignOffsetOctaveAccidentals"))
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Kerning")
        hint: qsTrc("notation/engravingoptions", "Tucking accidentals into each other saves a column.")
        music: "<ees' aes'>4"

        EoToggle {
            sid: "accidentalKernFourths"
            music: "<ees' aes'>4"
            title: qsTrc("notation/engravingoptions", "Tuck a flat under the accidental a fourth above")
            hint: qsTrc("notation/engravingoptions", "Under a flat or a natural. Off: it stands fully to the left.")
        }

        EoNumber {
            sid: "accidentalFlatKerningOfFourth"
            music: "<ees' aes'>4"
            musicStyle: ({ accidentalKernFourths: true })
            title: qsTrc("notation/engravingoptions", "Flat under a flat")
            hint: qsTrc("notation/engravingoptions", "Sideways gap; negative overlaps.")
            min: -1
            max: 1
            step: 0.01
            enabled: Boolean(page.value("accidentalKernFourths"))
        }

        EoNumber {
            sid: "accidentalNaturalKerningOfFourth"
            music: "<ees' a'!>4"
            musicStyle: ({ accidentalKernFourths: true })
            title: qsTrc("notation/engravingoptions", "Flat under a natural")
            hint: qsTrc("notation/engravingoptions", "Sideways gap; negative overlaps.")
            min: -1
            max: 1
            step: 0.01
            enabled: Boolean(page.value("accidentalKernFourths"))
        }

        EoToggle {
            sid: "accidentalNaturalSixthsShareColumn"
            music: "<e'! c''!>4"
            musicStyle: ({ accidentalVerticalClearance: 0.5 })
            title: qsTrc("notation/engravingoptions", "Naturals a sixth apart share a column")
            hint: qsTrc("notation/engravingoptions", "They interlock although their outlines are closer than usual.")
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Cautionary accidentals and parentheses")

        EoToggle {
            sid: "showCautionaryAccidentals"
            music: "fis''4 | f''4"
            title: qsTrc("notation/engravingoptions", "Remind of accidentals in the next measure")
            hint: qsTrc("notation/engravingoptions",
                        "The first time an altered note comes back in the next measure. Not after a change of key.")
        }

        EoToggle {
            sid: "cautionaryAccidentalsInParentheses"
            music: "fis''4 | f''4"
            musicStyle: ({ showCautionaryAccidentals: true })
            title: qsTrc("notation/engravingoptions", "Put these reminders in parentheses")
            enabled: Boolean(page.value("showCautionaryAccidentals"))
        }

        EoToggle {
            sid: "bracketedAccidentalUseSmuflSym"
            music: "cis''?4 bes'?4"
            musicStyle: ({ musicalSymbolFont: "Bravura" })
            title: qsTrc("notation/engravingoptions", "Use the font’s own signs with parentheses")
            hint: qsTrc("notation/engravingoptions", "Tighter. Off: parentheses are added at the distance below.")
        }

        EoNumber {
            sid: "bracketedAccidentalPadding"
            music: "cis''?4 bes'?4"
            musicStyle: ({ bracketedAccidentalUseSmuflSym: false })
            title: qsTrc("notation/engravingoptions", "Gap inside the brackets")
            hint: qsTrc("notation/engravingoptions",
                        "Between the accidental and its parentheses or brackets. Not for the font’s own signs.")
            min: -10
            max: 10
            step: 0.1
            decimals: 3
        }
    }
}
