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

import MuseScore.Atelier 1.0

AtSwitchRow {
    id: root

    required property var settings
    property string name: ""
    property int order: 0

    width: parent ? parent.width : 0
    font: AtStyle.font(12.5)
    checked: Boolean(root.settings.values[root.name])

    navigation.name: root.name
    navigation.panel: root.settings.navigationPanel
    navigation.row: root.order
    navigation.onHighlightChanged: root.settings.showRow(root, navigation.highlight)

    onToggled: root.settings.editor.setValue(root.name, !root.checked)
}
