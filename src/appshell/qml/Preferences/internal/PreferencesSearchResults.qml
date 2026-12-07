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
import QtQuick.Window

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0

import "PreferencesSearchIndex.js" as SearchIndex

//! NOTE: Grouped instant search results view for Atelier Global Preferences.
Rectangle {
    id: root

    property string query: ""
    property var searchResult: ({ query: "", totalMatches: 0, pageMatchCounts: {}, groups: [] })

    readonly property bool isScrolled: flickable.contentY > -flickable.topMargin + 2
    readonly property bool isScrolling: flickable.moving
    readonly property real scrollContentY: flickable.contentY

    signal resultSelected(string pageId, string sectionKey)
    signal deepSearchRequested(string pageId, string query)

    color: AtStyle.homeSurface

    function resetScroll() {
        flickable.contentY = -flickable.topMargin
    }

    onQueryChanged: resetScroll()

    StyledFlickable {
        id: flickable

        anchors.fill: parent
        contentWidth: Math.max(0, width - leftMargin - rightMargin)
        contentHeight: contentColumn.height

        topMargin: 62
        leftMargin: 24
        rightMargin: 24
        bottomMargin: 78

        ScrollBar.vertical: StyledScrollBar {
            topPadding: 60
            bottomPadding: 74
        }

        Column {
            id: contentColumn

            width: flickable.contentWidth
            spacing: 18

            // Empty state card when no indexed settings match
            Item {
                width: parent.width
                height: emptyColumn.height + 44
                visible: (root.searchResult.groups || []).length === 0

                Rectangle {
                    anchors.fill: parent
                    radius: 12
                    color: AtStyle.cardSurface
                    border.width: AtStyle.highContrastEffective ? 1.5 : 1
                    border.color: AtStyle.cardBorder
                }

                Column {
                    id: emptyColumn

                    anchors.centerIn: parent
                    width: Math.max(0, parent.width - 48)
                    spacing: 6

                    AtIcon {
                        anchors.horizontalCenter: parent.horizontalCenter
                        size: 20
                        name: "search"
                        color: AtStyle.text3
                    }

                    StyledTextLabel {
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap

                        text: qsTrc("appshell/preferences", "No matching settings")
                        font: AtStyle.font(14, Font.DemiBold)
                        color: AtStyle.text
                    }

                    StyledTextLabel {
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap

                        text: qsTrc("appshell/preferences", "Try a different keyword, or search directly in Shortcuts or Advanced settings below.")
                        font: AtStyle.font(12, Font.Normal)
                        color: AtStyle.text3
                    }
                }
            }

            // Grouped matching results per preference category
            Repeater {
                model: root.searchResult.groups || []

                delegate: Column {
                    id: groupBlock

                    readonly property var groupData: modelData

                    width: contentColumn.width
                    spacing: 8

                    // Category header with colored squircle badge
                    Row {
                        x: 4
                        spacing: 8

                        Rectangle {
                            anchors.verticalCenter: parent.verticalCenter
                            width: 20
                            height: 20
                            radius: 5
                            color: groupBlock.groupData.badgeColor
                            border.width: AtStyle.highContrastEffective ? 1 : 0
                            border.color: AtStyle.text

                            StyledIconLabel {
                                anchors.centerIn: parent
                                iconCode: groupBlock.groupData.icon
                                font.pixelSize: 12
                                color: "#FFFFFF"
                            }
                        }

                        StyledTextLabel {
                            anchors.verticalCenter: parent.verticalCenter
                            text: groupBlock.groupData.pageTitle
                            font: AtStyle.font(13, Font.DemiBold)
                            color: AtStyle.text
                        }

                        Rectangle {
                            anchors.verticalCenter: parent.verticalCenter
                            width: Math.max(20, countLabel.implicitWidth + 10)
                            height: 18
                            radius: 9
                            color: AtStyle.controlNormal

                            StyledTextLabel {
                                id: countLabel
                                anchors.centerIn: parent
                                text: String(groupBlock.groupData.items.length)
                                font: AtStyle.tabularFont(11, Font.Medium)
                                color: AtStyle.text2
                            }
                        }
                    }

                    // Card hosting matching settings for this page
                    Item {
                        width: parent.width
                        height: groupItemsCol.height + 12

                        Loader {
                            anchors.fill: groupCardBg
                            active: ui.isEffectsAllowed
                                    && GraphicsInfo.api !== GraphicsInfo.Software
                                    && !AtStyle.highContrastEffective
                            visible: active

                            sourceComponent: StyledRectangularShadow {
                                radius: groupCardBg.radius
                                offset.x: 0
                                offset.y: 2
                                blur: AtStyle.dark ? 10 : 8
                                color: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.24) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.045)
                            }
                        }

                        Rectangle {
                            id: groupCardBg

                            anchors.fill: parent
                            radius: 12
                            color: AtStyle.cardSurface
                            border.width: AtStyle.highContrastEffective ? 1.5 : 1
                            border.color: AtStyle.cardBorder
                        }

                        Column {
                            id: groupItemsCol

                            x: 6
                            y: 6
                            width: parent.width - 12
                            spacing: 0

                            Repeater {
                                model: groupBlock.groupData.items

                                delegate: Column {
                                    id: resultEntry

                                    readonly property var itemData: modelData

                                    width: groupItemsCol.width

                                    Rectangle {
                                        x: 10
                                        width: Math.max(0, parent.width - 20)
                                        height: 1
                                        visible: model.index > 0
                                        color: AtStyle.dividerHairline
                                    }

                                    Item {
                                        width: parent.width
                                        height: Math.max(46, rowTextCol.implicitHeight + 16)

                                        Rectangle {
                                            anchors.fill: parent
                                            anchors.topMargin: 2
                                            anchors.bottomMargin: 2
                                            radius: AtStyle.controlRadius
                                            color: rowMouse.pressed
                                                   ? AtStyle.controlPressed
                                                   : (rowMouse.containsMouse ? AtStyle.controlHover : "transparent")

                                            Behavior on color {
                                                enabled: !AtStyle.reduceMotion
                                                ColorAnimation { duration: AtStyle.motionFast }
                                            }
                                        }

                                        Column {
                                            id: rowTextCol

                                            anchors.left: parent.left
                                            anchors.leftMargin: 10
                                            anchors.right: chevronIcon.left
                                            anchors.rightMargin: 12
                                            anchors.verticalCenter: parent.verticalCenter
                                            spacing: 2

                                            StyledTextLabel {
                                                width: parent.width
                                                horizontalAlignment: Text.AlignLeft
                                                elide: Text.ElideRight

                                                text: resultEntry.itemData.title
                                                font: AtStyle.font(13, Font.Medium)
                                                color: AtStyle.text
                                            }

                                            StyledTextLabel {
                                                width: parent.width
                                                horizontalAlignment: Text.AlignLeft
                                                elide: Text.ElideRight

                                                text: resultEntry.itemData.sectionTitle !== resultEntry.itemData.title
                                                      ? (resultEntry.itemData.pageTitle + " › " + resultEntry.itemData.sectionTitle)
                                                      : resultEntry.itemData.pageTitle
                                                font: AtStyle.font(11, Font.Normal)
                                                color: AtStyle.text3
                                            }
                                        }

                                        AtIcon {
                                            id: chevronIcon

                                            anchors.right: parent.right
                                            anchors.rightMargin: 10
                                            anchors.verticalCenter: parent.verticalCenter

                                            size: 12
                                            name: "chevron-right"
                                            color: rowMouse.containsMouse ? AtStyle.ink : AtStyle.text3
                                        }

                                        MouseArea {
                                            id: rowMouse

                                            anchors.fill: parent
                                            hoverEnabled: true
                                            cursorShape: Qt.PointingHandCursor

                                            onClicked: {
                                                root.resultSelected(resultEntry.itemData.pageId, resultEntry.itemData.sectionKey)
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // Deep search actions card (Shortcuts & Advanced)
            Column {
                width: parent.width
                spacing: 8
                visible: Boolean(root.query)

                StyledTextLabel {
                    x: 4
                    width: Math.max(0, parent.width - 8)
                    horizontalAlignment: Text.AlignLeft
                    text: qsTrc("appshell/preferences", "More search options")
                    font: AtStyle.font(13, Font.DemiBold)
                    color: AtStyle.text
                }

                Item {
                    width: parent.width
                    height: deepLinksCol.height + 12

                    Loader {
                        anchors.fill: deepCardBg
                        active: ui.isEffectsAllowed
                                && GraphicsInfo.api !== GraphicsInfo.Software
                                && !AtStyle.highContrastEffective
                        visible: active

                        sourceComponent: StyledRectangularShadow {
                            radius: deepCardBg.radius
                            offset.x: 0
                            offset.y: 2
                            blur: AtStyle.dark ? 10 : 8
                            color: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.24) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.045)
                        }
                    }

                    Rectangle {
                        id: deepCardBg

                        anchors.fill: parent
                        radius: 12
                        color: AtStyle.cardSurface
                        border.width: AtStyle.highContrastEffective ? 1.5 : 1
                        border.color: AtStyle.cardBorder
                    }

                    Column {
                        id: deepLinksCol

                        x: 6
                        y: 6
                        width: parent.width - 12
                        spacing: 0

                        Repeater {
                            model: 2

                            delegate: Column {
                                id: deepEntry

                                readonly property bool isShortcuts: model.index === 0
                                readonly property string targetPageId: isShortcuts ? "shortcuts" : "advanced"
                                readonly property int badgeIcon: isShortcuts ? IconCode.SHORTCUTS : IconCode.CONFIGURE
                                readonly property color badgeColor: SearchIndex.badgeColorForPage(targetPageId, AtStyle.dark)
                                readonly property string entryTitle: isShortcuts
                                                                     ? qsTrc("appshell/preferences", "Search in Shortcuts for “%1”").arg(root.query)
                                                                     : qsTrc("appshell/preferences", "Search in Advanced settings for “%1”").arg(root.query)
                                readonly property string entrySubtitle: isShortcuts
                                                                        ? qsTrc("appshell/preferences", "Filter all keyboard shortcuts by this term")
                                                                        : qsTrc("appshell/preferences", "Filter internal configuration keys by this term")

                                width: deepLinksCol.width

                                Rectangle {
                                    x: 10
                                    width: Math.max(0, parent.width - 20)
                                    height: 1
                                    visible: model.index > 0
                                    color: AtStyle.dividerHairline
                                }

                                Item {
                                    width: parent.width
                                    height: Math.max(48, deepTextCol.implicitHeight + 16)

                                    Rectangle {
                                        anchors.fill: parent
                                        anchors.topMargin: 2
                                        anchors.bottomMargin: 2
                                        radius: AtStyle.controlRadius
                                        color: deepMouse.pressed
                                               ? AtStyle.controlPressed
                                               : (deepMouse.containsMouse ? AtStyle.controlHover : "transparent")

                                        Behavior on color {
                                            enabled: !AtStyle.reduceMotion
                                            ColorAnimation { duration: AtStyle.motionFast }
                                        }
                                    }

                                    Rectangle {
                                        id: deepBadge

                                        anchors.left: parent.left
                                        anchors.leftMargin: 10
                                        anchors.verticalCenter: parent.verticalCenter

                                        width: 22
                                        height: 22
                                        radius: 6
                                        color: deepEntry.badgeColor

                                        StyledIconLabel {
                                            anchors.centerIn: parent
                                            iconCode: deepEntry.badgeIcon
                                            font.pixelSize: 13
                                            color: "#FFFFFF"
                                        }
                                    }

                                    Column {
                                        id: deepTextCol

                                        anchors.left: deepBadge.right
                                        anchors.leftMargin: 10
                                        anchors.right: deepChevron.left
                                        anchors.rightMargin: 12
                                        anchors.verticalCenter: parent.verticalCenter
                                        spacing: 2

                                        StyledTextLabel {
                                            width: parent.width
                                            horizontalAlignment: Text.AlignLeft
                                            elide: Text.ElideRight

                                            text: deepEntry.entryTitle
                                            font: AtStyle.font(13, Font.Medium)
                                            color: AtStyle.text
                                        }

                                        StyledTextLabel {
                                            width: parent.width
                                            horizontalAlignment: Text.AlignLeft
                                            elide: Text.ElideRight

                                            text: deepEntry.entrySubtitle
                                            font: AtStyle.font(11, Font.Normal)
                                            color: AtStyle.text3
                                        }
                                    }

                                    AtIcon {
                                        id: deepChevron

                                        anchors.right: parent.right
                                        anchors.rightMargin: 10
                                        anchors.verticalCenter: parent.verticalCenter

                                        size: 12
                                        name: "chevron-right"
                                        color: deepMouse.containsMouse ? AtStyle.ink : AtStyle.text3
                                    }

                                    MouseArea {
                                        id: deepMouse

                                        anchors.fill: parent
                                        hoverEnabled: true
                                        cursorShape: Qt.PointingHandCursor

                                        onClicked: {
                                            root.deepSearchRequested(deepEntry.targetPageId, root.query)
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
