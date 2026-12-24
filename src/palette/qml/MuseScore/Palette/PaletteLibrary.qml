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
import QtQuick.Layouts

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Palette 1.0
import MuseScore.Atelier 1.0

import "internal"

//! NOTE: the palettes as a library (the Atelier skin): a rail with a button for each palette,
//! and beside it the name of the chosen palette, the search field and its cells
Item {
    id: root

    property NavigationSection navigationSection: null
    property int navigationOrderStart: 1

    readonly property PaletteProvider paletteProvider: paletteRootModel.paletteProvider
    readonly property var paletteModel: paletteTree.paletteModel

    //! NOTE: the row of the palette which is shown
    property int currentRow: -1

    readonly property bool isSearching: Boolean(searchField.searchText)

    readonly property string currentTitle: {
        if (root.isSearching) {
            return qsTrc("palette", "Search results")
        }

        return root.currentRow >= 0 && Boolean(root.paletteModel) ? paletteTree.paletteName(root.currentRow) : ""
    }

    signal searchRequested()

    function applyCurrentPaletteElement() {
        paletteTree.applyCurrentElement()
    }

    function paletteIndex(row) {
        return root.paletteModel.index(row, 0)
    }

    function isExpanded(row) {
        return Boolean(root.paletteModel.data(paletteIndex(row), PaletteTreeModel.PaletteExpandedRole))
    }

    //! NOTE: exactly one palette is shown
    function selectPalette(row) {
        if (!Boolean(root.paletteModel) || row < 0 || row >= root.paletteModel.rowCount()) {
            return
        }

        for (var idx = 0; idx < root.paletteModel.rowCount(); idx++) {
            if (idx !== row && isExpanded(idx)) {
                root.paletteModel.setData(paletteIndex(idx), false, PaletteTreeModel.PaletteExpandedRole)
            }
        }

        if (!isExpanded(row)) {
            root.paletteModel.setData(paletteIndex(row), true, PaletteTreeModel.PaletteExpandedRole)
        }

        root.currentRow = row
        paletteTree.currentIndex = row
        paletteTree.positionViewAtBeginning()
    }

    function selectPaletteByName(name) {
        if (Boolean(root.paletteModel)) {
            selectPalette(paletteTree.rowOfPalette(name))
        }
    }

    function syncCurrentRow() {
        if (!Boolean(root.paletteModel) || root.isSearching) {
            return
        }

        var count = root.paletteModel.rowCount()
        if (count === 0) {
            root.currentRow = -1
            return
        }

        var row = -1
        for (var idx = 0; idx < count; idx++) {
            if (isExpanded(idx)) {
                row = idx
                break
            }
        }

        selectPalette(row >= 0 ? row : Math.min(Math.max(root.currentRow, 0), count - 1))
    }

    Component.onCompleted: {
        Qt.callLater(root.syncCurrentRow)
    }

    Connections {
        target: root.paletteModel

        function onRowsInserted() { Qt.callLater(root.syncCurrentRow) }
        function onRowsRemoved() { Qt.callLater(root.syncCurrentRow) }
        function onModelReset() { Qt.callLater(root.syncCurrentRow) }
    }

    PaletteRootModel {
        id: paletteRootModel

        onPaletteSearchRequested: {
            root.searchRequested()
            searchField.forceActiveFocus()
        }

        onApplyCurrentPaletteElementRequested: {
            root.applyCurrentPaletteElement()
        }
    }

    // ---------- unified top search bar ----------

    Item {
        id: topSearchBar

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: 46

        SearchField {
            id: searchField

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            anchors.leftMargin: 10
            anchors.rightMargin: 10

            height: 30

            hint: qsTrc("palette", "Search symbols")

            background.color: AtStyle.field
            background.radius: height / 2
            background.border.color: AtStyle.dividerHairline

            navigation.name: "SearchSymbols"
            navigation.panel: headerNavPanel
            navigation.order: 1

            Keys.onEscapePressed: {
                searchField.clear()
            }

            onAccepted: {
                root.applyCurrentPaletteElement()
            }
        }

        Rectangle {
            anchors.left: parent.left
            anchors.leftMargin: 1
            anchors.right: parent.right
            anchors.rightMargin: 1
            id: searchDivider

            anchors.bottom: parent.bottom
            height: 1
            readonly property color lineColor: AtStyle.dividerHairline
            readonly property color endColor: AtStyle.glassBoldness > 0 && !AtStyle.highContrastEffective
                                              ? "transparent" : lineColor
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: searchDivider.endColor }
                GradientStop { position: 0.25; color: searchDivider.lineColor }
                GradientStop { position: 0.75; color: searchDivider.lineColor }
                GradientStop { position: 1.0; color: searchDivider.endColor }
            }
        }
    }

    // ---------- icon-only category rail (hover tooltips) ----------

    Rectangle {
        id: rail

        anchors.left: parent.left
        anchors.leftMargin: 1
        anchors.top: topSearchBar.bottom
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 1
        width: 51

        topLeftRadius: 0
        topRightRadius: 0
        bottomRightRadius: 0
        bottomLeftRadius: Math.max(0, AtStyle.paneRadius - 1)
        color: AtStyle.railTint

        NavigationPanel {
            id: railNavPanel
            name: "PaletteLibraryRail"
            section: root.navigationSection
            order: root.navigationOrderStart
            direction: NavigationPanel.Vertical
            enabled: root.enabled && root.visible
            accessible.name: qsTrc("palette", "Palettes")
        }

        function firstCellIcon(row) {
            if (!Boolean(root.paletteModel)) {
                return undefined
            }

            var index = root.paletteIndex(row)
            if (root.paletteModel.rowCount(index) === 0) {
                return undefined
            }

            return root.paletteModel.data(root.paletteModel.index(0, 0, index), Qt.DecorationRole)
        }

        StyledListView {
            id: railView

            anchors.top: parent.top
            anchors.topMargin: 6
            anchors.bottom: addPalettesDivider.top
            anchors.bottomMargin: 4
            width: parent.width - 1

            clip: true
            spacing: 2
            scrollBarThickness: 4
            scrollBarPolicy: ScrollBar.AsNeeded

            model: paletteProvider ? paletteProvider.mainPaletteModel : null

            delegate: FlatButton {
                id: railButton

                readonly property bool checked: !root.isSearching && model.index === root.currentRow
                //! NOTE: the palettes without their own icon are represented by their first cell
                readonly property bool hasIcon: Boolean(model.paletteIcon) && model.paletteIcon !== IconCode.NONE
                readonly property int fontRevision: Boolean(root.paletteProvider) ? root.paletteProvider.musicFontRevision : 0
                readonly property var cellIcon: hasIcon ? undefined : (fontRevision >= 0 ? rail.firstCellIcon(model.index) : undefined)
                readonly property size cellSize: model.gridSize

                x: 5
                width: Math.max(0, ListView.view.width - 11)
                height: 34

                transparent: true
                isClickOnKeyNavTriggered: true

                toolTipTitle: model.display

                navigation.name: model.display
                navigation.panel: railNavPanel
                navigation.row: model.index
                navigation.accessible.name: model.display

                AtSpring {
                    id: railPressSpring
                    target: (railButton.mouseArea.pressed && !AtStyle.reduceMotion) ? 1.065 : 1.0
                    preset: railButton.mouseArea.pressed ? AtStyle.springPress : AtStyle.springBouncy
                }

                backgroundItem: Rectangle {
                    radius: AtStyle.concentric(AtStyle.paneRadius, 5)
                    scale: railPressSpring.value

                    color: {
                        if (railButton.checked) {
                            return AtStyle.soft
                        }

                        if (railButton.mouseArea.pressed) {
                            return AtStyle.controlPressed
                        }

                        return railButton.mouseArea.containsMouse ? AtStyle.controlHover : "transparent"
                    }

                    border.width: AtStyle.highContrastEffective && (railButton.checked || railButton.mouseArea.containsMouse) ? 1 : 0
                    border.color: railButton.checked ? AtStyle.accent : AtStyle.text

                    Behavior on color {
                        enabled: !AtStyle.reduceMotion
                        ColorAnimation { duration: AtStyle.motionFast }
                    }

                    NavigationFocusBorder {
                        navigationCtrl: railButton.navigation
                        border.color: AtStyle.focusRing
                    }
                }

                contentItem: Item {
                    implicitWidth: 0
                    implicitHeight: 0
                }

                Item {
                    id: iconSlot

                    anchors.centerIn: parent
                    width: 28
                    height: 20
                    clip: true
                    scale: railPressSpring.value

                    StyledIconLabel {
                        anchors.centerIn: parent
                        visible: railButton.hasIcon
                        iconCode: railButton.hasIcon ? model.paletteIcon : IconCode.NONE
                        font.pixelSize: 16
                        scale: implicitWidth > iconSlot.width && implicitWidth > 0
                               ? iconSlot.width / implicitWidth
                               : 1.0
                        color: railButton.checked ? AtStyle.ink : AtStyle.text2
                    }

                    IconView {
                        anchors.centerIn: parent
                        visible: !railButton.hasIcon && Boolean(railButton.cellIcon)

                        //! NOTE: the cell is painted in its own size, and then it is scaled down to fit the slot
                        width: railButton.cellSize.width
                        height: railButton.cellSize.height
                        scale: Math.min(1, (iconSlot.width - 2) / Math.max(width, 1), iconSlot.height / Math.max(height, 1))

                        icon: railButton.cellIcon
                    }

                    Rectangle {
                        anchors.centerIn: parent
                        visible: !railButton.hasIcon && !Boolean(railButton.cellIcon)

                        width: 18
                        height: 18
                        radius: 5
                        color: railButton.checked
                               ? Utils.colorWithAlpha(AtStyle.accent, AtStyle.dark ? 0.24 : 0.16)
                               : AtStyle.controlNormal

                        StyledTextLabel {
                            anchors.centerIn: parent
                            font: AtStyle.font(11, Font.DemiBold)
                            color: railButton.checked ? AtStyle.ink : AtStyle.text2
                            text: model.display.charAt(0)
                        }
                    }
                }

                onClicked: {
                    if (root.isSearching) {
                        //! NOTE: while searching, the rail shows only the palettes with found cells,
                        //! so the rows are not the rows of the whole list
                        var name = model.display
                        searchField.clear()
                        Qt.callLater(root.selectPaletteByName, name)
                        return
                    }

                    root.selectPalette(model.index)
                }
            }
        }

        //! NOTE: subtle top/bottom scroll-edge fade cues so users see more categories exist
        Rectangle {
            anchors.top: railView.top
            anchors.left: railView.left
            anchors.right: railView.right
            height: 14
            z: 2
            enabled: false
            visible: !railView.atYBeginning && railView.contentHeight > railView.height

            gradient: Gradient {
                GradientStop {
                    position: 0.0
                    color: AtStyle.dark ? Qt.rgba(22 / 255, 24 / 255, 29 / 255, 0.72)
                                        : Qt.rgba(242 / 255, 244 / 255, 249 / 255, 0.78)
                }
                GradientStop { position: 1.0; color: "transparent" }
            }
        }

        Rectangle {
            anchors.bottom: railView.bottom
            anchors.left: railView.left
            anchors.right: railView.right
            height: 14
            z: 2
            enabled: false
            visible: !railView.atYEnd && railView.contentHeight > railView.height

            gradient: Gradient {
                GradientStop { position: 0.0; color: "transparent" }
                GradientStop {
                    position: 1.0
                    color: AtStyle.dark ? Qt.rgba(22 / 255, 24 / 255, 29 / 255, 0.72)
                                        : Qt.rgba(242 / 255, 244 / 255, 249 / 255, 0.78)
                }
            }
        }

        Rectangle {
            id: addPalettesDivider

            anchors.bottom: addPalettesButton.top
            anchors.bottomMargin: 5
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 5
            anchors.rightMargin: 7
            height: 1
            readonly property color lineColor: AtStyle.dividerHairline
            readonly property color endColor: AtStyle.glassBoldness > 0 && !AtStyle.highContrastEffective
                                              ? "transparent" : lineColor
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: addPalettesDivider.endColor }
                GradientStop { position: 0.25; color: addPalettesDivider.lineColor }
                GradientStop { position: 0.75; color: addPalettesDivider.lineColor }
                GradientStop { position: 1.0; color: addPalettesDivider.endColor }
            }
        }

        FlatButton {
            id: addPalettesButton

            anchors.bottom: parent.bottom
            anchors.bottomMargin: 5
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 5
            anchors.rightMargin: 7

            height: 32
            transparent: true
            isClickOnKeyNavTriggered: true

            toolTipTitle: qsTrc("palette", "Add palettes")

            navigation.name: "AddPalettes"
            navigation.panel: railNavPanel
            navigation.row: 100000
            navigation.accessible.name: qsTrc("palette", "Add palettes")

            backgroundItem: Rectangle {
                radius: 10
                color: {
                    if (addPalettesButton.mouseArea.pressed) {
                        return AtStyle.controlPressed
                    }
                    return addPalettesButton.mouseArea.containsMouse ? AtStyle.controlHover : "transparent"
                }

                border.width: AtStyle.highContrastEffective && addPalettesButton.mouseArea.containsMouse ? 1 : 0
                border.color: AtStyle.text

                Behavior on color {
                    enabled: !AtStyle.reduceMotion
                    ColorAnimation { duration: AtStyle.motionFast }
                }

                NavigationFocusBorder {
                    navigationCtrl: addPalettesButton.navigation
                    border.color: AtStyle.focusRing
                }
            }

            contentItem: Item {
                implicitWidth: 0
                implicitHeight: 0
            }

            AtIcon {
                anchors.centerIn: parent
                size: 14
                name: "plus"
                color: addPalettesButton.mouseArea.containsMouse ? AtStyle.ink : AtStyle.text2
            }

            onClicked: {
                popups.toggle(addPalettesPopup, paletteProvider.availableExtraPalettesModel())
            }
        }

        Rectangle {
            id: railDivider

            anchors.right: parent.right
            width: 1
            height: parent.height
            readonly property color lineColor: AtStyle.dividerHairline
            readonly property color endColor: AtStyle.glassBoldness > 0 && !AtStyle.highContrastEffective
                                              ? "transparent" : lineColor
            gradient: Gradient {
                orientation: Gradient.Vertical
                GradientStop { position: 0.0; color: railDivider.endColor }
                GradientStop { position: 0.25; color: railDivider.lineColor }
                GradientStop { position: 0.75; color: railDivider.lineColor }
                GradientStop { position: 1.0; color: railDivider.endColor }
            }
        }
    }

    QtObject {
        id: popups

        property var opened: null

        function toggle(popup, model) {
            var wasThis = opened === popup && popup.isOpened

            if (Boolean(opened) && opened.isOpened) {
                opened.close()
            }

            opened = null

            if (wasThis) {
                return
            }

            if (Boolean(model)) {
                popup.model = model
            }

            opened = popup
            popup.open()
        }
    }

    AddPalettesPopup {
        id: addPalettesPopup

        paletteProvider: root.paletteProvider

        popupAvailableWidth: panel.width
        maxHeight: panel.height - header.height
        anchorItem: panel

        onAddCustomPaletteRequested: {
            popups.toggle(createCustomPalettePopup)
        }
    }

    CreateCustomPalettePopup {
        id: createCustomPalettePopup

        popupAvailableWidth: panel.width
        anchorItem: panel

        onAddCustomPaletteRequested: function(paletteName) {
            paletteTree.insertCustomPalette(0, paletteName)
            Qt.callLater(root.selectPalette, 0)
        }
    }

    // ---------- the chosen palette ----------

    Item {
        id: panel

        anchors.left: rail.right
        anchors.right: parent.right
        anchors.top: topSearchBar.bottom
        anchors.bottom: parent.bottom

        NavigationPanel {
            id: headerNavPanel
            name: "PaletteLibraryHeader"
            section: root.navigationSection
            order: root.navigationOrderStart + 1
            direction: NavigationPanel.Horizontal
            enabled: root.enabled && root.visible
        }

        AtPaneHeader {
            id: header

            width: parent.width

            title: root.currentTitle
            leftPadding: 12
            rightPadding: 8
            scrolled: paletteTree.contentY > 2

            AtToolButton {
                id: optionsButton

                width: 26
                height: 26

                shape: "dots"
                visible: !root.isSearching && root.currentRow >= 0
                checked: optionsMenu.isMenuOpened
                checkedStyle: "soft"

                toolTipTitle: qsTrc("palette", "Palette options")

                navigation.name: "PaletteOptions"
                navigation.panel: headerNavPanel
                navigation.order: 2

                readonly property bool isCustom: root.currentRow >= 0 && Boolean(root.paletteModel)
                                                 && Boolean(root.paletteModel.data(root.paletteIndex(root.currentRow),
                                                                                   PaletteTreeModel.CustomRole))

                readonly property bool isEditingEnabled: root.currentRow >= 0 && Boolean(root.paletteModel)
                                                         && Boolean(root.paletteModel.data(root.paletteIndex(root.currentRow),
                                                                                           PaletteTreeModel.EditableRole))

                onClicked: {
                    optionsMenu.toggleOpened([
                        { id: "hide", title: isCustom ? qsTrc("palette", "Hide/Delete palette") : qsTrc("palette", "Hide palette") },
                        { id: "new", title: qsTrc("palette", "Insert new palette") },
                        { id: "", title: "" },
                        { id: "edit", title: qsTrc("palette", "Enable editing"), checkable: true, checked: isEditingEnabled },
                        { id: "", title: "" },
                        { id: "reset", title: qsTrc("palette", "Reset palette") },
                        { id: "save", title: qsTrc("palette", "Save palette…") },
                        { id: "load", title: qsTrc("palette", "Load palette…") },
                        { id: "", title: "" },
                        { id: "properties", title: qsTrc("palette", "Palette properties…") }
                    ])
                }

                StyledMenuLoader {
                    id: optionsMenu

                    onHandleMenuItem: function(itemId) {
                        var row = root.currentRow
                        var index = root.paletteIndex(row)

                        switch (itemId) {
                        case "hide": paletteTree.hidePaletteAtRow(row); break
                        case "new":
                            paletteTree.insertCustomPalette(row, qsTrc("palette", "Untitled palette"))
                            Qt.callLater(root.selectPalette, row)
                            break
                        case "edit":
                            root.paletteModel.setData(index, !optionsButton.isEditingEnabled, PaletteTreeModel.EditableRole)
                            break
                        case "reset": root.paletteProvider.resetPalette(index); break
                        case "save": root.paletteProvider.savePalette(index); break
                        case "load": root.paletteProvider.loadPalette(index); break
                        case "properties": Qt.callLater(paletteTree.paletteController.editPaletteProperties, index); break
                        }
                    }
                }
            }
        }

        StyledTextLabel {
            anchors.top: header.bottom
            anchors.topMargin: 16
            anchors.left: parent.left
            anchors.leftMargin: 12
            anchors.right: parent.right
            anchors.rightMargin: 12

            horizontalAlignment: Text.AlignLeft
            wrapMode: Text.WordWrap
            color: AtStyle.text2

            visible: root.isSearching && !paletteTree.isResultFound
            text: qsTrc("global", "No results found")
        }

        PaletteTree {
            id: paletteTree

            anchors.top: header.bottom
            anchors.topMargin: 4
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.leftMargin: 8
            anchors.right: parent.right
            anchors.rightMargin: 8

            clip: true
            paletteProvider: root.paletteProvider

            navigation.section: root.navigationSection
            navigation.order: root.navigationOrderStart + 2

            toolboxMode: true
            libraryMode: true
            libraryTileColor: AtStyle.cell

            filter: searchField.searchText
            searchOpened: root.isSearching
            enableAnimations: false

            onSearchOpenedChanged: {
                if (!searchOpened) {
                    Qt.callLater(root.syncCurrentRow)
                }
            }
        }
    }
}
