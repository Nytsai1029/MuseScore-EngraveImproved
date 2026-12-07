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
import Muse.Audio 1.0
import MuseScore.Playback 1.0
import MuseScore.Atelier 1.0

MixerPanelSection {
    id: root

    headerTitle: qsTrc("playback", "Name")

    Item {
        width: root.channelItemWidth
        height: root.atelierStyle ? 26 : 22

        Rectangle {
            anchors.fill: parent
            anchors.leftMargin: root.atelierStyle ? 6 : 0
            anchors.rightMargin: root.atelierStyle ? 6 : 0
            anchors.topMargin: root.atelierStyle ? 2 : 0
            anchors.bottomMargin: root.atelierStyle ? 2 : 0

            function resolveLabelColor() {
                switch(channelItem.type) {
                case MixerChannelItem.PrimaryInstrument:
                case MixerChannelItem.SecondaryInstrument:
                    return root.atelierStyle ? AtStyle.accent : ui.theme.accentColor
                case MixerChannelItem.Aux:
                    return root.atelierStyle ? AtStyle.success : "#63D47B"
                case MixerChannelItem.Master:
                    return root.atelierStyle ? (AtStyle.dark ? "#FF5CA8" : "#D63384") : "#F87BDC"
                }

                return root.atelierStyle ? AtStyle.accent : ui.theme.accentColor
            }

            function resolveLabelColorOpacity() {
                if (root.atelierStyle) {
                    if (channelItem.type === MixerChannelItem.SecondaryInstrument) {
                        return AtStyle.dark ? 0.16 : 0.10
                    }

                    return AtStyle.dark ? 0.28 : 0.16
                }

                if (channelItem.type === MixerChannelItem.SecondaryInstrument) {
                    return 0.25
                }

                return 0.5
            }

            readonly property color labelColor: resolveLabelColor()

            radius: root.atelierStyle ? 6 : 0
            color: Utils.colorWithAlpha(labelColor, resolveLabelColorOpacity())
            border.color: root.atelierStyle
                          ? Utils.colorWithAlpha(labelColor, AtStyle.highContrastEffective ? 1.0 : (AtStyle.dark ? 0.48 : 0.34))
                          : labelColor
            border.width: 1

            StyledTextLabel {
                id: textLabel
                anchors.centerIn: parent

                font: root.atelierStyle ? AtStyle.font(11, Font.DemiBold) : ui.theme.bodyBoldFont
                color: root.atelierStyle ? AtStyle.text : ui.theme.fontPrimaryColor

                readonly property int margin: root.atelierStyle ? -6 : -8
                width: margin + parent.width + margin

                text: channelItem.title
            }

            MouseArea {
                id: mouseArea
                anchors.fill: parent

                enabled: parent.enabled
                hoverEnabled: true

                onContainsMouseChanged: {
                    if (mouseArea.containsMouse && textLabel.truncated) {
                        ui.tooltip.show(mouseArea, channelItem.title)
                    } else {
                        ui.tooltip.hide(mouseArea)
                    }
                }
            }
        }
    }
}
