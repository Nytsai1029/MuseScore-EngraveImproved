/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021-2024 MuseScore Limited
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
import QtQuick.Window

import Muse.Ui 1.0
import Muse.UiComponents 1.0

import MuseScore.AppShell 1.0
import MuseScore.Atelier 1.0

StyledDialogView {
    id: root

    readonly property bool isAtelier: ui.theme.skin === "atelier"

    title: qsTrc("appshell/about", "About MuseScore Engrave Improved")

    contentHeight: isAtelier ? 484 : 424
    contentWidth: isAtelier ? 488 : 480

    AboutModel {
        id: aboutModel
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: root.isAtelier ? 18 : 30

        ColumnLayout {
            id: content

            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: root.isAtelier ? 20 : 36
            Layout.leftMargin: root.isAtelier ? 32 : 40
            Layout.rightMargin: root.isAtelier ? 32 : 40

            spacing: root.isAtelier ? 18 : 32

            // Atelier G-clef medallion card (preserves legacy bare logo and 3-click dev-mode toggle)
            Item {
                Layout.alignment: Qt.AlignHCenter
                implicitWidth: root.isAtelier ? 104 : 100
                implicitHeight: root.isAtelier ? 104 : 100

                StyledRectangularShadow {
                    anchors.fill: medallionCard
                    visible: root.isAtelier
                             && !AtStyle.highContrastEffective
                             && ui.isEffectsAllowed
                             && GraphicsInfo.api !== GraphicsInfo.Software
                    radius: medallionCard.radius
                    blur: AtStyle.dark ? 24 : 18
                    offset.y: AtStyle.dark ? 8 : 5
                    color: AtStyle.dark
                           ? Qt.rgba(0, 0, 0, 0.50)
                           : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.14)
                }

                Rectangle {
                    id: medallionCard

                    anchors.fill: parent
                    visible: root.isAtelier
                    radius: 24
                    color: AtStyle.cardSurface
                    border.width: AtStyle.highContrastEffective ? 1.5 : 1
                    border.color: AtStyle.cardBorder

                    Rectangle {
                        anchors.fill: parent
                        anchors.margins: 1
                        visible: !AtStyle.highContrastEffective
                        radius: 23
                        color: "transparent"
                        border.width: 1
                        border.color: AtStyle.specularTop
                        opacity: AtStyle.dark ? 0.72 : 0.85
                    }
                }

                Image {
                    id: logo
                    anchors.centerIn: parent

                    source: "qrc:/qml/resources/mu_logo.svg"
                    sourceSize: root.isAtelier ? Qt.size(84, 84) : Qt.size(100, 100)

                    MouseArea {
                        anchors.fill: parent

                        property int clickCount: 0

                        onClicked: {
                            clickCount++

                            if (clickCount % 3 == 0) {
                                aboutModel.toggleDevMode()
                            }
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: versionColumn.implicitHeight + (root.isAtelier ? 20 : 0)
                radius: root.isAtelier ? 12 : 0
                color: root.isAtelier ? AtStyle.cardSurface : "transparent"
                border.width: root.isAtelier ? (AtStyle.highContrastEffective ? 1.5 : 1) : 0
                border.color: AtStyle.cardBorder

                Column {
                    id: versionColumn

                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.leftMargin: root.isAtelier ? 14 : 0
                    anchors.rightMargin: root.isAtelier ? 14 : 0
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 6

                    StyledTextLabel {
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.Wrap
                        text: qsTrc("appshell/about", "Version:") + " " + aboutModel.releaseVersion()
                        font: root.isAtelier ? AtStyle.font(14, Font.DemiBold) : ui.theme.bodyBoldFont
                        color: root.isAtelier ? AtStyle.text : ui.theme.fontPrimaryColor
                    }

                    StyledTextLabel {
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.Wrap
                        text: aboutModel.museScoreVersion()
                        font: root.isAtelier ? AtStyle.font(12, Font.Normal) : ui.theme.bodyFont
                        color: root.isAtelier ? AtStyle.text2 : ui.theme.fontPrimaryColor
                    }

                    Row {
                        spacing: 4
                        anchors.horizontalCenter: parent.horizontalCenter

                        StyledTextLabel {
                            anchors.verticalCenter: parent.verticalCenter
                            text: qsTrc("appshell/about", "Revision:") + " " + aboutModel.museScoreRevision()
                            font: root.isAtelier ? AtStyle.tabularFont(12, Font.Normal) : ui.theme.bodyFont
                            color: root.isAtelier ? AtStyle.text2 : ui.theme.fontPrimaryColor
                        }

                        FlatButton {
                            anchors.verticalCenter: parent.verticalCenter
                            icon: IconCode.COPY
                            transparent: root.isAtelier

                            onClicked: {
                                aboutModel.copyRevisionToClipboard()
                            }
                        }
                    }
                }
            }

            StyledTextLabel {
                Layout.fillWidth: true
                text: {
                    let museScoreUrl = aboutModel.museScoreUrl()

                    //: %1 will be a link to the MuseScore website
                    let line1 = qsTrc("appshell/about", "Visit %1 for new versions and more information.")
                                .arg(`<a href="${museScoreUrl.url}">${museScoreUrl.displayName}</a>`)

                    let line2 = qsTrc("appshell/about", "Get <a href=\"%1\">help</a> with the program or <a href=\"%2\">contribute</a> to its development.")
                                .arg(aboutModel.museScoreForumUrl().url)
                                .arg(aboutModel.museScoreContributionUrl().url)

                    return line1 + "<br>" + line2
                }
                color: root.isAtelier ? AtStyle.text2 : ui.theme.fontPrimaryColor
                wrapMode: Text.WordWrap
                maximumLineCount: 3
            }

            StyledTextLabel {
                Layout.fillWidth: true

                text: qsTrc("appshell/about", "For privacy information, see our <a href=\"%1\">privacy policy</a>.")
                      .arg(aboutModel.museScorePrivacyPolicyUrl().url)

                color: root.isAtelier ? AtStyle.text2 : ui.theme.fontPrimaryColor
                wrapMode: Text.WordWrap
                maximumLineCount: 3
            }

            StyledTextLabel {
                Layout.fillWidth: true
                text: qsTrc("appshell/about", "Copyright © 1999-2025 MuseScore Limited.\nPublished under the <a href=\"%1\">GNU General Public License version 3</a>.")
                      .arg("https://www.gnu.org/licenses/gpl-3.0.html")
                      .replace("\n", "<br>")

                color: root.isAtelier ? AtStyle.text3 : ui.theme.fontPrimaryColor
                wrapMode: Text.WordWrap
                maximumLineCount: 3
            }
        }

        RowLayout {
            Layout.alignment: Qt.AlignRight
            Layout.rightMargin: root.isAtelier ? 24 : 16
            Layout.bottomMargin: root.isAtelier ? 18 : 16

            spacing: 12

            FlatButton {
                visible: !root.isAtelier
                text: qsTrc("global", "OK")

                onClicked: {
                    root.hide()
                }
            }

            // Atelier Tahoe Liquid Glass primary pill OK button
            Item {
                id: atelierOkPill

                visible: root.isAtelier
                implicitWidth: Math.max(88, okPillLabel.implicitWidth + 32)
                implicitHeight: 32

                NavigationPanel {
                    id: aboutButtonsNavPanel
                    name: "AboutButtonsPanel"
                    section: root.navigationSection
                    order: 1
                    enabled: root.isAtelier && Boolean(root.isOpened)
                }

                NavigationControl {
                    id: okPillNav
                    name: "AboutOkButton"
                    panel: aboutButtonsNavPanel
                    row: 0
                    column: 0
                    enabled: root.isAtelier && Boolean(root.isOpened)
                    accessible.role: MUAccessible.Button
                    accessible.name: okPillLabel.text
                    onTriggered: root.hide()
                }

                Rectangle {
                    anchors.fill: parent
                    radius: height / 2

                    scale: okPillMouse.pressed && !AtStyle.reduceMotion ? 0.965 : 1.0
                    Behavior on scale {
                        enabled: !AtStyle.reduceMotion
                        NumberAnimation { duration: AtStyle.motionFast; easing.type: Easing.OutCubic }
                    }

                    gradient: Gradient {
                        GradientStop {
                            position: 0.0
                            color: AtStyle.highContrastEffective
                                   ? AtStyle.accent
                                   : (okPillMouse.pressed ? Qt.darker(AtStyle.accentGlassTop, 1.08)
                                                          : (okPillMouse.containsMouse ? Qt.lighter(AtStyle.accentGlassTop, 1.06)
                                                                                       : AtStyle.accentGlassTop))
                        }
                        GradientStop {
                            position: 1.0
                            color: AtStyle.highContrastEffective
                                   ? AtStyle.accent
                                   : (okPillMouse.pressed ? Qt.darker(AtStyle.accentGlassBottom, 1.08)
                                                          : (okPillMouse.containsMouse ? Qt.lighter(AtStyle.accentGlassBottom, 1.04)
                                                                                       : AtStyle.accentGlassBottom))
                        }
                    }

                    border.width: AtStyle.highContrastEffective ? 1.5 : 1
                    border.color: AtStyle.highContrastEffective
                                  ? AtStyle.text
                                  : Utils.colorWithAlpha(AtStyle.accent, 0.55)

                    Rectangle {
                        anchors.top: parent.top
                        anchors.topMargin: 1
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.leftMargin: 10
                        anchors.rightMargin: 10
                        height: 1
                        visible: !AtStyle.highContrastEffective
                        color: Qt.rgba(1, 1, 1, 0.36)
                    }

                    NavigationFocusBorder {
                        navigationCtrl: okPillNav
                        border.color: AtStyle.focusRing
                        border.width: AtStyle.highContrastEffective ? 2.5 : 2
                    }
                }

                StyledTextLabel {
                    id: okPillLabel
                    anchors.centerIn: parent
                    text: qsTrc("global", "OK")
                    font: AtStyle.font(13, Font.DemiBold)
                    color: "#FFFFFF"
                }

                MouseArea {
                    id: okPillMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        okPillNav.requestActiveByInteraction()
                        root.hide()
                    }
                }
            }
        }
    }
}
