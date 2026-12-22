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
import QtQuick
import QtQuick.Window

import Muse.GraphicalEffects 1.0

//! NOTE: the thumb of a control as a clear lens over its labels, while it is touched or moves.
//! It fills the control. At rest nothing is drawn here, and the labels are drawn as they are
Item {
    id: root

    //! NOTE: the item with the labels, a child of the control
    property Item content: null

    //! NOTE: the thumb as it is seen (with its scale), in the coordinates of the control
    property rect thumb: Qt.rect(0, 0, 0, 0)
    property real radius: thumb.height / 2

    //! NOTE: 0…1
    property real strength: 0

    readonly property bool isLensShown: Boolean(root.content)
                                        && AtStyle.useGpuGlass
                                        && AtStyle.glassBoldness > 0
                                        && GraphicsInfo.api !== GraphicsInfo.Software
                                        && root.strength > 0.01
                                        && root.width > 0 && root.height > 0

    ShaderEffectSource {
        id: labels

        anchors.fill: parent
        visible: false

        sourceItem: root.isLensShown ? root.content : null
        sourceRect: Boolean(root.content) ? Qt.rect(-root.content.x, -root.content.y, root.width, root.height)
                                          : Qt.rect(0, 0, 0, 0)
        hideSource: root.isLensShown
        live: true
        smooth: true
    }

    ThumbLensEffect {
        anchors.fill: parent

        visible: root.isLensShown

        source: labels
        thumb: root.thumb
        radius: root.radius
        strength: Math.min(1, root.strength) * AtStyle.glassBoldness
    }
}
