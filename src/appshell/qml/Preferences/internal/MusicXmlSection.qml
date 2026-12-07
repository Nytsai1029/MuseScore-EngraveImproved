/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited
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

import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0

BaseSection {
    id: root

    sectionKey: "musicXml"
    rowSpacing: atelierStyle ? 8 : 12
    title: qsTrc("appshell/preferences", "MusicXML")

    property alias importLayout: importLayoutBox.checked
    property alias importBreaks: importBreaksBox.checked
    property alias needUseDefaultFont: needUseDefaultFontBox.checked
    property alias inferTextType: inferTextTypeBox.checked

    signal importLayoutChangeRequested(bool importLayout)
    signal importBreaksChangeRequested(bool importBreaks)
    signal useDefaultFontChangeRequested(bool use)
    signal inferTextTypeChangeRequested(bool inferText)

    PrefSwitchRow {
        id: importLayoutBox
        width: parent.width

        text: qsTrc("appshell/preferences", "Import layout")

        navigationName: "ImportLayoutBox"
        navigationPanel: root.navigation
        navigationRow: 0

        onToggled: {
            root.importLayoutChangeRequested(!checked)
        }
    }

    AtDivider {
        orientation: Qt.Horizontal
        sideMargin: 2
        width: parent.width
        visible: root.atelierStyle
    }

    PrefSwitchRow {
        id: importBreaksBox
        width: parent.width

        text: qsTrc("appshell/preferences", "Import system and page breaks")

        navigationName: "ImportBreaksBox"
        navigationPanel: root.navigation
        navigationRow: 1

        onToggled: {
            root.importBreaksChangeRequested(!checked)
        }
    }

    AtDivider {
        orientation: Qt.Horizontal
        sideMargin: 2
        width: parent.width
        visible: root.atelierStyle
    }

    PrefSwitchRow {
        id: needUseDefaultFontBox
        width: parent.width

        text: qsTrc("appshell/preferences", "Apply default typeface (Edwin) to imported scores")

        navigationName: "UseDefaultFontBox"
        navigationPanel: root.navigation
        navigationRow: 2

        onToggled: {
            root.useDefaultFontChangeRequested(!checked)
        }
    }

    AtDivider {
        orientation: Qt.Horizontal
        sideMargin: 2
        width: parent.width
        visible: root.atelierStyle
    }

    PrefSwitchRow {
        id: inferTextTypeBox
        width: parent.width

        text: qsTrc("appshell/preferences", "Infer text type based on content where possible")

        navigationName: "InferTextTypeBox"
        navigationPanel: root.navigation
        navigationRow: 3

        onToggled: {
            root.inferTextTypeChangeRequested(!checked)
        }
    }
}
