/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2025 MuseScore Limited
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

import "../../internal"

BaseSection {
    id: root

    sectionKey: "noteColors"
    rowSpacing: atelierStyle ? 8 : 12

    property alias colorNotes: colorNotesBox.checked
    property alias warnGuitarBends: warnBendsBox.checked

    signal colorNotesChangeRequested(bool color)
    signal warnGuitarBendsChangeRequested(bool warn)

    title: qsTrc("appshell/preferences", "Note colors")

    PrefSwitchRow {
        id: colorNotesBox
        width: parent.width

        text: qsTrc("appshell/preferences", "Color notes outside of usable pitch range")

        navigationName: "ColorNotesBox"
        navigationPanel: root.navigation
        navigationRow: 0

        onToggled: {
            root.colorNotesChangeRequested(!checked)
        }
    }

    AtDivider {
        orientation: Qt.Horizontal
        sideMargin: 2
        width: parent.width
        visible: root.atelierStyle
    }

    PrefSwitchRow {
        id: warnBendsBox
        width: parent.width

        text: qsTrc("appshell/preferences", "Color guitar bends and hammer-ons/pull-offs outside of playable range")

        navigationName: "WarnBendBox"
        navigationPanel: root.navigation
        navigationRow: 1

        onToggled: {
            root.warnGuitarBendsChangeRequested(!checked)
        }
    }
}
