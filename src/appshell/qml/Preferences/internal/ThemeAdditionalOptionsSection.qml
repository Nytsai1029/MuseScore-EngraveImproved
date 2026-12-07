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

    sectionKey: "themeAdditionalOptions"

    property alias scoreInversionEnabled: scoreInversionEnable.checked

    signal resetThemeToDefaultRequested()
    signal scoreInversionEnableChangeRequested(bool enable)

    PrefSwitchRow {
        id: scoreInversionEnable
        width: parent.width

        text: qsTrc("appshell/preferences", "Invert score")

        navigationName: "ScoreInversionBox"
        navigationPanel: root.navigation
        navigationRow: 0

        onToggled: {
            root.scoreInversionEnableChangeRequested(!checked)
        }
    }

    AtDivider {
        orientation: Qt.Horizontal
        sideMargin: 2
        width: parent.width
        visible: root.atelierStyle
    }

    Loader {
        active: !root.atelierStyle
        visible: active

        sourceComponent: FlatButton {
            text: qsTrc("appshell/preferences", "Reset to default")

            navigation.name: "ResetButton"
            navigation.panel: root.navigation
            navigation.row: 1

            onClicked: {
                root.resetThemeToDefaultRequested()
            }
        }
    }

    Loader {
        active: root.atelierStyle
        visible: active

        sourceComponent: AtOutlineButton {
            pill: true
            shape: "reset"
            text: qsTrc("appshell/preferences", "Reset to default")

            navigation.name: "ResetButton"
            navigation.panel: root.navigation
            navigation.row: 1

            onClicked: {
                root.resetThemeToDefaultRequested()
            }
        }
    }
}
