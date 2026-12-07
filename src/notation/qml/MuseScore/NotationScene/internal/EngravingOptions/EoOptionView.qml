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

import "EoMusic.js" as EoMusic
import "EoTitles.js" as EoTitles

//! NOTE: an option row inside a section card: vivid modified-from-default accent indicator dot,
//! title & optional hint on the left, concentric 8px editor control on the right (or full-width below),
//! and a one-click reset button whenever the option differs from its default.
FocusScope {
    id: root

    //! NOTE: an EoOption, the EoSection and the EoPage it is in
    required property var option
    property var section: null
    property var page: null

    //! NOTE: the EoSession: the option under the pointer or with the focus is the one which the preview pane shows
    property var session: null

    readonly property bool isEoOptionHost: true
    readonly property bool isActive: Boolean(session) && session.activeOption === option

    readonly property var musicInfo: EoMusic.musicInfoOf(option, section, page)
    readonly property var musicStyle: EoMusic.musicStyleOf(option, section, page)

    //! NOTE: the EngravingOptionsModel
    required property var optionsModel

    property NavigationPanel navigationPanel: null
    property int navigationRow: 0

    readonly property var sids: {
        var result = Boolean(option.sid) ? [option.sid] : []
        return result.concat(option.extraSids)
    }

    readonly property bool isModified: {
        //! NOTE: the count is asked again when any value changes
        optionsModel.revision
        return sids.length > 0 && optionsModel.modifiedCount(sids) > 0
    }

    //! NOTE: the kinds of which the editor takes the width of the page, under the title:
    //! the ones the editor itself calls wide, the ones it does not edit (a note, a full-width
    //! custom view), and multi-part editors (offset, align) when the column is too narrow beside the title
    readonly property bool isWide: option.kind === "note" || option.kind === "link"
                                   || (option.kind === "custom" && Boolean(option.fullWidth))
                                   || ((option.kind === "offset" || option.kind === "align") && width > 0 && width < 460)
                                   || narrowEditor.isWide

    readonly property bool hasTitleRow: option.kind !== "note" && option.kind !== "link"
                                        && (Boolean(option.fullTitle) || Boolean(option.hint) || !isWide)

    //! NOTE: a title which is taken from a form ends with a colon, which a line of this list does not need
    readonly property string plainTitle: EoTitles.plain(option.fullTitle)

    implicitHeight: content.implicitHeight + 12
    height: implicitHeight

    enabled: option.enabled

    function resetToDefault() {
        optionsModel.resetValues(sids)
    }

    function activate() {
        if (Boolean(session)) {
            session.activate(option, section, page)
        }
    }

    onActiveFocusChanged: {
        if (activeFocus) {
            activate()
        }
    }

    //! NOTE: passive press activates the preview without stealing pointer events from child controls;
    //! hovering only gives subtle visual feedback so moving the pointer to the preview pane never hijacks selection
    HoverHandler {
        id: rowHover
    }

    PointHandler {
        onActiveChanged: {
            if (active) {
                root.activate()
            }
        }
    }

    //! NOTE: active option highlight inside the card with concentric 8px radius and left accent bar
    Rectangle {
        anchors.fill: parent
        anchors.topMargin: 2
        anchors.bottomMargin: 2

        radius: AtStyle.controlRadius
        color: root.isActive ? AtStyle.cell
                             : (rowHover.hovered && root.sids.length > 0 ? AtStyle.controlHover : "transparent")
        visible: root.isActive || (rowHover.hovered && root.sids.length > 0)

        Behavior on color {
            enabled: !AtStyle.reduceMotion
            ColorAnimation { duration: AtStyle.motionFast }
        }

        Rectangle {
            anchors.left: parent.left
            anchors.leftMargin: 2
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.topMargin: 7
            anchors.bottomMargin: 7

            width: 3
            radius: 1.5
            color: AtStyle.accent
            visible: root.isActive
        }
    }

    Column {
        id: content

        x: 10
        y: 6
        width: Math.max(0, parent.width - 18)
        spacing: 8

        // ----- the title, modified dot, and the editor if it has room beside it -----

        Item {
            id: titleRow

            width: parent.width
            height: Math.max(30, titleColumn.implicitHeight + 6, trailing.height)

            visible: root.hasTitleRow

            //! NOTE: vivid per-row modified-from-default indicator dot
            Rectangle {
                id: modifiedDot

                anchors.left: parent.left
                anchors.top: parent.top
                anchors.topMargin: Math.max(8, Math.round((titleRow.height - height) / 2))

                width: 6
                height: 6
                radius: 3

                visible: root.isModified
                color: AtStyle.accent
            }

            Column {
                id: titleColumn

                anchors.left: parent.left
                anchors.leftMargin: root.isModified ? 12 : 0
                anchors.right: trailing.left
                anchors.rightMargin: 14
                anchors.verticalCenter: parent.verticalCenter

                spacing: 2
                opacity: root.enabled ? 1.0 : 0.55

                StyledTextLabel {
                    width: parent.width
                    horizontalAlignment: Text.AlignLeft
                    wrapMode: Text.WordWrap

                    text: root.plainTitle
                    font: AtStyle.font(13, root.isModified ? Font.Medium : Font.Normal)
                    color: AtStyle.text
                }

                StyledTextLabel {
                    width: parent.width
                    horizontalAlignment: Text.AlignLeft
                    wrapMode: Text.WordWrap

                    visible: Boolean(root.option.hint)
                    text: root.option.hint
                    font: AtStyle.font(12)
                    color: AtStyle.text3
                }
            }

            Row {
                id: trailing

                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter

                height: Math.max(narrowEditor.height, resetButton.height)
                spacing: 6

                EoEditor {
                    id: narrowEditor

                    anchors.verticalCenter: parent.verticalCenter

                    active: !root.isWide && root.option.kind !== "custom"

                    option: root.option
                    optionsModel: root.optionsModel
                    session: root.session
                    navigationPanel: root.navigationPanel
                    navigationRow: root.navigationRow
                    navigationColumn: 1

                    musicInfo: root.musicInfo
                    musicStyle: root.musicStyle
                }

                Loader {
                    anchors.verticalCenter: parent.verticalCenter

                    active: !root.isWide && root.option.kind === "custom"
                    sourceComponent: customComp
                }

                //! NOTE: the room of the button is kept, so that the controls of the options are in a line
                Item {
                    anchors.verticalCenter: parent.verticalCenter

                    width: resetButton.width
                    height: resetButton.height

                    AtToolButton {
                        id: resetButton

                        width: 26
                        height: 26
                        radius: AtStyle.controlRadius

                        shape: "reset"
                        visible: root.isModified

                        toolTipTitle: qsTrc("notation/engravingoptions", "Reset to default")

                        navigation.panel: root.navigationPanel
                        navigation.row: root.navigationRow
                        navigation.column: 100
                        navigation.name: "Reset_" + (Boolean(root.option.sid) ? root.option.sid : root.option.kind)
                        navigation.accessible.name: toolTipTitle + ": " + root.plainTitle

                        onClicked: {
                            root.resetToDefault()
                        }
                    }
                }
            }
        }

        // ----- the editor which needs the width -----

        Loader {
            id: wideLoader

            width: parent.width

            active: root.isWide
            visible: active

            sourceComponent: {
                switch (root.option.kind) {
                case "note": return noteComp
                case "link": return linkComp
                case "custom": return customComp
                }
                return wideEditorComp
            }
        }
    }

    Component {
        id: wideEditorComp

        EoEditor {
            option: root.option
            optionsModel: root.optionsModel
            session: root.session
            navigationPanel: root.navigationPanel
            navigationRow: root.navigationRow
            navigationColumn: 1

            musicInfo: root.musicInfo
            musicStyle: root.musicStyle
        }
    }

    Component {
        id: noteComp

        StyledTextLabel {
            horizontalAlignment: Text.AlignLeft
            wrapMode: Text.WordWrap

            text: root.option.title
            font: AtStyle.font(12)
            color: AtStyle.text2
        }
    }

    Component {
        id: linkComp

        Item {
            implicitHeight: linkButton.height

            AtOutlineButton {
                id: linkButton

                height: 26
                pill: true

                text: root.option.title
                textFont: AtStyle.font(12, Font.Medium)

                navigation.panel: root.navigationPanel
                navigation.row: root.navigationRow
                navigation.column: 1
                navigation.name: "Link_" + root.option.target
                navigation.accessible.name: root.option.title

                onClicked: {
                    if (Boolean(root.session)) {
                        root.session.openPage(root.option.targetPage, root.option.target)
                    }
                }
            }
        }
    }

    Component {
        id: customComp

        Loader {
            sourceComponent: root.option.component

            onLoaded: {
                if (item.hasOwnProperty("option")) {
                    item.option = root.option
                }

                if (item.hasOwnProperty("optionsModel")) {
                    item.optionsModel = root.optionsModel
                }

                if (item.hasOwnProperty("navigationPanel")) {
                    item.navigationPanel = Qt.binding(function() { return root.navigationPanel })
                }

                if (item.hasOwnProperty("navigationRow")) {
                    item.navigationRow = Qt.binding(function() { return root.navigationRow })
                }
            }
        }
    }
}
