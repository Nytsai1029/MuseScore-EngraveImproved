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

//! NOTE: a thin hairline divider between groups of controls
Item {
    id: root

    property int orientation: Qt.Vertical
    property int lineHeight: 18
    property int sideMargin: 6

    readonly property bool isHorizontal: orientation === Qt.Horizontal

    implicitWidth: isHorizontal ? (parent ? parent.width : 0) : 1 + 2 * sideMargin
    implicitHeight: isHorizontal ? 1 + 2 * sideMargin : lineHeight

    Rectangle {
        anchors.centerIn: parent
        width: root.isHorizontal ? parent.width : 1
        height: root.isHorizontal ? 1 : root.lineHeight
        color: AtStyle.dividerHairline
    }
}
