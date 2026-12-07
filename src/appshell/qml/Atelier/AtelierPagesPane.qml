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
import MuseScore.AppShell 1.0
import MuseScore.NotationScene 1.0
import MuseScore.Atelier 1.0

//! NOTE: the left floating glass pane of the Preview mode: page thumbnails and page geometry facts
Item {
    id: root

    //! NOTE: a PreviewPagesModel
    required property var pagesModel

    property NavigationSection navigationSection: null
    property int navigationOrderStart: 1

    readonly property int thumbnailWidth: 148

    NavigationPanel {
        id: navPanel
        name: "PagesPane"
        section: root.navigationSection
        order: root.navigationOrderStart
        direction: NavigationPanel.Vertical
        enabled: root.enabled && root.visible
        accessible.name: qsTrc("appshell", "Pages")
    }

    NavigationPanel {
        id: footerNavPanel
        name: "PagesPaneFooter"
        section: root.navigationSection
        order: root.navigationOrderStart + 1
        enabled: root.enabled && root.visible
    }

    AtelierActionsModel {
        id: actions

        actionCodes: ["page-settings"]

        Component.onCompleted: {
            load()
        }
    }

    AtPaneHeader {
        id: header

        width: parent.width

        title: qsTrc("appshell", "Pages")
        scrolled: pagesView.contentY > 2
        leftPadding: 14
        rightPadding: 14

        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            height: 20
            width: pageCountLabel.implicitWidth + 14
            radius: height / 2
            color: AtStyle.controlNormal

            StyledTextLabel {
                id: pageCountLabel

                anchors.centerIn: parent

                //: The number of pages of the score
                text: qsTrc("appshell", "%n page(s)", "", root.pagesModel.pageCount)
                font: AtStyle.tabularFont(11.5, Font.Medium)
                color: AtStyle.text2
            }
        }
    }

    StyledListView {
        id: pagesView

        anchors.top: header.bottom
        anchors.topMargin: 4
        anchors.bottom: footer.top
        anchors.left: parent.left
        anchors.leftMargin: 12
        anchors.right: parent.right
        anchors.rightMargin: 12

        clip: true
        spacing: 6

        scrollBarPolicy: ScrollBar.AsNeeded

        model: root.pagesModel.pageCount

        delegate: Item {
            id: pageItem

            readonly property bool isCurrent: index === root.pagesModel.currentPageIndex

            width: ListView.view.width
            height: 12 + thumbnailFrame.height + 8 + numberLabel.height + 8

            Rectangle {
                anchors.fill: parent

                radius: AtStyle.controlRadius
                color: pageItem.isCurrent ? AtStyle.soft
                                          : (mouseArea.pressed ? AtStyle.controlPressed
                                                               : (mouseArea.containsMouse ? AtStyle.controlHover : "transparent"))

                Behavior on color {
                    enabled: !AtStyle.reduceMotion
                    ColorAnimation {
                        duration: AtStyle.motionFast
                        easing.type: Easing.OutCubic
                    }
                }

                NavigationFocusBorder {
                    navigationCtrl: pageNav
                    border.color: AtStyle.focusRing
                    border.width: AtStyle.highContrastEffective ? 2.5 : 2
                }
            }

            NavigationControl {
                id: pageNav

                name: "Page" + (index + 1)
                panel: navPanel
                row: index

                accessible.role: MUAccessible.ListItem
                //: The number of a page of the score
                accessible.name: qsTrc("appshell", "Page %1").arg(index + 1)

                onTriggered: {
                    root.pagesModel.showPage(index)
                }
            }

            Item {
                id: thumbnailFrame

                anchors.horizontalCenter: parent.horizontalCenter
                y: 12

                width: Math.min(root.thumbnailWidth, parent.width - 20)
                height: Math.round(width / Math.max(0.25, root.pagesModel.pageAspectRatio))

                Loader {
                    anchors.fill: parent

                    active: ui.isEffectsAllowed && !AtStyle.highContrastEffective
                    visible: active

                    sourceComponent: StyledRectangularShadow {
                        radius: 4
                        offset.x: 0
                        offset.y: 2
                        blur: 8
                        color: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.40) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.12)
                    }
                }

                Rectangle {
                    anchors.fill: parent
                    color: "#FFFFFF"
                    radius: 3
                }

                PageThumbnailView {
                    id: thumbnail

                    anchors.fill: parent
                    pageIndex: index
                }

                //! NOTE: crisp paper rim + accent selection ring
                Rectangle {
                    anchors.fill: parent
                    anchors.margins: pageItem.isCurrent ? -2 : -1

                    radius: pageItem.isCurrent ? 5 : 4
                    color: "transparent"
                    border.width: pageItem.isCurrent ? 2 : 1
                    border.color: pageItem.isCurrent ? AtStyle.accent : AtStyle.outerHairline

                    Behavior on border.color {
                        enabled: !AtStyle.reduceMotion
                        ColorAnimation { duration: AtStyle.motionFast }
                    }
                }
            }

            StyledTextLabel {
                id: numberLabel

                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: thumbnailFrame.bottom
                anchors.topMargin: 8

                text: index + 1
                font: AtStyle.tabularFont(12, Font.DemiBold)
                color: pageItem.isCurrent ? AtStyle.ink : AtStyle.text2
            }

            MouseArea {
                id: mouseArea

                anchors.fill: parent
                hoverEnabled: true

                onClicked: {
                    pageNav.requestActiveByInteraction()
                    root.pagesModel.showPage(index)
                }
            }
        }

        footer: Column {
            width: ListView.view.width

            Item {
                width: 1
                height: 16
            }

            AtSectionTitle {
                x: 4
                width: parent.width - 8
                text: qsTrc("appshell", "Page")
            }

            Item {
                width: 1
                height: 6
            }

            Rectangle {
                width: parent.width
                height: metaColumn.implicitHeight + 8

                radius: AtStyle.controlRadius
                color: AtStyle.controlNormal
                border.width: 1
                border.color: AtStyle.dividerHairline

                Column {
                    id: metaColumn

                    x: 10
                    y: 4
                    width: parent.width - 20

                    Repeater {
                        model: [
                            { title: qsTrc("appshell", "Paper"), value: root.pagesModel.paperTitle },
                            { title: qsTrc("appshell", "Printable width"), value: root.pagesModel.printableWidthTitle },
                            { title: qsTrc("appshell", "Staff space"), value: root.pagesModel.staffSpaceTitle }
                        ]

                        delegate: Item {
                            width: metaColumn.width
                            height: 26

                            StyledTextLabel {
                                anchors.left: parent.left
                                anchors.right: valueLabel.left
                                anchors.rightMargin: 8
                                anchors.verticalCenter: parent.verticalCenter

                                horizontalAlignment: Text.AlignLeft
                                elide: Text.ElideRight

                                text: modelData.title
                                font: AtStyle.font(12)
                                color: AtStyle.text2
                            }

                            StyledTextLabel {
                                id: valueLabel

                                anchors.right: parent.right
                                anchors.verticalCenter: parent.verticalCenter

                                text: modelData.value
                                font: AtStyle.tabularFont(12, Font.Medium)
                                color: AtStyle.text
                            }

                            Rectangle {
                                anchors.bottom: parent.bottom
                                width: parent.width
                                height: 1
                                visible: index < 2
                                color: AtStyle.dividerHairline
                            }
                        }
                    }
                }
            }

            Item {
                width: 1
                height: 14
            }
        }
    }

    Item {
        id: footer

        anchors.bottom: parent.bottom
        width: parent.width
        height: 50

        Rectangle {
            width: parent.width
            height: 1
            color: AtStyle.dividerHairline
        }

        AtOutlineButton {
            x: 12
            y: 11
            width: parent.width - 24

            readonly property var item: actions.items.length > 0 ? actions.items[0] : null

            shape: "page-setup"

            //! NOTE: the size of the paper is a part of the preview, so the settings can be opened from it
            text: Boolean(item) ? AtStyle.plainTitle(item.title) : ""

            navigation.name: "PageSettings"
            navigation.panel: footerNavPanel

            onClicked: {
                actions.trigger("page-settings")
            }
        }
    }
}
