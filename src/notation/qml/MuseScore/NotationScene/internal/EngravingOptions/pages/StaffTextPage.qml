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

    code: "staff-text"
    legacyCodes: ["staff-text", "expression"]
    title: qsTrc("EditStyleBase", "Staff text")
    group: qsTrc("notation/engravingoptions", "Text")

    EoSection {
        title: qsTrc("notation/engravingoptions", "Staff text")
        music: "c''4^\"pizz.\" e''4 g''4 e''4"

        EoChoice {
            sid: "staffTextPlacement"
            title: qsTrc("EditStyleBase", "Position:")
            hint: qsTrc("notation/engravingoptions", "Those which were flipped by hand stay.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Above") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Below") }
            ]
        }

        EoGrid {
            hint: qsTrc("notation/engravingoptions",
                        "Offset: sideways, and up or down from the nearest staff line; negative is up.")
            rowTitles: [
                qsTrc("notation/engravingoptions", "Offset")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Above the staff"),
                qsTrc("notation/engravingoptions", "Below the staff")
            ]

            EoOffset {
                sid: "staffTextPosAbove"
                musicStyle: ({ staffTextPlacement: 0 })
                hint: qsTrc("notation/engravingoptions",
                            "Horizontal shift and height of a staff text placed above, measured from the top staff " +
                            "line (negative is up); notes and signs in the way still push it further out.")
            }

            EoOffset {
                sid: "staffTextPosBelow"
                musicStyle: ({ staffTextPlacement: 1 })
                hint: qsTrc("notation/engravingoptions",
                            "Horizontal shift and depth of a staff text placed below, measured from the bottom staff " +
                            "line (positive is down); notes and signs in the way still push it further out.")
            }
        }

        EoNumber {
            sid: "staffTextMinDistance"
            music: "a''4^\"pizz.\" c'''4 e'''4 c'''4"
            musicStyle: ({ staffTextPlacement: 0 })
            title: qsTrc("notation/engravingoptions", "Least gap to notes and signs")
            hint: qsTrc("notation/engravingoptions", "Vertical.")
            min: -100
            step: 0.5
            decimals: 1
        }

        EoLink {
            title: qsTrc("notation/engravingoptions", "Edit staff text style")
            target: "staff"
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Expression text")
        music: "c'4 \\p \\expression \"dolce\" e'4 g'4 e'4"

        EoToggle {
            sid: "snapToDynamics"
            music: "e4 \\p \\expression \"dolce\" c''4 e''4 c''4"
            title: qsTrc("notation/engravingoptions", "Expression text at the height of a dynamic")
            hint: qsTrc("notation/engravingoptions", "Both move together.")
        }

        EoToggle {
            sid: "snapBeforeDynamics"
            title: qsTrc("notation/engravingoptions", "Expression text before the dynamic")
            hint: qsTrc("notation/engravingoptions", "On: dolce p. Off: p dolce.")
        }

        EoOffset {
            sid: "expressionPosAbove"
            music: "\\instrument voice c''4 \\expression \"dolce\" e''4 g''4 e''4"
            title: qsTrc("notation/engravingoptions", "Offset above the staff")
            hint: qsTrc("notation/engravingoptions", "Sideways, and from the top staff line; negative is up.")
        }

        EoOffset {
            sid: "expressionPosBelow"
            music: "c'4 \\expression \"dolce\" e'4 g'4 e'4"
            title: qsTrc("notation/engravingoptions", "Offset below the staff")
            hint: qsTrc("notation/engravingoptions", "Sideways, and from the bottom staff line; positive is down.")
        }

        EoNumber {
            sid: "expressionMinDistance"
            music: "a4 \\expression \"dolce\" f4 d4 f4"
            title: qsTrc("notation/engravingoptions", "Least gap to notes and signs")
            hint: qsTrc("notation/engravingoptions", "Vertical.")
        }

        EoLink {
            title: qsTrc("notation/engravingoptions", "Edit expression text style")
            target: "expression"
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "System text")
        hint: qsTrc("notation/engravingoptions", "It belongs to the whole system, so every part shows it.")
        music: "c''4 \\systemText \"Tutti\" e''4 g''4 e''4"

        EoChoice {
            sid: "systemTextPlacement"
            title: qsTrc("EditStyleBase", "Position:")
            hint: qsTrc("notation/engravingoptions", "Those which were flipped by hand stay.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Above") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Below") }
            ]
        }

        EoOffset {
            sid: "systemTextPosBelow"
            musicStyle: ({ systemTextPlacement: 1 })
            title: qsTrc("notation/engravingoptions", "Offset below the staff")
            hint: qsTrc("notation/engravingoptions",
                        "Sideways, and from the bottom staff line. Above the staff, the text style ‘System’ sets " +
                        "it.")
        }

        EoNumber {
            sid: "systemTextMinDistance"
            music: "a''4 \\systemText \"Tutti\" c'''4 e'''4 c'''4"
            musicStyle: ({ systemTextPlacement: 0 })
            title: qsTrc("notation/engravingoptions", "Least gap to notes and signs")
            hint: qsTrc("notation/engravingoptions", "Vertical.")
        }

        EoLink {
            title: qsTrc("notation/engravingoptions", "Edit system text style")
            target: "system"
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Instrument changes")
        music: "c''4 \\instrumentChange \"To flute\" e''4 g''4 e''4"
        hint: qsTrc("notation/engravingoptions", "As ‘To Piccolo’.")

        EoChoice {
            sid: "instrumentChangePlacement"
            music: "c''4 \\instrumentChange \"To flute\" e''4 g''4 e''4"
            title: qsTrc("EditStyleBase", "Position:")
            hint: qsTrc("notation/engravingoptions", "Those which were flipped by hand stay.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Above") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Below") }
            ]
        }

        EoNumber {
            sid: "instrumentChangeMinDistance"
            music: "a''4 \\instrumentChange \"To flute\" c'''4 e'''4 c'''4"
            musicStyle: ({ instrumentChangePlacement: 0 })
            title: qsTrc("notation/engravingoptions", "Least gap to notes and signs")
            hint: qsTrc("notation/engravingoptions", "Vertical.")
        }

        EoLink {
            title: qsTrc("notation/engravingoptions", "Edit instrument change text style")
            target: "instrument-change"
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Harp pedal diagrams")
        music: "c''4 \\harpPedals e''4 g''4 e''4"
        hint: qsTrc("notation/engravingoptions",
                    "As a drawing or as the names of the strings; each has its own settings.")

        EoChoice {
            sid: "harpPedalDiagramPlacement"
            music: "c''4 \\harpPedals e''4 g''4 e''4"
            title: qsTrc("notation/engravingoptions", "Diagram: position")
            hint: qsTrc("notation/engravingoptions", "Those which were flipped by hand stay.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Above") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Below") }
            ]
        }

        EoNumber {
            sid: "harpPedalDiagramMinDistance"
            music: "a''4 \\harpPedals c'''4 e'''4 c'''4"
            musicStyle: ({ harpPedalDiagramPlacement: 0 })
            title: qsTrc("notation/engravingoptions", "Diagram: least gap to notes and signs")
            hint: qsTrc("notation/engravingoptions", "Vertical.")
        }

        EoChoice {
            sid: "harpPedalTextDiagramPlacement"
            music: "c''4 \\harpPedalsText e''4 g''4 e''4"
            title: qsTrc("notation/engravingoptions", "Text: position")
            hint: qsTrc("notation/engravingoptions", "Those which were flipped by hand stay.")
            choices: [
                { value: 0, title: qsTrc("notation/engravingoptions", "Above") },
                { value: 1, title: qsTrc("notation/engravingoptions", "Below") }
            ]
        }

        EoNumber {
            sid: "harpPedalTextDiagramMinDistance"
            music: "a''4 \\harpPedalsText c'''4 e'''4 c'''4"
            musicStyle: ({ harpPedalTextDiagramPlacement: 0 })
            title: qsTrc("notation/engravingoptions", "Text: least gap to notes and signs")
            hint: qsTrc("notation/engravingoptions", "Vertical.")
        }

        EoLink {
            title: qsTrc("notation/engravingoptions", "Edit harp pedal diagram text style")
            target: "harp-pedal-diagram"
        }

        EoLink {
            title: qsTrc("notation/engravingoptions", "Edit harp pedal text diagram style")
            target: "harp-pedal-text-diagram"
        }
    }
}
