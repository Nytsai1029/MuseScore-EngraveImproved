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
import MuseScore.NotationScene 1.0
import MuseScore.Atelier 1.0

import "EoFilter.js" as EoFilter

//! NOTE: the sections of a page rendered as crisp opaque Z0 elevated cards (AtStyle.cardSurface,
//! radius 12, AtStyle.cardBorder, internal AtStyle.dividerHairline separators — zero Glass-on-Glass).
Column {
    id: root

    //! NOTE: an EoPage
    required property var page

    //! NOTE: the EngravingOptionsModel
    required property var optionsModel

    //! NOTE: the EoSession, which takes the option under the pointer or with the focus
    property var session: null

    property var searchWords: []
    property bool modifiedOnly: false

    property NavigationPanel navigationPanel: null

    //! NOTE: the rows of the navigation panel which the page has to itself begin here
    property int navigationRowStart: 10

    readonly property bool isFiltered: searchWords.length > 0 || modifiedOnly

    //! NOTE: where the section begins in the column
    function sectionY(sectionIndex) {
        var item = sectionsRepeater.itemAt(sectionIndex)
        return Boolean(item) ? item.y : 0
    }

    //! NOTE: the section which is at this height of the column (the last one which begins above it)
    function sectionIndexAt(y) {
        var result = 0

        for (var i = 0; i < sectionsRepeater.count; ++i) {
            var item = sectionsRepeater.itemAt(i)
            if (Boolean(item) && item.visible && item.y <= y) {
                result = i
            }
        }

        return result
    }

    spacing: 22

    Repeater {
        id: sectionsRepeater

        model: root.page.sections

        delegate: Column {
            id: sectionItem

            readonly property var section: modelData
            readonly property int sectionIndex: index
            readonly property int navigationRowStart: root.navigationRowStart + sectionIndex * 5000

            readonly property var sids: EoFilter.sectionSids(section)

            readonly property int modifiedCount: {
                root.optionsModel.revision
                return root.optionsModel.modifiedCount(sids)
            }

            readonly property bool isShown: {
                if (!section.visible) {
                    return false
                }

                if (!root.isFiltered) {
                    return true
                }

                root.optionsModel.revision
                return EoFilter.shownOptionCount(section, root.page, root.searchWords, root.modifiedOnly,
                                                 root.optionsModel) > 0
            }

            function isOptionEntryShown(opt) {
                if (!opt.visible || opt.kind === "context") {
                    return false
                }
                if (!root.isFiltered) {
                    return true
                }
                return EoFilter.isOptionShown(opt, sectionItem.section, root.page, root.searchWords,
                                              root.modifiedOnly, root.optionsModel)
            }

            readonly property int firstVisibleOptionIndex: {
                root.optionsModel.revision
                var opts = sectionItem.section.options
                for (var i = 0; i < opts.length; ++i) {
                    if (isOptionEntryShown(opts[i])) {
                        return i
                    }
                }
                return -1
            }

            width: root.width
            visible: isShown
            spacing: 8

            // ----- section title row outside & above the card -----

            Item {
                width: parent.width
                height: Math.max(26, sectionTitles.implicitHeight + 2)

                visible: Boolean(sectionItem.section.title) || Boolean(sectionItem.section.hint)

                Column {
                    id: sectionTitles

                    anchors.left: parent.left
                    anchors.leftMargin: 4
                    anchors.right: sectionResetButton.visible ? sectionResetButton.left : parent.right
                    anchors.rightMargin: 12
                    anchors.verticalCenter: parent.verticalCenter

                    spacing: 2

                    Row {
                        width: parent.width
                        spacing: 8

                        StyledTextLabel {
                            anchors.verticalCenter: parent.verticalCenter
                            horizontalAlignment: Text.AlignLeft

                            visible: Boolean(sectionItem.section.title)
                            text: sectionItem.section.title
                            font: AtStyle.font(14, Font.DemiBold)
                            color: AtStyle.text
                        }

                        Rectangle {
                            anchors.verticalCenter: parent.verticalCenter
                            visible: !root.isFiltered && sectionItem.modifiedCount > 0
                            width: Math.max(18, secModLabel.implicitWidth + 10)
                            height: 18
                            radius: 9
                            color: AtStyle.soft

                            StyledTextLabel {
                                id: secModLabel
                                anchors.centerIn: parent
                                text: String(sectionItem.modifiedCount)
                                font: AtStyle.tabularFont(11, Font.DemiBold)
                                color: AtStyle.ink
                            }
                        }
                    }

                    StyledTextLabel {
                        width: parent.width
                        horizontalAlignment: Text.AlignLeft
                        wrapMode: Text.WordWrap

                        visible: Boolean(sectionItem.section.hint)
                        text: sectionItem.section.hint
                        font: AtStyle.font(12)
                        color: AtStyle.text3
                    }
                }

                AtToolButton {
                    id: sectionResetButton

                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter

                    height: 24
                    pill: true

                    visible: !root.isFiltered && sectionItem.modifiedCount > 0

                    shape: "reset"
                    text: qsTrc("notation/engravingoptions", "Reset section")
                    textFont: AtStyle.font(12, Font.Medium)

                    //: %n is the number of options which differ from their defaults
                    toolTipTitle: qsTrc("notation/engravingoptions", "%n changed option(s)", "",
                                        sectionItem.modifiedCount)

                    navigation.panel: root.navigationPanel
                    navigation.row: sectionItem.navigationRowStart
                    navigation.column: 1
                    navigation.name: "ResetSection_" + root.page.code + "_" + sectionItem.sectionIndex

                    onClicked: {
                        root.optionsModel.resetValues(sectionItem.sids)
                    }
                }
            }

            // ----- elevated opaque Z0 card hosting the options -----

            Rectangle {
                id: sectionCard

                width: parent.width
                height: cardOptionsColumn.implicitHeight + 12
                visible: sectionItem.firstVisibleOptionIndex >= 0

                radius: 12
                color: AtStyle.cardSurface
                border.width: 1
                border.color: AtStyle.cardBorder

                Column {
                    id: cardOptionsColumn

                    x: 8
                    y: 6
                    width: parent.width - 16
                    spacing: 0

                    Repeater {
                        model: sectionItem.section.options

                        //! NOTE: an option which is not shown is not made
                        delegate: Column {
                            id: optionSlot

                            readonly property var option: modelData
                            readonly property int optionIndex: index

                            readonly property bool isShown: {
                                root.optionsModel.revision
                                return sectionItem.isOptionEntryShown(option)
                            }

                            width: cardOptionsColumn.width
                            visible: isShown
                            spacing: 0

                            Rectangle {
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.leftMargin: 8
                                anchors.rightMargin: 8

                                height: 1
                                visible: optionSlot.isShown && optionSlot.optionIndex > sectionItem.firstVisibleOptionIndex
                                color: AtStyle.dividerHairline
                            }

                            Loader {
                                id: optionLoader

                                width: parent.width
                                active: optionSlot.isShown
                                visible: active

                                sourceComponent: optionSlot.option.kind === "grid" ? gridComp : optionComp

                                Component {
                                    id: optionComp

                                    EoOptionView {
                                        option: optionSlot.option
                                        section: sectionItem.section
                                        page: root.page
                                        session: root.session
                                        optionsModel: root.optionsModel

                                        navigationPanel: root.navigationPanel
                                        navigationRow: sectionItem.navigationRowStart + optionSlot.optionIndex * 50 + 1
                                    }
                                }

                                Component {
                                    id: gridComp

                                    Item {
                                        implicitHeight: gridView.implicitHeight + 16
                                        height: implicitHeight

                                        EoGridView {
                                            id: gridView

                                            x: 8
                                            y: 8
                                            width: parent.width - 16

                                            option: optionSlot.option
                                            section: sectionItem.section
                                            page: root.page
                                            session: root.session
                                            optionsModel: root.optionsModel

                                            searchWords: root.searchWords
                                            modifiedOnly: root.modifiedOnly

                                            navigationPanel: root.navigationPanel
                                            navigationRow: sectionItem.navigationRowStart + optionSlot.optionIndex * 50 + 1
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
