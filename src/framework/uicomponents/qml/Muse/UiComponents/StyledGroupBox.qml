/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2024 MuseScore BVBA and others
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
import QtQuick.Controls 2.15

import Muse.Ui 1.0
import Muse.UiComponents 1.0

GroupBox {
    id: root

    padding: 12
    spacing: groupBg.isAtelier ? 6 : 4

    background: Rectangle {
        id: groupBg

        readonly property bool isAtelier: ui.theme.skin === "atelier"
        readonly property bool isAtelierDark: isAtelier && ui.theme.isDark
        readonly property bool isAtelierHighContrast: isAtelier && (ui.theme.isHighContrast || ui.theme.increaseContrast)

        y: root.label && root.label.visible
           ? root.topInset + root.implicitLabelHeight + root.spacing
           : root.topInset

        width: parent.width
        height: root.height - y

        color: {
            if (!isAtelier) {
                return ui.theme.backgroundPrimaryColor
            }
            if (isAtelierHighContrast) {
                return isAtelierDark ? "#0A0B0E" : "#FFFFFF"
            }
            return isAtelierDark ? "#22242A" : "#FFFFFF"
        }
        border.width: 1
        border.color: {
            if (!isAtelier) {
                return ui.theme.strokeColor
            }
            if (isAtelierHighContrast) {
                return isAtelierDark ? "#FFFFFF" : "#000000"
            }
            return isAtelierDark ? Qt.rgba(1, 1, 1, 0.10) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.08)
        }
        radius: isAtelier ? 12 : ui.theme.controlRadius
    }

    label: Loader {
        sourceComponent: root.title ? titleLabel : emptyLabel
    }

    Component {
        id: titleLabel
        StyledTextLabel {
            readonly property bool isAtelierLabel: ui.theme.skin === "atelier"

            x: root.leftInset + (isAtelierLabel ? 4 : 0)
            y: root.topInset
            width: Math.max(0, root.availableWidth - (isAtelierLabel ? 4 : 0))
            text: root.title
            font: isAtelierLabel ? ui.theme.bodyBoldFont : ui.theme.bodyFont
            horizontalAlignment: Text.AlignLeft
            elide: Text.ElideRight
        }
    }

    Component {
        id: emptyLabel
        Item {}
    }
}
