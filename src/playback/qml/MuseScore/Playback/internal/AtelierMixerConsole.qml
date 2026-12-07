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
import QtQuick.Controls

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Playback 1.0
import MuseScore.Atelier 1.0

//! NOTE: World-class Apple Logic Pro × macOS Tahoe 26 Liquid Glass Mixing Console for Atelier.
//! Replaces the legacy 8-row ListView table with a virtualized horizontal bay of cohesive vertical
//! studio channel strips, a permanently docked right-hand Master ("全局") output stage,
//! responsive fader height compression, and a sleek 30px top console header bar.
Item {
    id: root

    property var mixerPanelModel: null
    property var contextMenuModel: null
    property NavigationSection navigationSection: null
    property int navigationOrderStart: 1
    property bool needReadChannelName: false

    signal navigateControlIndexChanged(var index)

    readonly property bool soundVisible: root.contextMenuModel ? root.contextMenuModel.soundSectionVisible : true
    readonly property bool fxVisible: root.contextMenuModel ? root.contextMenuModel.audioFxSectionVisible : true
    readonly property bool auxVisible: root.contextMenuModel ? root.contextMenuModel.auxSendsSectionVisible : true
    readonly property int visibleAuxSlotCount: root.contextMenuModel ? root.contextMenuModel.visibleAuxSendCount : 0
    readonly property bool balanceVisible: root.contextMenuModel ? root.contextMenuModel.balanceSectionVisible : true
    readonly property bool volumeVisible: root.contextMenuModel ? root.contextMenuModel.volumeSectionVisible : true
    readonly property bool faderVisible: root.contextMenuModel ? root.contextMenuModel.faderSectionVisible : true
    readonly property bool muteAndSoloVisible: root.contextMenuModel ? root.contextMenuModel.muteAndSoloSectionVisible : true
    readonly property bool titleVisible: root.contextMenuModel ? root.contextMenuModel.titleSectionVisible : true

    readonly property QtObject masterItem: root.mixerPanelModel ? root.mixerPanelModel.masterChannelItem : null

    readonly property int fxSlotCount: {
        if (!root.fxVisible) {
            return 0
        }
        if (root.masterItem && root.masterItem.outputResourceItemList) {
            return Math.max(1, root.masterItem.outputResourceItemList.length)
        }
        return 1
    }

    readonly property int rackHeight: {
        var hasAux = root.auxVisible && root.visibleAuxSlotCount > 0
        if (!root.soundVisible && !root.fxVisible && !hasAux) {
            return 0
        }

        var h = 0
        var blocks = 0

        if (root.soundVisible) {
            h += 22
            blocks++
        }
        if (root.fxVisible) {
            h += root.fxSlotCount * 22 + Math.max(0, root.fxSlotCount - 1) * 3
            blocks++
        }
        if (hasAux) {
            h += root.visibleAuxSlotCount * 22 + Math.max(0, root.visibleAuxSlotCount - 1) * 3
            blocks++
        }

        // + 4px between rack sub-blocks, + 4px gap + 1px divider
        return h + Math.max(0, blocks - 1) * 4 + 5
    }

    function computeStripHeight(faderHeight) {
        var h = 11 // 6px top + 5px bottom card padding
        var sections = 0

        if (root.rackHeight > 0) {
            h += root.rackHeight
            sections++
        }
        if (root.balanceVisible) {
            h += 28
            sections++
        }
        if (root.faderVisible) {
            h += faderHeight
            sections++
        }
        if (root.volumeVisible) {
            h += 20
            sections++
        }
        if (root.muteAndSoloVisible) {
            h += 22
            sections++
        }
        if (root.titleVisible) {
            h += 24
            sections++
        }

        return h + Math.max(0, sections - 1) * 5
    }

    readonly property int minStripHeight: computeStripHeight(96)
    readonly property int preferredStripHeight: computeStripHeight(124)
    readonly property int scrollbarAllowance: horizontalScrollBar.isScrollbarNeeded ? 10 : 0

    // Drives MixerPanel.implicitHeight -> AtelierScorePage/AtelierPreviewPage drawer auto-sizing
    // +20px matches vertical bayWell (6+6) + channelList (4+4) and masterDock (10+10) padding
    implicitHeight: headerBar.height + 20 + preferredStripHeight + scrollbarAllowance

    function scrollToFocusedItem(focusedIndex) {
        if (!root.mixerPanelModel || focusedIndex < 0 || focusedIndex >= channelList.count) {
            return
        }

        var item = root.mixerPanelModel.get(focusedIndex)
        if (item && item.channelItem && item.channelItem.type === MixerChannelItem.Master) {
            return
        }

        channelList.positionViewAtIndex(focusedIndex, ListView.Contain)
    }

    // ---------- Top 30px Console Header Strip ----------

    AtelierMixerHeader {
        id: headerBar

        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right

        contextMenuModel: root.contextMenuModel
        masterChannelItem: root.masterItem
        navigationSection: root.navigationSection
        navigationOrder: root.navigationOrderStart
    }

    // ---------- Main Console Deck (Scrollable Channel Bay + Docked Right Master) ----------

    Flickable {
        id: verticalHost

        anchors.top: headerBar.bottom
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right

        clip: true
        boundsBehavior: Flickable.StopAtBounds
        contentWidth: width
        contentHeight: Math.max(height, root.minStripHeight + 20 + root.scrollbarAllowance)
        interactive: contentHeight > height

        ScrollBar.vertical: StyledScrollBar {
            policy: ScrollBar.AsNeeded
        }

        Item {
            id: deckContent

            width: verticalHost.width
            height: verticalHost.contentHeight

            readonly property bool hasMaster: Boolean(root.masterItem)
            readonly property int masterStripWidth: 116
            readonly property int rightDockWidth: hasMaster ? (masterStripWidth + 21) : 8

            // Subtle recessed studio desk floor behind scrollable channel bay
            Rectangle {
                id: bayWell

                anchors.left: parent.left
                anchors.leftMargin: 8
                anchors.right: parent.right
                anchors.rightMargin: deckContent.rightDockWidth
                anchors.top: parent.top
                anchors.topMargin: 6
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 6 + root.scrollbarAllowance

                radius: 12
                color: AtStyle.railTint
                border.width: AtStyle.highContrastEffective ? 1 : 0
                border.color: AtStyle.dividerHairline

                ListView {
                    id: channelList

                    anchors.fill: parent
                    anchors.margins: 4

                    orientation: Qt.Horizontal
                    spacing: 0
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    cacheBuffer: 420

                    model: root.mixerPanelModel
                    ScrollBar.horizontal: horizontalScrollBar

                    delegate: Item {
                        id: stripWrapper

                        required property var channelItem
                        required property int index

                        readonly property bool isMaster: Boolean(channelItem)
                                                         && channelItem.type === MixerChannelItem.Master

                        width: isMaster ? 0 : (96 + 6)
                        height: channelList.height
                        visible: !isMaster

                        Loader {
                            x: 0
                            y: 0
                            width: 96
                            height: parent.height
                            active: !stripWrapper.isMaster && Boolean(stripWrapper.channelItem)

                            sourceComponent: AtelierChannelStrip {
                                channelItem: stripWrapper.channelItem
                                isMaster: false

                                soundVisible: root.soundVisible
                                fxVisible: root.fxVisible
                                auxVisible: root.auxVisible
                                visibleAuxSlotCount: root.visibleAuxSlotCount
                                balanceVisible: root.balanceVisible
                                volumeVisible: root.volumeVisible
                                faderVisible: root.faderVisible
                                muteAndSoloVisible: root.muteAndSoloVisible
                                titleVisible: root.titleVisible
                                needReadChannelName: root.needReadChannelName

                                onNavigateControlIndexChanged: function(idx) {
                                    root.navigateControlIndexChanged(idx)
                                }
                            }
                        }
                    }
                }

                // Subtle horizontal scroll edge fade scrims
                Rectangle {
                    anchors.left: parent.left
                    anchors.leftMargin: 4
                    anchors.top: parent.top
                    anchors.topMargin: 4
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 4
                    width: 14
                    visible: channelList.contentX > 2 && !AtStyle.highContrastEffective

                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop {
                            position: 0.0
                            color: AtStyle.dark
                                   ? Qt.rgba(22 / 255, 24 / 255, 29 / 255, 0.72)
                                   : Qt.rgba(240 / 255, 242 / 255, 247 / 255, 0.80)
                        }
                        GradientStop { position: 1.0; color: "transparent" }
                    }
                }

                Rectangle {
                    anchors.right: parent.right
                    anchors.rightMargin: 4
                    anchors.top: parent.top
                    anchors.topMargin: 4
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 4
                    width: 14
                    visible: channelList.contentWidth > channelList.width
                             && channelList.contentX < (channelList.contentWidth - channelList.width - 2)
                             && !AtStyle.highContrastEffective

                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop { position: 0.0; color: "transparent" }
                        GradientStop {
                            position: 1.0
                            color: AtStyle.dark
                                   ? Qt.rgba(22 / 255, 24 / 255, 29 / 255, 0.72)
                                   : Qt.rgba(240 / 255, 242 / 255, 247 / 255, 0.80)
                        }
                    }
                }
            }

            // Slim auto-hidden horizontal scrollbar under channel bay
            StyledScrollBar {
                id: horizontalScrollBar

                anchors.left: bayWell.left
                anchors.right: bayWell.right
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 1

                orientation: Qt.Horizontal
                policy: ScrollBar.AsNeeded
            }

            // Crisp console output stage divider
            Rectangle {
                id: masterDivider

                visible: deckContent.hasMaster
                anchors.right: masterDock.left
                anchors.rightMargin: 6
                anchors.top: parent.top
                anchors.topMargin: 10
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 10 + root.scrollbarAllowance
                width: 1
                color: AtStyle.dividerHairline
            }

            // Permanently docked right-hand Master ("全局") output strip
            Item {
                id: masterDock

                visible: deckContent.hasMaster
                anchors.right: parent.right
                anchors.rightMargin: 8
                anchors.top: parent.top
                anchors.topMargin: 10
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 10 + root.scrollbarAllowance
                width: deckContent.masterStripWidth

                Loader {
                    anchors.fill: parent
                    active: deckContent.hasMaster

                    sourceComponent: AtelierChannelStrip {
                        channelItem: root.masterItem
                        isMaster: true

                        soundVisible: root.soundVisible
                        fxVisible: root.fxVisible
                        auxVisible: root.auxVisible
                        visibleAuxSlotCount: root.visibleAuxSlotCount
                        balanceVisible: root.balanceVisible
                        volumeVisible: root.volumeVisible
                        faderVisible: root.faderVisible
                        muteAndSoloVisible: root.muteAndSoloVisible
                        titleVisible: root.titleVisible
                        needReadChannelName: root.needReadChannelName

                        onNavigateControlIndexChanged: function(idx) {
                            root.navigateControlIndexChanged(idx)
                        }
                    }
                }
            }
        }
    }
}
