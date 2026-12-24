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
import Muse.UiComponents 1.0

import ".."

EoPage {
    id: page

    code: "chord-symbols"
    legacyCodes: ["chord-symbols"]
    title: qsTrc("EditStyleBase", "Chord symbols")
    group: qsTrc("notation/engravingoptions", "Text")

    EoSection {
        title: qsTrc("notation/engravingoptions", "Appearance")
        music: "c''2 \\chordSymbol \"C7(b9)\" b'2 \\chordSymbol \"Bm7/D\" | f'2 \\chordSymbol \"Fmaj7\" g'2 " +
               "\\chordSymbol \"G7sus4\""

        EoChoice {
            sid: "chordStyle"
            title: qsTrc("notation/editstyle/chordsymbols", "Preset")
            hint: qsTrc("notation/engravingoptions",
                        "Standard: in the text font. Jazz: handwritten, with raised modifiers. Legacy: as before " +
                        "MuseScore 4.6. Custom file: your own style file.")
            presentation: "list"
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Standard") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Jazz") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Legacy MuseScore") },
                { value: 3, title: qsTrc("notation/engravingoptions", "Custom file") }
            ]
        }

        EoCustom {
            sid: "chordDescriptionFile"
            title: qsTrc("notation/engravingoptions", "Chord symbol style file")
            hint: qsTrc("notation/engravingoptions",
                        "The XML file of your own which describes how chord symbols are drawn, as a copy of a " +
                        "built-in one (chords_std.xml, chords_jazz.xml) changed to your liking.")
            visible: page.value("chordStyle") === 3
            fullWidth: false

            component: FilePicker {
                property var optionsModel: null
                property NavigationPanel navigationPanel: null
                readonly property var styleItem: optionsModel ? optionsModel.item("chordDescriptionFile") : null

                implicitWidth: 280
                path: styleItem ? String(styleItem.value) : ""
                dir: optionsModel ? optionsModel.userStylesPath : ""
                filter: [ qsTrc("notation", "MuseScore chord symbol style files") + " (*.xml)" ]
                dialogTitle: qsTrc("notation", "Load style")
                navigation: navigationPanel

                onPathEdited: function(newPath) {
                    if (styleItem) {
                        styleItem.value = newPath
                    }
                }
            }
        }

        EoChoice {
            sid: "chordSymbolSpelling"
            title: qsTrc("notation/editstyle/chordsymbols", "Spelling")
            hint: qsTrc("notation/engravingoptions",
                        "Standard: B♭, B. German: B♭, H. Full German: B, H, Fis, Es. Solfeggio: Do Re Mi. French: " +
                        "Do Ré Mi.")
            presentation: "dropdown"
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Standard") },
                { value: 1, title: qsTrc("notation/engravingoptions", "German") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Full German") },
                { value: 3, title: qsTrc("notation/engravingoptions", "Solfeggio") },
                { value: 4, title: qsTrc("notation/engravingoptions", "French") }
            ]
        }

        EoToggle {
            sid: "automaticCapitalization"
            musicStyle: ({ lowerCaseMinorChords: true })
            title: qsTrc("notation/editstyle/chordsymbols", "Automatically capitalize note names")
            hint: qsTrc("notation/engravingoptions", "Off: as typed.")
        }

        EoToggle {
            sid: "lowerCaseMinorChords"
            musicStyle: ({ automaticCapitalization: true })
            title: qsTrc("notation/engravingoptions", "Lowercase roots of minor chords")
            hint: qsTrc("notation/engravingoptions",
                        "As c for C minor; also diminished chords. Only with automatic capitalization.")
            enabled: page.value("automaticCapitalization") === true
        }

        EoToggle {
            sid: "lowerCaseBassNotes"
            musicStyle: ({ automaticCapitalization: true })
            title: qsTrc("notation/editstyle/chordsymbols", "Lowercase bass notes")
            hint: qsTrc("notation/engravingoptions", "As C/e. Only with automatic capitalization.")
            enabled: page.value("automaticCapitalization") === true
        }

        EoToggle {
            sid: "allCapsNoteNames"
            musicStyle: ({ automaticCapitalization: true, chordSymbolSpelling: 3 })
            title: qsTrc("notation/editstyle/chordsymbols", "All caps note names")
            hint: qsTrc("notation/engravingoptions",
                        "As DO and FIS instead of Do and Fis. Only with automatic capitalization.")
            enabled: page.value("automaticCapitalization") === true
        }

        EoLink {
            title: qsTrc("notation", "Edit chord symbol text style")
            target: "chord-symbols"
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Extensions and modifiers")
        music: "c''2 \\chordSymbol \"C13\" g'2 \\chordSymbol \"G7sus4\""

        EoGrid {
            hint: qsTrc("notation/engravingoptions",
                        "Scale: relative to the root letter. Vertical offset: in % of the height of a capital " +
                        "letter; negative is up.")
            rowTitles: [
                qsTrc("notation/engravingoptions", "Scale"),
                qsTrc("notation/engravingoptions", "Vertical offset")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Extensions (e.g. 7, 11)"),
                qsTrc("notation/engravingoptions", "Modifiers (e.g. sus4, no 3)")
            ]

            EoNumber {
                sid: "chordExtensionMag"
                hint: qsTrc("notation/engravingoptions",
                            "Size of extensions (7, 9, 11, 13…) relative to the root letter.")
                min: 0
                max: 999
                step: 5
                decimals: 0
                percent: true
            }

            EoNumber {
                sid: "chordModifierMag"
                hint: qsTrc("notation/engravingoptions",
                            "Size of modifiers (sus4, add9, ♭5…) relative to the root letter.")
                min: 0
                max: 999
                step: 5
                decimals: 0
                percent: true
            }

            EoNumber {
                sid: "chordExtensionAdjust"
                hint: qsTrc("notation/engravingoptions",
                            "Vertical shift of extensions as a percentage of the height of a capital letter; " +
                            "negative values raise, positive values lower.")
                min: -999
                max: 999
                step: 5
                decimals: 0
                percent: true
            }

            EoNumber {
                sid: "chordModifierAdjust"
                hint: qsTrc("notation/engravingoptions",
                            "Vertical shift of modifiers as a percentage of the height of a capital letter; negative " +
                            "values raise, positive values lower.")
                min: -999
                max: 999
                step: 5
                decimals: 0
                percent: true
            }
        }

        EoToggle {
            sid: "verticallyStackModifiers"
            music: "c''2 \\chordSymbol \"C7b9#11\" r2"
            title: qsTrc("notation/engravingoptions", "Stack modifiers")
            hint: qsTrc("notation/engravingoptions", "Two or more stand above each other instead of in a row.")
        }

        EoNumber {
            sid: "chordStackedModifierMag"
            music: "c''2 \\chordSymbol \"C7b9#11\" r2"
            musicStyle: ({ verticallyStackModifiers: true })
            title: qsTrc("notation/engravingoptions", "Stacked modifiers: scale")
            hint: qsTrc("notation/engravingoptions", "Relative to the modifier scale above.")
            min: 10
            max: 999
            step: 5
            decimals: 0
            percent: true
            enabled: page.value("verticallyStackModifiers") === true
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Bass notes and polychords")
        music: "c''2 \\chordSymbol \"A7/G\" f'2 \\chordSymbol \"D|C7\""

        EoChoice {
            sid: "chordBassNoteStagger"
            musicStyle: ({ chordStyle: 0 })
            title: qsTrc("notation/engravingoptions", "Bass note of slash chords")
            hint: qsTrc("notation/engravingoptions", "As A7/G on one line, or with the bass note lower.")
            choices: [
                { value: false, title: qsTrc("notation/engravingoptions", "On the same line") },
                { value: true, title: qsTrc("notation/engravingoptions", "Lowered diagonally") }
            ]
            enabled: page.value("chordStyle") !== 2
        }

        EoNumber {
            sid: "chordBassNoteScale"
            title: qsTrc("notation", "Bass note scale:")
            hint: qsTrc("notation/engravingoptions", "Relative to the root letter.")
            min: 0
            max: 999
            step: 5
            decimals: 0
            percent: true
        }

        EoNumber {
            sid: "chordBassNoteStackedOffset"
            music: "c''2 \\chordSymbol \"C7b9#11/E\" r2"
            musicStyle: ({ verticallyStackModifiers: true })
            title: qsTrc("notation/engravingoptions", "Bass note further right after stacked modifiers")
            hint: qsTrc("notation/engravingoptions", "In heights of a capital letter. Also for 6/9 chords.")
            min: -0.5
            max: 1
            step: 0.01
        }

        EoNumber {
            sid: "polychordDividerThickness"
            title: qsTrc("notation/engravingoptions", "Polychord line: thickness")
            hint: qsTrc("notation/engravingoptions", "Of the line between the two chords.")
            min: 0
            max: 99
            step: 0.01
            decimals: 2
        }

        EoNumber {
            sid: "polychordDividerSpacing"
            title: qsTrc("notation/engravingoptions", "Polychord line: gap")
            hint: qsTrc("notation/engravingoptions", "Above and below the line.")
            min: 0
            max: 99
            step: 0.05
            decimals: 2
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Position")
        music: "c''4 \\chordSymbol \"C\" e''4 \\chordSymbol \"Am7\" f''4 \\chordSymbol \"Dm7\" g''4 \\chordSymbol " +
               "\"G7\""

        EoChoice {
            sid: "chordSymPosition"
            title: qsTrc("notation", "Alignment to notehead:")
            hint: qsTrc("notation/engravingoptions", "Which part of the symbol stands at the note.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Left") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Centre") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Right") }
            ]
        }

        EoToggle {
            sid: "verticallyAlignChordSymbols"
            music: "c''2 \\chordSymbol \"C\" c'''2 \\chordSymbol \"Am7\""
            title: qsTrc("notation/engravingoptions", "All chord symbols of a system at one height")
            hint: qsTrc("notation/engravingoptions",
                        "As high as the highest one. Also for fretboard diagrams. Off: each as close to the staff " +
                        "as it can.")
        }

        EoChoice {
            sid: "chordAlignmentToFretboard"
            music: "c''2 \\fretDiagram \"x32010\" \\chordSymbol \"Cmaj7(#11)\" r2"
            title: qsTrc("notation", "Alignment to fretboard diagram:")
            hint: qsTrc("notation/engravingoptions", "For chord symbols above a fretboard diagram.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Left") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Centre") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Right") }
            ]
        }

        EoToggle {
            sid: "chordAlignmentExcludeModifiers"
            music: "c''2 \\chordSymbol \"C7sus4\" g'2 \\chordSymbol \"G\""
            musicStyle: ({ chordSymPosition: 2 })
            title: qsTrc("notation/engravingoptions", "Align without the modifiers")
            hint: qsTrc("notation/engravingoptions", "Only what comes before them is centered or right-aligned.")
            enabled: page.value("chordSymPosition") !== 0 || page.value("chordAlignmentToFretboard") !== 0
        }

        EoNumber {
            sid: "minHarmonyDistance"
            music: "e'''4 \\chordSymbol \"C7\" c'''4 a''4 c'''4"
            musicStyle: ({ harmonyPlacement: 0 })
            title: qsTrc("notation/engravingoptions", "Least gap to notes and signs")
            hint: qsTrc("notation/engravingoptions", "Vertical.")
            min: -100
            step: 0.5
            decimals: 1
        }

        EoNumber {
            sid: "harmonyHarmonyDistance"
            music: "c''8 \\chordSymbol \"Cmaj7\" d''8 \\chordSymbol \"Dm7\" e''8 \\chordSymbol \"Em7\" f''8 " +
                   "\\chordSymbol \"Fmaj7\" g''2"
            title: qsTrc("notation/engravingoptions", "Chord symbol to chord symbol")
            hint: qsTrc("notation/engravingoptions",
                        "Least gap; the notes move apart for it. Half of it to a barline.")
            min: 0
            max: 99
            step: 0.1
            decimals: 2
        }

        EoNumber {
            sid: "harmonyFretDist"
            music: "c''2 \\fretDiagram \"x32010\" \\chordSymbol \"Cmaj7(#11)\" r2"
            musicStyle: ({ minHarmonyDistance: 0 })
            title: qsTrc("notation/engravingoptions", "Above a fretboard diagram")
            hint: qsTrc("notation/engravingoptions",
                        "From the nut. At small values, the least gap to the ○ and × marks counts instead.")
            min: 0
            max: 99
            step: 0.05
            decimals: 2
        }

        EoChoice {
            sid: "harmonyPlacement"
            title: qsTrc("notation/engravingoptions", "Above or below the staff")
            hint: qsTrc("notation/engravingoptions", "Those which were flipped by hand stay.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Above") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Below") }
            ]
        }

        EoOffset {
            sid: "chordSymbolAPosBelow"
            musicStyle: ({ harmonyPlacement: 1 })
            title: qsTrc("notation/engravingoptions", "Offset below the staff")
            hint: qsTrc("notation/engravingoptions",
                        "Sideways, and from the bottom staff line. Above the staff, the text style ‘Chord symbol’ " +
                        "sets it.")
        }

        EoOffset {
            sid: "chordSymbolBPosBelow"
            music: "c''2 \\chordSymbol \"C7\" alternate g'2 \\chordSymbol \"G7\" alternate"
            musicStyle: ({ harmonyPlacement: 1 })
            title: qsTrc("notation/engravingoptions", "Offset below the staff, alternate text style")
            hint: qsTrc("notation/engravingoptions", "For the text style ‘Chord symbol (alternate)’.")
        }

        EoLink {
            title: qsTrc("notation/engravingoptions", "Edit alternate chord symbol text style")
            target: "chord-symbols-alternate"
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Playback")
        hint: qsTrc("notation/engravingoptions", "How chord symbols sound in playback; nothing changes on the page.")

        EoChoice {
            sid: "harmonyVoiceLiteral"
            playbackOnly: true
            title: qsTrc("notation", "Interpretation:")
            hint: qsTrc("notation/engravingoptions",
                        "Literal: only the notes of the symbol. Jazz: as a jazz player would, with a few notes " +
                        "added or left out.")
            choices: [
                { value: false, title: qsTrc("notation/engravingoptions", "Jazz") },
                { value: true, title: qsTrc("notation/engravingoptions", "Literal") }
            ]
        }

        EoChoice {
            sid: "harmonyVoicing"
            playbackOnly: true
            presentation: "dropdown"
            title: qsTrc("notation", "Voicing:")
            hint: qsTrc("notation/engravingoptions", "How the notes of the chord are spread.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Automatic") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Root only") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Close") },
                { value: 3, title: qsTrc("notation/engravingoptions", "Drop two") },
                { value: 4, title: qsTrc("notation/engravingoptions", "Six note") },
                { value: 5, title: qsTrc("notation/engravingoptions", "Four note") },
                { value: 6, title: qsTrc("notation/engravingoptions", "Three note") }
            ]
        }

        EoChoice {
            sid: "harmonyDuration"
            playbackOnly: true
            presentation: "list"
            title: qsTrc("notation", "Duration:")
            hint: qsTrc("notation/engravingoptions", "How long the chord sounds.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Until next chord symbol") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Until end of measure") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Chord/rest duration") }
            ]
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Capo")
        music: "c''2 \\chordSymbol \"Eb\" g'2 \\chordSymbol \"Bb7\""

        EoNumber {
            sid: "capoPosition"
            title: qsTrc("notation", "Capo fret position:")
            hint: qsTrc("notation/engravingoptions",
                        "Writes the chord to finger in parentheses after each symbol, as E♭ (D) at fret 1. 0: none.")
            min: 0
            max: 11
            step: 1
            decimals: 0
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Roman numerals and Nashville numbers")
        music: "c'4 \\romanNumeral \"I\" f'4 \\romanNumeral \"IV\" g'4 \\romanNumeral \"V7\" c'4 \\romanNumeral \"I\""

        EoChoice {
            sid: "romanNumeralPlacement"
            title: qsTrc("notation/engravingoptions", "Roman numerals: position")
            hint: qsTrc("notation/engravingoptions", "Those which were flipped by hand stay.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Above") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Below") }
            ]
        }

        EoOffset {
            sid: "romanNumeralPosBelow"
            musicStyle: ({ romanNumeralPlacement: 1 })
            title: qsTrc("notation/engravingoptions", "Roman numerals: offset below the staff")
            hint: qsTrc("notation/engravingoptions",
                        "Sideways, and from the bottom staff line. Above the staff, the text style ‘Roman numeral " +
                        "analysis’ sets it.")
        }

        EoChoice {
            sid: "nashvilleNumberPlacement"
            music: "c''4 \\nashville \"1\" f''4 \\nashville \"4\" g''4 \\nashville \"5\" c''4 \\nashville \"1\""
            title: qsTrc("notation/engravingoptions", "Nashville numbers: position")
            hint: qsTrc("notation/engravingoptions", "Those which were flipped by hand stay.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Above") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Below") }
            ]
        }

        EoOffset {
            sid: "nashvilleNumberPosBelow"
            music: "c''4 \\nashville \"1\" f''4 \\nashville \"4\" g''4 \\nashville \"5\" c''4 \\nashville \"1\""
            musicStyle: ({ nashvilleNumberPlacement: 1 })
            title: qsTrc("notation/engravingoptions", "Nashville numbers: offset below the staff")
            hint: qsTrc("notation/engravingoptions",
                        "Sideways, and from the bottom staff line. Above the staff, the text style ‘Nashville " +
                        "number’ sets it.")
        }

        EoLink {
            title: qsTrc("notation/engravingoptions", "Edit Roman numeral text style")
            target: "roman-numeral-analysis"
        }

        EoLink {
            title: qsTrc("notation/engravingoptions", "Edit Nashville number text style")
            target: "nashville-number"
        }
    }
}
