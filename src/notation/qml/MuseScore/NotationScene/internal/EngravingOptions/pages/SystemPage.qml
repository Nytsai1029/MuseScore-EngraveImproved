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

    code: "system"
    legacyCodes: ["system"]
    title: qsTrc("EditStyleBase", "System")
    group: qsTrc("notation/engravingoptions", "Layout")

    EoSection {
        title: qsTrc("notation/engravingoptions", "Brackets and braces")
        music: "\\staves 2 \\group bracket c''1 | c''1"

        EoGrid {
            rowTitles: [
                qsTrc("notation/engravingoptions", "Bracket", "system bracket"),
                qsTrc("notation/engravingoptions", "Brace")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Thickness"),
                qsTrc("notation/engravingoptions", "Distance from the staves")
            ]

            EoNumber {
                sid: "bracketWidth"
                hint: qsTrc("notation/engravingoptions", "Thickness of the heavy vertical line.")
                min: 0
                max: 1000
                step: 0.1
            }

            EoNumber {
                sid: "bracketDistance"
                hint: qsTrc("notation/engravingoptions",
                            "Gap to the line which joins the staves at the start of a system.")
                min: -1000
                max: 1000
                step: 0.1
            }

            EoNumber {
                sid: "akkoladeWidth"
                music: "\\staves 2 \\group brace c''1 | c''1"
                musicStyle: ({ musicalSymbolFont: "Emmentaler" })
                hint: qsTrc("notation/engravingoptions",
                            "Only with the music fonts Emmentaler and Gonville. Other fonts bring their own brace; " +
                            "use ‘Brace width’ below.")
                step: 0.1
                enabled: page.value("musicalSymbolFont") === "Emmentaler"
                         || page.value("musicalSymbolFont") === "Gonville"
            }

            EoNumber {
                sid: "akkoladeBarDistance"
                music: "\\staves 2 \\group brace c''1 | c''1"
                hint: qsTrc("notation/engravingoptions",
                            "Gap to the line which joins the staves at the start of a system.")
                step: 0.1
            }
        }

        EoToggle {
            sid: "alignSystemToMargin"
            previewScope: "page"
            musicStyle: ({
                pageWidth: 4.5,
                pageHeight: 2.3,
                pagePrintableWidth: 3.3,
                pageOddLeftMargin: 0.6,
                pageEvenLeftMargin: 0.6,
                pageOddTopMargin: 0.35,
                pageEvenTopMargin: 0.35,
                pageOddBottomMargin: 0.35,
                pageEvenBottomMargin: 0.35,
                headerFirstPage: true,
                oddHeaderL: "Sonata",
                headerFontSize: 11,
                enableIndentationOnFirstSystem: false,
                firstSystemInstNameVisibility: 2
            })
            title: qsTrc("notation/engravingoptions", "Put brackets into the left margin")
            hint: qsTrc("notation/engravingoptions",
                        "On: the staves begin at the margin and the brackets stand outside. Off: the staves move in " +
                        "to make room. Only without instrument names.")
        }

        EoNumber {
            sid: "bracketOvershoot"
            musicStyle: ({ musicalSymbolFont: "Emmentaler" })
            title: qsTrc("notation/engravingoptions", "How far a bracket goes beyond the staves")
            hint: qsTrc("notation/engravingoptions",
                        "Up to where its curved tips begin. For all music fonts except Leland.")
            max: 2
            enabled: page.value("musicalSymbolFont") !== "Leland"
        }

        EoNumber {
            sid: "bracketOvershootLeland"
            title: qsTrc("notation/engravingoptions", "How far a bracket goes beyond the staves (Leland)")
            hint: qsTrc("notation/engravingoptions", "Up to where its curved tips begin. For the music font Leland.")
            max: 2
            enabled: page.value("musicalSymbolFont") === "Leland"
        }

        EoNumber {
            sid: "bracketSquareHookLength"
            music: "\\staves 2 \\group square c''1 | c''1"
            title: qsTrc("notation/engravingoptions", "Square bracket: length of the hooks")
            hint: qsTrc("notation/engravingoptions", "Also how far it stands from the staves.")
            max: 3
        }

        EoNumber {
            sid: "bracketLineWidthRatio"
            music: "\\staves 2 \\group line c''1 | c''1"
            title: qsTrc("notation/engravingoptions", "Line bracket: thickness")
            hint: qsTrc("notation/engravingoptions", "Relative to the straight bracket: 0.67 is two thirds of it.")
            min: 0.1
            max: 2
            step: 0.01
        }

        EoNumber {
            sid: "braceWidthGapFactor"
            music: "\\staves 2 \\group brace c''1 | c''1"
            title: qsTrc("notation/engravingoptions", "Brace width")
            hint: qsTrc("notation/engravingoptions",
                        "Smaller is slimmer. The more staves a brace joins, the wider it gets. Not for Emmentaler " +
                        "and Gonville.")
            max: 5
            step: 0.025
            decimals: 3
            enabled: page.value("musicalSymbolFont") !== "Emmentaler"
                     && page.value("musicalSymbolFont") !== "Gonville"
        }

        EoNumber {
            sid: "bracketSquareLineWidthRatio"
            music: "\\staves 2 \\group square c''1 | c''1"
            title: qsTrc("notation/engravingoptions", "Square bracket: thickness")
            hint: qsTrc("notation/engravingoptions", "In multiples of the staff line thickness.")
            min: 0.5
            max: 20
            step: 0.5
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "System dividers")
        hint: qsTrc("notation/engravingoptions",
                    "The pair of slanted strokes which separates two systems of a large score.")
        music: "\\staves 2 c''4 c''4 c''4 c''4 | c''1 \\break c''1 | c''1"
        systemWidth: 30
        musicStyle: ({ lastSystemFillLimit: 0, minSystemDistance: 11, maxSystemDistance: 11 })

        EoGrid {
            cornerTitle: qsTrc("notation/engravingoptions", "Divider", "system divider")
            rowTitles: [
                qsTrc("notation/engravingoptions", "Left"),
                qsTrc("notation/engravingoptions", "Right")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Show"),
                qsTrc("notation/engravingoptions", "Symbol"),
                qsTrc("notation/engravingoptions", "Horizontal offset"),
                qsTrc("notation/engravingoptions", "Vertical offset")
            ]

            EoToggle {
                sid: "dividerLeft"
                hint: qsTrc("notation/engravingoptions", "At the left margin, between two systems on the same page.")
            }

            EoChoice {
                sid: "dividerLeftSym"
                musicStyle: ({ dividerLeft: true })
                presentation: "dropdown"
                choices: page.model.choices("dividerSymbols")
                enabled: Boolean(page.value("dividerLeft"))
            }

            EoNumber {
                sid: "dividerLeftX"
                musicStyle: ({ dividerLeft: true })
                hint: qsTrc("notation/engravingoptions",
                            "Positive values move the left divider to the right, towards the staves.")
                min: -99
                step: 0.25
                unit: qsTrc("global", "sp")
                enabled: Boolean(page.value("dividerLeft"))
            }

            EoNumber {
                sid: "dividerLeftY"
                musicStyle: ({ dividerLeft: true })
                hint: qsTrc("notation/engravingoptions",
                            "Positive values move the left divider down from the middle between the two systems.")
                min: -99
                step: 0.25
                unit: qsTrc("global", "sp")
                enabled: Boolean(page.value("dividerLeft"))
            }

            EoToggle {
                sid: "dividerRight"
                hint: qsTrc("notation/engravingoptions",
                            "At the right margin, between two systems on the same page.")
            }

            EoChoice {
                sid: "dividerRightSym"
                musicStyle: ({ dividerRight: true })
                presentation: "dropdown"
                choices: page.model.choices("dividerSymbols")
                enabled: Boolean(page.value("dividerRight"))
            }

            EoNumber {
                sid: "dividerRightX"
                musicStyle: ({ dividerRight: true })
                hint: qsTrc("notation/engravingoptions",
                            "Positive values move the right divider to the right, out into the margin; negative " +
                            "values towards the staves.")
                min: -99
                step: 0.25
                unit: qsTrc("global", "sp")
                enabled: Boolean(page.value("dividerRight"))
            }

            EoNumber {
                sid: "dividerRightY"
                musicStyle: ({ dividerRight: true })
                hint: qsTrc("notation/engravingoptions",
                            "Positive values move the right divider down from the middle between the two systems.")
                min: -99
                step: 0.25
                unit: qsTrc("global", "sp")
                enabled: Boolean(page.value("dividerRight"))
            }
        }
    }
}
