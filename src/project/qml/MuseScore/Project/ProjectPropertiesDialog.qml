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
import QtQuick.Layouts 1.15

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Project 1.0
import MuseScore.Atelier 1.0

import "internal/Properties"

StyledDialogView {
    id: root

    readonly property bool isAtelier: ui.theme.skin === "atelier"

    title: qsTrc("project/properties", "Project properties")

    contentWidth: 680
    contentHeight: isAtelier ? 520 : 500
    margins: isAtelier ? 20 : 16

    readonly property int propertyNameWidth: 160
    readonly property int propertyRowHorizontalSpacing: 8
    readonly property int propertyRowRightMargin: propertiesListView.propertyRowRightMargin

    property NavigationPanel navigationPanel: NavigationPanel {
        name: "ProjectPropertiesPanel"
        section: root.navigationSection
        direction: NavigationPanel.Horizontal
        order: 1
        onActiveChanged: function(active) {
            if (active) {
                root.forceActiveFocus()
            }
        }
    }

    ProjectPropertiesModel {
        id: projectPropertiesModel
    }

    Component.onCompleted: {
        projectPropertiesModel.load()
    }

    ColumnLayout {
        anchors.fill: parent

        spacing: root.isAtelier ? 12 : 8

        Rectangle {
            Layout.fillHeight: true
            Layout.fillWidth: true
            radius: root.isAtelier ? 12 : 0
            color: root.isAtelier ? AtStyle.cardSurface : "transparent"
            border.width: root.isAtelier ? (AtStyle.highContrastEffective ? 1.5 : 1) : 0
            border.color: AtStyle.cardBorder
            clip: root.isAtelier

            ProjectPropertiesView {
                id: propertiesListView

                anchors.fill: parent
                anchors.margins: root.isAtelier ? 10 : 0

                propertiesModel: projectPropertiesModel

                propertyNameWidth: root.propertyNameWidth
                propertyRowHorizontalSpacing: root.propertyRowHorizontalSpacing

                navigationPanel: root.navigationPanel
                navigationColumnStart: propertiesFileInfoPanel.navigationColumnEnd + 1
            }
        }

        SeparatorLine {
            visible: !root.isAtelier
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.topMargin: root.isAtelier ? 0 : 4
            Layout.bottomMargin: root.isAtelier ? 2 : 8
            implicitHeight: propertiesFileInfoPanel.implicitHeight + (root.isAtelier ? 20 : 0)
            radius: root.isAtelier ? 10 : 0
            color: root.isAtelier ? AtStyle.cell : "transparent"
            border.width: root.isAtelier ? 1 : 0
            border.color: AtStyle.dividerHairline

            ProjectPropertiesFileInfoPanel {
                id: propertiesFileInfoPanel

                anchors.fill: parent
                anchors.topMargin: root.isAtelier ? 10 : 0
                anchors.bottomMargin: root.isAtelier ? 10 : 0
                anchors.leftMargin: root.isAtelier ? 12 : 0
                anchors.rightMargin: root.isAtelier ? 12 : root.propertyRowRightMargin

                propertiesModel: projectPropertiesModel

                propertyNameWidth: root.propertyNameWidth
                propertyRowHorizontalSpacing: root.propertyRowHorizontalSpacing
                propertyRowRightMargin: root.propertyRowRightMargin

                navigationPanel: root.navigationPanel
            }
        }

        ButtonBox {
            Layout.fillWidth: true

            buttons: [ ButtonBoxModel.Ok, ButtonBoxModel.Cancel ]

            navigationPanel.section: root.navigationSection
            navigationPanel.order: 2

            FlatButton {
                text: qsTrc("project", "New property")
                buttonRole: ButtonBoxModel.CustomRole
                buttonId: ButtonBoxModel.CustomButton + 1
                isLeftSide: true

                onClicked: {
                    projectPropertiesModel.newProperty()
                }
            }

            onStandardButtonClicked: function(buttonId) {
                if (buttonId === ButtonBoxModel.Ok) {
                    projectPropertiesModel.saveProperties()
                    root.hide()
                } else if (buttonId === ButtonBoxModel.Cancel) {
                    root.hide()
                }
            }
        }
    }
}
