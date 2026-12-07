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
import QtQuick.Layouts 1.3

import Muse.Ui 1.0

Rectangle {
    id: root

    property int orientation: prv.parentIsHorizontal ? Qt.Vertical : Qt.Horizontal
    property int thickness: 1

    color: {
        if (!prv.isAtelier) {
            return ui.theme.strokeColor
        }
        if (prv.isAtelierHighContrast) {
            return ui.theme.isDark ? Qt.rgba(1, 1, 1, 0.45) : Qt.rgba(0, 0, 0, 0.35)
        }
        return ui.theme.isDark ? Qt.rgba(1, 1, 1, 0.09) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.08)
    }

    QtObject {
        id: prv

        readonly property bool isAtelier: ui.theme.skin === "atelier"
        readonly property bool isAtelierHighContrast: isAtelier && (ui.theme.isHighContrast || ui.theme.increaseContrast)
        readonly property bool parentIsHorizontal: root.parent instanceof Row || root.parent instanceof RowLayout
        readonly property bool parentIsLayout: root.parent instanceof ColumnLayout || root.parent instanceof RowLayout || root.parent instanceof GridLayout
        readonly property bool parentIsLoader: root.parent instanceof Loader
    }

    states: [
        State {
            name: "HORIZONTAL"
            when: orientation == Qt.Horizontal

            PropertyChanges {
                target: root
                height: root.thickness
                Layout.fillWidth: true
            }

            StateChangeScript {
                script: {
                    if (prv.parentIsLayout) {
                        root.Layout.fillWidth = true
                    } else {
                        if (prv.parentIsLoader && root.parent.status !== Loader.Ready) {
                            return
                        }

                        root.anchors.left = root.parent.left
                        root.anchors.right = root.parent.right
                    }
                }
            }
        },

        State {
            name: "VERTICAL"
            when: orientation == Qt.Vertical

            PropertyChanges {
                target: root
                width: root.thickness
                Layout.fillHeight: true
            }

            StateChangeScript {
                script: {
                    if (prv.parentIsLayout) {
                        root.Layout.fillHeight = true
                    } else {
                        if (prv.parentIsLoader && root.parent.status !== Loader.Ready) {
                            return
                        }

                        root.anchors.top = root.parent.top
                        root.anchors.bottom = root.parent.bottom
                    }
                }
            }
        }
    ]
}
