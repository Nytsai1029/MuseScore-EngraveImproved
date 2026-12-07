/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore BVBA and others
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

TabBar {
    id: root

    spacing: ui.theme.skin === "atelier" ? 2 : 36
    padding: ui.theme.skin === "atelier" ? 3 : 0

    background: Rectangle {
        readonly property bool isAtelier: ui.theme.skin === "atelier"
        readonly property bool isAtelierDark: isAtelier && ui.theme.isDark
        readonly property bool isAtelierHighContrast: isAtelier && (ui.theme.isHighContrast || ui.theme.increaseContrast)

        implicitHeight: 32
        radius: isAtelier ? height / 2 : 0
        color: {
            if (!isAtelier) {
                return "transparent"
            }
            if (isAtelierHighContrast) {
                return isAtelierDark ? Qt.rgba(1, 1, 1, 0.14) : Qt.rgba(0, 0, 0, 0.09)
            }
            return isAtelierDark ? Qt.rgba(1, 1, 1, 0.075) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.055)
        }
        border.width: isAtelier ? 1 : 0
        border.color: {
            if (!isAtelier) {
                return "transparent"
            }
            if (isAtelierHighContrast) {
                return isAtelierDark ? "#FFFFFF" : "#000000"
            }
            return isAtelierDark ? Qt.rgba(1, 1, 1, 0.08) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.06)
        }
    }

    function focusOnTab(index) {
        let item = itemAt(index)
        if (item && item.navigation) {
            item.navigation.requestActive()
        }
    }

    function focusOnCurrentTab() {
        focusOnTab(currentIndex)
    }
}
