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

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0

StyledTabBar {
    id: root

    readonly property bool atelierStyle: ui.theme.skin === "atelier"

    width: parent.width
    spacing: atelierStyle ? 2 : 12
    padding: atelierStyle ? 2 : 0

    background: Rectangle {
        implicitHeight: root.atelierStyle ? 30 : 28
        radius: root.atelierStyle ? height / 2 : 0
        color: root.atelierStyle ? AtStyle.controlNormal : "transparent"
        border.width: root.atelierStyle && AtStyle.highContrastEffective ? 1 : 0
        border.color: root.atelierStyle ? AtStyle.dividerHairline : "transparent"
    }
}
