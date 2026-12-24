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

    code: "fretboard-diagrams"
    legacyCodes: ["fretboard-diagrams"]
    title: qsTrc("EditStyleBase", "Fretboard diagrams")
    group: qsTrc("notation/engravingoptions", "Text")

    EoSection {
        title: qsTrc("notation/engravingoptions", "Fretboard diagrams")
        music: "c''2 \\fretDiagram \"x32010\" b'2 \\fretDiagram \"x02210\""

        EoChoice {
            sid: "fretPlacement"
            title: qsTrc("EditStyleBase", "Position:")
            hint: qsTrc("notation/engravingoptions", "Those which were flipped by hand stay.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Above") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Below") }
            ]
        }

        EoNumber {
            sid: "fretY"
            musicStyle: ({ fretPlacement: 0 })
            title: qsTrc("notation/engravingoptions", "Above the staff")
            hint: qsTrc("notation/engravingoptions",
                        "From the top line to the bottom of the diagram; notes and signs push it higher.")
            min: -100
            max: 100
            step: 0.05
            enabled: page.value("fretPlacement") === 0
        }

        EoNumber {
            sid: "fretMag"
            title: qsTrc("notation", "Scale:")
            hint: qsTrc("notation/engravingoptions", "Of the whole diagram, with its dots and lines.")
            min: 10
            max: 500
            step: 5
            decimals: 0
            percent: true
        }

        EoChoice {
            sid: "fretOrientation"
            title: qsTrc("notation", "Orientation:")
            hint: qsTrc("notation/engravingoptions", "Vertical: nut at the top. Horizontal: nut on the left.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Vertical") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Horizontal") }
            ]
        }

        EoNumber {
            sid: "fretMinDistance"
            music: "e'''2 \\fretDiagram \"x32010\" a'2"
            musicStyle: ({ fretPlacement: 0 })
            title: qsTrc("notation/engravingoptions", "Least gap to notes and signs")
            hint: qsTrc("notation/engravingoptions", "Vertical.")
            min: -100
            step: 0.5
            decimals: 1
        }

        EoNumber {
            sid: "fretDiagramPadding"
            music: "c''4 \\fretDiagram \"x32010\" a'4 \\fretDiagram \"x02210\" f'4 \\fretDiagram \"133211\" g'4 " +
                   "\\fretDiagram \"320003\""
            title: qsTrc("notation/engravingoptions", "Diagram to diagram")
            hint: qsTrc("notation/engravingoptions", "Least gap; the notes move apart for it.")
            max: 5
            step: 0.05
        }

        EoNumber {
            sid: "harmonyFretDiagramPadding"
            music: "c''4 \\chordSymbol \"Cmaj7(#11)\" a'4 \\fretDiagram \"x02210\" r2"
            title: qsTrc("notation/engravingoptions", "Diagram to a chord symbol beside it")
            hint: qsTrc("notation/engravingoptions", "Least gap; the notes move apart for it.")
            max: 5
            step: 0.05
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Strings and frets")
        music: "c''2 \\fretDiagram \"x32010\" b'2 \\fretDiagram \"x02210\""

        EoNumber {
            sid: "fretStringSpacing"
            title: qsTrc("notation", "String spacing:")
            min: 0.1
            max: 5
            step: 0.05
        }

        EoNumber {
            sid: "fretFretSpacing"
            title: qsTrc("notation", "Fret spacing:")
            min: 0.1
            max: 5
            step: 0.05
        }

        EoNumber {
            sid: "fretNutThickness"
            musicStyle: ({ fretNut: true })
            title: qsTrc("notation", "Nut line thickness:")
            hint: qsTrc("notation/engravingoptions", "Drawn thick only when the diagram begins at the first fret.")
            min: 0
            max: 2
            step: 0.05
        }

        EoNumber {
            sid: "fretLineThickness"
            title: qsTrc("notation/engravingoptions", "String and fret line thickness")
            min: 0.01
            max: 0.5
            step: 0.01
        }

        EoNumber {
            sid: "fretDotSpatiumSize"
            title: qsTrc("notation/engravingoptions", "Dot size")
            hint: qsTrc("notation/engravingoptions", "Diameter of the finger dots.")
            min: 0.05
            max: 2
            step: 0.05
        }

        EoNumber {
            sid: "fretMarkerSizeRatio"
            title: qsTrc("notation/engravingoptions", "○ and ×: size")
            hint: qsTrc("notation/engravingoptions", "In string distances.")
            min: 0.2
            max: 1.5
        }

        EoNumber {
            sid: "fretMarkerNutDistance"
            title: qsTrc("notation/engravingoptions", "○ and ×: gap to the nut")
            max: 2
        }

        EoNumber {
            sid: "fretMarkerLineThicknessRatio"
            title: qsTrc("notation/engravingoptions", "○ and ×: line thickness")
            hint: qsTrc("notation/engravingoptions",
                        "In string line thicknesses. Also for crosses, squares and triangles.")
            min: 0.2
            max: 5
            step: 0.1
            decimals: 1
        }

        EoChoice {
            sid: "fretStyleExtended"
            title: qsTrc("notation/engravingoptions", "Fretboard style")
            hint: qsTrc("notation/engravingoptions",
                        "Trimmed: the strings end at the last fret. Extended: they go on for half a fret.")
            choices: [
                { value: false, title: qsTrc("notation/engravingoptions", "Trimmed") },
                { value: true, title: qsTrc("notation/engravingoptions", "Extended") }
            ]
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Fret number")
        music: "c''2 \\fretDiagram \"x35553\" at 3 r2"
        hint: qsTrc("notation/engravingoptions", "Beside diagrams which do not begin at the first fret.")

        EoChoice {
            sid: "fretNumPos"
            title: qsTrc("notation/engravingoptions", "Side of the diagram")
            hint: qsTrc("notation/engravingoptions", "For horizontal diagrams: below or above.")
            choices: [
                { value: 0, title: page.value("fretOrientation") === 1 ? qsTrc("notation", "Bottom")
                                                                      : qsTrc("notation", "Left") },
                { value: 1, title: page.value("fretOrientation") === 1 ? qsTrc("notation", "Top")
                                                                      : qsTrc("notation", "Right") }
            ]
        }

        EoNumber {
            sid: "fretNumPadding"
            title: qsTrc("notation/engravingoptions", "Number to the diagram")
            hint: qsTrc("notation/engravingoptions", "In string distances.")
            max: 3
        }

        EoChoice {
            sid: "fretUseCustomSuffix"
            title: qsTrc("notation", "Format:")
            choices: [
                { value: false, title: qsTrc("notation/engravingoptions", "Number only") },
                { value: true, title: qsTrc("notation/engravingoptions", "Number with suffix") }
            ]
        }

        EoText {
            sid: "fretCustomSuffix"
            musicStyle: ({ fretUseCustomSuffix: true })
            title: qsTrc("notation", "Custom suffix:")
            hint: qsTrc("notation/engravingoptions", "‘fr’ makes ‘3fr’.")
            enabled: page.value("fretUseCustomSuffix") === true
        }

        EoLink {
            title: qsTrc("notation", "Edit fret number text style")
            target: "fretboard-diagram-fret-number"
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Fingerings and barrés")
        music: "c''2 \\fretDiagram \"x35553\" at 3 barre 3 fingers \"013331\" r2"

        EoToggle {
            sid: "fretShowFingerings"
            title: qsTrc("notation", "Show fingerings")
            hint: qsTrc("notation/engravingoptions", "Below the strings.")
        }

        EoNumber {
            sid: "fretDiagramFingeringDistance"
            musicStyle: ({ fretShowFingerings: true })
            title: qsTrc("notation/engravingoptions", "Diagram to its fingerings")
            max: 2
            enabled: page.value("fretShowFingerings") === true
        }

        EoChoice {
            sid: "barreAppearanceSlur"
            title: qsTrc("notation/engravingoptions", "Barré appearance")
            hint: qsTrc("notation/engravingoptions", "Line: a thick bar. Slur: dots with an arc above.")
            choices: [
                { value: false, title: qsTrc("notation/engravingoptions", "Line") },
                { value: true, title: qsTrc("notation/engravingoptions", "Slur") }
            ]
        }

        EoNumber {
            sid: "barreLineWidth"
            musicStyle: ({ barreAppearanceSlur: false })
            title: qsTrc("notation/engravingoptions", "Barré line thickness")
            hint: qsTrc("notation/engravingoptions", "In % of the dot size. For ‘Line’.")
            min: 5
            max: 200
            step: 5
            decimals: 0
            percent: true
            enabled: page.value("barreAppearanceSlur") === false
        }

        EoGrid {
            title: qsTrc("notation/engravingoptions", "Slur-style barrés")
            hint: qsTrc("notation/engravingoptions", "For ‘Slur’. Height in fret distances.")
            rowTitles: [
                qsTrc("notation/engravingoptions", "Arc height"),
                qsTrc("notation/engravingoptions", "Thickness")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Two strings"),
                qsTrc("notation/engravingoptions", "Three strings"),
                qsTrc("notation/engravingoptions", "Four or more strings")
            ]
            compact: true

            EoNumber {
                sid: "barreSlurHeightTwoStrings"
                music: "c''1 \\fretDiagram \"xx0233\" barre 3"
                musicStyle: ({ barreAppearanceSlur: true, fretMag: 1.8 })
                hint: qsTrc("notation/engravingoptions",
                            "How far the arc of a slur-style barré across two strings bulges above its ends, as a " +
                            "fraction of the fret spacing.")
                max: 1.5
                step: 0.05
                enabled: page.value("barreAppearanceSlur") === true
            }

            EoNumber {
                sid: "barreSlurHeightThreeStrings"
                music: "c''1 \\fretDiagram \"x02220\" barre 2"
                musicStyle: ({ barreAppearanceSlur: true, fretMag: 1.8 })
                hint: qsTrc("notation/engravingoptions",
                            "How far the arc of a slur-style barré across three strings bulges above its ends, as a " +
                            "fraction of the fret spacing.")
                max: 1.5
                step: 0.05
                enabled: page.value("barreAppearanceSlur") === true
            }

            EoNumber {
                sid: "barreSlurHeight"
                music: "c''1 \\fretDiagram \"x24432\" barre 2"
                musicStyle: ({ barreAppearanceSlur: true, fretMag: 1.8 })
                hint: qsTrc("notation/engravingoptions",
                            "How far the arc of a slur-style barré across four or more strings bulges above its " +
                            "ends, as a fraction of the fret spacing.")
                max: 1.5
                step: 0.05
                enabled: page.value("barreAppearanceSlur") === true
            }

            EoNumber {
                sid: "barreSlurThicknessTwoStrings"
                music: "c''1 \\fretDiagram \"xx0233\" barre 3"
                musicStyle: ({ barreAppearanceSlur: true, fretMag: 1.8 })
                hint: qsTrc("notation/engravingoptions",
                            "Thickness of the arc of a slur-style barré across two strings.")
                max: 0.5
                step: 0.01
                enabled: page.value("barreAppearanceSlur") === true
            }

            EoNumber {
                sid: "barreSlurThickness"
                music: "c''1 \\fretDiagram \"x24432\" barre 2"
                musicStyle: ({ barreAppearanceSlur: true, fretMag: 1.8 })
                hint: qsTrc("notation/engravingoptions",
                            "Thickness of the arc of a slur-style barré across three or more strings.")
                max: 0.5
                step: 0.01
                enabled: page.value("barreAppearanceSlur") === true
            }

            EoGap {
            }
        }

        EoNumber {
            sid: "barreSlurShoulderOffsetRatio"
            music: "c''1 \\fretDiagram \"x24432\" barre 2"
            musicStyle: ({ barreAppearanceSlur: true, fretMag: 1.8 })
            title: qsTrc("notation/engravingoptions", "Shape of the arc")
            hint: qsTrc("notation/engravingoptions", "Smaller: flat top and steep ends. 0.5: pointed. For ‘Slur’.")
            max: 0.5
            step: 0.01
            enabled: page.value("barreAppearanceSlur") === true
        }

        EoLink {
            title: qsTrc("notation", "Edit fingering text style")
            target: "fretboard-diagram-fingering"
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "New diagrams")
        music: "c''2 \\fretDiagram \"x32010\" b'2 \\fretDiagram \"x02210\""
        hint: qsTrc("notation/engravingoptions",
                    "Used until a diagram is changed in the Properties panel. Those from the palette or a chord " +
                    "symbol bring their own strings and frets.")

        EoNumber {
            sid: "fretStrings"
            title: qsTrc("inspector", "Strings")
            min: 1
            max: 12
            step: 1
            decimals: 0
        }

        EoNumber {
            sid: "fretFrets"
            title: qsTrc("inspector", "Visible frets")
            min: 1
            max: 24
            step: 1
            decimals: 0
        }

        EoToggle {
            sid: "fretNut"
            title: qsTrc("inspector", "Show nut")
            hint: qsTrc("notation/engravingoptions", "For diagrams which begin at the first fret.")
        }
    }
}
