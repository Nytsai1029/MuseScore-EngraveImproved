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

StyledDialogView {
    id: root

    property alias title: titleLabel.text
    property var progress: undefined

    readonly property bool isAtelier: ui.theme.skin === "atelier"
    readonly property bool isAtelierDark: isAtelier && ui.theme.isDark
    readonly property bool isAtelierHighContrast: isAtelier && (ui.theme.isHighContrast || ui.theme.increaseContrast)

    chromeMode: StyledDialogView.Alert
    chromeClosable: false

    modal: true
    frameless: !(isAtelier && Qt.platform.os === "osx")
    closeOnEscape: false

    contentWidth: content.width
    contentHeight: content.height

    margins: isAtelier ? 22 : 16

    ProgressDialogModel {
        id: model

        onFinished: {
            root.close()
        }
    }

    Component.onCompleted: {
        model.load(root.progress)
    }

    ColumnLayout {
        id: content

        readonly property int defaultWidth: root.isAtelier ? 360 : 320
        readonly property int defaultHeight: progressStatusLabel.visible ? 140 : 120
        readonly property font atelierTitleFont: Qt.font({
            family: ui.theme.bodyFont.family,
            pixelSize: 15,
            weight: Font.DemiBold
        })
        readonly property font atelierStatusFont: Qt.font({
            family: ui.theme.bodyFont.family,
            pixelSize: 13,
            weight: Font.Normal
        })

        width: Math.max(childrenRect.width, content.defaultWidth)
        height: Math.max(childrenRect.height, content.defaultHeight)

        spacing: root.isAtelier ? 14 : 16

        StyledTextLabel {
            id: titleLabel
            Layout.fillWidth: true

            font: root.isAtelier ? content.atelierTitleFont : ui.theme.largeBodyBoldFont
            color: !root.isAtelier
                   ? ui.theme.fontPrimaryColor
                   : (root.isAtelierHighContrast
                      ? (root.isAtelierDark ? "#FFFFFF" : "#000000")
                      : (root.isAtelierDark
                         ? Qt.rgba(248 / 255, 249 / 255, 252 / 255, 0.94)
                         : Qt.rgba(18 / 255, 20 / 255, 26 / 255, 0.90)))
            horizontalAlignment: Text.AlignLeft
            wrapMode: Text.Wrap

            visible: !isEmpty
        }

        StyledTextLabel {
            id: progressStatusLabel
            Layout.fillWidth: true

            font: root.isAtelier ? content.atelierStatusFont : ui.theme.bodyFont
            color: !root.isAtelier
                   ? ui.theme.fontPrimaryColor
                   : (root.isAtelierHighContrast
                      ? (root.isAtelierDark ? "#E8EAF2" : "#1D1F26")
                      : (root.isAtelierDark
                         ? Qt.rgba(235 / 255, 237 / 255, 245 / 255, 0.74)
                         : Qt.rgba(18 / 255, 20 / 255, 26 / 255, 0.62)))
            horizontalAlignment: Text.AlignLeft
            elide: Text.ElideMiddle

            visible: !isEmpty
            text: model.statusMessage
        }

        ProgressBar {
            Layout.fillWidth: true
            Layout.preferredHeight: 30

            from: model.from
            value: model.value
            to: model.to

            progressStatus: model.to != 0 ? Math.round(model.value * 100 / model.to) + "%" : "0%"
        }

        FlatButton {
            Layout.alignment: Qt.AlignRight

            minWidth: root.isAtelier ? 92 : 132
            backgroundRadius: root.isAtelier ? height / 2 : ui.theme.controlRadius

            text: qsTrc("global", "Cancel")

            onClicked: {
                model.cancel()
                root.reject()
            }
        }
    }
}
