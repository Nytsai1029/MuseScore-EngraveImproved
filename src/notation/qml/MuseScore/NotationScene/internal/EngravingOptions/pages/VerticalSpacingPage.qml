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

    code: "vertical-spacing"
    title: qsTrc("EditStyleBase", "Vertical spacing")
    group: qsTrc("notation/engravingoptions", "Layout")
    previewScope: "page"
    music: "\\instruments 2 \\group bracket c''1 \\break c''1 \\break c''1"
    musicStyle: ({
        pageWidth: 4.8,
        pageHeight: 6.2,
        pagePrintableWidth: 4.0,
        pageOddLeftMargin: 0.4,
        pageEvenLeftMargin: 0.4,
        pageOddTopMargin: 0.35,
        pageEvenTopMargin: 0.35,
        pageOddBottomMargin: 0.35,
        pageEvenBottomMargin: 0.35,
        showMeasureNumber: false
    })

    EoSection {
        title: qsTrc("notation/engravingoptions", "Music area")

        EoNumber {
            sid: "staffUpperBorder"
            title: qsTrc("notation/engravingoptions", "Top margin to first staff")
            hint: qsTrc("notation/engravingoptions",
                        "High notes and signs above that staff can push it further down.")
            min: -1000
            max: 1000
            step: 0.5
            decimals: 1
        }

        EoNumber {
            sid: "staffLowerBorder"
            musicStyle: ({ maxPageFillSpread: 100 })
            title: qsTrc("notation/engravingoptions", "Last staff to bottom margin")
            hint: qsTrc("notation/engravingoptions", "At least this much is kept free.")
            min: -1000
            max: 1000
            step: 0.5
            decimals: 1
        }

        EoNumber {
            sid: "staffHeaderFooterPadding"
            music: "\\instruments 2 \\group bracket c''1 | c''1"
            musicStyle: ({
                pageWidth: 4.5,
                pageHeight: 2.8,
                pagePrintableWidth: 3.7,
                pageOddLeftMargin: 0.4,
                pageEvenLeftMargin: 0.4,
                pageOddTopMargin: 0.35,
                pageEvenTopMargin: 0.35,
                pageOddBottomMargin: 0.35,
                pageEvenBottomMargin: 0.35,
                showMeasureNumber: false,
                headerFirstPage: true,
                oddHeaderC: "Sonata",
                headerFontSize: 12,
                staffUpperBorder: 0
            })
            title: qsTrc("notation/engravingoptions", "Music to header and footer")
            hint: qsTrc("notation/engravingoptions",
                        "The least gap between the notes and signs of the music and the text of the header or " +
                        "footer.")
            step: 0.5
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Vertical justification")
        music: "\\instruments 2 \\group bracket c''1 \\break c''1"

        EoToggle {
            sid: "enableVerticalSpread"
            musicStyle: ({ maxPageFillSpread: 100 })
            title: qsTrc("notation/engravingoptions", "Fill the page from top to bottom")
            hint: qsTrc("notation/engravingoptions",
                        "On: the gaps between staves and between systems grow until the music reaches the bottom " +
                        "margin. Off: staves keep their distance and only the gaps between systems grow.")
        }

        EoGrid {
            title: qsTrc("notation/engravingoptions", "Distance")
            hint: qsTrc("notation/engravingoptions",
                        "The limits between which the gaps may vary when the page is justified.")
            rowTitles: [
                qsTrc("notation/engravingoptions", "Between systems"),
                qsTrc("notation/engravingoptions", "Between staves")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Minimum"),
                qsTrc("notation/engravingoptions", "Maximum")
            ]

            EoNumber {
                sid: "minSystemSpread"
                music: "\\instruments 2 \\group bracket c''1 \\break c''1 \\break c''1"
                musicStyle: ({
                    staffUpperBorder: 2.0,
                    maxSystemSpread: 8.5,
                    maxPageFillSpread: 0
                })
                hint: qsTrc("notation/engravingoptions",
                            "From the bottom line of one system to the top line of the next. Notes and signs in " +
                            "between can make it larger.")
                max: 1000
                step: 0.5
                decimals: 1
                enabled: Boolean(page.value("enableVerticalSpread"))
            }

            EoNumber {
                sid: "maxSystemSpread"
                musicStyle: ({ pageHeight: 7.0, maxPageFillSpread: 100 })
                hint: qsTrc("notation/engravingoptions", "The gap between systems never grows beyond this.")
                max: 1000
                step: 0.5
                decimals: 1
                enabled: Boolean(page.value("enableVerticalSpread"))
            }

            EoNumber {
                sid: "minStaffSpread"
                music: "\\instruments 2 \\group bracket c''1 \\break c''1 \\break c''1"
                musicStyle: ({ maxPageFillSpread: 0 })
                hint: qsTrc("notation/engravingoptions", "Between all staves of a system, those of a piano too.")
                max: 1000
                step: 0.5
                decimals: 1
                enabled: Boolean(page.value("enableVerticalSpread"))
            }

            EoNumber {
                sid: "maxStaffSpread"
                musicStyle: ({ pageHeight: 7.0, maxSystemSpread: 8.5, maxPageFillSpread: 100 })
                hint: qsTrc("notation/engravingoptions",
                            "The gap between staves never grows beyond this. Staves joined by a brace have a " +
                            "maximum of their own below.")
                max: 1000
                step: 0.5
                decimals: 1
                enabled: Boolean(page.value("enableVerticalSpread"))
            }
        }

        EoNumber {
            sid: "spreadSystem"
            musicStyle: ({ maxPageFillSpread: 100 })
            title: qsTrc("notation/engravingoptions", "Extra space between systems")
            hint: qsTrc("notation/engravingoptions",
                        "2.5: the gap between two systems is 2.5 times the gap between two staves.")
            min: 1
            max: 1000
            step: 0.5
            decimals: 1
            enabled: Boolean(page.value("enableVerticalSpread"))
        }

        EoNumber {
            sid: "spreadSquareBracket"
            music: "\\instruments 3 \\group bracket 2 2 c''1 \\break c''1"
            musicStyle: ({ pageHeight: 6.8, maxPageFillSpread: 100 })
            title: qsTrc("notation/engravingoptions", "Extra space around a bracketed group")
            hint: qsTrc("notation/engravingoptions",
                        "1.2: the gap above and below the group is 1.2 times the gap inside it.")
            min: 1
            max: 1000
            step: 0.1
            decimals: 1
            enabled: Boolean(page.value("enableVerticalSpread"))
        }

        EoNumber {
            sid: "spreadCurlyBracket"
            music: "\\instruments 3 \\group brace 2 2 c''1 \\break c''1"
            musicStyle: ({ pageHeight: 6.8, maxPageFillSpread: 100 })
            title: qsTrc("notation/engravingoptions", "Extra space around a braced instrument")
            hint: qsTrc("notation/engravingoptions",
                        "1.1: the gap above and below a piano is 1.1 times the usual gap between staves.")
            min: 1
            max: 1000
            step: 0.1
            decimals: 1
            enabled: Boolean(page.value("enableVerticalSpread"))
        }

        EoNumber {
            sid: "maxAkkoladeDistance"
            music: "\\staves 2 c''1 \\break c''1"
            musicStyle: ({ maxPageFillSpread: 100 })
            title: qsTrc("notation/engravingoptions", "Largest gap between braced staves")
            hint: qsTrc("notation/engravingoptions", "The two staves of a piano never move further apart than this.")
            max: 1000
            step: 0.5
            decimals: 1
            enabled: Boolean(page.value("enableVerticalSpread"))
        }

        EoNumber {
            sid: "maxPageFillSpread"
            music: "\\instruments 2 \\group bracket c''1 \\break c''1"
            musicStyle: ({ pageHeight: 6.4 })
            title: qsTrc("notation/engravingoptions", "Last stretch to reach the bottom")
            hint: qsTrc("notation/engravingoptions",
                        "When all maximums are reached, every gap may still grow by this much. If that is not " +
                        "enough, the page stays open at the bottom.")
            step: 0.5
            decimals: 1
            enabled: Boolean(page.value("enableVerticalSpread"))
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Without vertical justification")
        hint: qsTrc("notation/engravingoptions", "These distances apply while ‘Justify staves vertically’ is off.")
        music: "\\instruments 2 \\group bracket c''1 \\break c''1"
        musicStyle: ({ enableVerticalSpread: false, pageHeight: 5.4 })

        EoNumber {
            sid: "staffDistance"
            title: qsTrc("notation/engravingoptions", "Between instruments")
            hint: qsTrc("notation/engravingoptions",
                        "From the bottom line of one staff to the top line of the next. Notes and signs in between " +
                        "can make it larger.")
            min: -1000
            max: 1000
            step: 0.5
            decimals: 1
            enabled: !Boolean(page.value("enableVerticalSpread"))
        }

        EoNumber {
            sid: "akkoladeDistance"
            music: "\\staves 2 c''1 \\break c''1"
            title: qsTrc("notation/engravingoptions", "Between the staves of one instrument")
            hint: qsTrc("notation/engravingoptions", "Such as the two staves of a piano.")
            max: 1000
            step: 0.5
            decimals: 1
            enabled: !Boolean(page.value("enableVerticalSpread"))
        }

        EoNumber {
            sid: "minSystemDistance"
            music: "\\instruments 2 \\group bracket c''1 \\break c''1 \\break c''1"
            musicStyle: ({
                enableVerticalSpread: false,
                pageHeight: 6.2,
                staffUpperBorder: 2.0,
                maxSystemDistance: 8.5
            })
            title: qsTrc("notation/engravingoptions", "Between systems, at least")
            hint: qsTrc("notation/engravingoptions",
                        "From the bottom line of one system to the top line of the next.")
            min: -1000
            max: 1000
            step: 0.5
            decimals: 1
            enabled: !Boolean(page.value("enableVerticalSpread"))
        }

        EoNumber {
            sid: "maxSystemDistance"
            music: "\\instruments 2 \\group bracket c''1 \\break c''1 \\pageBreak c''1"
            musicStyle: ({ enableVerticalSpread: false, pageHeight: 5.8 })
            title: qsTrc("notation/engravingoptions", "Between systems, at most")
            hint: qsTrc("notation/engravingoptions",
                        "To fill the page, the gaps between systems grow evenly up to this.")
            max: 1000
            step: 0.5
            decimals: 1
            enabled: !Boolean(page.value("enableVerticalSpread"))
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Frames")
        music: "\\title \"Sonata\" c''1"
        musicStyle: ({ pageHeight: 4.5 })

        EoNumber {
            sid: "systemFrameDistance"
            music: "c''1 \\break \\vbox \"II\" c''1"
            title: qsTrc("notation/engravingoptions", "System to the frame below it")
            hint: qsTrc("notation/engravingoptions", "For frames which have no distance of their own.")
            min: -100
            step: 0.5
            decimals: 1
        }

        EoNumber {
            sid: "frameSystemDistance"
            title: qsTrc("notation/engravingoptions", "Frame to the system below it")
            hint: qsTrc("notation/engravingoptions", "For frames which have no distance of their own.")
            min: -100
            step: 0.5
            decimals: 1
        }

        EoNumber {
            sid: "verticalFrameAutoSizeMinHeight"
            title: qsTrc("notation/engravingoptions", "Smallest height of an auto-sized frame")
            hint: qsTrc("notation/engravingoptions",
                        "A frame which fits its height to its text is never lower than this.")
            max: 30
            step: 0.5
            decimals: 1
        }

        EoNumber {
            sid: "paddingToNotationAbove"
            music: "g,1 \\break \\vbox \"II\" c''1"
            musicStyle: ({ pageHeight: 4.5, systemFrameDistance: 0 })
            title: qsTrc("notation/engravingoptions", "Lowest note above to the frame")
            hint: qsTrc("notation/engravingoptions",
                        "If less is left, the frame moves down. For frames without a value of their own.")
            step: 0.5
            decimals: 1
        }

        EoNumber {
            sid: "paddingToNotationBelow"
            music: "\\title \"Sonata\" c''''1"
            title: qsTrc("notation/engravingoptions", "Frame to the highest note below")
            hint: qsTrc("notation/engravingoptions",
                        "If less is left, the system moves down. For frames without a value of their own.")
            step: 0.5
            decimals: 1
        }
    }
}
