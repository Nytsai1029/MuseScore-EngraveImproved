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
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import Muse.Audio 1.0
import MuseScore.Playback 1.0

import "internal"

ColumnLayout {
    id: root

    property NavigationSection navigationSection: null
    property int contentNavigationPanelOrderStart: 1

    property alias contextMenuModel: menuModel
    property Component toolbarComponent: MixerPanelToolbar {
        navigation.section: root.navigationSection
        navigation.order: root.contentNavigationPanelOrderStart
    }

    readonly property bool atelierStyle: ui.theme.skin === "atelier"

    signal resizeRequested(var newWidth, var newHeight)

    spacing: 0

    function resizePanelToContentHeight() {
        if (contentLoader.item && implicitHeight > 0) {
            if (root.atelierStyle || contentLoader.item.isContentCompleted) {
                root.resizeRequested(width, implicitHeight)
            }
        }
    }

    onImplicitHeightChanged: {
        root.resizePanelToContentHeight()
    }

    QtObject {
        id: prv

        property var currentNavigateControlIndex: undefined
        property bool isPanelActivated: false

        readonly property real headerWidth: 98
        readonly property real channelItemWidth: 108

        function setNavigateControlIndex(index) {
            if (!Boolean(prv.currentNavigateControlIndex) ||
                    index.row !== prv.currentNavigateControlIndex.row ||
                    index.column !== prv.currentNavigateControlIndex.column) {
                prv.isPanelActivated = false
            }

            prv.currentNavigateControlIndex = index
        }
    }

    function scrollToFocusedItem(focusedIndex) {
        if (contentLoader.item && contentLoader.item.scrollToFocusedItem) {
            contentLoader.item.scrollToFocusedItem(focusedIndex)
        }
    }

    MixerPanelModel {
        id: panelModel

        navigationSection: root.navigationSection
        navigationOrderStart: root.contentNavigationPanelOrderStart + 1 // +1 for toolbar / header

        Component.onCompleted: {
            panelModel.load()
        }

        onModelReset: {
            Qt.callLater(setupConnections)
        }

        function setupConnections() {
            for (let i = 0; i < panelModel.rowCount(); i++) {
                let item = panelModel.get(i)
                item.channelItem.panel.navigationEvent.connect(function(event) {
                    if (event.type === NavigationEvent.AboutActive) {
                        if (Boolean(prv.currentNavigateControlIndex)) {
                            event.setData("controlIndex", [prv.currentNavigateControlIndex.row, prv.currentNavigateControlIndex.column])
                            event.setData("controlOptional", true)
                        }

                        prv.isPanelActivated = true
                        root.scrollToFocusedItem(i)
                    }
                })
            }
        }
    }

    MixerPanelContextMenuModel {
        id: menuModel

        Component.onCompleted: {
            menuModel.load()
        }
    }

    Loader {
        id: contentLoader

        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredHeight: item ? item.implicitHeight : 0

        sourceComponent: root.atelierStyle ? atelierConsoleComponent : legacyConsoleComponent

        onItemChanged: {
            Qt.callLater(root.resizePanelToContentHeight)
        }
    }

    // ---------- Atelier Liquid Glass Studio Console (Zero Canvas, Docked Master) ----------

    Component {
        id: atelierConsoleComponent

        AtelierMixerConsole {
            mixerPanelModel: panelModel
            contextMenuModel: menuModel
            navigationSection: root.navigationSection
            navigationOrderStart: root.contentNavigationPanelOrderStart
            needReadChannelName: prv.isPanelActivated

            onNavigateControlIndexChanged: function(index) {
                prv.setNavigateControlIndex(index)
            }
        }
    }

    // ---------- Legacy Default / Dorico Mixer Table (100% Untouched Parity) ----------

    Component {
        id: legacyConsoleComponent

        ColumnLayout {
            id: legacyRoot

            readonly property alias isContentCompleted: contentColumn.completed

            spacing: 0

            function scrollToFocusedItem(focusedIndex) {
                let targetScrollPosition = (focusedIndex) * (prv.channelItemWidth + 1) // + 1 for separators
                let maxContentX = flickable.contentWidth - flickable.width

                if (targetScrollPosition + prv.channelItemWidth > flickable.contentX + flickable.width) {
                    flickable.contentX = Math.min(targetScrollPosition + prv.channelItemWidth - flickable.width, maxContentX)
                } else if (targetScrollPosition < flickable.contentX) {
                    flickable.contentX = Math.max(targetScrollPosition - prv.channelItemWidth, 0)
                }
            }

            StyledFlickable {
                id: flickable

                Layout.fillWidth: true
                Layout.fillHeight: true

                contentWidth: contentColumn.width + 1 // for trailing separator
                contentHeight: Math.max(contentColumn.height, height)

                implicitHeight: contentColumn.height

                interactive: height < contentHeight || width < contentWidth

                ScrollBar.horizontal: horizontalScrollBar
                ScrollBar.vertical: StyledScrollBar { policy: ScrollBar.AlwaysOn }

                property bool completed: false

                function positionViewAtEnd() {
                    if (!flickable.completed) {
                        return
                    }

                    if (flickable.contentY === flickable.contentHeight) {
                        return
                    }

                    flickable.contentY = flickable.contentHeight - flickable.height
                }

                onContentHeightChanged: {
                    flickable.positionViewAtEnd()
                }

                Component.onCompleted: {
                    flickable.completed = true
                }

                Row {
                    id: separators

                    anchors.fill: parent
                    anchors.leftMargin: menuModel.labelsSectionVisible ? prv.headerWidth : prv.channelItemWidth

                    spacing: prv.channelItemWidth

                    Repeater {
                        model: menuModel.labelsSectionVisible ? panelModel.count + 1 : panelModel.count

                        SeparatorLine { orientation: Qt.Vertical }
                    }
                }

                Column {
                    id: contentColumn

                    anchors.bottom: parent.bottom
                    width: childrenRect.width
                    spacing: 0

                    property bool completed: false

                    Component.onCompleted: {
                        contentColumn.completed = true
                    }

                    MixerSoundSection {
                        id: soundSection

                        visible: menuModel.soundSectionVisible
                        headerVisible: menuModel.labelsSectionVisible
                        headerWidth: prv.headerWidth
                        channelItemWidth: prv.channelItemWidth
                        spacingAbove: 8

                        model: panelModel

                        navigationRowStart: 1
                        needReadChannelName: prv.isPanelActivated

                        onNavigateControlIndexChanged: function(index) {
                            prv.setNavigateControlIndex(index)
                        }
                    }

                    MixerFxSection {
                        id: fxSection

                        visible: menuModel.audioFxSectionVisible
                        headerVisible: menuModel.labelsSectionVisible
                        headerWidth: prv.headerWidth
                        channelItemWidth: prv.channelItemWidth

                        model: panelModel

                        navigationRowStart: 100
                        needReadChannelName: prv.isPanelActivated

                        onNavigateControlIndexChanged: function(index) {
                            prv.setNavigateControlIndex(index)
                        }
                    }

                    MixerAuxSendsSection {
                        id: auxSendsSection

                        visible: menuModel.auxSendsSectionVisible
                        headerVisible: menuModel.labelsSectionVisible
                        headerWidth: prv.headerWidth
                        channelItemWidth: prv.channelItemWidth

                        model: panelModel

                        navigationRowStart: 200
                        needReadChannelName: prv.isPanelActivated

                        onNavigateControlIndexChanged: function(index) {
                            prv.setNavigateControlIndex(index)
                        }
                    }

                    MixerBalanceSection {
                        id: balanceSection

                        visible: menuModel.balanceSectionVisible
                        headerVisible: menuModel.labelsSectionVisible
                        headerWidth: prv.headerWidth
                        channelItemWidth: prv.channelItemWidth

                        model: panelModel

                        navigationRowStart: 300
                        needReadChannelName: prv.isPanelActivated

                        onNavigateControlIndexChanged: function(index) {
                            prv.setNavigateControlIndex(index)
                        }
                    }

                    MixerVolumeSection {
                        id: volumeSection

                        visible: menuModel.volumeSectionVisible
                        headerVisible: menuModel.labelsSectionVisible
                        headerWidth: prv.headerWidth
                        channelItemWidth: prv.channelItemWidth

                        model: panelModel

                        navigationRowStart: 400
                        needReadChannelName: prv.isPanelActivated

                        onNavigateControlIndexChanged: function(index) {
                            prv.setNavigateControlIndex(index)
                        }
                    }

                    MixerFaderSection {
                        id: faderSection

                        visible: menuModel.faderSectionVisible
                        headerVisible: menuModel.labelsSectionVisible
                        headerWidth: prv.headerWidth
                        channelItemWidth: prv.channelItemWidth
                        spacingAbove: -3
                        spacingBelow: -2

                        model: panelModel

                        navigationRowStart: 500
                        needReadChannelName: prv.isPanelActivated

                        onNavigateControlIndexChanged: function(index) {
                            prv.setNavigateControlIndex(index)
                        }
                    }

                    MixerMuteAndSoloSection {
                        id: muteAndSoloSection

                        visible: menuModel.muteAndSoloSectionVisible
                        headerVisible: menuModel.labelsSectionVisible
                        headerWidth: prv.headerWidth
                        channelItemWidth: prv.channelItemWidth

                        model: panelModel

                        navigationRowStart: 600
                        needReadChannelName: prv.isPanelActivated

                        onNavigateControlIndexChanged: function(index) {
                            prv.setNavigateControlIndex(index)
                        }
                    }

                    MixerTitleSection {
                        id: titleSection

                        visible: menuModel.titleSectionVisible
                        headerVisible: menuModel.labelsSectionVisible
                        headerWidth: prv.headerWidth
                        channelItemWidth: prv.channelItemWidth
                        spacingAbove: 2
                        spacingBelow: 0

                        model: panelModel

                        navigationRowStart: 700
                        needReadChannelName: prv.isPanelActivated

                        onNavigateControlIndexChanged: function(index) {
                            prv.setNavigateControlIndex(index)
                        }
                    }
                }
            }

            Column {
                spacing: 0
                Layout.fillWidth: true
                visible: horizontalScrollBar.isScrollbarNeeded

                SeparatorLine {
                    color: ui.theme.strokeColor
                }

                StyledScrollBar {
                    id: horizontalScrollBar
                    width: parent.width
                    policy: ScrollBar.AlwaysOn
                }
            }

            onHeightChanged: {
                flickable.positionViewAtEnd()
            }
        }
    }
}
