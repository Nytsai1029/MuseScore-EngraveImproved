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

import Muse.Ui 1.0
import Muse.UiComponents 1.0

//! NOTE: the title of a pane, with a subtle bottom hairline that deepens when scrolled
//! and an optional trailing button row on the right
Item {
    id: root

    property string title: ""
    property string subtitle: ""

    property bool separatorVisible: false
    property bool scrolled: false

    property int leftPadding: 16
    property int rightPadding: 10

    default property alias trailingContent: trailing.data

    implicitHeight: column.y + column.height + (subtitleLabel.visible ? 12 : 8)

    Column {
        id: column

        x: root.leftPadding
        y: subtitleLabel.visible ? 13 : 12
        width: parent.width - root.leftPadding - root.rightPadding - trailing.width - (trailing.width > 0 ? 8 : 0)

        spacing: 3

        StyledTextLabel {
            width: parent.width
            horizontalAlignment: Text.AlignLeft
            text: root.title
            font: AtStyle.font(14, Font.DemiBold)
            color: AtStyle.text
        }

        StyledTextLabel {
            id: subtitleLabel

            width: parent.width
            horizontalAlignment: Text.AlignLeft
            visible: Boolean(root.subtitle)
            text: root.subtitle
            font: AtStyle.font(11.5)
            color: AtStyle.text2
            wrapMode: Text.WordWrap
            maximumLineCount: 2
        }
    }

    Row {
        id: trailing

        anchors.right: parent.right
        anchors.rightMargin: root.rightPadding
        y: 9

        spacing: 2
    }

    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1

        opacity: root.scrolled || root.separatorVisible ? 1.0 : 0.0
        visible: opacity > 0.001

        color: {
            if (root.scrolled) {
                if (AtStyle.highContrastEffective) {
                    return AtStyle.text
                }
                return AtStyle.dark ? Qt.rgba(1, 1, 1, 0.16) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.14)
            }

            return AtStyle.dividerHairline
        }

        Behavior on opacity {
            enabled: !AtStyle.reduceMotion
            NumberAnimation {
                duration: AtStyle.motionFast
                easing.type: Easing.OutCubic
            }
        }

        Behavior on color {
            enabled: !AtStyle.reduceMotion
            ColorAnimation {
                duration: AtStyle.motionFast
                easing.type: Easing.OutCubic
            }
        }
    }
}
