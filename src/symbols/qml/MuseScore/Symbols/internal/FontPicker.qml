/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited and others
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
import QtQuick.Controls

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0

//! NOTE: the fonts for text, each written in itself. The one of the score comes first
Rectangle {
    id: root

    property var fonts: []
    property string currentFont: ""

    property NavigationSection navigationSection: null
    property int navigationOrder: 0

    signal chosen(string font)
    signal closeRequested()

    readonly property var found: {
        var words = searchField.searchText.toLowerCase()
        if (!words) {
            return [""].concat(root.fonts)
        }
        var matching = root.fonts.filter(font => font.toLowerCase().includes(words))
        var isFirst = font => font.toLowerCase().startsWith(words)
        return matching.filter(isFirst).concat(matching.filter(font => !isFirst(font)))
    }

    function open() {
        searchField.clear()
        root.visible = true
        list.positionViewAtIndex(Math.max(0, root.found.indexOf(root.currentFont)), ListView.Center)
        Qt.callLater(searchField.navigation.requestActive)
    }

    width: 280
    height: 420
    radius: AtStyle.popoverRadius

    visible: false

    color: AtStyle.dark ? "#26282F" : "#FFFFFF"
    border.width: 1
    border.color: AtStyle.popoverHairline

    StyledRectangularShadow {
        anchors.fill: parent
        z: -1
        visible: ui.isEffectsAllowed && GraphicsInfo.api !== GraphicsInfo.Software && !AtStyle.highContrastEffective
        radius: root.radius
        blur: 22
        offset.y: 5
        color: Qt.rgba(0, 0, 0, AtStyle.dark ? 0.45 : 0.16)
    }

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
        onWheel: function(wheel) { wheel.accepted = true }
    }

    NavigationPanel {
        id: headerPanel
        name: "FontPickerHeader"
        section: root.navigationSection
        order: root.navigationOrder
        enabled: root.visible
        direction: NavigationPanel.Horizontal
    }

    NavigationPanel {
        id: fontsPanel
        name: "FontPicker"
        section: root.navigationSection
        order: root.navigationOrder + 1
        enabled: root.visible
        direction: NavigationPanel.Vertical
        accessible.name: qsTrc("symbols", "Font")
    }

    SearchField {
        id: searchField

        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 12
        height: 30

        navigation.name: "SearchFonts"
        navigation.panel: headerPanel
        navigation.order: 1

        onEscaped: root.closeRequested()
        onAccepted: {
            if (root.found.length > 0) {
                root.chosen(root.found[0])
            }
        }
    }

    ListView {
        id: list

        anchors.top: searchField.bottom
        anchors.topMargin: 10
        anchors.left: parent.left
        anchors.leftMargin: 8
        anchors.right: parent.right
        anchors.rightMargin: 6
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 8

        clip: true
        boundsBehavior: Flickable.StopAtBounds
        model: root.found

        ScrollBar.vertical: StyledScrollBar { policy: ScrollBar.AsNeeded }

        delegate: ListItemBlank {
            width: list.width - 8
            height: 32
            radius: 8
            isSelected: modelData === root.currentFont

            navigation.name: Boolean(modelData) ? modelData : "ScoreFont"
            navigation.panel: fontsPanel
            navigation.row: model.index
            navigation.accessible.name: nameLabel.text
            navigation.onActiveChanged: {
                if (navigation.active) {
                    list.positionViewAtIndex(model.index, ListView.Contain)
                }
            }

            onClicked: root.chosen(modelData)

            StyledTextLabel {
                id: nameLabel

                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                horizontalAlignment: Text.AlignLeft
                text: Boolean(modelData) ? modelData : qsTrc("symbols", "As in the score")
                font: {
                    var font = AtStyle.font(14)
                    if (Boolean(modelData)) {
                        font.family = modelData
                    }
                    return font
                }
                color: AtStyle.text
            }
        }
    }

    StyledTextLabel {
        anchors.centerIn: list
        visible: root.found.length === 0
        text: qsTrc("global", "No results found")
        color: AtStyle.text2
    }
}
