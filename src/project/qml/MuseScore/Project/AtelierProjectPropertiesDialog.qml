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
import QtQuick.Controls 2.15

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Project 1.0
import MuseScore.Atelier 1.0

//! NOTE: what is written about the project, with the facts about its file in the sidebar
StyledDialogView {
    id: root

    title: qsTrc("project/properties", "Project properties")

    objectName: "ProjectPropertiesDialog"

    chromeMode: StyledDialogView.Custom
    chromeTitleBarHeight: 48

    contentWidth: 800
    contentHeight: 600
    resizable: true

    background.color: frame.useNativeSidebarGlass ? "transparent" : AtStyle.homeSurface

    readonly property int propertyNameWidth: 128
    readonly property string fileName: projectPropertiesModel.filePath.split("/").pop().replace(/\.[^.]+$/, "")

    onNavigationActivateRequested: {
        propertiesView.focusOnRow(0)
    }

    Component.onCompleted: {
        projectPropertiesModel.load()
    }

    ProjectPropertiesModel {
        id: projectPropertiesModel

        onPropertyAdded: function(index) {
            propertiesView.focusOnRow(index)
        }
    }

    component FileFact: Column {
        id: fact

        property string label: ""
        property string value: ""

        width: parent.width
        spacing: 2

        visible: Boolean(fact.value)

        StyledTextLabel {
            width: parent.width
            horizontalAlignment: Text.AlignLeft
            text: fact.label
            font: AtStyle.font(12, Font.Medium)
            color: AtStyle.text2
        }

        StyledTextLabel {
            width: parent.width
            horizontalAlignment: Text.AlignLeft
            wrapMode: Text.WrapAnywhere
            maximumLineCount: 8
            text: fact.value
            font: AtStyle.font(13)
            color: AtStyle.text
        }
    }

    AtDialogFrame {
        id: frame

        anchors.fill: parent

        dialog: root
        contentMoving: propertiesView.moving

        sidebarData: Column {
            x: 18
            y: 14
            width: parent.width - 2 * x
            spacing: 14

            Column {
                width: parent.width
                spacing: 8

                visible: Boolean(projectPropertiesModel.filePath)

                FileFact {
                    label: qsTrc("project/properties", "File path")
                    value: projectPropertiesModel.filePath
                }

                AtOutlineButton {
                    pill: true
                    text: qsTrc("project/properties", "Open file location")
                    textFont: AtStyle.font(12, Font.Medium)

                    navigation.name: "OpenFileLocation"
                    navigation.panel: NavigationPanel {
                        name: "FileInfo"
                        section: root.navigationSection
                        order: 1
                    }

                    onClicked: {
                        projectPropertiesModel.openFileLocation()
                    }
                }
            }

            FileFact {
                label: qsTrc("project/properties", "MuseScore Studio version")
                value: projectPropertiesModel.version
            }

            FileFact {
                label: qsTrc("project/properties", "Revision")
                value: projectPropertiesModel.revision
            }

            FileFact {
                label: qsTrc("project/properties", "API level")
                value: projectPropertiesModel.apiLevel
            }
        }

        AtDialogTitle {
            id: titleItem

            anchors.left: parent.left
            anchors.leftMargin: 24
            anchors.right: parent.right
            anchors.rightMargin: 24

            caption: Boolean(root.fileName) ? root.title : ""
            text: Boolean(root.fileName) ? root.fileName : root.title
        }

        ListView {
            id: propertiesView

            function focusOnRow(index) {
                propertiesView.positionViewAtIndex(index, ListView.Contain) // makes the row if it is not there yet
                var row = propertiesView.itemAtIndex(index)
                if (Boolean(row)) {
                    row.focusOnFirst()
                }
            }

            //! NOTE: the capsule with the buttons covers the end of the view
            function showRow(row) {
                var top = row.y - topMargin
                var bottom = row.y + row.height - (height - frame.footerClearance)
                if (top < contentY) {
                    contentY = top
                } else if (bottom > contentY) {
                    contentY = bottom
                }
            }

            anchors.top: titleItem.bottom
            anchors.topMargin: 16
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom

            clip: true
            boundsBehavior: Flickable.StopAtBounds
            maximumFlickVelocity: ui.theme.flickableMaxVelocity
            topMargin: 4
            bottomMargin: frame.footerClearance
            spacing: 8

            //! NOTE: all the rows are there, so that the keyboard reaches them
            cacheBuffer: 10000

            model: projectPropertiesModel

            ScrollBar.vertical: StyledScrollBar {
                policy: ScrollBar.AsNeeded
                bottomPadding: frame.footerClearance
            }

            NavigationPanel {
                id: propertiesPanel
                name: "ProjectPropertiesPanel"
                section: root.navigationSection
                order: 2
                direction: NavigationPanel.Both
                accessible.name: root.title
            }

            delegate: Item {
                id: row

                readonly property bool isCustom: !model.isStandardProperty

                function focusOnFirst() {
                    var field = row.isCustom ? nameField : valueLoader.item
                    field.navigation.requestActive()
                }

                readonly property int sideMargin: 24

                width: ListView.view.width
                height: valueLoader.height

                StyledTextLabel {
                    x: row.sideMargin
                    y: 7
                    width: root.propertyNameWidth - 12

                    visible: !row.isCustom
                    horizontalAlignment: Text.AlignLeft
                    text: model.propertyName
                    font: AtStyle.font(12, Font.Medium)
                    color: AtStyle.text2
                }

                TextInputField {
                    id: nameField

                    x: row.sideMargin
                    width: root.propertyNameWidth - 8
                    height: 30

                    visible: row.isCustom
                    hint: qsTrc("project/properties", "Property")
                    currentText: model.propertyName

                    navigation.name: "PropertyName"
                    navigation.panel: propertiesPanel
                    navigation.row: model.index
                    navigation.column: 0
                    navigation.onActiveChanged: {
                        if (navigation.active) {
                            propertiesView.showRow(row)
                        }
                    }

                    onTextChanged: function(newTextValue) {
                        model.propertyName = newTextValue
                    }
                }

                Loader {
                    id: valueLoader

                    anchors.left: parent.left
                    anchors.leftMargin: row.sideMargin + root.propertyNameWidth
                    anchors.right: row.isCustom ? deleteButton.left : parent.right
                    anchors.rightMargin: row.isCustom ? 4 : row.sideMargin

                    sourceComponent: model.isMultiLineEdit ? textAreaComp : textFieldComp
                }

                Component {
                    id: textFieldComp

                    TextInputField {
                        height: 30

                        hint: row.isCustom ? qsTrc("project/properties", "Value") : ""
                        currentText: model.propertyValue

                        navigation.name: "PropertyValue"
                        navigation.panel: propertiesPanel
                        navigation.row: model.index
                        navigation.column: 1
                        navigation.accessible.name: model.propertyName + " " + currentText
                        navigation.onActiveChanged: {
                            if (navigation.active) {
                                propertiesView.showRow(row)
                            }
                        }

                        onTextChanged: function(newTextValue) {
                            model.propertyValue = newTextValue
                        }
                    }
                }

                Component {
                    id: textAreaComp

                    TextInputArea {
                        currentText: model.propertyValue
                        resizeVerticallyWithText: true

                        navigation.name: "PropertyValue"
                        navigation.panel: propertiesPanel
                        navigation.row: model.index
                        navigation.column: 1
                        navigation.accessible.name: model.propertyName + " " + currentText
                        navigation.onActiveChanged: {
                            if (navigation.active) {
                                propertiesView.showRow(row)
                            }
                        }

                        onTextChanged: function(newTextValue) {
                            model.propertyValue = newTextValue
                        }
                    }
                }

                AtToolButton {
                    id: deleteButton

                    anchors.right: parent.right
                    anchors.rightMargin: row.sideMargin

                    pill: true
                    visible: row.isCustom
                    shape: "trash"
                    toolTipTitle: qsTrc("global", "Delete")

                    navigation.name: "DeleteProperty"
                    navigation.panel: propertiesPanel
                    navigation.row: model.index
                    navigation.column: 2

                    onClicked: {
                        projectPropertiesModel.deleteProperty(model.index)
                    }
                }
            }
        }

        footerData: [
            AtOutlineButton {
                anchors.left: parent.left
                anchors.leftMargin: -10
                anchors.verticalCenter: parent.verticalCenter
                height: 30
                pill: true

                shape: "plus"
                text: qsTrc("project", "New property")

                navigation.name: "NewProperty"
                navigation.panel: NavigationPanel {
                    name: "NewProperty"
                    section: root.navigationSection
                    order: 3
                }

                onClicked: {
                    projectPropertiesModel.newProperty()
                }
            },

            AtDialogButtons {
                anchors.right: parent.right
                width: parent.width / 2
                height: parent.height

                navigationPanel.section: root.navigationSection
                navigationPanel.order: 100

                buttons: [
                    { id: "cancel", title: qsTrc("global", "Cancel") },
                    { id: "ok", title: qsTrc("global", "OK"), accent: true }
                ]

                onButtonClicked: function(buttonId) {
                    if (buttonId === "ok") {
                        projectPropertiesModel.saveProperties()
                        root.accept()
                    } else {
                        root.reject()
                    }
                }
            }
        ]
    }
}
