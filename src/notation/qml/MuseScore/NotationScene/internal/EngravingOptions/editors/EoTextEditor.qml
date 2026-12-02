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

import "../EoTitles.js" as EoTitles

//! NOTE: the control of a text option (kind "text"): one line, or several lines when the text is long
Loader {
    id: root

    required property var option
    required property var optionsModel

    property var session: null

    property NavigationPanel navigationPanel: null
    property int navigationRow: 0
    property int navigationColumn: 1
    property bool compact: false

    readonly property var styleItem: Boolean(option.sid) ? optionsModel.item(option.sid) : null

    //! NOTE: a text of several lines is a small area in a grid, a bigger one in a row
    sourceComponent: option.multiline ? textAreaComp : textComp

    Component {
        id: textComp

        EoTextField {
            id: field

            property string pendingText: ""
            property bool hasPending: false

            function commitPending() {
                debounce.stop()
                if (hasPending && Boolean(root.styleItem)) {
                    hasPending = false
                    if (String(root.styleItem.value) !== pendingText) {
                        root.styleItem.value = pendingText
                    }
                }
            }

            width: root.compact ? parent.width : 260

            currentText: root.styleItem.value
            hint: root.option.placeholder

            navigation.panel: root.navigationPanel
            navigation.row: root.navigationRow
            navigation.column: root.navigationColumn
            navigation.name: "Value_" + root.option.sid
            navigation.accessible.name: EoTitles.plain(root.option.fullTitle)

            Timer {
                id: debounce
                interval: 150
                onTriggered: field.commitPending()
            }

            onTextEdited: function(newTextValue) {
                pendingText = String(newTextValue)
                hasPending = true
                debounce.restart()
            }

            onTextCleared: {
                pendingText = ""
                hasPending = true
                commitPending()
            }

            onTextEditingFinished: function(newTextValue) {
                pendingText = String(newTextValue)
                hasPending = true
                commitPending()
            }

            Component.onDestruction: commitPending()
        }
    }

    Component {
        id: textAreaComp

        TextInputArea {
            id: area

            property string pendingText: ""
            property bool hasPending: false

            function commitPending() {
                areaDebounce.stop()
                if (hasPending && Boolean(root.styleItem)) {
                    hasPending = false
                    if (String(root.styleItem.value) !== pendingText) {
                        root.styleItem.value = pendingText
                    }
                }
            }

            width: parent.width
            height: root.compact ? 48 : 64
            textSidePadding: root.compact ? 6 : 10

            currentText: root.styleItem.value
            hint: root.option.placeholder

            navigation.panel: root.navigationPanel
            navigation.row: root.navigationRow
            navigation.column: root.navigationColumn
            navigation.name: "Value_" + root.option.sid
            navigation.accessible.name: EoTitles.plain(root.option.fullTitle)

            Timer {
                id: areaDebounce
                interval: 150
                onTriggered: area.commitPending()
            }

            onTextChanged: function(newTextValue) {
                if (String(newTextValue) !== String(root.styleItem.value)) {
                    pendingText = String(newTextValue)
                    hasPending = true
                    areaDebounce.restart()
                }
            }

            onTextEditingFinished: function(newTextValue) {
                pendingText = String(newTextValue)
                hasPending = true
                commitPending()
            }

            Component.onDestruction: commitPending()
        }
    }
}
