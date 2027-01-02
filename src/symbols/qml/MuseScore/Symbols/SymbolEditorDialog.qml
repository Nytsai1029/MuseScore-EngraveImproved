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

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0
import MuseScore.Symbols 1.0

import "internal"

//! NOTE: the symbol editor: the layers and the music they are for on the left, the canvas in the middle,
//! and what can be set on the right
StyledDialogView {
    id: root

    //! NOTE: what to edit; empty: a new symbol of this kind (see SymbolEditorModel::load)
    property string symbolId: ""
    property bool isFromScore: false
    property bool isOnlySelected: false
    property int newKind: 0

    title: qsTrc("symbols", "Symbol editor")

    objectName: "SymbolEditorDialog"

    chromeMode: StyledDialogView.Custom
    chromeTitleBarHeight: 48

    contentWidth: 1180
    contentHeight: 740
    resizable: true
    modal: true

    background.color: frame.useNativeSidebarGlass ? "transparent" : AtStyle.homeSurface

    readonly property int kind: editorModel.values["kind"] ?? 0

    //! NOTE: whatever closes the window, a drawing is not lost without a question
    property bool isClosingAllowed: false

    onAboutToClose: function(closeEvent) {
        //! NOTE: what is being typed counts too
        canvas.forceActiveFocus()
        if (!root.isClosingAllowed && editorModel.hasChanges()) {
            closeEvent.accepted = false
            Qt.callLater(editorModel.askToSave)
        }
    }

    function closeNow() {
        root.isClosingAllowed = true
        root.hide()
    }

    function save() {
        //! NOTE: what is being typed counts too
        canvas.forceActiveFocus()
        if (editorModel.save()) {
            root.closeNow()
        }
    }

    onNavigationActivateRequested: {
        nameField.navigation.requestActive()
    }

    Component.onCompleted: {
        editorModel.load(root.symbolId, root.isFromScore, root.newKind, root.isOnlySelected)
        canvas.fit()
        if (!root.symbolId) {
            Qt.callLater(nameField.selectAll)
        }
    }

    SymbolEditorModel {
        id: editorModel

        onTextRequested: Qt.callLater(settings.editText)
        onCloseRequested: root.closeNow()
    }

    //! NOTE: also while the settings have the focus. A text field takes the keys for itself
    Shortcut {
        sequences: [StandardKey.Undo]
        enabled: editorModel.canUndo
        onActivated: editorModel.undo()
    }

    Shortcut {
        sequences: [StandardKey.Redo]
        enabled: editorModel.canRedo
        onActivated: editorModel.redo()
    }

    AtDialogFrame {
        id: frame

        anchors.fill: parent

        dialog: root
        sidebarWidth: 236

        sidebarData: Item {
            anchors.fill: parent
            anchors.margins: 14

            NavigationPanel {
                id: namePanel
                name: "SymbolName"
                section: root.navigationSection
                order: 1
                direction: NavigationPanel.Vertical
            }

            StyledTextLabel {
                id: kindLabel

                anchors.top: parent.top
                anchors.topMargin: 2
                anchors.left: parent.left
                anchors.right: parent.right

                horizontalAlignment: Text.AlignLeft
                text: [qsTrc("symbols", "Symbol"), qsTrc("symbols", "Line"), qsTrc("symbols", "Notehead"),
                       qsTrc("symbols", "Shape")][root.kind]
                font: AtStyle.font(20, Font.DemiBold)
                color: AtStyle.text
            }

            TextInputField {
                id: nameField

                anchors.top: kindLabel.bottom
                anchors.topMargin: 10
                anchors.left: parent.left
                anchors.right: parent.right

                currentText: editorModel.values["name"] ?? ""
                hint: qsTrc("symbols", "Name")

                navigation.name: "SymbolName"
                navigation.panel: namePanel
                navigation.order: 1
                navigation.accessible.name: qsTrc("symbols", "Name")

                onTextEdited: function(newTextValue) {
                    editorModel.setValue("name", newTextValue)
                }
            }

            //! NOTE: the one text or arrow of a line needs no list
            SymbolLayersList {
                id: layersList

                anchors.top: nameField.bottom
                anchors.topMargin: 16
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: previewCard.top
                anchors.bottomMargin: 14

                visible: editorModel.layers.length > (root.kind === 0 || root.kind === 2 ? 0 : 1)
                editor: editorModel
                navigationPanel.section: root.navigationSection
                navigationPanel.order: 2
            }

            ReadyLooks {
                anchors.fill: layersList

                visible: !layersList.visible && editorModel.readyLooks.length > 0
                editor: editorModel
                navigationPanel.section: root.navigationSection
                navigationPanel.order: 2
            }

            //! NOTE: paper, as in the score, whatever the theme is
            Rectangle {
                id: previewCard

                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 132

                radius: AtStyle.controlRadius
                color: "#FFFFFF"
                border.width: 1
                border.color: AtStyle.cardBorder

                SymbolPreview {
                    id: preview

                    anchors.fill: parent
                    anchors.margins: 8

                    definition: editorModel.definition
                }
            }
        }

        Rectangle {
            id: canvasArea

            anchors.left: parent.left
            anchors.right: settingsArea.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            color: AtStyle.cardSurface
            clip: true

            SymbolCanvas {
                id: canvas

                anchors.fill: parent
                bottomInset: frame.footerClearance

                model: editorModel
                backgroundColor: AtStyle.cardSurface
                inkColor: AtStyle.dark ? "#F2F3F7" : "#14161A"
                accentColor: AtStyle.dark ? AtStyle.ink : AtStyle.accent
                guideColor: AtStyle.guide

                NavigationControl {
                    id: canvasNavigation
                    name: "SymbolCanvas"
                    panel: NavigationPanel {
                        name: "SymbolCanvas"
                        section: root.navigationSection
                        order: 4
                        direction: NavigationPanel.Both
                    }
                    accessible.role: MUAccessible.Group
                    accessible.name: qsTrc("symbols", "Drawing")
                    //! NOTE: the canvas has keys of its own
                    onActiveChanged: {
                        if (canvasNavigation.active) {
                            canvas.forceActiveFocus()
                        }
                    }
                }
            }

            NavigationFocusBorder {
                navigationCtrl: canvasNavigation
                drawOutsideParent: false
            }

            SymbolToolStrip {
                id: toolStrip

                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: parent.top
                anchors.topMargin: Math.max(12, frame.titleInset)

                editor: editorModel
                maximumWidth: canvasArea.width - 24
                glyphPickerOpened: glyphPicker.visible

                navigationPanel.section: root.navigationSection
                navigationPanel.order: 3

                onGlyphRequested: glyphPicker.visible ? glyphPicker.visible = false : glyphPicker.openFor("")
            }

            AtSegmented {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: toolStrip.bottom
                anchors.topMargin: 10

                visible: editorModel.parts.length > 0
                pill: true
                segmentWidth: 0
                fontSize: 12
                color: AtStyle.dark ? "#2C2F37" : "#ECEEF3"

                model: editorModel.parts
                currentValue: editorModel.part
                navigationPanel: toolStrip.navigationPanel
                navigationOrderStart: 40
                navigationNamePrefix: "Part"

                onActivated: function(value) {
                    editorModel.part = value
                }
            }

            Row {
                anchors.left: parent.left
                anchors.leftMargin: 14
                anchors.bottom: parent.bottom
                anchors.bottomMargin: frame.footerClearance

                AtToolButton {
                    width: 26
                    height: 26
                    shape: "minus"
                    toolTipTitle: qsTrc("symbols", "Zoom out")
                    navigation.panel: toolStrip.navigationPanel
                    navigation.name: "ZoomOut"
                    navigation.order: 50
                    onClicked: canvas.zoomOut()
                }

                AtToolButton {
                    height: 26
                    text: canvas.zoomPercent + "%"
                    textFont: AtStyle.tabularFont(12)
                    toolTipTitle: qsTrc("symbols", "Show all")
                    navigation.panel: toolStrip.navigationPanel
                    navigation.name: "ZoomFit"
                    navigation.order: 51
                    onClicked: canvas.fit()
                }

                AtToolButton {
                    width: 26
                    height: 26
                    shape: "plus"
                    toolTipTitle: qsTrc("symbols", "Zoom in")
                    navigation.panel: toolStrip.navigationPanel
                    navigation.name: "ZoomIn"
                    navigation.order: 52
                    onClicked: canvas.zoomIn()
                }
            }

            EmptyCanvas {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom
                anchors.bottomMargin: frame.footerClearance + 42

                maximumWidth: canvasArea.width - 24
                visible: editorModel.hasLayers && editorModel.layers.length === 0 && editorModel.tool === 0
                navigationPanel.section: root.navigationSection
                navigationPanel.order: 4

                onChosen: function(what) {
                    if (what === "text") {
                        editorModel.addText()
                    } else if (what === "glyph") {
                        glyphPicker.openFor("")
                    } else if (what === "draw") {
                        editorModel.tool = 7
                    } else {
                        editorModel.importSvg()
                    }
                }
            }

            MouseArea {
                anchors.fill: parent
                visible: glyphPicker.visible || fontPicker.visible
                onPressed: {
                    glyphPicker.visible = false
                    fontPicker.visible = false
                }
            }

            GlyphPicker {
                id: glyphPicker

                //! NOTE: the setting that gets the glyph. Empty: it is put on the canvas
                property string target: ""

                function openFor(name) {
                    fontPicker.visible = false
                    glyphPicker.target = name
                    glyphPicker.open()
                }

                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: toolStrip.bottom
                anchors.topMargin: 8
                height: Math.min(420, canvasArea.height - y - frame.footerClearance)

                navigationSection: root.navigationSection
                navigationOrder: 5

                onChosen: function(glyph) {
                    glyphPicker.visible = false
                    if (Boolean(glyphPicker.target)) {
                        editorModel.setValue(glyphPicker.target, glyph)
                    } else {
                        editorModel.addGlyph(glyph)
                    }
                    canvas.forceActiveFocus()
                }

                onCloseRequested: {
                    glyphPicker.visible = false
                    canvas.forceActiveFocus()
                }
            }

            FontPicker {
                id: fontPicker

                property string target: ""

                anchors.right: parent.right
                anchors.rightMargin: 12
                anchors.top: toolStrip.top
                height: Math.min(460, canvasArea.height - y - frame.footerClearance)

                fonts: editorModel.textFonts
                currentFont: editorModel.values[fontPicker.target] ?? ""
                navigationSection: root.navigationSection
                navigationOrder: 5

                onChosen: function(font) {
                    fontPicker.visible = false
                    editorModel.setValue(fontPicker.target, font)
                }

                onCloseRequested: fontPicker.visible = false
            }
        }

        Rectangle {
            id: settingsArea

            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: 296
            color: AtStyle.homeSurface

            Rectangle {
                width: 1
                height: parent.height
                color: AtStyle.dividerHairline
            }

            SymbolSettings {
                id: settings

                anchors.fill: parent
                anchors.topMargin: frame.titleInset
                bottomMargin: frame.footerClearance

                editor: editorModel
                navigationPanel.section: root.navigationSection
                navigationPanel.order: 7

                onFontRequested: function(name) {
                    glyphPicker.visible = false
                    fontPicker.target = name
                    fontPicker.open()
                }

                onGlyphRequested: glyphPicker.openFor("line.glyph")
            }
        }

        footerData: AtDialogButtons {
            anchors.fill: parent

            description: editorModel.error || editorModel.scope

            navigationPanel.section: root.navigationSection
            navigationPanel.order: 8

            buttons: [
                { "id": "cancel", "title": qsTrc("global", "Cancel") },
                { "id": "save", "title": qsTrc("global", "Save"), "accent": true, "enabled": editorModel.canSave }
            ]

            onButtonClicked: function(buttonId) {
                if (buttonId === "save") {
                    root.save()
                } else {
                    root.reject()
                }
            }
        }
    }
}
