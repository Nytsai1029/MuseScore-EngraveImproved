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
import QtQuick.Window

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Preferences 1.0
import MuseScore.Atelier 1.0

import "internal"

PreferencesPage {
    id: root

    contentFillsAvailableHeight: true

    Component.onCompleted: {
        preferencesModel.load()
    }

    AdvancedPreferencesModel {
        id: preferencesModel
    }

    function setSearchQuery(query) {
        topSection.setSearchText(query)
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

    ColumnLayout {
        anchors.fill: parent
        spacing: root.atelierStyle ? 12 : root.sectionsSpacing

        AdvancedTopSection {
            id: topSection
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignTop
            Layout.preferredHeight: root.atelierStyle ? 34 : 30

            navigation.section: root.navigationSection
            navigation.order: root.navigationOrderStart + 1

            onResetToDefaultRequested: {
                preferencesModel.resetToDefault()
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            Loader {
                anchors.fill: tableCard
                active: root.atelierStyle
                        && ui.isEffectsAllowed
                        && GraphicsInfo.api !== GraphicsInfo.Software
                        && !AtStyle.highContrastEffective
                visible: active

                sourceComponent: StyledRectangularShadow {
                    radius: tableCard.radius
                    offset.x: 0
                    offset.y: 2
                    blur: AtStyle.dark ? 10 : 8
                    color: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.24) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.045)
                }
            }

            Rectangle {
                id: tableCard

                anchors.fill: parent
                visible: root.atelierStyle

                radius: 12
                color: AtStyle.cardSurface
                border.width: AtStyle.highContrastEffective ? 1.5 : 1
                border.color: AtStyle.cardBorder
            }

            ValueList {
                anchors.fill: parent
                anchors.margins: root.atelierStyle ? 8 : 0

                keyRoleName: "descriptionRole"
                keyTitle: qsTrc("appshell/preferences", "Preference")
                valueRoleName: "valueRole"
                valueTitle: qsTrc("appshell/preferences", "Value")
                valueTypeRole: "typeRole"
                minValueRoleName: "minValueRole"
                maxValueRoleName: "maxValueRole"

                navigationSection: root.navigationSection
                navigationOrderStart: root.navigationOrderStart + 2

                model: SortFilterProxyModel {
                    sourceModel: preferencesModel

                    filters: [
                        FilterValue {
                            roleName: "descriptionRole"
                            roleValue: topSection.searchText
                            compareType: CompareType.Contains
                        }
                    ]
                }
            }

            Rectangle {
                id: cardHighlightOverlay

                anchors.fill: tableCard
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
}
