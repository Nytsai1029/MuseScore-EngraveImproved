/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited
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
import MuseScore.AppShell 1.0
import MuseScore.NotationScene 1.0
import MuseScore.Atelier 1.0

//! NOTE: the left pane of the Engrave mode: grouped vibrancy cards with crisp vector icons
//! for fitting music, breaks, spacers/frames, and resets, plus style and page settings at the bottom.
Item {
    id: root

    property NavigationSection navigationSection: null
    property int navigationOrderStart: 1

    //! NOTE: the paint view of the score, which shows the selected systems as they will be printed
    property var notationView: null

    EngraveModeModel {
        id: engraveModel

        Component.onCompleted: {
            load()
        }
    }

    AtelierActionsModel {
        id: actions

        actionCodes: [
            "fit-music-reflow", "measures-per-system",
            "system-break", "page-break", "section-break", "toggle-system-lock",
            "insert-vbox", "insert-hbox", "insert-textframe",
            "reset", "reset-beammode", "reset-text-style-overrides", "reset-stretch",
            "edit-style", "page-settings"
        ]

        Component.onCompleted: {
            load()
        }
    }

    //! NOTE: the actions indexed by their codes
    readonly property var items: {
        var result = {}
        var list = actions.items

        for (var i = 0; i < list.length; ++i) {
            result[list[i].code] = list[i]
        }

        return result
    }

    //! NOTE: grouped visual sections rendered as concentric vibrancy cards (never Glass-on-Glass).
    //! Every existing action code, spacer enum, and localized label is preserved.
    readonly property var groups: [
        {
            title: qsTrc("appshell", "Reflow"),
            navBase: 10,
            entries: [
                { code: "fit-music-reflow", icon: "page-setup" },
                { code: "measures-per-system", icon: "barlines" }
            ]
        },
        {
            title: qsTrc("appshell", "Breaks"),
            navBase: 20,
            entries: [
                { code: "system-break", title: qsTrc("engraving/layoutbreaktype", "System break"), icon: "breaks" },
                { code: "page-break", title: qsTrc("engraving/layoutbreaktype", "Page break"), icon: "page-setup" },
                { code: "section-break", title: qsTrc("engraving/layoutbreaktype", "Section break"), icon: "barlines" },
                { code: "toggle-system-lock", icon: "lock" }
            ]
        },
        {
            title: qsTrc("appshell", "Spacers and frames"),
            navBase: 30,
            entries: [
                { spacer: EngraveModeModel.SpacerDown, title: qsTrc("engraving/spacertype", "Staff spacer down"), icon: "arrow-down" },
                { spacer: EngraveModeModel.SpacerUp, title: qsTrc("engraving/spacertype", "Staff spacer up"), icon: "arrow-up" },
                { spacer: EngraveModeModel.SpacerFixedDown, title: qsTrc("engraving/spacertype", "Staff spacer fixed down"), icon: "staff-spacing" },
                { code: "insert-vbox", icon: "layout-frame" },
                { code: "insert-hbox", icon: "widen" },
                { code: "insert-textframe", icon: "font" }
            ]
        },
        {
            title: qsTrc("global", "Reset"),
            navBase: 40,
            entries: [
                { code: "reset", icon: "reset" },
                { code: "reset-beammode", icon: "scores" },
                { code: "reset-text-style-overrides", icon: "font" },
                { code: "reset-stretch", icon: "stretch-less" }
            ]
        }
    ]

    NavigationPanel {
        id: navPanel
        name: "LayoutPane"
        section: root.navigationSection
        order: root.navigationOrderStart
        direction: NavigationPanel.Vertical
        enabled: root.enabled && root.visible
        accessible.name: qsTrc("appshell", "Layout")
    }

    NavigationPanel {
        id: footerNavPanel
        name: "LayoutPaneFooter"
        section: root.navigationSection
        order: root.navigationOrderStart + 1
        direction: NavigationPanel.Horizontal
        enabled: root.enabled && root.visible
    }

    AtPaneHeader {
        id: header

        width: parent.width

        title: qsTrc("appshell", "Layout")
        leftPadding: 14
        scrolled: flickable.contentY > 2

        AtToolButton {
            id: linePreviewButton

            pill: true
            height: 26

            shape: "eye"
            text: root.width >= 264 ? qsTrc("appshell", "Preview system") : ""
            textFont: AtStyle.font(12, Font.Medium)

            //! NOTE: any range selection expands to the whole systems it touches when previewed
            checked: Boolean(root.notationView) && root.notationView.isLinePreviewShown
            checkedStyle: "soft"
            enabled: checked || (Boolean(root.notationView) && engraveModel.canPreviewLines)

            toolTipTitle: qsTrc("appshell", "Shows the selected systems as they will be printed")
            toolTipDescription: enabled ? "" : qsTrc("appshell", "Select one or more measures first")

            navigation.panel: navPanel
            navigation.name: "PreviewSystem"
            navigation.row: 0

            onClicked: {
                root.notationView.toggleLinePreview()
            }
        }
    }

    StyledFlickable {
        id: flickable

        anchors.top: header.bottom
        anchors.bottom: footer.top
        width: parent.width

        clip: true

        contentHeight: content.height + 16

        Column {
            id: content

            x: 10
            y: 6
            width: parent.width - 20
            spacing: 12

            Repeater {
                model: root.groups

                delegate: Column {
                    id: groupColumn

                    required property var modelData
                    readonly property int groupNavBase: modelData.navBase

                    width: content.width
                    spacing: 5

                    AtSectionTitle {
                        x: 6
                        width: parent.width - 12
                        visible: Boolean(groupColumn.modelData.title)
                        text: groupColumn.modelData.title
                    }

                    Rectangle {
                        width: parent.width
                        height: cardColumn.implicitHeight + 6

                        radius: AtStyle.controlRadius
                        color: AtStyle.cell
                        border.width: 1
                        border.color: AtStyle.highContrastEffective ? AtStyle.outerHairline : AtStyle.dividerHairline

                        Column {
                            id: cardColumn

                            x: 3
                            y: 3
                            width: parent.width - 6
                            spacing: 0

                            Repeater {
                                model: groupColumn.modelData.entries

                                delegate: Column {
                                    id: entryItem

                                    required property var modelData
                                    required property int index

                                    readonly property bool isSpacer: modelData.spacer !== undefined
                                    readonly property var item: isSpacer ? null : root.items[modelData.code]

                                    width: cardColumn.width
                                    spacing: 0

                                    Rectangle {
                                        visible: entryItem.index > 0
                                        x: 30
                                        width: Math.max(0, parent.width - 38)
                                        height: 1
                                        color: AtStyle.dividerHairline
                                        opacity: 0.7
                                    }

                                    AtListRow {
                                        width: parent.width

                                        iconName: entryItem.modelData.icon || ""
                                        text: Boolean(entryItem.modelData.title)
                                              ? entryItem.modelData.title
                                              : (Boolean(entryItem.item) ? AtStyle.plainTitle(entryItem.item.title) : "")
                                        keyHint: Boolean(entryItem.item) ? AtStyle.keyHint(entryItem.item.shortcuts) : ""

                                        enabled: entryItem.isSpacer
                                                 ? engraveModel.hasSelection
                                                 : (Boolean(entryItem.item) && entryItem.item.enabled)

                                        toolTipTitle: Boolean(entryItem.item) && entryItem.item.description !== text
                                                      ? entryItem.item.description
                                                      : ""

                                        navigation.panel: navPanel
                                        navigation.name: entryItem.isSpacer
                                                         ? "Spacer" + entryItem.modelData.spacer
                                                         : entryItem.modelData.code
                                        navigation.row: groupColumn.groupNavBase + entryItem.index

                                        onClicked: {
                                            if (entryItem.isSpacer) {
                                                engraveModel.addSpacer(entryItem.modelData.spacer)
                                            } else {
                                                actions.trigger(entryItem.modelData.code)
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

    // ----- the style and the page -----

    Item {
        id: footer

        anchors.bottom: parent.bottom
        width: parent.width
        height: 50

        Rectangle {
            width: parent.width
            height: 1
            color: AtStyle.dividerHairline
        }

        Row {
            x: 10
            y: 11
            width: parent.width - 20

            spacing: 8

            AtOutlineButton {
                width: (parent.width - parent.spacing) / 2

                readonly property var item: root.items["edit-style"]

                shape: root.width >= 248 ? "sliders" : ""
                text: Boolean(item) ? AtStyle.plainTitle(item.title) : ""
                toolTipTitle: text
                textFont: AtStyle.font(12.5, Font.Medium)
                enabled: Boolean(item) && item.enabled

                navigation.panel: footerNavPanel
                navigation.name: "EditStyle"
                navigation.order: 1

                onClicked: {
                    actions.trigger("edit-style")
                }
            }

            AtOutlineButton {
                width: (parent.width - parent.spacing) / 2

                readonly property var item: root.items["page-settings"]

                shape: root.width >= 248 ? "page-setup" : ""
                text: Boolean(item) ? AtStyle.plainTitle(item.title) : ""
                toolTipTitle: text
                textFont: AtStyle.font(12.5, Font.Medium)
                enabled: Boolean(item) && item.enabled

                navigation.panel: footerNavPanel
                navigation.name: "PageSettings"
                navigation.order: 2

                onClicked: {
                    actions.trigger("page-settings")
                }
            }
        }
    }
}
