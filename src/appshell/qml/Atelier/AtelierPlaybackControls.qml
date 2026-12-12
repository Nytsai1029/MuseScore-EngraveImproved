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
import MuseScore.AppShell 1.0
import MuseScore.Playback 1.0

import MuseScore.Atelier 1.0

//! NOTE: transport buttons and rock-steady tabular playback readout (measure.beat & tempo),
//! hosted inside a shared toolbar glass capsule (zero nested glass).
Item {
    id: root

    property NavigationPanel navigationPanel: null
    property int navigationOrderStart: 0
    property var glassPopover: null

    implicitWidth: contentRow.implicitWidth
    implicitHeight: contentRow.implicitHeight

    PlaybackToolBarModel {
        id: playbackModel
    }

    AtelierContextModel {
        id: contextModel
    }

    Component.onCompleted: {
        playbackModel.load()
        contextModel.load()
    }

    //! NOTE: the line icons of the actions which have one; the others keep the icon of the icon font
    function shapeFor(item) {
        switch (item.code) {
        case "rewind": return "rewind"
        case "loop": return "loop"
        case "metronome": return "metronome"
        case "play": return item.icon === IconCode.PAUSE ? "pause" : "play"
        }

        return ""
    }

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
        onWheel: function(wheel) { wheel.accepted = true }
    }

    Row {
        id: contentRow

        anchors.fill: parent
        spacing: 2

        Repeater {
            model: playbackModel

            delegate: AtToolButton {
                id: btn

                readonly property var item: model.itemRole
                readonly property bool hasMenu: Boolean(item) && item.subitems.length !== 0
                readonly property bool isPlaying: Boolean(item) && item.code === "play" && item.icon === IconCode.PAUSE

                anchors.verticalCenter: parent.verticalCenter

                pill: true
                width: AtStyle.toolbarButtonSize
                height: AtStyle.toolbarButtonSize

                enabled: playbackModel.isPlayAllowed

                shape: Boolean(item) ? root.shapeFor(item) : ""
                icon: Boolean(item) ? item.icon : IconCode.NONE
                iconFont: ui.theme.toolbarIconsFont

                contentColor: Boolean(item) && item.code === "play" ? AtStyle.text : AtStyle.text2
                checked: (Boolean(item) && (item.code === "play" ? btn.isPlaying : item.checked))
                         || (root.glassPopover
                             ? (root.glassPopover.isOpened && root.glassPopover.anchorItem === btn)
                             : menuLoader.isMenuOpened)
                checkedStyle: "soft"

                toolTipTitle: Boolean(item) ? item.title : ""
                toolTipDescription: Boolean(item) ? item.description : ""
                toolTipShortcut: Boolean(item) ? item.shortcuts : ""

                navigation.name: Boolean(item) ? (item.id || (btn.hasMenu ? "playback-settings" : item.code)) : ""
                navigation.panel: root.navigationPanel
                navigation.order: root.navigationOrderStart + model.index

                onClicked: {
                    if (btn.hasMenu) {
                        if (root.glassPopover) {
                            root.glassPopover.toggleMenu(btn, item.subitems, function(itemId) {
                                playbackModel.handleMenuItem(itemId)
                            }, { placement: "below", align: "right", minWidth: 196 })
                        } else {
                            menuLoader.toggleOpened(item.subitems)
                        }
                        return
                    }

                    Qt.callLater(playbackModel.handleMenuItem, item.id)
                }

                StyledMenuLoader {
                    id: menuLoader

                    onHandleMenuItem: function(itemId) {
                        playbackModel.handleMenuItem(itemId)
                    }
                }
            }
        }

        AtDivider {
            anchors.verticalCenter: parent.verticalCenter
            lineHeight: 16
            sideMargin: 5
        }

        Item {
            anchors.verticalCenter: parent.verticalCenter
            width: Math.max(42, measureBeatLabel.implicitWidth)
            height: measureBeatLabel.implicitHeight

            StyledTextLabel {
                id: measureBeatLabel

                anchors.centerIn: parent

                //: The playback position: measure number, then beat number
                text: playbackModel.measureNumber + "." + playbackModel.beatNumber
                font: AtStyle.tabularFont(12, Font.Medium)
                color: AtStyle.text2
            }
        }

        Item {
            width: 6
            height: 1
        }

        Item {
            id: tempoReadout

            readonly property var tempoDisplay: contextModel.musicFontFamily.length > 0
                                                && Boolean(playbackModel.tempo)
                                                && Boolean(playbackModel.tempo.noteSymbol)
                                                ? contextModel.tempoNoteDisplay(playbackModel.tempo.noteSymbol)
                                                : ({ valid: false })

            anchors.verticalCenter: parent.verticalCenter

            width: Math.max(52, tempoNote.implicitWidth + 3 + tempoValue.implicitWidth)
            height: tempoValue.implicitHeight

            //! NOTE: the note stands on the baseline of the number
            StyledTextLabel {
                id: tempoNote

                anchors.baseline: tempoValue.baseline

                elide: Text.ElideNone
                text: tempoReadout.tempoDisplay.valid ? tempoReadout.tempoDisplay.text
                                                      : (Boolean(playbackModel.tempo) ? playbackModel.tempo.noteSymbol : "")
                font.family: tempoReadout.tempoDisplay.valid ? tempoReadout.tempoDisplay.family : ui.theme.musicalFont.family
                font.pixelSize: tempoReadout.tempoDisplay.valid ? tempoReadout.tempoDisplay.pixelSize : 16
                color: AtStyle.text2
            }

            StyledTextLabel {
                id: tempoValue

                x: tempoNote.implicitWidth + 3

                text: "= " + (Boolean(playbackModel.tempo) ? Math.round(playbackModel.tempo.value * playbackModel.tempoMultiplier) : "")
                font: AtStyle.tabularFont(12, Font.Medium)
                color: AtStyle.text2
            }
        }

        Item {
            width: 7
            height: 1
        }
    }
}
