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

    code: "notes"
    legacyCodes: ["notes"]
    title: qsTrc("EditStyleBase", "Notes")
    group: qsTrc("notation/engravingoptions", "Notes and rests")

    EoSection {
        title: qsTrc("notation/engravingoptions", "Ledger lines")
        music: "c'''4"

        EoNumber {
            sid: "ledgerLineWidth"
            music: "c'''4"
            title: qsTrc("EditStyleBase", "Ledger line thickness:")
            step: 0.01
        }

        EoNumber {
            sid: "ledgerLineLength"
            music: "c'''4"
            title: qsTrc("notation/engravingoptions", "Length beyond the notehead")
            hint: qsTrc("notation/engravingoptions", "On each side.")
            step: 0.1
        }

        EoToggle {
            sid: "ledgerLineAutoCut"
            music: "c'''16[ d''' e''' f''']"
            title: qsTrc("notation/engravingoptions", "Shorten ledger lines which would touch")
            hint: qsTrc("notation/engravingoptions",
                        "In fast passages only the part beyond the notehead is cut. Choose below what they keep " +
                        "clear of.")
        }

        EoToggle {
            sid: "ledgerLineAutoCutAvoidLedgerLines"
            music: "c'''16[ d''' e''' f''']"
            musicStyle: ({ ledgerLineAutoCut: true })
            title: qsTrc("notation/engravingoptions", "Keep clear of other ledger lines")
            hint: qsTrc("notation/engravingoptions", "Those at the same height.")
            enabled: Boolean(page.value("ledgerLineAutoCut"))
        }

        EoToggle {
            sid: "ledgerLineAutoCutAvoidNoteheads"
            music: "<< { a''4 } \\\\ { g''4 } >>"
            musicStyle: ({ ledgerLineAutoCut: true })
            title: qsTrc("notation/engravingoptions", "Keep clear of noteheads")
            hint: qsTrc("notation/engravingoptions", "Those of other chords or voices, not of the same chord.")
            enabled: Boolean(page.value("ledgerLineAutoCut"))
        }

        EoToggle {
            sid: "ledgerLineAutoCutAvoidStems"
            music: "\\stemUp f'''32[ c'''' f''' c'''']"
            musicStyle: ({ ledgerLineAutoCut: true })
            title: qsTrc("notation/engravingoptions", "Keep clear of stems")
            hint: qsTrc("notation/engravingoptions", "Those of other chords or voices, not of the same chord.")
            enabled: Boolean(page.value("ledgerLineAutoCut"))
        }

        EoNumber {
            sid: "ledgerLineLedgerLineDistance"
            music: "c'''16[ d''' e''' f''']"
            musicStyle: ({ ledgerLineAutoCut: true })
            title: qsTrc("notation/engravingoptions", "Normal gap between ledger lines")
            hint: qsTrc("notation/engravingoptions",
                        "The gap of shortened lines below is a part of it. Notes are not moved apart by it.")
            max: 2
            enabled: Boolean(page.value("ledgerLineAutoCut"))
                     && (Boolean(page.value("ledgerLineAutoCutAvoidLedgerLines"))
                         || Boolean(page.value("ledgerLineAutoCutAvoidNoteheads"))
                         || Boolean(page.value("ledgerLineAutoCutAvoidStems")))
        }

        EoNumber {
            sid: "ledgerLineAutoCutGapRatio"
            music: "c'''16[ d''' e''' f''']"
            musicStyle: ({ ledgerLineAutoCut: true })
            title: qsTrc("notation/engravingoptions", "Gap after shortening")
            hint: qsTrc("notation/engravingoptions", "As a part of the normal gap: 0.5 leaves half of it.")
            max: 2
            enabled: Boolean(page.value("ledgerLineAutoCut"))
                     && (Boolean(page.value("ledgerLineAutoCutAvoidLedgerLines"))
                         || Boolean(page.value("ledgerLineAutoCutAvoidNoteheads"))
                         || Boolean(page.value("ledgerLineAutoCutAvoidStems")))
        }

        EoNumber {
            sid: "ledgerLineAutoCutMinGap"
            music: "c'''16[ d''' e''' f''']"
            musicStyle: ({ ledgerLineAutoCut: true })
            title: qsTrc("notation/engravingoptions", "Gap after shortening, at least")
            hint: qsTrc("notation/engravingoptions", "0: only the ratio above counts.")
            max: 2
            step: 0.05
            enabled: Boolean(page.value("ledgerLineAutoCut"))
                     && (Boolean(page.value("ledgerLineAutoCutAvoidLedgerLines"))
                         || Boolean(page.value("ledgerLineAutoCutAvoidNoteheads"))
                         || Boolean(page.value("ledgerLineAutoCutAvoidStems")))
        }

        EoNumber {
            sid: "ledgerLineAutoCutMinExtension"
            music: "c'''16[ d''' e''' f''']"
            musicStyle: ({ ledgerLineAutoCut: true, ledgerLineAutoCutMinGap: 1.5 })
            title: qsTrc("notation/engravingoptions", "Length kept beyond the notehead")
            hint: qsTrc("notation/engravingoptions",
                        "Counts more than the gap. 0: a line may be cut down to the notehead.")
            max: 1
            step: 0.01
            enabled: Boolean(page.value("ledgerLineAutoCut"))
                     && (Boolean(page.value("ledgerLineAutoCutAvoidLedgerLines"))
                         || Boolean(page.value("ledgerLineAutoCutAvoidNoteheads"))
                         || Boolean(page.value("ledgerLineAutoCutAvoidStems")))
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Augmentation dots")
        music: "c'4."

        EoNumber {
            sid: "dotMag"
            music: "c'4."
            title: qsTrc("EditStyleBase", "Dot size:")
            hint: qsTrc("notation/engravingoptions", "Relative to the note it belongs to.")
            min: 50
            max: 200
            step: 1
            decimals: 0
            percent: true
        }

        EoNumber {
            sid: "dotNoteDistance"
            music: "c'4."
            title: qsTrc("notation/engravingoptions", "Note to dot")
            hint: qsTrc("notation/engravingoptions", "Also from a rest to its dot.")
            step: 0.1
        }

        EoNumber {
            sid: "dotDotDistance"
            music: "c'4.."
            title: qsTrc("notation/engravingoptions", "Dot to dot")
            hint: qsTrc("notation/engravingoptions", "From left edge to left edge.")
            step: 0.1
        }

        EoToggle {
            sid: "dotBelowLineForLowerVoices"
            music: "<< { b'4. r8 r2 } \\\\ { g'4. r8 r2 } >>"
            title: qsTrc("notation/engravingoptions", "Dots of voices 2 and 4 go below the line")
            hint: qsTrc("notation/engravingoptions", "For notes on a staff line. Off: all dots go above it.")
        }

        EoNumber {
            sid: "dotFlagVerticalClearance"
            music: "\\stemUp f'8."
            musicStyle: ({ stemLength: 3.75 })
            title: qsTrc("notation/engravingoptions", "Room under a flag for a dot")
            hint: qsTrc("notation/engravingoptions",
                        "With less room than this, the dot moves to the right of the flag.")
            min: -1
            max: 2
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Voices sharing a staff")

        EoToggle {
            sid: "combineVoice"
            music: "<< { \\stemUp c''4 d''4 } \\\\ { \\stemUp b'4 c''4 } >>"
            title: qsTrc("notation/engravingoptions", "Set voices with the same stem direction as one chord")
            hint: qsTrc("notation/engravingoptions",
                        "Seconds go to both sides of the stem and the dots stand in one column.")
        }

        EoToggle {
            sid: "voiceUnisonShareHeadsDifferentDots"
            music: "<< { g'4. g'8 } \\\\ { g'8 g'4. } >>"
            title: qsTrc("notation/engravingoptions", "Unisons share a notehead even if only one is dotted")
            hint: qsTrc("notation/engravingoptions", "Off: they stand side by side.")
        }

        EoNumber {
            sid: "voiceOffsetNoteheadGap"
            music: "<< { c''2 } \\\\ { c''4 r4 } >>"
            title: qsTrc("notation/engravingoptions", "Noteheads side by side")
            hint: qsTrc("notation/engravingoptions",
                        "When two voices cannot overlap, as a unison which cannot share its head.")
            min: -0.5
            max: 1
            step: 0.01
        }

        EoNumber {
            sid: "voiceOffsetReducedNoteheadGap"
            music: "<< { d''4. r8 } \\\\ { c''4 r4 } >>"
            title: qsTrc("notation/engravingoptions", "Stem-up voice on the right")
            hint: qsTrc("notation/engravingoptions",
                        "When it goes there because of its dot or the other voice’s flag.")
            min: -0.5
            max: 1
            step: 0.01
        }

        EoNumber {
            sid: "voiceOffsetCrossedSecondOverlap"
            music: "<< { c''4 } \\\\ { d''4 } >>"
            title: qsTrc("notation/engravingoptions", "Crossed second: how far the heads overlap")
            hint: qsTrc("notation/engravingoptions",
                        "When the stem-down voice is the higher one. 0: the heads touch.")
            min: -1
            max: 1
            step: 0.01
        }

        EoNumber {
            sid: "voiceOffsetCrossedSecondDottedGap"
            music: "<< { c''4 r4 } \\\\ { d''4. r8 } >>"
            title: qsTrc("notation/engravingoptions", "Crossed second with a dot")
            hint: qsTrc("notation/engravingoptions",
                        "When only the higher, stem-down voice is dotted, it goes to the right.")
            min: -0.5
            max: 1
            step: 0.01
        }

        EoNumber {
            sid: "voiceOffsetFlagClearance"
            music: "<< { c''4 } \\\\ { e''8 r8 } >>"
            title: qsTrc("notation/engravingoptions", "Stem-down voice with a flag")
            hint: qsTrc("notation/engravingoptions", "It goes to the right, this far from the other notehead.")
            max: 2
            step: 0.01
        }

        EoNumber {
            sid: "voiceOffsetStemNoteheadPadding"
            music: "<< { c''4 } \\\\ { e''4 } >>"
            title: qsTrc("notation/engravingoptions", "Stem to the other voice’s notehead")
            hint: qsTrc("notation/engravingoptions", "For voices which cross without a unison or a second.")
            max: 2
            step: 0.01
        }

        EoNumber {
            sid: "voiceOffsetLedgerLineGap"
            music: "<< { a4 } \\\\ { c'4 } >>"
            title: qsTrc("notation/engravingoptions", "Stem to the other voice’s ledger lines")
            hint: qsTrc("notation/engravingoptions", "Outside the staff. Counts for flags too.")
            max: 1
            step: 0.01
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Grace notes")
        music: "\\acciaccatura c''8 e''4"

        EoToggle {
            sid: "graceNoteStemAlwaysUp"
            music: "\\acciaccatura e''8 d''4"
            title: qsTrc("notation/engravingoptions", "Grace note stems always up")
            hint: qsTrc("notation/engravingoptions", "With several voices, the stems follow the voice.")
        }

        EoNumber {
            sid: "graceToMainNoteDist"
            music: "\\appoggiatura a'4 a'4"
            title: qsTrc("notation/engravingoptions", "Grace note to normal note")
            hint: qsTrc("notation/engravingoptions", "The least gap; also to a rest.")
            step: 0.1
        }

        EoNumber {
            sid: "graceToGraceNoteDist"
            music: "\\acciaccatura { c''16 c'' c'' } c''4"
            title: qsTrc("notation/engravingoptions", "Grace note to grace note")
            hint: qsTrc("notation/engravingoptions", "The least gap.")
            step: 0.1
        }

        EoNumber {
            sid: "stemSlashPosition"
            music: "\\acciaccatura c''8 e''4"
            title: qsTrc("notation/engravingoptions", "Slash: distance from the stem tip")
            hint: qsTrc("notation/engravingoptions", "For grace notes with a curved flag.")
            step: 0.1
        }

        EoNumber {
            sid: "stemSlashAngle"
            music: "\\acciaccatura c''8 e''4"
            title: qsTrc("notation/engravingoptions", "Slash: angle")
            hint: qsTrc("notation/engravingoptions", "Larger is steeper.")
            max: 90
            step: 1
            decimals: 1
            unit: "°"
        }

        EoNumber {
            sid: "stemSlashThickness"
            music: "\\acciaccatura c''8 e''4"
            title: qsTrc("notation/engravingoptions", "Slash: thickness")
            step: 0.01
            decimals: 3
            showsDimension: false
        }

        EoNumber {
            sid: "stemSlashPositionReduction"
            music: "\\acciaccatura { c''8 d''8 } e''4"
            title: qsTrc("notation/engravingoptions", "Slash without a curved flag: how close to the tip")
            hint: qsTrc("notation/engravingoptions",
                        "As a part of the distance above. For beamed grace notes and straight flags.")
            max: 2
            step: 0.01
        }

        EoNumber {
            sid: "stemSlashMultiFlagAngleFactor"
            music: "\\acciaccatura c''16 e''4"
            musicStyle: ({ musicalSymbolFont: "Bravura" })
            title: qsTrc("notation/engravingoptions", "Slash with two or more flags: angle")
            hint: qsTrc("notation/engravingoptions",
                        "As a multiple of the angle above. Only for Bravura, Finale Maestro and Gonville, whose " +
                        "double flags are tall.")
            min: 0.5
            max: 2
            step: 0.01
        }

        EoNumber {
            sid: "stemSlashBeamedLength"
            music: "\\acciaccatura { c''8 d''8 } e''4"
            title: qsTrc("notation/engravingoptions", "Slash on a beamed group: length")
            hint: qsTrc("notation/engravingoptions", "It crosses the first stem and the beam.")
            min: 0.5
            max: 5
        }

        EoNumber {
            sid: "stemSlashBeamedObtuseLengthFactor"
            music: "\\stemUp \\acciaccatura { c''8 g''8 } e''4"
            title: qsTrc("notation/engravingoptions", "Slash on a beam which slants away: longer by")
            hint: qsTrc("notation/engravingoptions", "So that it still crosses the beam.")
            min: 0.5
            max: 2
            step: 0.01
        }

        EoNumber {
            sid: "stemSlashOverhangRatio"
            music: "\\acciaccatura c''8 e''4"
            title: qsTrc("notation/engravingoptions", "Slash: how far it starts left of the stem")
            hint: qsTrc("notation/engravingoptions", "In notehead widths.")
            max: 1.5
            step: 0.05
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Ambitus")

        EoNumber {
            sid: "ambitusMargin"
            music: "\\ambitus c''4 e''4 g'4"
            title: qsTrc("notation/engravingoptions", "Room beside the range sign")
            hint: qsTrc("notation/engravingoptions", "To the clef, key or time signature and to the first note.")
            step: 0.1
        }

        EoNumber {
            sid: "ambitusLineOffset"
            music: "\\ambitus c'4 c''4"
            title: qsTrc("notation/engravingoptions", "Line to notehead")
            hint: qsTrc("notation/engravingoptions", "Measured from the middle of each notehead.")
            max: 3
        }

        EoNumber {
            sid: "ambitusAccidentalUndercutRatio"
            music: "\\ambitus bes'2 des''2"
            title: qsTrc("notation/engravingoptions", "How far the lower accidental moves out")
            hint: qsTrc("notation/engravingoptions",
                        "When the two accidentals touch: 1 moves it fully to the left, less tucks it under the " +
                        "upper one.")
            max: 1
        }
    }
}
