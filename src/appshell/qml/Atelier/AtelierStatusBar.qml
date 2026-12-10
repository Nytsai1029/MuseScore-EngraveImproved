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

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.AppShell 1.0
import MuseScore.Atelier 1.0
import MuseScore.NotationScene 1.0

//! NOTE: two detached floating bottom Liquid Glass pills positioned over the center canvas span:
//! left semantic selection pill (auto-hides when empty) and right view/zoom control pill.
Item {
    id: root

    property var glassBackdrop: null
    property var glassPopover: null

    property NavigationSection navigationSection: NavigationSection {
        name: "NotationStatusBar"
        enabled: root.enabled && root.visible
        order: 8
    }

    //! NOTE: raw accessibility string kept intact for Properties header parsing
    //! (e.g. "Note; Pitch: F5; Duration: Half; …", empty if nothing is selected)
    readonly property string selectionInfo: model.accessibilityInfo

    //! NOTE: concise middle-dot formatted selection summary for the floating left pill
    readonly property string formattedSelectionInfo: {
        if (!Boolean(root.selectionInfo)) {
            return ""
        }

        var rawParts = String(root.selectionInfo).split(/[;；]\s*/)
        var formatted = []
        for (var i = 0; i < rawParts.length; ++i) {
            var part = rawParts[i].trim()
            if (!part) {
                continue
            }

            // Strip redundant Pitch/Duration prefixes in EN/zh_CN while preserving meaningful labels
            part = part.replace(/^(?:Pitch|Duration|音高|时值)\s*[:：]\s*/i, "")
            part = part.replace(/\s*[:：]\s*/, " ")
            formatted.push(part)
        }

        return formatted.join(" · ")
    }

    property bool isEngrave: false

    height: AtStyle.statusBarHeight

    NotationStatusBarModel {
        id: model
    }

    EngraveModeModel {
        id: engraveModel

        Component.onCompleted: {
            load()
        }
    }

    LayoutConsistencyModel {
        id: consistencyModel

        Component.onCompleted: {
            load()
        }
    }

    NavigationPanel {
        id: navPanel
        name: "NotationStatusBar"
        section: root.navigationSection
        order: 0
        direction: NavigationPanel.Horizontal
        enabled: root.enabled && root.visible
    }

    // ---------- Unified Liquid Glass cluster for left selection pill + right view/zoom pill ----------

    AtGlassGroup {
        id: statusGlassGroup

        anchors.fill: parent

        tier: "pill"
        backdrop: root.glassBackdrop
        mergeK: 15.0
        interactive: true
        shapes: [leftPill, rightPill]

        // Left floating semantic status pill (condenses with bouncy spring when selection appears)
        Item {
            id: leftPill

            readonly property real maxAvailableWidth: Math.max(0, root.width - rightPill.width - AtStyle.chromeGap)
            readonly property bool shouldShow: Boolean(root.formattedSelectionInfo) && maxAvailableWidth >= 72

            AtSpring {
                id: leftPillSpring
                target: leftPill.shouldShow ? 1.0 : 0.0
                preset: leftPill.shouldShow ? AtStyle.springBouncy : AtStyle.springSmooth
            }

            PointHandler {
                id: leftPillPress
                enabled: !AtStyle.highContrastEffective
                acceptedButtons: Qt.LeftButton
            }

            AtSpring {
                id: leftPillPressSpring
                target: (leftPillPress.active && !AtStyle.reduceMotion) ? 1.04 : 1.0
                preset: leftPillPress.active ? AtStyle.springPress : AtStyle.springBouncy
            }

            readonly property real showVal: Math.max(0.0, Math.min(1.0, leftPillSpring.value))

            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter

            width: Math.min(maxAvailableWidth, selectionLabel.implicitWidth + 24)
            height: AtStyle.statusBarHeight

            visible: showVal > 0.02
            enabled: shouldShow
            scale: (AtStyle.reduceMotion ? 1.0 : Math.max(0.05, 0.25 + 0.75 * leftPillSpring.value)) * leftPillPressSpring.value

            MouseArea {
                anchors.fill: parent
                hoverEnabled: true
                acceptedButtons: Qt.AllButtons

                onWheel: function(wheel) {
                    wheel.accepted = true
                }

                onContainsMouseChanged: {
                    if (selectionLabel.truncated && containsMouse) {
                        ui.tooltip.show(leftPill, root.formattedSelectionInfo, "", "")
                    } else {
                        ui.tooltip.hide(leftPill)
                    }
                }
            }

            StyledTextLabel {
                id: selectionLabel

                anchors.left: parent.left
                anchors.leftMargin: 12
                anchors.right: parent.right
                anchors.rightMargin: 12
                anchors.verticalCenter: parent.verticalCenter

                opacity: Math.max(0.0, Math.min(1.0, (leftPill.showVal - 0.30) / 0.60))
                horizontalAlignment: Text.AlignLeft
                elide: Text.ElideRight

                text: root.formattedSelectionInfo
                font: AtStyle.tabularFont(11.5, Font.Medium)
                color: AtStyle.text2
            }
        }

        // Right floating view & zoom pill
        Item {
            id: rightPill

            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter

            width: Math.min(root.width, controls.implicitWidth + 6)
            height: AtStyle.statusBarHeight

            PointHandler {
                id: rightPillPress
                enabled: !AtStyle.highContrastEffective
                acceptedButtons: Qt.LeftButton
            }

            AtSpring {
                id: rightPillPressSpring
                target: (rightPillPress.active && !AtStyle.reduceMotion) ? 1.032 : 1.0
                preset: rightPillPress.active ? AtStyle.springPress : AtStyle.springBouncy
            }

            scale: rightPillPressSpring.value

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons
                onWheel: function(wheel) { wheel.accepted = true }
            }

            Row {
                id: controls

            anchors.centerIn: parent
            spacing: 2

            AtToolButton {
                id: consistencyButton

                anchors.verticalCenter: parent.verticalCenter
                radius: height / 2
                height: 24

                visible: consistencyModel.hasDifferences && !consistencyModel.isDismissed
                enabled: visible

                shape: "warning"
                shapeColor: AtStyle.guide
                contentColor: AtStyle.guide
                //: %n is the number of places where the layout differs from the saved one
                text: qsTrc("notation/layoutconsistency", "Layout differs from the saved one (%n place(s))", "",
                            consistencyModel.differenceCount)
                textFont: AtStyle.font(11.5, Font.Medium)

                checked: consistencyPopup.isOpened
                checkedStyle: "soft"

                navigation.name: "LayoutConsistency"
                navigation.panel: navPanel
                navigation.order: 0
                navigation.enabled: visible

                onVisibleChanged: {
                    if (!visible && consistencyPopup.isOpened) {
                        consistencyPopup.close()
                    }
                }

                onClicked: {
                    consistencyPopup.toggleOpened()
                }

                StyledPopupView {
                    id: consistencyPopup

                    objectName: "LayoutConsistencyPopup"
                    placementPolicies: PopupView.PreferAbove
                    margins: 12
                    contentWidth: 356
                    contentHeight: popupContent.implicitHeight
                    navigationSection.name: "LayoutConsistencyPopup"

                    Column {
                        id: popupContent

                        width: 356
                        spacing: 10

                        NavigationPanel {
                            id: popupNavPanel

                            name: "LayoutConsistencyList"
                            section: consistencyPopup.navigationSection
                            order: 1
                            direction: NavigationPanel.Vertical
                            enabled: consistencyPopup.isOpened
                        }

                        StyledTextLabel {
                            width: parent.width
                            horizontalAlignment: Text.AlignLeft
                            wrapMode: Text.WordWrap

                            text: {
                                if (consistencyModel.isSameProgram) {
                                    return qsTrc("notation/layoutconsistency",
                                                 "After opening, this score is not laid out as it was when it was "
                                                 + "saved. This is a defect of the program; the places are listed below.")
                                }
                                if (Boolean(consistencyModel.savedProgram)) {
                                    return qsTrc("notation/layoutconsistency",
                                                 "This score was saved by another version (%1). Its layout has changed "
                                                 + "in the places listed below.").arg(consistencyModel.savedProgram)
                                }
                                return qsTrc("notation/layoutconsistency",
                                             "This score was saved by another version. Its layout has changed in the "
                                             + "places listed below.")
                            }
                            font: AtStyle.font(12)
                            color: AtStyle.text
                        }

                        Rectangle {
                            width: parent.width
                            height: 1
                            color: AtStyle.dividerHairline
                        }

                        StyledListView {
                            id: diffList

                            width: parent.width
                            height: Math.min(contentHeight, 322)
                            topMargin: 2
                            bottomMargin: 2
                            clip: true
                            spacing: 2

                            model: consistencyModel.differences

                            delegate: Rectangle {
                                id: diffRow

                                required property var modelData
                                required property int index

                                readonly property bool locatable: Boolean(modelData.canLocate)

                                x: 2
                                width: diffList.width - 4
                                height: rowColumn.implicitHeight + 10
                                radius: AtStyle.controlRadius
                                color: locatable && rowMouse.pressed ? AtStyle.controlPressed
                                       : (locatable && rowMouse.containsMouse ? AtStyle.controlHover : "transparent")

                                NavigationControl {
                                    id: rowNav

                                    name: "LayoutDiff_" + diffRow.index
                                    panel: popupNavPanel
                                    row: diffRow.index
                                    enabled: diffRow.locatable && consistencyPopup.isOpened
                                    accessible.role: MUAccessible.Button
                                    accessible.name: Boolean(diffRow.modelData.title)
                                                     ? diffRow.modelData.title + ": " + diffRow.modelData.detail
                                                     : diffRow.modelData.detail

                                    onTriggered: {
                                        consistencyModel.locate(diffRow.index)
                                        consistencyPopup.close()
                                    }
                                }

                                NavigationFocusBorder {
                                    navigationCtrl: rowNav
                                    border.color: AtStyle.focusRing
                                    border.width: AtStyle.highContrastEffective ? 2.5 : 2
                                }

                                Column {
                                    id: rowColumn

                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.leftMargin: 8
                                    anchors.rightMargin: 8
                                    anchors.verticalCenter: parent.verticalCenter
                                    spacing: 2

                                    StyledTextLabel {
                                        width: parent.width
                                        horizontalAlignment: Text.AlignLeft
                                        wrapMode: Text.WordWrap
                                        visible: Boolean(diffRow.modelData.title)

                                        text: diffRow.modelData.title
                                        font: AtStyle.font(11.5, Font.Medium)
                                        color: AtStyle.text
                                    }

                                    StyledTextLabel {
                                        width: parent.width
                                        horizontalAlignment: Text.AlignLeft
                                        wrapMode: Text.WordWrap

                                        text: diffRow.modelData.detail
                                        font: AtStyle.font(11.5)
                                        color: AtStyle.text2
                                    }
                                }

                                MouseArea {
                                    id: rowMouse

                                    anchors.fill: parent
                                    hoverEnabled: diffRow.locatable
                                    enabled: diffRow.locatable
                                    cursorShape: diffRow.locatable ? Qt.PointingHandCursor : Qt.ArrowCursor

                                    onClicked: {
                                        consistencyModel.locate(diffRow.index)
                                        consistencyPopup.close()
                                    }
                                }
                            }
                        }

                        StyledTextLabel {
                            width: parent.width
                            horizontalAlignment: Text.AlignLeft
                            wrapMode: Text.WordWrap
                            visible: consistencyModel.differenceCount > consistencyModel.differences.length

                            //: %1 is the number of displayed places, %2 is the total number of differences
                            text: qsTrc("notation/layoutconsistency", "Showing the first %1 of %2 places.")
                                  .arg(consistencyModel.differences.length)
                                  .arg(consistencyModel.differenceCount)
                            font: AtStyle.font(11.5)
                            color: AtStyle.text3
                        }

                        Rectangle {
                            width: parent.width
                            height: 1
                            color: AtStyle.dividerHairline
                        }

                        Item {
                            width: parent.width
                            height: dismissButton.height

                            AtToolButton {
                                id: dismissButton

                                anchors.right: parent.right
                                height: 26
                                radius: AtStyle.controlRadius

                                text: qsTrc("notation/layoutconsistency", "Do not show again for this score")
                                textFont: AtStyle.font(11.5, Font.Medium)
                                contentColor: AtStyle.text2

                                navigation.name: "DismissLayoutConsistency"
                                navigation.panel: popupNavPanel
                                navigation.row: 1000

                                onClicked: {
                                    consistencyPopup.close()
                                    consistencyModel.dismiss()
                                }
                            }
                        }
                    }
                }
            }

            AtDivider {
                anchors.verticalCenter: parent.verticalCenter
                visible: consistencyButton.visible
                lineHeight: 14
                sideMargin: 3
            }

            StyledTextLabel {
                id: engraveStepLabel

                anchors.verticalCenter: parent.verticalCenter
                leftPadding: 9
                rightPadding: 3
                visible: root.isEngrave && !consistencyButton.visible && root.width >= 540

                //: %1 is the current Engrave nudge step in staff spaces (e.g. 0.1)
                text: Qt.platform.os === "osx"
                      ? qsTrc("appshell", "Nudge %1 sp · ⌘ 1 sp · ⇧ 0.25 sp").arg(Number(engraveModel.nudgeStep))
                      : qsTrc("appshell", "Nudge %1 sp · Ctrl 1 sp · Shift 0.25 sp").arg(Number(engraveModel.nudgeStep))
                font: AtStyle.tabularFont(11.5, Font.Medium)
                color: AtStyle.text3
            }

            AtDivider {
                anchors.verticalCenter: parent.verticalCenter
                visible: engraveStepLabel.visible
                lineHeight: 14
                sideMargin: 3
            }

            AtToolButton {
                anchors.verticalCenter: parent.verticalCenter
                radius: height / 2
                height: 24

                shape: "concert-pitch"
                text: model.concertPitchItem.title
                textFont: AtStyle.font(11.5, Font.Medium)

                checked: model.concertPitchItem.checked
                checkedStyle: "soft"
                enabled: model.concertPitchItem.enabled

                toolTipTitle: model.concertPitchItem.title
                toolTipDescription: model.concertPitchItem.description

                navigation.name: "ConcertPitch"
                navigation.panel: navPanel
                navigation.order: 1

                onClicked: {
                    model.toggleConcertPitch()
                }
            }

            AtToolButton {
                id: viewModeButton

                anchors.verticalCenter: parent.verticalCenter
                radius: height / 2
                height: 24

                text: Boolean(model.currentViewMode) ? model.currentViewMode.title : ""
                textFont: AtStyle.font(11.5, Font.Medium)
                hasMenuArrow: true

                checked: root.glassPopover
                         ? (root.glassPopover.isOpened && root.glassPopover.anchorItem === viewModeButton)
                         : viewModeMenu.isMenuOpened
                checkedStyle: "soft"

                navigation.name: "ViewMode"
                navigation.panel: navPanel
                navigation.order: 2

                onClicked: {
                    if (root.glassPopover) {
                        root.glassPopover.toggleMenu(viewModeButton, model.availableViewModeList, function(itemId) {
                            model.setCurrentViewMode(itemId)
                        }, { placement: "above", align: "center", minWidth: 152 })
                    } else {
                        viewModeMenu.toggleOpened(model.availableViewModeList)
                    }
                }

                StyledMenuLoader {
                    id: viewModeMenu

                    onHandleMenuItem: function(itemId) {
                        model.setCurrentViewMode(itemId)
                    }
                }
            }

            AtDivider {
                anchors.verticalCenter: parent.verticalCenter
                lineHeight: 14
                sideMargin: 3
            }

            AtToolButton {
                anchors.verticalCenter: parent.verticalCenter
                pill: true
                width: 24
                height: 24

                shape: "minus"
                enabled: model.zoomEnabled && model.currentZoomPercentage > model.minZoomPercentage()

                toolTipTitle: qsTrc("notation", "Zoom out")

                navigation.name: "ZoomOut"
                navigation.panel: navPanel
                navigation.order: 3

                onClicked: {
                    model.zoomOut()
                }
            }

            AtToolButton {
                id: zoomButton

                anchors.verticalCenter: parent.verticalCenter
                radius: height / 2
                width: Math.max(44, implicitWidth)
                height: 24

                text: model.currentZoomPercentage + "%"
                textFont: AtStyle.tabularFont(11.5, Font.Medium)
                contentColor: AtStyle.text
                enabled: model.zoomEnabled

                checked: root.glassPopover
                         ? (root.glassPopover.isOpened && root.glassPopover.anchorItem === zoomButton)
                         : zoomMenu.isMenuOpened
                checkedStyle: "soft"

                toolTipTitle: qsTrc("notation", "Zoom")

                navigation.name: "Zoom"
                navigation.panel: navPanel
                navigation.order: 4

                onClicked: {
                    if (root.glassPopover) {
                        root.glassPopover.toggleMenu(zoomButton, model.availableZoomList, function(itemId) {
                            model.setCurrentZoom(itemId)
                        }, { placement: "above", align: "right", minWidth: 132 })
                    } else {
                        zoomMenu.toggleOpened(model.availableZoomList)
                    }
                }

                StyledMenuLoader {
                    id: zoomMenu

                    onHandleMenuItem: function(itemId) {
                        model.setCurrentZoom(itemId)
                    }
                }
            }

            AtToolButton {
                anchors.verticalCenter: parent.verticalCenter
                pill: true
                width: 24
                height: 24

                shape: "plus"
                enabled: model.zoomEnabled && model.currentZoomPercentage < model.maxZoomPercentage()

                toolTipTitle: qsTrc("notation", "Zoom in")

                navigation.name: "ZoomIn"
                navigation.panel: navPanel
                navigation.order: 5

                onClicked: {
                    model.zoomIn()
                }
            }
        }
        }
    }
}
