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

//! NOTE: Responsive two-column inspector row with an 8px gutter that stacks vertically
//! when narrower than collapseThreshold so narrow sidebars never clip or collide.
Item {
    id: root

    property real collapseThreshold: 216
    property real columnSpacing: 8
    property real rowSpacing: 12
    property real firstColumnWeight: 0.5

    property alias first: firstHost.data
    property alias second: secondHost.data

    readonly property Item firstChild: firstHost.children.length > 0 ? firstHost.children[0] : null
    readonly property Item secondChild: secondHost.children.length > 0 ? secondHost.children[0] : null
    readonly property bool hasFirst: Boolean(firstChild) && firstChild.visible
    readonly property bool hasSecond: Boolean(secondChild) && secondChild.visible
    readonly property bool twoVisible: hasFirst && hasSecond
    readonly property bool isStacked: width > 0 && width < collapseThreshold

    width: parent ? parent.width : 0
    height: !hasFirst && !hasSecond
            ? 0
            : (isStacked
               ? (firstHost.height + (twoVisible ? root.rowSpacing : 0) + secondHost.height)
               : Math.max(firstHost.height, secondHost.height))
    implicitHeight: height

    Item {
        id: firstHost

        x: 0
        y: 0
        width: (root.isStacked || !root.hasSecond)
               ? root.width
               : Math.floor(Math.max(0, root.width - root.columnSpacing) * root.firstColumnWeight)
        height: root.hasFirst ? root.firstChild.height : 0
    }

    Item {
        id: secondHost

        x: (root.isStacked || !root.hasFirst) ? 0 : (firstHost.width + root.columnSpacing)
        y: (root.isStacked && root.hasFirst) ? (firstHost.height + root.rowSpacing) : 0
        width: (root.isStacked || !root.hasFirst)
               ? root.width
               : Math.max(0, root.width - firstHost.width - root.columnSpacing)
        height: root.hasSecond ? root.secondChild.height : 0
    }
}
