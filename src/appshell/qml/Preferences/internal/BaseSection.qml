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
import QtQuick.Window

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0

Column {
    id: root

    readonly property bool atelierStyle: ui.theme.skin === "atelier"
    property bool cardEnabled: true
    readonly property bool useCard: atelierStyle && cardEnabled

    default property alias contentData: sectionContent.data

    width: parent ? parent.width : 0
    spacing: useCard ? 8 : 18

    property alias title: titleLabel.text
    property string sectionKey: ""
    property var sectionKeys: []
    property int columnWidth: 208
    property int columnSpacing: 12
    property int rowSpacing: 12

    function matchesSectionKey(key) {
        if (!Boolean(key)) {
            return false
        }
        if (root.sectionKey === key) {
            return true
        }
        return Boolean(root.sectionKeys) && root.sectionKeys.indexOf(key) !== -1
    }

    function pulseHighlight() {
        if (!root.useCard) {
            return
        }
        if (AtStyle.reduceMotion) {
            highlightPulseAnim.stop()
            highlightOverlay.opacity = 1.0
            reduceMotionHighlightTimer.restart()
        } else {
            reduceMotionHighlightTimer.stop()
            highlightPulseAnim.restart()
        }
    }

    property int navigationOrderStart: 0
    property NavigationPanel navigation: NavigationPanel {
        name: root.title
        direction: NavigationPanel.Vertical
        accessible.name: root.title
        enabled: root.enabled && root.visible

        onActiveChanged: function(active) {
            if (active) {
                root.forceActiveFocus()
            }
        }
    }

    StyledTextLabel {
        id: titleLabel

        x: root.useCard ? 4 : 0
        width: Math.max(0, root.width - x)
        visible: !root.atelierStyle || Boolean(text)

        horizontalAlignment: Text.AlignLeft
        elide: Text.ElideRight

        font: root.atelierStyle ? AtStyle.font(13, Font.DemiBold) : ui.theme.bodyBoldFont
        color: root.atelierStyle ? AtStyle.text : ui.theme.fontPrimaryColor
    }

    Item {
        id: cardFrame

        width: root.width
        height: sectionContent.height + (root.useCard ? 28 : 0)

        Loader {
            anchors.fill: cardBackground
            active: root.useCard
                    && ui.isEffectsAllowed
                    && GraphicsInfo.api !== GraphicsInfo.Software
                    && !AtStyle.highContrastEffective
            visible: active

            sourceComponent: StyledRectangularShadow {
                radius: cardBackground.radius
                offset.x: 0
                offset.y: 2
                blur: AtStyle.dark ? 10 : 8
                color: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.24) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.045)
            }
        }

        Rectangle {
            id: cardBackground

            anchors.fill: parent
            visible: root.useCard

            radius: 12
            color: AtStyle.cardSurface
            border.width: AtStyle.highContrastEffective ? 1.5 : 1
            border.color: AtStyle.cardBorder

            Rectangle {
                anchors.top: parent.top
                anchors.topMargin: 1
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                height: 1
                visible: AtStyle.dark && !AtStyle.highContrastEffective
                color: Qt.rgba(1, 1, 1, 0.045)
            }
        }

        Column {
            id: sectionContent

            x: root.useCard ? 16 : 0
            y: root.useCard ? 14 : 0
            width: Math.max(0, cardFrame.width - (root.useCard ? 32 : 0))
            spacing: root.rowSpacing
        }

        // 1.2s accent highlight pulse overlay when jumped to from global search
        Rectangle {
            id: highlightOverlay

            anchors.fill: parent
            z: 5
            enabled: false
            visible: root.useCard && opacity > 0.001
            opacity: 0.0

            radius: 12
            color: AtStyle.highContrastEffective
                   ? "transparent"
                   : Utils.colorWithAlpha(AtStyle.accent, AtStyle.dark ? 0.14 : 0.09)
            border.width: AtStyle.highContrastEffective ? 2.5 : 2
            border.color: AtStyle.accent
        }

        SequentialAnimation {
            id: highlightPulseAnim

            NumberAnimation {
                target: highlightOverlay
                property: "opacity"
                from: 0.0
                to: 1.0
                duration: 180
                easing.type: Easing.OutCubic
            }
            PauseAnimation {
                duration: 520
            }
            NumberAnimation {
                target: highlightOverlay
                property: "opacity"
                from: 1.0
                to: 0.0
                duration: 500
                easing.type: Easing.InOutCubic
            }
        }

        Timer {
            id: reduceMotionHighlightTimer

            interval: 1000
            repeat: false
            onTriggered: {
                highlightOverlay.opacity = 0.0
            }
        }
    }
}
