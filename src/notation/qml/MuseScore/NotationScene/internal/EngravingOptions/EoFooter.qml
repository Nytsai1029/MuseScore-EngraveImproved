/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited and others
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

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Atelier 1.0

//! NOTE: the floating Liquid Glass capsule footer of the Engraving Options studio:
//! Reset all (with 2-click safety), Apply to all parts, Live score sync pause/batch controls, Cancel and OK.
//! Transparent root: rendered inside an AtGlassSurface(tier: "pill") in EngravingOptionsDialog.
Item {
    id: root

    required property var optionsModel
    required property int modifiedCount
    required property var navigationPanel

    signal acceptClicked()
    signal cancelClicked()

    onModifiedCountChanged: {
        if (root.modifiedCount === 0) {
            resetAllButton.isArmed = false
            disarmTimer.stop()
        }
    }

    height: 50

    Row {
        id: leftCluster

        anchors.left: parent.left
        anchors.leftMargin: 12
        anchors.verticalCenter: parent.verticalCenter

        spacing: 8

        //! NOTE: all the options are reset with the second click, so that it is not done by mistake
        AtOutlineButton {
            id: resetAllButton

            property bool isArmed: false

            height: 30
            pill: true
            shape: "reset"
            enabled: root.modifiedCount > 0 || isArmed

            text: isArmed ? qsTrc("notation/engravingoptions", "Click again to reset all options")
                          : (root.modifiedCount > 0
                             ? qsTrc("notation/engravingoptions", "Reset all (%1)").arg(root.modifiedCount)
                             : qsTrc("notation/engravingoptions", "Reset all to defaults"))
            textFont: AtStyle.font(12, Font.Medium)
            toolTipTitle: qsTrc("notation/engravingoptions",
                                "Sets all the options to their defaults, except the page size and margins, " +
                                "staff size, concert pitch and multimeasure rests")

            navigation.panel: root.navigationPanel
            navigation.column: 1
            navigation.name: "ResetAll"

            onClicked: {
                if (isArmed) {
                    isArmed = false
                    root.optionsModel.resetAllValues()
                    return
                }

                isArmed = true
                disarmTimer.restart()
            }

            Timer {
                id: disarmTimer

                interval: 4000

                onTriggered: {
                    resetAllButton.isArmed = false
                }
            }
        }

        AtOutlineButton {
            height: 30
            pill: true
            visible: root.optionsModel.canApplyToAllParts

            text: qsTrc("notation/editstyle", "Apply to all parts")
            textFont: AtStyle.font(12, Font.Medium)

            navigation.panel: root.navigationPanel
            navigation.column: 2
            navigation.name: "ApplyToAllParts"

            onClicked: {
                root.optionsModel.applyToAllParts()
            }
        }

        AtDivider {
            anchors.verticalCenter: parent.verticalCenter
            lineHeight: 18
            sideMargin: 2
            visible: liveSyncCluster.visible
        }

        Row {
            id: liveSyncCluster

            anchors.verticalCenter: parent.verticalCenter
            spacing: 7
            visible: (!root.optionsModel.liveScoreSync && root.optionsModel.pendingChangesCount > 0)
                     || root.width >= (root.optionsModel.canApplyToAllParts ? 680 : 520)

            AtSwitch {
                id: liveSyncSwitch

                anchors.verticalCenter: parent.verticalCenter
                checked: root.optionsModel.liveScoreSync

                navigation.panel: root.navigationPanel
                navigation.column: 3
                navigation.name: "LiveScoreSync"
                navigation.accessible.name: qsTrc("notation/engravingoptions", "Live score sync")

                onToggled: {
                    root.optionsModel.liveScoreSync = !root.optionsModel.liveScoreSync
                }
            }

            StyledTextLabel {
                anchors.verticalCenter: parent.verticalCenter
                visible: !resetAllButton.isArmed
                         && root.width >= (root.optionsModel.canApplyToAllParts ? 820 : 640)
                text: qsTrc("notation/engravingoptions", "Live sync")
                font: AtStyle.font(12, Font.Medium)
                color: root.optionsModel.liveScoreSync ? AtStyle.text2 : AtStyle.warning

                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onContainsMouseChanged: {
                        if (containsMouse) {
                            ui.tooltip.show(parent,
                                            qsTrc("notation/engravingoptions",
                                                  "Update the open score immediately on each change. Turn off on large scores to batch edits until applied."))
                        } else {
                            ui.tooltip.hide(parent)
                        }
                    }
                    onClicked: {
                        root.optionsModel.liveScoreSync = !root.optionsModel.liveScoreSync
                    }
                }
            }

            AtToolButton {
                anchors.verticalCenter: parent.verticalCenter
                height: 26
                pill: true
                checked: true
                checkedStyle: "soft"

                visible: !root.optionsModel.liveScoreSync && root.optionsModel.pendingChangesCount > 0

                text: qsTrc("notation/engravingoptions", "Apply (%1)").arg(root.optionsModel.pendingChangesCount)
                textFont: AtStyle.tabularFont(12, Font.DemiBold)
                toolTipTitle: qsTrc("notation/engravingoptions", "Apply buffered style edits to the score now")

                navigation.panel: root.navigationPanel
                navigation.column: 4
                navigation.name: "ApplyPendingChanges"

                onClicked: {
                    root.optionsModel.applyPendingChanges()
                }
            }
        }
    }

    Row {
        id: rightCluster

        anchors.right: parent.right
        anchors.rightMargin: 12
        anchors.verticalCenter: parent.verticalCenter

        spacing: 8

        AtOutlineButton {
            width: Math.max(84, implicitWidth)
            height: 30
            pill: true

            text: qsTrc("global", "Cancel")
            textFont: AtStyle.font(13, Font.Medium)

            navigation.panel: root.navigationPanel
            navigation.column: 5
            navigation.name: "Cancel"

            onClicked: {
                root.cancelClicked()
            }
        }

        AtToolButton {
            width: Math.max(88, implicitWidth)
            height: 30
            pill: true

            checked: true
            checkedStyle: "accentGlass"

            text: qsTrc("global", "OK")
            textFont: AtStyle.font(13, Font.DemiBold)

            navigation.panel: root.navigationPanel
            navigation.column: 6
            navigation.name: "OK"

            onClicked: {
                root.acceptClicked()
            }
        }
    }
}
