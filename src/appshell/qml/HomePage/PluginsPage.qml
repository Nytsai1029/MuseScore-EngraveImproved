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
import Muse.Extensions 1.0
import MuseScore.Atelier 1.0

FocusScope {
    id: root

    property alias color: background.color
    property string section: ""
    readonly property bool atelierStyle: ui.theme.skin === "atelier"

    QtObject {
        id: prv

        readonly property int sideMargin: root.atelierStyle ? Math.max(32, Math.round((root.width - Math.min(1040, root.width - 64)) / 2)) : 46
        readonly property int topMargin: root.atelierStyle ? 20 : 46
    }

    NavigationSection {
        id: navSec
        name: "Extensions"
        enabled: root.enabled && root.visible
        order: 3
        onActiveChanged: function(active) {
            if (active) {
                root.forceActiveFocus()
            }
        }
    }

    onSectionChanged: {
        if (!Boolean(root.section)) {
            return
        }

        tabBar.selectPage(root.section)
    }

    Rectangle {
        id: background
        anchors.fill: parent
        color: ui.theme.backgroundSecondaryColor
    }

    NavigationPanel {
        id: navTopPanel
        name: "PluginsTopPanel"
        section: navSec
        order: 1
        accessible.name: qsTrc("appshell", "Plugins")
    }

    Column {
        id: topLayout

        anchors.top: parent.top
        anchors.topMargin: prv.topMargin
        anchors.left: parent.left
        anchors.leftMargin: prv.sideMargin
        anchors.right: parent.right
        anchors.rightMargin: prv.sideMargin

        spacing: root.atelierStyle ? 16 : 24

        RowLayout {
            width: parent.width

            spacing: root.atelierStyle ? 10 : 12

            StyledTextLabel {
                id: pageTitle
                Layout.fillWidth: true

                text: qsTrc("appshell", "Plugins")
                font: root.atelierStyle ? AtStyle.font(26, Font.DemiBold) : ui.theme.titleBoldFont
                color: root.atelierStyle ? AtStyle.text : ui.theme.fontPrimaryColor
                horizontalAlignment: Text.AlignLeft
            }

            SearchField {
                id: searchField

                Layout.preferredWidth: root.atelierStyle ? 200 : 220

                navigation.name: "PluginsSearch"
                navigation.panel: navTopPanel
                navigation.order: 1
                accessible.name: qsTrc("appshell", "Plugins search")

                onSearchTextChanged: {
                    categoryDropdown.selectedCategory = ""
                }
            }

            StyledDropdown {
                id: categoryDropdown

                Layout.preferredWidth: root.atelierStyle ? 190 : searchField.width
                width: root.atelierStyle ? 190 : searchField.width

                navigation.name: "CategoryDropdown"
                navigation.panel: navTopPanel
                navigation.order: 2

                readonly property string allCategoryValue: "ALL_CATEGORY"
                property string selectedCategory: (currentValue !== allCategoryValue) ? currentValue : ""

                displayText: qsTrc("appshell", "Category:") + " " + categoryDropdown.currentText
                currentIndex: indexOfValue(allCategoryValue)

                function initModel() {
                    var categories = pluginsPage.categories()
                    var result = []

                    //: The title of an option to display the plugins from all categories.
                    result.push({ "text": qsTrc("appshell", "All"), "value": allCategoryValue })

                    for (var i = 0; i < categories.length; ++i) {
                        var category = categories[i]
                        result.push({ "text": category.title, "value": category.code })
                    }

                    model = result
                }

                Component.onCompleted: {
                    initModel()
                }

                onActivated: function(index, value) {
                    currentIndex = index
                }
            }

            FlatButton {
                id: atelierReloadButton

                visible: root.atelierStyle
                Layout.preferredHeight: 30
                backgroundRadius: AtStyle.controlRadius

                text: qsTrc("extensions", "Reload plugins")
                icon: IconCode.UPDATE
                orientation: Qt.Horizontal

                navigation.name: "PluginsReloadButton"
                navigation.panel: navTopPanel
                navigation.order: 3

                onClicked: {
                    pluginsPage.reloadPlugins()
                }
            }
        }

        FlatButton {
            id: reloadButton

            visible: !root.atelierStyle
            anchors.right: parent.right

            text: qsTrc("extensions", "Reload plugins")
            icon: IconCode.UPDATE
            orientation: Qt.Horizontal

            navigation.name: "PluginsReloadButton"
            navigation.panel: navTopPanel
            navigation.order: 3

            onClicked: {
                pluginsPage.reloadPlugins()
            }
        }
    }

    ExtensionsListPanel {
        id: pluginsPage

        anchors.top: topLayout.bottom
        anchors.topMargin: root.atelierStyle ? 16 : 24
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom

        search: searchField.searchText
        selectedCategory: categoryDropdown.selectedCategory
        backgroundColor: root.color

        sideMargin: prv.sideMargin

        navigationSection: navSec
    }
}
