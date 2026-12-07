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

    Item {
        id: content

        height: childrenRect.height
        width: root.channelItemWidth

        property string accessibleName: (Boolean(root.needReadChannelName) ? channelItem.title + " " : "") + root.headerTitle

        Row {
            anchors.horizontalCenter: parent.horizontalCenter

            spacing: 6

            FlatToggleButton {
                id: muteButton

                visible: !root.atelierStyle
                height: 20
                width: 20

                icon: IconCode.MUTE
                checked: channelItem.muted

                // TODO: not use `enabled` for this, but present visually in some other way
                enabled: !root.atelierStyle && !(channelItem.muted && channelItem.forceMute)

                navigation.name: "MuteButton"
                navigation.panel: channelItem.panel
                navigation.row: root.navigationRowStart
                navigation.accessible.name: content.accessibleName + " " + qsTrc("playback", "Mute")
                navigation.onActiveChanged: {
                    if (navigation.active) {
                        root.navigateControlIndexChanged({row: navigation.row, column: navigation.column})
                    }
                }

                onToggled: {
                    channelItem.muted = !checked
                }
            }

            FlatButton {
                id: atelierMuteButton

                visible: root.atelierStyle
                height: 22
                width: 24
                minWidth: 0
                margins: 0
                backgroundRadius: 6

                icon: IconCode.MUTE
                accentButton: channelItem.muted

                enabled: root.atelierStyle && !(channelItem.muted && channelItem.forceMute)

                navigation.name: "MuteButton"
                navigation.panel: channelItem.panel
                navigation.row: root.navigationRowStart
                navigation.accessible.name: content.accessibleName + " " + qsTrc("playback", "Mute")
                navigation.onActiveChanged: {
                    if (navigation.active) {
                        root.navigateControlIndexChanged({row: navigation.row, column: navigation.column})
                    }
                }

                onClicked: {
                    channelItem.muted = !channelItem.muted
                }
            }

            FlatToggleButton {
                id: soloButton

                height: 20
                width: 20

                icon: IconCode.SOLO
                checked: channelItem.solo

                enabled: !root.atelierStyle && channelItem.type !== MixerChannelItem.Aux && (!channelItem.muted || channelItem.forceMute)
                visible: !root.atelierStyle && channelItem.type !== MixerChannelItem.Master && channelItem.type !== MixerChannelItem.Metronome

                navigation.name: "SoloButton"
                navigation.panel: channelItem.panel
                navigation.row: root.navigationRowStart + 1
                navigation.accessible.name: content.accessibleName + " " + qsTrc("playback", "Solo")
                navigation.onActiveChanged: {
                    if (navigation.active) {
                        root.navigateControlIndexChanged({row: navigation.row, column: navigation.column})
                    }
                }

                onToggled: {
                    channelItem.solo = !channelItem.solo
                }
            }

            FlatButton {
                id: atelierSoloButton

                height: 22
                width: 24
                minWidth: 0
                margins: 0
                backgroundRadius: 6

                icon: IconCode.SOLO
                accentButton: channelItem.solo

                enabled: root.atelierStyle && channelItem.type !== MixerChannelItem.Aux && (!channelItem.muted || channelItem.forceMute)
                visible: root.atelierStyle && channelItem.type !== MixerChannelItem.Master && channelItem.type !== MixerChannelItem.Metronome

                navigation.name: "SoloButton"
                navigation.panel: channelItem.panel
                navigation.row: root.navigationRowStart + 1
                navigation.accessible.name: content.accessibleName + " " + qsTrc("playback", "Solo")
                navigation.onActiveChanged: {
                    if (navigation.active) {
                        root.navigateControlIndexChanged({row: navigation.row, column: navigation.column})
                    }
                }

                onClicked: {
                    channelItem.solo = !channelItem.solo
                }
            }
        }
    }
}
