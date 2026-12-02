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

    code: "header-and-footer"
    legacyCodes: ["headerAndFooter"]
    title: qsTrc("EditStyleBase", "Header & footer")
    group: qsTrc("notation/engravingoptions", "Layout")
    //! NOTE: three compact pages (first with title, even, odd) with larger header/footer text so the bands read clearly
    previewScope: "page"
    music: "\\title \"Sonata\" c''1 \\pageBreak c''1 \\pageBreak c''1"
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
        headerFontSize: 12,
        footerFontSize: 12,
        oddHeaderR: "Sonata — $p",
        evenHeaderL: "$p — Sonata",
        oddFooterC: "$C"
    })

    EoSection {
        title: qsTrc("notation/engravingoptions", "Header")

        EoToggle {
            sid: "showHeader"
            title: qsTrc("notation/engravingoptions", "Show header")
        }

        EoToggle {
            sid: "headerFirstPage"
            musicStyle: ({ showHeader: true, oddHeaderC: "$:workTitle:" })
            title: qsTrc("EditStyleBase", "Show on first page")
            enabled: Boolean(page.value("showHeader"))
        }

        EoToggle {
            sid: "headerOddEven"
            musicStyle: ({ showHeader: true })
            title: qsTrc("EditStyleBase", "Different odd/even pages")
            hint: qsTrc("notation/engravingoptions", "Off, the texts of the odd pages are used on every page.")
            enabled: Boolean(page.value("showHeader"))
        }

        EoGrid {
            title: qsTrc("notation/engravingoptions", "Header text")
            hint: qsTrc("notation/engravingoptions",
                        "Each field may hold several lines and the variables listed below, such as $p for the page " +
                        "number.")
            rowTitles: [
                Boolean(page.value("headerOddEven"))
                    ? qsTrc("notation/engravingoptions", "Odd pages")
                    : qsTrc("notation/engravingoptions", "All pages"),
                qsTrc("notation/engravingoptions", "Even pages")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Left"),
                qsTrc("notation/engravingoptions", "Middle"),
                qsTrc("notation/engravingoptions", "Right")
            ]

            EoText {
                multiline: true
                sid: "oddHeaderL"
                musicStyle: ({ showHeader: true })
                enabled: Boolean(page.value("showHeader"))
            }

            EoText {
                multiline: true
                sid: "oddHeaderC"
                musicStyle: ({ showHeader: true })
                enabled: Boolean(page.value("showHeader"))
            }

            EoText {
                multiline: true
                sid: "oddHeaderR"
                musicStyle: ({ showHeader: true })
                enabled: Boolean(page.value("showHeader"))
            }

            EoText {
                multiline: true
                sid: "evenHeaderL"
                musicStyle: ({ showHeader: true, headerOddEven: true })
                hint: qsTrc("notation/engravingoptions", "Only with ‘Different odd/even pages’ on.")
                enabled: Boolean(page.value("showHeader")) && Boolean(page.value("headerOddEven"))
            }

            EoText {
                multiline: true
                sid: "evenHeaderC"
                musicStyle: ({ showHeader: true, headerOddEven: true })
                hint: qsTrc("notation/engravingoptions", "Only with ‘Different odd/even pages’ on.")
                enabled: Boolean(page.value("showHeader")) && Boolean(page.value("headerOddEven"))
            }

            EoText {
                multiline: true
                sid: "evenHeaderR"
                musicStyle: ({ showHeader: true, headerOddEven: true })
                hint: qsTrc("notation/engravingoptions", "Only with ‘Different odd/even pages’ on.")
                enabled: Boolean(page.value("showHeader")) && Boolean(page.value("headerOddEven"))
            }
        }

        EoLink {
            title: qsTrc("notation/engravingoptions", "Edit header text style")
            target: "header"
        }
    }

    EoSection {
        title: qsTrc("notation/engravingoptions", "Footer")

        EoToggle {
            sid: "showFooter"
            musicStyle: ({ oddFooterR: "$p", evenFooterL: "$p" })
            title: qsTrc("notation/engravingoptions", "Show footer")
        }

        EoToggle {
            sid: "footerFirstPage"
            musicStyle: ({ showFooter: true, oddFooterC: "$:workTitle:" })
            title: qsTrc("EditStyleBase", "Show on first page")
            enabled: Boolean(page.value("showFooter"))
        }

        EoToggle {
            sid: "footerOddEven"
            musicStyle: ({ showFooter: true, oddFooterR: "$p", evenFooterL: "$p" })
            title: qsTrc("EditStyleBase", "Different odd/even pages")
            hint: qsTrc("notation/engravingoptions", "Off, the texts of the odd pages are used on every page.")
            enabled: Boolean(page.value("showFooter"))
        }

        EoGrid {
            title: qsTrc("notation/engravingoptions", "Footer text")
            hint: qsTrc("notation/engravingoptions",
                        "Each field may hold several lines and the variables listed below, such as $p for the page " +
                        "number.")
            rowTitles: [
                Boolean(page.value("footerOddEven"))
                    ? qsTrc("notation/engravingoptions", "Odd pages")
                    : qsTrc("notation/engravingoptions", "All pages"),
                qsTrc("notation/engravingoptions", "Even pages")
            ]
            columnTitles: [
                qsTrc("notation/engravingoptions", "Left"),
                qsTrc("notation/engravingoptions", "Middle"),
                qsTrc("notation/engravingoptions", "Right")
            ]

            EoText {
                multiline: true
                sid: "oddFooterL"
                musicStyle: ({ showFooter: true })
                enabled: Boolean(page.value("showFooter"))
            }

            EoText {
                multiline: true
                sid: "oddFooterC"
                musicStyle: ({ showFooter: true })
                enabled: Boolean(page.value("showFooter"))
            }

            EoText {
                multiline: true
                sid: "oddFooterR"
                musicStyle: ({ showFooter: true })
                enabled: Boolean(page.value("showFooter"))
            }

            EoText {
                multiline: true
                sid: "evenFooterL"
                musicStyle: ({ showFooter: true, footerOddEven: true })
                hint: qsTrc("notation/engravingoptions", "Only with ‘Different odd/even pages’ on.")
                enabled: Boolean(page.value("showFooter")) && Boolean(page.value("footerOddEven"))
            }

            EoText {
                multiline: true
                sid: "evenFooterC"
                musicStyle: ({ showFooter: true, footerOddEven: true })
                hint: qsTrc("notation/engravingoptions", "Only with ‘Different odd/even pages’ on.")
                enabled: Boolean(page.value("showFooter")) && Boolean(page.value("footerOddEven"))
            }

            EoText {
                multiline: true
                sid: "evenFooterR"
                musicStyle: ({ showFooter: true, footerOddEven: true })
                hint: qsTrc("notation/engravingoptions", "Only with ‘Different odd/even pages’ on.")
                enabled: Boolean(page.value("showFooter")) && Boolean(page.value("footerOddEven"))
            }
        }

        EoLink {
            title: qsTrc("notation/engravingoptions", "Edit footer text style")
            target: "footer"
        }
    }

    EoSection {
        title: qsTrc("notation/editstyle", "Using variables in the header/footer")

        EoCustom {
            component: EoVariablesTable {
            }
        }
    }
}
