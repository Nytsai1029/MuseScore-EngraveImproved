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
import QtQuick
import QtQuick.Controls

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0
import MuseScore.Symbols 1.0

//! NOTE: the glyphs of the music font, to choose one
Rectangle {
    id: root

    property NavigationSection navigationSection: null
    property int navigationOrder: 0

    signal chosen(string glyph)
    signal closeRequested()

    function open() {
        root.visible = true
        Qt.callLater(searchField.navigation.requestActive)
    }

    width: 372
    height: 420
    radius: AtStyle.popoverRadius

    visible: false

    color: AtStyle.dark ? "#26282F" : "#FFFFFF"
    border.width: 1
    border.color: AtStyle.popoverHairline

    GlyphPickerModel {
        id: glyphsModel

        searchText: searchField.searchText

        Component.onCompleted: load()
    }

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
        name: "GlyphPickerHeader"
        section: root.navigationSection
        order: root.navigationOrder
        enabled: root.visible
        direction: NavigationPanel.Horizontal
    }

    NavigationPanel {
        id: glyphsPanel
        name: "GlyphPicker"
        section: root.navigationSection
        order: root.navigationOrder + 1
        enabled: root.visible
        direction: NavigationPanel.Both
        accessible.name: qsTrc("symbols", "Glyph of the music font")
    }

    SearchField {
        id: searchField

        anchors.top: parent.top
        anchors.topMargin: 12
        anchors.left: parent.left
        anchors.leftMargin: 12
        anchors.right: scopeSwitch.left
        anchors.rightMargin: 10
        height: 30

        navigation.name: "SearchGlyphs"
        navigation.panel: headerPanel
        navigation.order: 1

        onEscaped: root.closeRequested()
        onAccepted: {
            if (glyphsModel.count > 0) {
                glyphsView.choose(0)
            }
        }
    }

    AtSegmented {
        id: scopeSwitch

        anchors.verticalCenter: searchField.verticalCenter
        anchors.right: parent.right
        anchors.rightMargin: 12

        segmentWidth: 0
        fontSize: 12
        pill: true
        enabled: !searchField.hasText
        opacity: enabled ? 1.0 : ui.theme.itemOpacityDisabled

        model: [
            { title: qsTrc("symbols", "Common"), value: false },
            { title: qsTrc("symbols", "All"), value: true }
        ]
        currentValue: glyphsModel.showsAll

        navigationPanel: headerPanel
        navigationOrderStart: 2

        onActivated: function(value) {
            glyphsModel.showsAll = value
        }
    }

    GridView {
        id: glyphsView

        readonly property int columns: 6

        function choose(row) {
            root.chosen(glyphsModel.data(glyphsModel.index(row, 0), Qt.UserRole + 2))
        }

        anchors.top: searchField.bottom
        anchors.topMargin: 10
        anchors.left: parent.left
        anchors.leftMargin: 10
        anchors.right: parent.right
        anchors.rightMargin: 6
        anchors.bottom: nameLabel.top
        anchors.bottomMargin: 6

        clip: true
        boundsBehavior: Flickable.StopAtBounds
        cellWidth: Math.floor((width - 6) / columns)
        cellHeight: 54

        model: glyphsModel

        ScrollBar.vertical: StyledScrollBar { policy: ScrollBar.AsNeeded }

        delegate: Item {
            width: glyphsView.cellWidth
            height: glyphsView.cellHeight

            ListItemBlank {
                id: tile

                anchors.fill: parent
                anchors.margins: 2
                radius: 10
                normalColor: AtStyle.cell

                navigation.name: model.glyph
                navigation.panel: glyphsPanel
                navigation.row: Math.floor(model.index / glyphsView.columns)
                navigation.column: model.index % glyphsView.columns
                navigation.accessible.name: model.name

                navigation.onActiveChanged: {
                    if (navigation.active) {
                        nameLabel.text = model.name
                        glyphsView.positionViewAtIndex(model.index, GridView.Contain)
                    }
                }

                onHovered: function(isHovered) {
                    if (isHovered) {
                        nameLabel.text = model.name
                    }
                }

                onClicked: root.chosen(model.glyph)

                SymbolView {
                    anchors.fill: parent
                    anchors.margins: 7
                    definition: model.definition
                    color: AtStyle.text
                    maxStaffSpace: 9
                }
            }
        }
    }

    StyledTextLabel {
        anchors.centerIn: glyphsView
        visible: glyphsModel.count === 0
        text: qsTrc("global", "No results found")
        color: AtStyle.text2
    }

    StyledTextLabel {
        id: nameLabel

        anchors.bottom: parent.bottom
        anchors.bottomMargin: 10
        anchors.left: parent.left
        anchors.leftMargin: 14
        anchors.right: parent.right
        anchors.rightMargin: 14
        height: 18

        horizontalAlignment: Text.AlignLeft
        font: AtStyle.font(12)
        color: AtStyle.text2
    }
}
