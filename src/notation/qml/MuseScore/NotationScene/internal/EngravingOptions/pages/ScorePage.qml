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
import MuseScore.Atelier 1.0

import ".."

EoPage {
    id: page

    code: "score"
    legacyCodes: ["score"]
    title: qsTrc("EditStyleBase", "Score")
    group: qsTrc("notation/engravingoptions", "Layout")

    EoSection {
        title: qsTrc("notation/engravingoptions", "Music fonts")
        music: "c''4 \\fermata d''8[ e''8] \\clef bass e4"

        EoChoice {
            sid: "musicalSymbolFont"
            title: qsTrc("notation/engravingoptions", "Music font")
            hint: qsTrc("notation/engravingoptions",
                        "Draws the notes, rests, clefs and all other signs. With ‘Automatically load style settings " +
                        "based on font’ on, it also brings the line thicknesses and distances the font recommends.")
            presentation: "dropdown"
            choices: page.model.choices("musicFonts")
        }

        EoCustom {
            title: qsTrc("EditStyleBase", "Automatically load style settings based on font")
            hint: qsTrc("notation/engravingoptions", "MuseScore Engrave Improved will change the style to suit the font better.")
            fullWidth: false

            component: AtSwitch {
                property var optionsModel: null
                property NavigationPanel navigationPanel: null
                property int navigationRow: 0

                checked: Boolean(optionsModel) && optionsModel.loadsFontDefaults

                navigation.panel: navigationPanel
                navigation.row: navigationRow
                navigation.column: 1
                navigation.name: "LoadsFontDefaults"
                navigation.accessible.name: qsTrc("EditStyleBase", "Automatically load style settings based on font")

                onToggled: {
                    optionsModel.loadsFontDefaults = !optionsModel.loadsFontDefaults
                }
            }
        }

        EoChoice {
            sid: "musicalTextFont"
            music: "c''4 \\tempo \"<sym>metNoteQuarterUp</sym> = 120\" d''4 \\chordSymbol \"Bb7\" e''2"
            title: qsTrc("notation/engravingoptions", "Font of music signs in text")
            hint: qsTrc("notation/engravingoptions",
                        "Draws the note in a metronome mark and the accidentals of chord symbols.")
            presentation: "dropdown"
            choices: page.model.choices("musicTextFonts")
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "General")

        EoNumber {
            sid: "staffLineWidth"
            music: "c''4 d''4"
            title: qsTrc("EditStyleBase", "Staff line thickness:")
            step: 0.01
        }

        EoToggle {
            sid: "concertPitch"
            music: "\\transpose -1 -2 \\key 2 c''4 d''4 e''4 f''4"
            title: qsTrc("EditStyleBase", "Display in concert pitch")
            hint: qsTrc("notation/engravingoptions",
                        "On: transposing instruments are shown at the pitch they sound. Off: at the pitch the " +
                        "player reads.")
        }

        EoToggle {
            sid: "crossMeasureValues"
            music: "c''2 c''2~ | c''4 c''2."
            title: qsTrc("notation/engravingoptions", "Write notes tied over a barline as one longer note")
            hint: qsTrc("notation/engravingoptions",
                        "As in early music: two tied notes which add up to one note value become a single note " +
                        "before the barline. Experimental.")
        }

        EoToggle {
            sid: "systemObjectsBelowBottomStaff"
            music: "\\instruments 2 \\systemObjects 2 c''4 \\tempo \"Allegro\" e''4 g''4 e''4"
            musicStyle: ({
                enableVerticalSpread: false,
                staffDistance: 3.0,
                minVerticalDistance: 0.5
            })
            title: qsTrc("notation/engravingoptions", "Tempo, rehearsal marks and voltas below the bottom staff")
            hint: qsTrc("notation/engravingoptions",
                        "Applies when the bottom staff also shows these signs. Moving the system markings below the " +
                        "last instrument in the Layout panel turns this on.")
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Superscript and subscript in text")

        EoNumber {
            sid: "textSubSuperscriptSizeRatio"
            music: "a'4^\"1<sup>st</sup>\" a'4^\"H<sub>2</sub>O\""
            title: qsTrc("notation/engravingoptions", "Size")
            hint: qsTrc("notation/engravingoptions", "Relative to the text around it: 0.6 is 60 % of its size.")
            min: 0.3
            max: 1
            step: 0.05
        }

        EoNumber {
            sid: "textSuperscriptOffsetRatio"
            music: "a'4^\"1<sup>st</sup>\""
            title: qsTrc("notation/engravingoptions", "Superscript position")
            hint: qsTrc("notation/engravingoptions",
                        "How high the raised letters stand, in heights of a small x. Negative is up.")
            min: -2
            max: 1
            step: 0.05
        }

        EoNumber {
            sid: "textSubscriptOffsetRatio"
            music: "a'4^\"H<sub>2</sub>O\""
            title: qsTrc("notation/engravingoptions", "Subscript position")
            hint: qsTrc("notation/engravingoptions",
                        "How low the lowered letters stand, in heights of a small x. Positive is down.")
            min: -1
            max: 2
            step: 0.05
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "First system")

        EoToggle {
            sid: "enableIndentationOnFirstSystem"
            music: "c''1 \\break c''1"
            systemWidth: 22
            title: qsTrc("notation/engravingoptions", "Indent the first system")
            hint: qsTrc("notation/engravingoptions", "Also the first system after every section break.")
        }

        EoNumber {
            sid: "firstSystemIndentationValue"
            music: "c''1 \\break c''1"
            systemWidth: 22
            musicStyle: ({ enableIndentationOnFirstSystem: true })
            title: qsTrc("notation/engravingoptions", "Indentation")
            hint: qsTrc("notation/engravingoptions", "Long instrument names can push the staves in further.")
            max: 1000
            step: 0.5
            enabled: Boolean(page.value("enableIndentationOnFirstSystem"))
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Empty staves")

        EoToggle {
            sid: "hideEmptyStaves"
            music: "\\staves 2 \\hideStavesIndividually c''1"
            musicStyle: ({ dontHideStavesInFirstSystem: false })
            title: qsTrc("notation/engravingoptions", "Hide empty staves")
            hint: qsTrc("notation/engravingoptions",
                        "A staff without notes is left out of that system. The staves of one instrument, such as a " +
                        "piano, are only left out together, unless the instrument’s own settings say otherwise.")
        }

        EoToggle {
            sid: "dontHideStavesInFirstSystem"
            previewScope: "page"
            music: "\\staves 2 \\hideStavesIndividually c''1 | \\break c''1"
            musicStyle: ({
                pageWidth: 4.5,
                pageHeight: 3.2,
                pagePrintableWidth: 3.7,
                pageOddLeftMargin: 0.4,
                pageEvenLeftMargin: 0.4,
                pageOddTopMargin: 0.35,
                pageEvenTopMargin: 0.35,
                pageOddBottomMargin: 0.35,
                pageEvenBottomMargin: 0.35,
                showMeasureNumber: false,
                staffUpperBorder: 2.0,
                hideEmptyStaves: true,
                enableVerticalSpread: false,
                akkoladeDistance: 4.5,
                minSystemDistance: 5.5
            })
            title: qsTrc("notation/engravingoptions", "Show all staves in the first system")
            hint: qsTrc("notation/engravingoptions",
                        "So that every instrument is seen once, also after each section break.")
            enabled: Boolean(page.value("hideEmptyStaves"))
        }

        EoToggle {
            sid: "alwaysShowBracketsWhenEmptyStavesAreHidden"
            music: "\\staves 2 \\hideStavesIndividually \\group bracket c''1"
            musicStyle: ({ hideEmptyStaves: true, dontHideStavesInFirstSystem: false })
            title: qsTrc("notation/engravingoptions", "Keep brackets and braces on a single staff")
            hint: qsTrc("notation/engravingoptions", "For groups of which all other staves are hidden.")
            enabled: Boolean(page.value("hideEmptyStaves"))
        }

        EoToggle {
            sid: "alwaysShowSquareBracketsWhenEmptyStavesAreHidden"
            music: "\\staves 2 \\hideStavesIndividually \\group square c''1"
            musicStyle: ({ hideEmptyStaves: true, dontHideStavesInFirstSystem: false })
            title: qsTrc("notation/engravingoptions", "Keep square brackets on a single staff")
            hint: qsTrc("notation/engravingoptions", "For groups of which all other staves are hidden.")
            enabled: Boolean(page.value("hideEmptyStaves"))
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Instrument names")

        EoToggle {
            sid: "hideInstrumentNameIfOneInstrument"
            music: "\\name \"Violin I\" \"Vln. I\" c''1 | c''1"
            musicStyle: ({
                firstSystemInstNameVisibility: 0,
                enableIndentationOnFirstSystem: true,
                firstSystemIndentationValue: 8.0
            })
            title: qsTrc("notation/engravingoptions", "Hide the name of a solo instrument")
        }

        EoChoice {
            sid: "firstSystemInstNameVisibility"
            music: "\\name \"Violin I\" \"Vln. I\" c''1 | c''1"
            musicStyle: ({
                hideInstrumentNameIfOneInstrument: false,
                subsSystemInstNameVisibility: 1
            })
            title: qsTrc("notation/engravingoptions", "Names at the first system")
            hint: qsTrc("notation/engravingoptions", "Also at the first system after every section break.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Long name") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Short name") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Hide") }
            ]
        }

        EoChoice {
            sid: "subsSystemInstNameVisibility"
            music: "\\name \"Violin I\" \"Vln. I\" c''1 | \\break c''1"
            systemWidth: 20
            musicStyle: ({
                hideInstrumentNameIfOneInstrument: false,
                firstSystemInstNameVisibility: 0
            })
            title: qsTrc("notation/engravingoptions", "Names at all other systems")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Long name") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Short name") },
                { value: 2, title: qsTrc("notation/engravingoptions", "Hide") }
            ]
        }

        EoNumber {
            sid: "instrumentNameOffset"
            music: "\\name \"Violin I\" \"Vln. I\" c''1 | c''1"
            musicStyle: ({
                hideInstrumentNameIfOneInstrument: false,
                firstSystemInstNameVisibility: 0,
                subsSystemInstNameVisibility: 1
            })
            title: qsTrc("notation/engravingoptions", "Distance between name and staff")
            hint: qsTrc("notation/engravingoptions", "Measured from the outermost bracket or brace if there is one.")
            step: 0.1
        }

        EoToggle {
            sid: "instrumentNameOffsetScaleWithFontSize"
            music: "\\name \"Violin I\" \"Vln. I\" c''1 | c''1"
            musicStyle: ({
                hideInstrumentNameIfOneInstrument: false,
                firstSystemInstNameVisibility: 0,
                subsSystemInstNameVisibility: 1,
                longInstrumentFontSize: 16
            })
            title: qsTrc("notation/engravingoptions", "Widen this distance with larger names")
            hint: qsTrc("notation/engravingoptions",
                        "Off: the distance above is kept exactly, whatever the font size.")
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Swing")
        hint: qsTrc("notation/engravingoptions", "For playback only; nothing changes on the page.")

        EoChoice {
            sid: "swingUnit"
            playbackOnly: true
            title: qsTrc("notation/engravingoptions", "Swung note value")
            hint: qsTrc("notation/engravingoptions",
                        "Pairs of these notes are played long–short. A swing text in the score takes over from " +
                        "where it stands.")
            choices: [
                { value: "", title: qsTrc("notation/engravingoptions", "Off") },
                { value: "eighth", title: qsTrc("notation/engravingoptions", "Eighth note") },
                { value: "16th", title: qsTrc("notation/engravingoptions", "Sixteenth note") }
            ]
        }

        EoNumber {
            sid: "swingRatio"
            playbackOnly: true
            title: qsTrc("notation/engravingoptions", "Swing ratio")
            hint: qsTrc("notation/engravingoptions",
                        "Share of the pair which the first note gets: 50 % is even, 67 % a triplet swing.")
            min: 25
            max: 99
            step: 1
            decimals: 0
            unit: "%"
            enabled: page.value("swingUnit") !== ""
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Automatic placement")

        EoNumber {
            sid: "minVerticalDistance"
            music: "\\staves 2 << { g1 } \\\\ { \\staff 2 a'1 } >>"
            title: qsTrc("notation/engravingoptions", "Least gap between two staves’ contents")
            hint: qsTrc("notation/engravingoptions",
                        "Between the lowest note or sign of a staff and the highest one of the staff below. Staves " +
                        "and systems move apart to keep it.")
            min: -999.99
            step: 0.1
        }

        EoNumber {
            sid: "skylineMinHorizontalClearance"
            music: "c8 c''8 \\f c''4 c''2"
            title: qsTrc("notation/engravingoptions", "Sideways gap which counts as clear")
            hint: qsTrc("notation/engravingoptions",
                        "Two signs one above the other are moved apart vertically when they pass each other " +
                        "sideways by less than this.")
        }

        EoToggle {
            sid: "autoplaceEnabled"
            music: "c'4 \\ff d'4 \\pp"
            title: qsTrc("notation/engravingoptions", "Move signs out of each other’s way")
            hint: qsTrc("notation/engravingoptions",
                        "Off: every sign stays at its default place or where you dragged it, even if it collides; " +
                        "accidentals, dots and lyrics get no extra room between the notes. Same as ‘Toggle " +
                        "automatic placement for entire score’.")
        }
    }
}
