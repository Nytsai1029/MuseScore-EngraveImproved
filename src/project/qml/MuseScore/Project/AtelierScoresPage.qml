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

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Project 1.0
import MuseScore.Atelier 1.0

import "internal/ScoresPage"

//! NOTE: the Scores workspace of the home page in the Atelier skin (pure opaque Z0 content layer):
//! elevated Hero card for the last-opened score, plus recent scores in grid or list view
FocusScope {
    id: root

    //! NOTE: safe insets clearing the floating Z1 sidebar and top toolbar capsules
    property real leftInset: 0
    property real topInset: 0

    readonly property string inputUri: "musescore://notation"
    readonly property string engraveUri: "musescore://engrave"
    readonly property string previewUri: "musescore://publish"

    readonly property real availableWidth: Math.max(320, root.width - root.leftInset)
    readonly property real contentWidth: Math.max(260, Math.min(1040, availableWidth) - 64)
    readonly property real contentX: root.leftInset + Math.round((availableWidth - contentWidth) / 2)

    readonly property string searchText: searchField.searchText.trim().toLowerCase()
    readonly property bool isSearching: Boolean(root.searchText)

    readonly property bool isListView: scoresPageModel.viewType === ScoresPageModel.List

    //! NOTE: the recent scores, without the items which the other views of the model need (new score, no results)
    readonly property var scores: {
        var result = []

        for (var i = 0; i < scoreItems.count; ++i) {
            var item = scoreItems.objectAt(i)
            if (Boolean(item) && Boolean(item.score) && Boolean(item.score.path)) {
                result.push(item.score)
            }
        }

        return result
    }

    readonly property var lastScore: root.scores.length > 0 ? root.scores[0] : null

    readonly property var shownScores: {
        if (!root.isSearching) {
            return root.scores
        }

        return root.scores.filter(function(score) {
            return String(score.name).toLowerCase().indexOf(root.searchText) !== -1
        })
    }

    function openScore(score) {
        Qt.callLater(scoresPageModel.openScore, score.path, score.name)
    }

    //! NOTE: the owner of the page opens the score in the mode (this page is gone before the score is open)
    signal openScoreInPageRequested(string scorePath, string displayName, string pageUri)

    function openScoreInPage(score, pageUri) {
        root.openScoreInPageRequested(score.path, score.name, pageUri)
    }

    NavigationSection {
        id: navSec
        name: "RecentScores"
        enabled: root.enabled && root.visible
        order: 3

        onActiveChanged: {
            if (navSec.active) {
                root.forceActiveFocus()
            }
        }
    }

    ScoresPageModel {
        id: scoresPageModel
    }

    RecentScoresModel {
        id: recentScoresModel

        Component.onCompleted: {
            load()
        }
    }

    Instantiator {
        id: scoreItems

        model: recentScoresModel

        delegate: QtObject {
            readonly property var score: model.score
        }
    }

    // Pure Z0 opaque workspace surface (strictly non-glass)
    Rectangle {
        anchors.fill: parent
        color: AtStyle.homeSurface
    }

    NavigationPanel {
        id: headerNavPanel
        name: "HomeScoresSearch"
        section: navSec
        order: 1
        direction: NavigationPanel.Horizontal
        enabled: root.enabled && root.visible
        accessible.name: qsTrc("project", "Scores")
    }

    NavigationPanel {
        id: heroNavPanel
        name: "LastOpenedScore"
        section: navSec
        order: 2
        direction: NavigationPanel.Horizontal
        enabled: root.enabled && root.visible && hero.visible
        accessible.name: qsTrc("project", "Last opened")
    }

    NavigationPanel {
        id: scoresNavPanel
        name: "RecentScoresList"
        section: navSec
        order: 3
        direction: NavigationPanel.Vertical
        enabled: root.enabled && root.visible
        accessible.name: qsTrc("project", "Recent scores list")
    }

    StyledFlickable {
        id: recentFlickable

        anchors.fill: parent
        clip: true

        contentWidth: width
        contentHeight: recentColumn.y + recentColumn.height + 44

        Column {
            id: recentColumn

            x: root.contentX
            y: root.topInset + 18
            width: root.contentWidth

            // ---------- page header: title, capsule search, and liquid view switcher ----------

            Item {
                id: titleRow

                width: parent.width
                height: 36

                StyledTextLabel {
                    anchors.left: parent.left
                    anchors.right: searchField.left
                    anchors.rightMargin: 16
                    anchors.verticalCenter: parent.verticalCenter

                    horizontalAlignment: Text.AlignLeft

                    text: qsTrc("project", "Scores")
                    font: AtStyle.font(26, Font.Bold)
                    color: AtStyle.text
                }

                SearchField {
                    id: searchField

                    anchors.right: viewToggle.left
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter

                    width: Math.max(140, Math.min(248, root.contentWidth - 220))
                    height: 30

                    hint: qsTrc("project", "Search recent scores")

                    background.color: AtStyle.controlNormal
                    background.radius: height / 2
                    background.border.color: AtStyle.dividerHairline

                    navigation.name: "Scores Search"
                    navigation.panel: headerNavPanel
                    navigation.order: 1
                    accessible.name: qsTrc("project", "Search recent scores")
                }

                AtSegmented {
                    id: viewToggle

                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter

                    pill: true
                    segmentWidth: 32
                    segmentHeight: 24
                    trackPadding: 3

                    navigationPanel: headerNavPanel
                    navigationOrderStart: 2

                    currentValue: scoresPageModel.viewType

                    model: [
                        { title: qsTrc("project", "Grid view"), value: ScoresPageModel.Grid, shape: "grid" },
                        { title: qsTrc("project", "List view"), value: ScoresPageModel.List, shape: "list" }
                    ]

                    onActivated: function(value) {
                        scoresPageModel.viewType = value
                    }
                }
            }

            // ---------- section heading ----------

            Item {
                id: listHeading

                width: parent.width
                height: 44

                StyledTextLabel {
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 10

                    text: qsTrc("project", "New & recent")
                    font: AtStyle.font(13, Font.DemiBold)
                    color: AtStyle.text2
                }

                Rectangle {
                    anchors.bottom: parent.bottom
                    width: parent.width
                    height: 1
                    color: AtStyle.dividerHairline
                }
            }

            Item {
                width: 1
                height: 20
            }

            // ---------- elevated Hero card (strictly opaque Z0 cardSurface, never glass) ----------

            Item {
                id: hero

                readonly property var score: root.lastScore
                readonly property var info: Boolean(score) ? scoresPageModel.scoreInfo(score.path) : ({})

                width: parent.width
                height: visible ? 248 + 30 : 0

                visible: Boolean(root.lastScore) && !root.isSearching

                Loader {
                    anchors.fill: card

                    active: ui.isEffectsAllowed && !AtStyle.highContrastEffective
                    visible: active

                    sourceComponent: StyledRectangularShadow {
                        radius: card.radius
                        offset.x: 0
                        offset.y: 8
                        blur: 24
                        color: AtStyle.dark ? Qt.rgba(0, 0, 0, 0.38) : Qt.rgba(15 / 255, 23 / 255, 42 / 255, 0.08)
                    }
                }

                Rectangle {
                    id: card

                    width: parent.width
                    height: 248

                    radius: AtStyle.paneRadius
                    color: AtStyle.cardSurface
                    border.width: 1
                    border.color: AtStyle.cardBorder

                    //! NOTE: concentric padded preview well — matches outer 16px radius cleanly on both GPU and software backends
                    Rectangle {
                        id: thumbnailArea

                        x: 10
                        y: 10
                        width: Math.min(356, Math.round(card.width * 0.37))
                        height: parent.height - 20

                        radius: 10
                        color: AtStyle.canvas
                        border.width: 1
                        border.color: AtStyle.dividerHairline
                        clip: true

                        //! NOTE: the top of the first page
                        Loader {
                            x: Math.round((parent.width - width) / 2)
                            y: 18
                            width: Math.min(236, parent.width - 36)
                            height: Math.round(width * 297 / 210)

                            active: hero.visible

                            sourceComponent: Item {
                                Loader {
                                    anchors.fill: parent
                                    active: ui.isEffectsAllowed && !AtStyle.highContrastEffective
                                    visible: active

                                    sourceComponent: StyledRectangularShadow {
                                        radius: 3
                                        offset.x: 0
                                        offset.y: 4
                                        blur: 14
                                        color: Qt.rgba(0, 0, 0, AtStyle.dark ? 0.42 : 0.14)
                                    }
                                }

                                Rectangle {
                                    anchors.fill: parent
                                    color: "#FFFFFF"
                                    radius: 2
                                }

                                ScoreThumbnail {
                                    anchors.fill: parent
                                    path: hero.score.path ?? ""
                                    suffix: hero.score.suffix ?? ""
                                    thumbnailUrl: hero.score.thumbnailUrl ?? ""
                                }
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor

                            onClicked: {
                                root.openScore(hero.score)
                            }
                        }
                    }

                    Column {
                        anchors.left: thumbnailArea.right
                        anchors.leftMargin: 28
                        anchors.right: parent.right
                        anchors.rightMargin: 28
                        anchors.verticalCenter: parent.verticalCenter

                        StyledTextLabel {
                            width: parent.width
                            horizontalAlignment: Text.AlignLeft

                            text: qsTrc("project", "Last opened")
                            font: AtStyle.font(11.5, Font.DemiBold)
                            color: AtStyle.text3
                        }

                        Item {
                            width: 1
                            height: 4
                        }

                        StyledTextLabel {
                            width: parent.width
                            horizontalAlignment: Text.AlignLeft
                            elide: Text.ElideRight

                            text: Boolean(hero.score) ? hero.score.name : ""
                            font: AtStyle.font(22, Font.Bold)
                            color: AtStyle.text
                        }

                        Item {
                            width: 1
                            height: 6
                        }

                        StyledTextLabel {
                            width: parent.width
                            horizontalAlignment: Text.AlignLeft
                            elide: Text.ElideRight

                            text: {
                                if (!Boolean(hero.score)) {
                                    return ""
                                }

                                var parts = []

                                if (Boolean(hero.info.composer)) {
                                    parts.push(hero.info.composer)
                                }

                                if (hero.info.partsCount > 0) {
                                    //: The number of instruments of a score
                                    parts.push(qsTrc("project", "%n instrument(s)", "", hero.info.partsCount))
                                }

                                if (Boolean(hero.score.timeSinceModified)) {
                                    //: %1 is when a score was modified, e.g. "yesterday" or a date
                                    parts.push(qsTrc("project", "Modified %1").arg(hero.score.timeSinceModified))
                                }

                                if (Boolean(hero.score.fileSize)) {
                                    parts.push(hero.score.fileSize)
                                }

                                return parts.join(" · ")
                            }

                            font: AtStyle.tabularFont(12.5)
                            color: AtStyle.text2
                        }

                        Item {
                            width: 1
                            height: 20
                        }

                        Row {
                            spacing: 8

                            AtToolButton {
                                height: 32
                                pill: true

                                checked: true
                                checkedStyle: "accentGlass"

                                text: qsTrc("appshell", "Input")
                                textFont: AtStyle.font(13, Font.DemiBold)

                                navigation.name: "OpenInInput"
                                navigation.panel: heroNavPanel
                                navigation.column: 1

                                onClicked: {
                                    root.openScoreInPage(hero.score, root.inputUri)
                                }
                            }

                            AtOutlineButton {
                                height: 32
                                pill: true

                                text: qsTrc("appshell", "Engrave")

                                navigation.name: "OpenInEngrave"
                                navigation.panel: heroNavPanel
                                navigation.column: 2

                                onClicked: {
                                    root.openScoreInPage(hero.score, root.engraveUri)
                                }
                            }

                            AtOutlineButton {
                                height: 32
                                pill: true

                                text: qsTrc("appshell", "Preview")

                                navigation.name: "OpenInPreview"
                                navigation.panel: heroNavPanel
                                navigation.column: 3

                                onClicked: {
                                    root.openScoreInPage(hero.score, root.previewUri)
                                }
                            }
                        }

                        Item {
                            width: 1
                            height: 12
                        }

                        StyledTextLabel {
                            width: parent.width
                            horizontalAlignment: Text.AlignLeft

                            text: qsTrc("project", "Opens the score straight in that mode.")
                            font: AtStyle.font(11.5)
                            color: AtStyle.text3
                        }
                    }
                }
            }

            // ---------- recent scores section ----------

            StyledTextLabel {
                width: parent.width
                height: implicitHeight + 12

                horizontalAlignment: Text.AlignLeft
                verticalAlignment: Text.AlignTop

                visible: root.shownScores.length > 0

                text: root.isSearching ? qsTrc("project", "Search results") : qsTrc("project", "Recent")
                font: AtStyle.font(13, Font.DemiBold)
                color: AtStyle.text
            }

            StyledTextLabel {
                width: parent.width
                height: 60

                visible: root.shownScores.length === 0

                text: root.isSearching ? qsTrc("global", "No results found")
                                       : qsTrc("project", "Scores which you open are listed here.")
                font: AtStyle.font(13)
                color: AtStyle.text2
            }

            // ---------- compact list view ----------

            Item {
                width: parent.width
                height: 26

                visible: root.isListView && root.shownScores.length > 0

                StyledTextLabel {
                    x: 10
                    width: parent.width - 20 - 150 - 84 - 24
                    horizontalAlignment: Text.AlignLeft

                    text: qsTrc("project", "Name")
                    font: AtStyle.font(11.5, Font.Medium)
                    color: AtStyle.text3
                }

                StyledTextLabel {
                    x: parent.width - 10 - 84 - 12 - 150
                    width: 150
                    horizontalAlignment: Text.AlignLeft

                    //: Stands for "Last time that this score was modified".
                    //: Used as the header of this column in the scores list.
                    text: qsTrc("project", "Modified")
                    font: AtStyle.font(11.5, Font.Medium)
                    color: AtStyle.text3
                }

                StyledTextLabel {
                    x: parent.width - 10 - 84
                    width: 84
                    horizontalAlignment: Text.AlignRight

                    text: qsTrc("global", "Size", "file size")
                    font: AtStyle.font(11.5, Font.Medium)
                    color: AtStyle.text3
                }

                Rectangle {
                    anchors.bottom: parent.bottom
                    width: parent.width
                    height: 1
                    color: AtStyle.dividerHairline
                }
            }

            Repeater {
                model: root.isListView ? root.shownScores : []

                delegate: Item {
                    id: row

                    readonly property var score: modelData

                    width: recentColumn.width
                    height: 42

                    Rectangle {
                        anchors.fill: parent

                        radius: AtStyle.controlRadius
                        color: rowMouseArea.pressed ? AtStyle.controlPressed
                                                    : (rowMouseArea.containsMouse ? AtStyle.controlHover : "transparent")

                        Behavior on color {
                            enabled: !AtStyle.reduceMotion
                            ColorAnimation {
                                duration: AtStyle.motionFast
                                easing.type: Easing.OutCubic
                            }
                        }

                        NavigationFocusBorder {
                            navigationCtrl: rowNav
                            border.color: AtStyle.focusRing
                            border.width: AtStyle.highContrastEffective ? 2.5 : 2
                        }
                    }

                    NavigationControl {
                        id: rowNav

                        name: "Score_" + index
                        panel: scoresNavPanel
                        row: index

                        accessible.role: MUAccessible.ListItem
                        accessible.name: row.score.name

                        onTriggered: {
                            root.openScore(row.score)
                        }

                        onActiveChanged: function(active) {
                            if (active) {
                                root.forceActiveFocus()
                            }
                        }
                    }

                    Rectangle {
                        id: rowThumbnail

                        x: 10
                        anchors.verticalCenter: parent.verticalCenter
                        width: 22
                        height: 28

                        radius: 2
                        color: "#FFFFFF"
                        border.width: 1
                        border.color: AtStyle.cardBorder

                        ScoreThumbnail {
                            anchors.fill: parent
                            anchors.margins: 1

                            path: row.score.path ?? ""
                            suffix: row.score.suffix ?? ""
                            thumbnailUrl: row.score.thumbnailUrl ?? ""
                        }
                    }

                    StyledTextLabel {
                        anchors.left: rowThumbnail.right
                        anchors.leftMargin: 12
                        anchors.verticalCenter: parent.verticalCenter
                        width: Math.max(80, parent.width - 42 - 12 - 150 - 84 - 24)

                        horizontalAlignment: Text.AlignLeft
                        elide: Text.ElideRight

                        text: row.score.name
                        font: AtStyle.font(13, Font.Medium)
                        color: AtStyle.text
                    }

                    StyledTextLabel {
                        x: parent.width - 10 - 84 - 12 - 150
                        anchors.verticalCenter: parent.verticalCenter
                        width: 150

                        horizontalAlignment: Text.AlignLeft
                        elide: Text.ElideRight

                        text: row.score.timeSinceModified ?? ""
                        font: AtStyle.tabularFont(12.5)
                        color: AtStyle.text2
                    }

                    StyledTextLabel {
                        x: parent.width - 10 - 84
                        anchors.verticalCenter: parent.verticalCenter
                        width: 84

                        horizontalAlignment: Text.AlignRight

                        text: Boolean(row.score.fileSize) ? row.score.fileSize : "–"
                        font: AtStyle.tabularFont(12.5)
                        color: AtStyle.text2
                    }

                    MouseArea {
                        id: rowMouseArea

                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor

                        onClicked: {
                            rowNav.requestActiveByInteraction()
                            root.openScore(row.score)
                        }
                    }
                }
            }

            // ---------- elevated opaque score grid view ----------

            Flow {
                width: parent.width
                spacing: 20

                visible: !root.isListView

                Repeater {
                    model: root.isListView ? [] : root.shownScores

                    delegate: Item {
                        id: gridCard

                        readonly property var score: modelData
                        readonly property bool hovered: gridMouseArea.containsMouse

                        width: 176
                        height: 278

                        NavigationControl {
                            id: gridNav

                            name: "ScoreGrid_" + index
                            panel: scoresNavPanel
                            row: index

                            accessible.role: MUAccessible.Button
                            accessible.name: gridCard.score.name

                            onTriggered: {
                                root.openScore(gridCard.score)
                            }

                            onActiveChanged: function(active) {
                                if (active) {
                                    root.forceActiveFocus()
                                }
                            }
                        }

                        Item {
                            id: cardBody

                            width: parent.width
                            height: parent.height
                            y: gridCard.hovered && !gridMouseArea.pressed && !AtStyle.reduceMotion ? -2 : 0

                            Behavior on y {
                                enabled: !AtStyle.reduceMotion
                                NumberAnimation {
                                    duration: AtStyle.motionFast
                                    easing.type: Easing.OutCubic
                                }
                            }

                            Loader {
                                anchors.fill: cardSurfaceRect

                                active: ui.isEffectsAllowed && !AtStyle.highContrastEffective
                                visible: active

                                sourceComponent: StyledRectangularShadow {
                                    radius: cardSurfaceRect.radius
                                    offset.x: 0
                                    offset.y: gridCard.hovered ? 8 : 4
                                    blur: gridCard.hovered ? 20 : 12
                                    color: AtStyle.dark ? Qt.rgba(0, 0, 0, gridCard.hovered ? 0.44 : 0.30)
                                                        : Qt.rgba(15 / 255, 23 / 255, 42 / 255, gridCard.hovered ? 0.13 : 0.07)
                                }
                            }

                            Rectangle {
                                id: cardSurfaceRect

                                anchors.fill: parent
                                radius: 12
                                color: AtStyle.cardSurface
                                border.width: 1
                                border.color: gridCard.hovered
                                              ? Utils.colorWithAlpha(AtStyle.accent, AtStyle.dark ? 0.65 : 0.48)
                                              : AtStyle.cardBorder

                                Behavior on border.color {
                                    enabled: !AtStyle.reduceMotion
                                    ColorAnimation { duration: AtStyle.motionFast }
                                }

                                NavigationFocusBorder {
                                    navigationCtrl: gridNav
                                    border.color: AtStyle.focusRing
                                    border.width: AtStyle.highContrastEffective ? 2.5 : 2
                                }
                            }

                            Rectangle {
                                id: thumbWell

                                x: 8
                                y: 8
                                width: parent.width - 16
                                height: 204

                                radius: 8
                                color: AtStyle.canvas
                                clip: true

                                Item {
                                    anchors.fill: parent
                                    anchors.margins: 8

                                    Rectangle {
                                        anchors.fill: parent
                                        color: "#FFFFFF"
                                        radius: 2
                                    }

                                    ScoreThumbnail {
                                        anchors.fill: parent
                                        path: gridCard.score.path ?? ""
                                        suffix: gridCard.score.suffix ?? ""
                                        thumbnailUrl: gridCard.score.thumbnailUrl ?? ""
                                    }
                                }
                            }

                            Column {
                                anchors.top: thumbWell.bottom
                                anchors.topMargin: 10
                                anchors.left: parent.left
                                anchors.leftMargin: 12
                                anchors.right: parent.right
                                anchors.rightMargin: 12

                                spacing: 3

                                StyledTextLabel {
                                    width: parent.width
                                    horizontalAlignment: Text.AlignLeft
                                    elide: Text.ElideRight

                                    text: gridCard.score.name
                                    font: AtStyle.font(13, Font.DemiBold)
                                    color: AtStyle.text
                                }

                                StyledTextLabel {
                                    width: parent.width
                                    horizontalAlignment: Text.AlignLeft
                                    elide: Text.ElideRight

                                    text: gridCard.score.timeSinceModified ?? ""
                                    font: AtStyle.tabularFont(11.5)
                                    color: AtStyle.text2
                                }
                            }
                        }

                        MouseArea {
                            id: gridMouseArea

                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor

                            onClicked: {
                                gridNav.requestActiveByInteraction()
                                root.openScore(gridCard.score)
                            }
                        }
                    }
                }
            }
        }
    }
}
