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

import MuseScore.Atelier 1.0

//! NOTE: one character in the middle of its room. The fonts of musical symbols have no useful line height,
//! so the ink itself is measured, and what is too large is made smaller
Item {
    id: root

    property string text: ""
    property font glyphFont
    property real maximumPixelSize: 30

    TextMetrics {
        id: metrics

        text: root.text
        font: label.font
    }

    readonly property rect ink: metrics.tightBoundingRect

    Text {
        id: label

        x: (root.width - root.ink.width) / 2 - root.ink.x
        y: (root.height - root.ink.height) / 2 - root.ink.y - baselineOffset

        text: root.text
        textFormat: Text.PlainText
        color: AtStyle.text

        font: Qt.font({
            family: root.glyphFont.family,
            pixelSize: root.maximumPixelSize,
            weight: root.glyphFont.weight,
            italic: root.glyphFont.italic
        })

        transform: Scale {
            readonly property real ratio: Math.min(1, root.width / Math.max(1, root.ink.width),
                                                   root.height / Math.max(1, root.ink.height))

            origin.x: root.width / 2 - label.x
            origin.y: root.height / 2 - label.y
            xScale: ratio
            yScale: ratio
        }
    }
}
