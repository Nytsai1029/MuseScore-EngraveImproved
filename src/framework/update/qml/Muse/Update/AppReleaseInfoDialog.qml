/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore BVBA and others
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

import "internal"

StyledDialogView {
    id: root

    readonly property bool isAtelier: ui.theme.skin === "atelier"

    property string version: ""
    property bool canInstall: false
    property alias notes: view.notes
    property alias previousReleasesNotes: view.previousReleasesNotes

    readonly property bool hasNotes: notes !== ""

    chromeMode: isAtelier ? StyledDialogView.Alert : StyledDialogView.Standard

    contentWidth: 644
    contentHeight: hasNotes ? (isAtelier ? 492 : 474) : content.implicitHeight

    margins: isAtelier ? 24 : 22

    onNavigationActivateRequested: {
        buttons.focusOnFirst()
    }

    onAccessibilityActivateRequested: {
        accessibleInfo.readInfo()
    }

    ColumnLayout {
        id: content

        anchors.fill: parent
        spacing: 24

        AccessibleItem {
             id: accessibleInfo

             visualItem: content
             role: MUAccessible.Button
             name: releaseTitleLabel.text + " " + view.notes + " " + buttons.defaultButtonName

             function readInfo() {
                 accessibleInfo.ignored = false
                 accessibleInfo.focused = true
             }

             function resetFocus() {
                 accessibleInfo.ignored = true
                 accessibleInfo.focused = false
             }
         }

        Column {
            Layout.alignment: Qt.AlignTop
            Layout.topMargin: root.isAtelier && root.titleBarMerged ? 14 : 0

            spacing: 8

            StyledTextLabel {
                id: releaseTitleLabel

                text: qsTrc("update", "MuseScore Engrave Improved %1 is available").arg(root.version)
                font: ui.theme.headerBoldFont
            }

            StyledTextLabel {
                id: releaseNotesLabel

                visible: root.hasNotes

                text: qsTrc("update", "Release notes")
                font: ui.theme.largeBodyBoldFont
                horizontalAlignment: Qt.AlignLeft
            }
        }

        SeparatorLine {
            Layout.leftMargin: -root.margins
            Layout.rightMargin: -root.margins

            visible: root.hasNotes
        }

        ReleaseNotesView {
            id: view

            Layout.fillWidth: true
            Layout.fillHeight: true

            visible: root.hasNotes
        }

        SeparatorLine {
            Layout.leftMargin: -root.margins
            Layout.rightMargin: -root.margins

            visible: root.hasNotes
        }

        AppReleaseInfoBottomPanel {
            id: buttons

            Layout.fillWidth: true
            Layout.preferredHeight: childrenRect.height
            Layout.alignment: Qt.AlignBottom

            navigationPanel.section: root.navigationSection
            navigationPanel.order: 1

            canInstall: root.canInstall

            onSkipRequested: {
                root.ret = { errcode: 0, value: "skip" }
                root.hide()
            }

            onRemindLaterRequested: {
                root.reject()
            }

            onUpdateRequested: {
                root.ret = { errcode: 0, value: "update" }
                root.hide()
            }
        }
    }
}
