/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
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

import Muse.UiComponents 1.0

SettingRow {
    id: root

    property real step: 0.1
    property int decimals: 2
    property real minimum: 0
    property real maximum: 100
    property string unit: qsTrc("global", "sp")

    IncrementalPropertyControl {
        anchors.fill: parent

        currentValue: root.value ?? 0
        step: root.step
        decimals: root.decimals
        minValue: root.minimum
        maxValue: root.maximum
        measureUnitsSymbol: root.unit

        navigation.name: root.name
        navigation.panel: root.settings.navigationPanel
        navigation.row: root.order
        navigation.accessible.name: root.title
        navigation.onHighlightChanged: root.showIf(navigation.highlight)

        onValueEdited: function(newValue) {
            root.settings.editor.setValue(root.name, newValue)
        }
    }
}
