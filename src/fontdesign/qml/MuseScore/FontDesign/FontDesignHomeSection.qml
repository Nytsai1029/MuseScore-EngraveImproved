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
import QtQuick.Layouts 1.15

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.FontDesign 1.0
import MuseScore.Atelier 1.0

Rectangle {
    id: root

    readonly property bool atelierStyle: ui.theme.skin === "atelier"
    readonly property real atelierContentWidth: Math.max(320, Math.min(1040, root.width - 64))

    color: atelierStyle ? AtStyle.homeSurface : ui.theme.backgroundPrimaryColor

    ProjectsPageModel {
        id: projectsModel
    }

    InstalledFontsModel {
        id: installedModel
    }

    property var recentList: []

    function refreshRecent() {
        root.recentList = projectsModel.recentFonts()
    }

    Component.onCompleted: {
        installedModel.load()
        refreshRecent()
    }

    onVisibleChanged: {
        if (visible) {
            refreshRecent()
        }
    }

    StyledFlickable {
        id: flickable

        anchors.fill: parent
        contentWidth: width
        contentHeight: mainColumn.implicitHeight + (root.atelierStyle ? 48 : 72)
        clip: true

        ColumnLayout {
            id: mainColumn

            x: root.atelierStyle
               ? Math.round((parent.width - root.atelierContentWidth) / 2)
               : 36
            y: root.atelierStyle ? 20 : 36
            width: root.atelierStyle ? root.atelierContentWidth : Math.max(0, parent.width - 72)

            spacing: root.atelierStyle ? 20 : 20

            // 头部：图标 + 标题 + 操作
            Item {
                Layout.fillWidth: true
                implicitHeight: heroColumn.implicitHeight + (root.atelierStyle ? 48 : 0)

                StyledRectangularShadow {
                    anchors.fill: heroCard
                    visible: root.atelierStyle && ui.isEffectsAllowed && GraphicsInfo.api !== GraphicsInfo.Software && !AtStyle.highContrastEffective
                    radius: heroCard.radius
                    blur: 14
                    offset: Qt.vector2d(0, 4)
                    color: Qt.rgba(0, 0, 0, AtStyle.dark ? 0.34 : 0.07)
                }

                Rectangle {
                    id: heroCard

                    anchors.fill: parent
                    visible: root.atelierStyle
                    radius: 16
                    color: AtStyle.cardSurface
                    border.width: 1
                    border.color: AtStyle.cardBorder
                }

                Column {
                    id: heroColumn

                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.leftMargin: root.atelierStyle ? 28 : 0
                    anchors.rightMargin: root.atelierStyle ? 28 : 0
                    y: root.atelierStyle ? 24 : 0

                    spacing: root.atelierStyle ? 12 : 16

                    Item {
                        anchors.horizontalCenter: root.atelierStyle ? undefined : parent.horizontalCenter
                        width: root.atelierStyle ? 44 : 48
                        height: root.atelierStyle ? 44 : 48

                        Rectangle {
                            anchors.fill: parent
                            visible: root.atelierStyle
                            radius: 12
                            color: AtStyle.soft
                            border.width: 1
                            border.color: Utils.colorWithAlpha(AtStyle.accent, AtStyle.dark ? 0.42 : 0.24)
                        }

                        StyledIconLabel {
                            anchors.centerIn: parent

                            iconCode: IconCode.BRUSH
                            font.pixelSize: root.atelierStyle ? 24 : 48
                            color: root.atelierStyle ? AtStyle.ink : ui.theme.fontPrimaryColor
                        }
                    }

                    StyledTextLabel {
                        anchors.horizontalCenter: root.atelierStyle ? undefined : parent.horizontalCenter
                        width: root.atelierStyle ? parent.width : Math.min(parent.width, 520)

                        text: qsTrc("fontdesign", "Font design")
                        font: root.atelierStyle ? AtStyle.font(22, Font.DemiBold) : ui.theme.headerBoldFont
                        color: root.atelierStyle ? AtStyle.text : ui.theme.fontPrimaryColor
                        horizontalAlignment: root.atelierStyle ? Text.AlignLeft : Text.AlignHCenter
                    }

                    StyledTextLabel {
                        anchors.horizontalCenter: root.atelierStyle ? undefined : parent.horizontalCenter
                        width: root.atelierStyle ? Math.min(parent.width, 640) : Math.min(parent.width, 520)

                        text: qsTrc("fontdesign", "Design SMuFL music fonts: open an existing font, edit glyphs and metadata, and try the result directly in your scores.")
                        font: root.atelierStyle ? AtStyle.font(13) : ui.theme.bodyFont
                        color: root.atelierStyle ? AtStyle.text2 : ui.theme.fontPrimaryColor
                        horizontalAlignment: root.atelierStyle ? Text.AlignLeft : Text.AlignHCenter
                        wrapMode: Text.WordWrap
                    }

                    Row {
                        anchors.horizontalCenter: root.atelierStyle ? undefined : parent.horizontalCenter

                        spacing: root.atelierStyle ? 8 : 12

                        FlatButton {
                            text: qsTrc("fontdesign", "New font…")
                            accentButton: true
                            backgroundRadius: root.atelierStyle ? AtStyle.controlRadius : ui.theme.controlRadius

                            onClicked: {
                                projectsModel.newFont()
                            }
                        }

                        FlatButton {
                            text: qsTrc("fontdesign", "Open font…")
                            backgroundRadius: root.atelierStyle ? AtStyle.controlRadius : ui.theme.controlRadius

                            onClicked: {
                                projectsModel.openFont()
                            }
                        }

                        FlatButton {
                            text: qsTrc("fontdesign", "Open font design workspace")
                            backgroundRadius: root.atelierStyle ? AtStyle.controlRadius : ui.theme.controlRadius

                            onClicked: {
                                projectsModel.openFontDesignPage()
                            }
                        }
                    }
                }
            }

            // 最近打开的字体
            StyledTextLabel {
                visible: root.recentList.length > 0

                text: qsTrc("fontdesign", "Recent fonts")
                font: root.atelierStyle ? AtStyle.font(14, Font.DemiBold) : ui.theme.bodyBoldFont
                color: root.atelierStyle ? AtStyle.text : ui.theme.fontPrimaryColor
            }

            Flow {
                Layout.fillWidth: true

                visible: root.recentList.length > 0

                spacing: 8

                Repeater {
                    model: root.recentList

                    delegate: FlatButton {
                        text: modelData.name
                        toolTipTitle: modelData.path
                        backgroundRadius: root.atelierStyle ? AtStyle.controlRadius : ui.theme.controlRadius

                        onClicked: {
                            projectsModel.openFontFile(modelData.path)
                        }
                    }
                }
            }

            SeparatorLine {
                visible: !root.atelierStyle
                Layout.fillWidth: true
            }

            // 已安装字体管理（MuseScore 私有音乐字体目录）
            RowLayout {
                Layout.fillWidth: true

                spacing: 8

                StyledTextLabel {
                    text: qsTrc("fontdesign", "Installed music fonts")
                    font: root.atelierStyle ? AtStyle.font(14, Font.DemiBold) : ui.theme.bodyBoldFont
                    color: root.atelierStyle ? AtStyle.text : ui.theme.fontPrimaryColor
                }

                StyledTextLabel {
                    text: installedModel.count > 0 ? "(" + installedModel.count + ")" : ""
                    font: root.atelierStyle ? AtStyle.tabularFont(12, Font.Medium) : ui.theme.bodyFont
                    color: root.atelierStyle ? AtStyle.text3 : ui.theme.fontPrimaryColor
                    opacity: root.atelierStyle ? 1.0 : 0.6
                }

                Item {
                    Layout.fillWidth: true
                }

                FlatButton {
                    text: qsTrc("fontdesign", "Refresh")
                    transparent: true
                    backgroundRadius: root.atelierStyle ? AtStyle.controlRadius : ui.theme.controlRadius

                    onClicked: {
                        installedModel.load()
                    }
                }
            }

            Item {
                Layout.fillWidth: true
                implicitHeight: installedModel.count === 0
                                ? (emptyLabel.implicitHeight + (root.atelierStyle ? 32 : 0))
                                : (installedList.contentHeight + (root.atelierStyle ? 8 : 0))

                Rectangle {
                    anchors.fill: parent
                    visible: root.atelierStyle
                    radius: 12
                    color: AtStyle.cardSurface
                    border.width: 1
                    border.color: AtStyle.cardBorder
                }

                StyledTextLabel {
                    id: emptyLabel

                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.leftMargin: root.atelierStyle ? 16 : 0
                    anchors.rightMargin: root.atelierStyle ? 16 : 0
                    anchors.verticalCenter: parent.verticalCenter

                    visible: installedModel.count === 0

                    text: qsTrc("fontdesign", "No fonts installed yet. Use “Install” in the font design editor to make a font available to MuseScore.")
                    font: root.atelierStyle ? AtStyle.font(13) : ui.theme.bodyFont
                    color: root.atelierStyle ? AtStyle.text2 : ui.theme.fontPrimaryColor
                    horizontalAlignment: Text.AlignLeft
                    opacity: root.atelierStyle ? 1.0 : 0.7
                    wrapMode: Text.WordWrap
                }

                StyledListView {
                    id: installedList

                    anchors.fill: parent
                    anchors.topMargin: root.atelierStyle ? 4 : 0
                    anchors.bottomMargin: root.atelierStyle ? 4 : 0

                    visible: installedModel.count > 0
                    interactive: false

                    model: installedModel
                    clip: true

                    delegate: Item {
                        width: ListView.view.width
                        height: 48

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: root.atelierStyle ? 16 : 4
                            anchors.rightMargin: root.atelierStyle ? 12 : 4

                            spacing: 8

                            StyledTextLabel {
                                text: model.name
                                font: root.atelierStyle ? AtStyle.font(13, Font.DemiBold) : ui.theme.bodyBoldFont
                                color: root.atelierStyle ? AtStyle.text : ui.theme.fontPrimaryColor
                                horizontalAlignment: Text.AlignLeft
                            }

                            StyledTextLabel {
                                visible: !model.hasMetadata

                                text: qsTrc("fontdesign", "No metadata")
                                font: root.atelierStyle ? AtStyle.font(11) : ui.theme.bodyFont
                                color: root.atelierStyle ? AtStyle.text3 : ui.theme.fontPrimaryColor
                                opacity: root.atelierStyle ? 1.0 : 0.55
                                horizontalAlignment: Text.AlignLeft
                            }

                            Item {
                                Layout.fillWidth: true
                            }

                            FlatButton {
                                text: qsTrc("fontdesign", "Open")
                                transparent: true
                                backgroundRadius: root.atelierStyle ? AtStyle.controlRadius : ui.theme.controlRadius
                                toolTipTitle: qsTrc("fontdesign", "Open in the font design editor")

                                onClicked: {
                                    projectsModel.openFontFile(model.fontFile)
                                }
                            }

                            FlatButton {
                                text: qsTrc("fontdesign", "New window")
                                transparent: true
                                backgroundRadius: root.atelierStyle ? AtStyle.controlRadius : ui.theme.controlRadius
                                toolTipTitle: qsTrc("fontdesign", "Open in a new window")

                                onClicked: {
                                    installedModel.openInNewWindow(index)
                                }
                            }

                            FlatButton {
                                text: qsTrc("fontdesign", "Reveal")
                                transparent: true
                                backgroundRadius: root.atelierStyle ? AtStyle.controlRadius : ui.theme.controlRadius
                                toolTipTitle: qsTrc("fontdesign", "Show the font file in the file manager")

                                onClicked: {
                                    installedModel.revealInFileBrowser(index)
                                }
                            }

                            FlatButton {
                                text: qsTrc("fontdesign", "Uninstall")
                                transparent: true
                                backgroundRadius: root.atelierStyle ? AtStyle.controlRadius : ui.theme.controlRadius
                                toolTipTitle: qsTrc("fontdesign", "Move the installed font folder to the trash")

                                onClicked: {
                                    installedModel.uninstall(index)
                                }
                            }
                        }

                        SeparatorLine {
                            visible: !root.atelierStyle || index < installedModel.count - 1
                            anchors.bottom: parent.bottom
                            anchors.leftMargin: root.atelierStyle ? 16 : 0
                            anchors.rightMargin: root.atelierStyle ? 16 : 0
                            color: root.atelierStyle ? AtStyle.dividerHairline : ui.theme.strokeColor
                        }
                    }
                }
            }
        }
    }
}
