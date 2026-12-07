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
import QtQuick.Window

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Preferences 1.0
import MuseScore.Atelier 1.0
import Muse.Shortcuts 1.0

PreferencesPage {
    id: root

    contentFillsAvailableHeight: true

    property alias shortcutCodeKey: page.shortcutCodeKey

    function apply() {
        return page.apply()
    }

    function reset() {
        page.reset()
    }

    function findSearchField(parentItem) {
        if (!Boolean(parentItem) || !Boolean(parentItem.children)) {
            return null
        }

        var kids = parentItem.children
        for (var i = 0; i < kids.length; ++i) {
            var child = kids[i]
            if (!Boolean(child)) {
                continue
            }
            if (child.navigation !== undefined && child.navigation.name === "ShortcutSearchField") {
                return child
            }
            var nested = findSearchField(child)
            if (Boolean(nested)) {
                return nested
            }
        }

        return null
    }

    function setSearchQuery(query) {
        var field = findSearchField(page)
        if (!Boolean(field)) {
            return
        }

        var value = String(query || "")
        field.currentText = value
        if (Boolean(field.inputField)) {
            field.inputField.text = value
        }
        field.searchText = value.trim()
    }

    function scrollToSetting(sectionKey) {
        if (!root.atelierStyle) {
            return false
        }
        if (AtStyle.reduceMotion) {
            cardHighlightAnim.stop()
            cardHighlightOverlay.opacity = 1.0
            cardHighlightTimer.restart()
        } else {
            cardHighlightTimer.stop()
            cardHighlightAnim.restart()
        }
        return true
    }

    Item {
        anchors.fill: parent

        Loader {
            anchors.fill: cardBackground
            active: root.atelierStyle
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
            visible: root.atelierStyle

            radius: 12
            color: AtStyle.cardSurface
            border.width: AtStyle.highContrastEffective ? 1.5 : 1
            border.color: AtStyle.cardBorder
        }

        ShortcutsPage {
            id: page

            anchors.fill: parent
            anchors.margins: root.atelierStyle ? 16 : 0

            navigationSection: root.navigationSection
            navigationOrderStart: root.navigationOrderStart
        }

        Rectangle {
            id: cardHighlightOverlay

            anchors.fill: cardBackground
            z: 5
            enabled: false
            visible: root.atelierStyle && opacity > 0.001
            opacity: 0.0
            radius: 12
            color: AtStyle.highContrastEffective
                   ? "transparent"
                   : Utils.colorWithAlpha(AtStyle.accent, AtStyle.dark ? 0.14 : 0.09)
            border.width: AtStyle.highContrastEffective ? 2.5 : 2
            border.color: AtStyle.accent
        }

        SequentialAnimation {
            id: cardHighlightAnim

            NumberAnimation { target: cardHighlightOverlay; property: "opacity"; from: 0.0; to: 1.0; duration: 180; easing.type: Easing.OutCubic }
            PauseAnimation { duration: 520 }
            NumberAnimation { target: cardHighlightOverlay; property: "opacity"; from: 1.0; to: 0.0; duration: 500; easing.type: Easing.InOutCubic }
        }

        Timer {
            id: cardHighlightTimer
            interval: 1000
            repeat: false
            onTriggered: cardHighlightOverlay.opacity = 0.0
        }
    }
}
