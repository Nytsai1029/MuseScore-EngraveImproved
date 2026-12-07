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

import Muse.Ui 1.0
import Muse.UiComponents 1.0
import MuseScore.Preferences 1.0
import MuseScore.Atelier 1.0

import "internal"

PreferencesPage {
    id: root

    AppearancePreferencesModel {
        id: appearanceModel
    }

    Component.onCompleted: {
        appearanceModel.init()
    }

    Column {
        width: parent.width
        spacing: root.sectionsSpacing

        SkinSection {
            width: parent.width

            skins: appearanceModel.skins
            currentSkinCode: appearanceModel.currentSkinCode
            restartRequired: appearanceModel.skinRestartRequired
            restartText: appearanceModel.skinRestartText
            glassAppearance: appearanceModel.glassAppearance

            navigation.section: root.navigationSection
            navigation.order: root.navigationOrderStart

            onSkinChangeRequested: function(newSkinCode) {
                appearanceModel.currentSkinCode = newSkinCode
            }

            onGlassAppearanceChangeRequested: function(newAppearance) {
                appearanceModel.glassAppearance = newAppearance
            }

            onRestartRequested: {
                root.restartRequested()
            }

            onFocusChanged: {
                if (activeFocus) {
                    root.ensureContentVisibleRequested(Qt.rect(x, y, width, height))
                }
            }
        }

        SeparatorLine {
            visible: !root.atelierStyle
        }

        ThemesSection {
            width: parent.width

            themes: appearanceModel.highContrastEnabled ? appearanceModel.highContrastThemes : appearanceModel.generalThemes
            currentThemeCode: appearanceModel.currentThemeCode
            highContrastEnabled: appearanceModel.highContrastEnabled
            isFollowSystemThemeAvailable: appearanceModel.isFollowSystemThemeAvailable
            isFollowSystemTheme: appearanceModel.isFollowSystemTheme
            accentColors: appearanceModel.accentColors
            currentAccentColorIndex: appearanceModel.currentAccentColorIndex

            navigation.section: root.navigationSection
            navigation.order: root.navigationOrderStart + 1

            onThemeChangeRequested: function(newThemeCode) {
                appearanceModel.currentThemeCode = newThemeCode
            }

            onHighContrastChangeRequested: function(enabled) {
                appearanceModel.highContrastEnabled = enabled
            }

            onSetFollowSystemThemeRequested: function(enabled) {
                appearanceModel.isFollowSystemTheme = enabled
            }

            onAccentColorChangeRequested: function(newColorIndex) {
                appearanceModel.currentAccentColorIndex = newColorIndex
            }

            onFocusChanged: {
                if (activeFocus) {
                    root.ensureContentVisibleRequested(Qt.rect(x, y, width, height))
                }
            }

            onEnsureContentVisibleRequested: function(contentRect) {
                root.ensureContentVisibleRequested(contentRect)
            }
        }

        SeparatorLine {
            visible: !root.atelierStyle && uiColorsSection.visible
        }

        UiColorsSection {
            id: uiColorsSection

            width: parent.width

            visible: appearanceModel.highContrastEnabled

            navigation.section: root.navigationSection
            //! NOTE: 3 because ThemesSection have two panels
            navigation.order: root.navigationOrderStart + 3

            onColorChangeRequested: function(newColor, propertyType) {
                appearanceModel.setNewColor(newColor, propertyType)
            }

            onFocusChanged: {
                if (activeFocus) {
                    root.ensureContentVisibleRequested(Qt.rect(x, y, width, height))
                }
            }
        }

        SeparatorLine {
            visible: !root.atelierStyle
        }

        UiFontSection {
            allFonts: appearanceModel.allFonts()
            currentFontIndex: appearanceModel.currentFontIndex
            bodyTextSize: appearanceModel.bodyTextSize

            navigation.section: root.navigationSection
            navigation.order: root.navigationOrderStart + 4

            onFontChangeRequested: function(newFontIndex) {
                appearanceModel.currentFontIndex = newFontIndex
            }

            onBodyTextSizeChangeRequested: function(newBodyTextSize) {
                appearanceModel.bodyTextSize = newBodyTextSize
            }

            onFocusChanged: {
                if (activeFocus) {
                    root.ensureContentVisibleRequested(Qt.rect(x, y, width, height))
                }
            }
        }

        // ---------- Atelier live interactive composite Background + Paper + Invert score card ----------

        Loader {
            width: parent.width
            active: root.atelierStyle
            visible: active

            sourceComponent: BaseSection {
                id: canvasPaperCard

                sectionKey: "canvasPaper"
                sectionKeys: ["background", "paper", "themeAdditionalOptions"]
                title: qsTrc("appshell/preferences", "Score canvas & paper")

                navigation.section: root.navigationSection
                navigation.order: root.navigationOrderStart + 5
                navigation.direction: NavigationPanel.Both

                ScoreCanvasPreview {
                    width: parent.width

                    backgroundUseColor: appearanceModel.backgroundUseColor
                    backgroundColor: appearanceModel.backgroundColor
                    backgroundWallpaperPath: appearanceModel.backgroundWallpaperPath

                    paperUseColor: appearanceModel.foregroundUseColor
                    paperColor: appearanceModel.foregroundColor
                    paperWallpaperPath: appearanceModel.foregroundWallpaperPath

                    scoreInversionEnabled: appearanceModel.scoreInversionEnabled

                    onScoreInversionToggleRequested: function(enabled) {
                        appearanceModel.scoreInversionEnabled = enabled
                    }
                }

                AtDivider {
                    orientation: Qt.Horizontal
                    sideMargin: 2
                    width: parent.width
                }

                // Background mode & picker
                Column {
                    width: parent.width
                    spacing: 10

                    PrefRow {
                        title: qsTrc("appshell/preferences", "Background")

                        Row {
                            spacing: 10

                            AtSegmented {
                                anchors.verticalCenter: parent.verticalCenter
                                pill: true
                                segmentWidth: 0
                                minSegmentWidth: 74
                                segmentHeight: 26
                                fontSize: 12
                                currentValue: appearanceModel.backgroundUseColor

                                navigationPanel: canvasPaperCard.navigation
                                navigationRow: 0
                                navigationOrderStart: 0
                                navigationNamePrefix: "BackgroundMode"

                                model: [
                                    { value: true, title: qsTrc("appshell/preferences", "Color") },
                                    { value: false, title: qsTrc("appshell/preferences", "Wallpaper") }
                                ]

                                onActivated: function(val) {
                                    appearanceModel.backgroundUseColor = val
                                }
                            }

                            ColorPicker {
                                anchors.verticalCenter: parent.verticalCenter
                                visible: appearanceModel.backgroundUseColor
                                width: 96
                                color: appearanceModel.backgroundColor

                                navigation.name: "BackgroundColorPicker"
                                navigation.panel: canvasPaperCard.navigation
                                navigation.row: 0
                                navigation.column: 2

                                onNewColorSelected: function(newColor) {
                                    appearanceModel.backgroundColor = newColor
                                }
                            }
                        }
                    }

                    FilePicker {
                        width: parent.width
                        visible: !appearanceModel.backgroundUseColor
                        pathFieldWidth: 0

                        dialogTitle: qsTrc("appshell/preferences", "Choose background wallpaper")
                        dir: appearanceModel.wallpapersDir()
                        filter: appearanceModel.wallpaperPathFilter()
                        path: appearanceModel.backgroundWallpaperPath

                        navigation: canvasPaperCard.navigation
                        navigationRowOrderStart: 1
                        navigationColumnOrderStart: 0

                        onPathEdited: function(newPath) {
                            appearanceModel.backgroundWallpaperPath = newPath
                        }
                    }
                }

                AtDivider {
                    orientation: Qt.Horizontal
                    sideMargin: 2
                    width: parent.width
                }

                // Paper mode & picker (dimmed when Invert score is enabled)
                Column {
                    width: parent.width
                    spacing: 10
                    enabled: !appearanceModel.scoreInversionEnabled
                    opacity: enabled ? 1.0 : 0.55

                    PrefRow {
                        title: qsTrc("appshell/preferences", "Paper")

                        Row {
                            spacing: 10

                            AtSegmented {
                                anchors.verticalCenter: parent.verticalCenter
                                pill: true
                                segmentWidth: 0
                                minSegmentWidth: 74
                                segmentHeight: 26
                                fontSize: 12
                                currentValue: appearanceModel.foregroundUseColor

                                navigationPanel: canvasPaperCard.navigation
                                navigationRow: 2
                                navigationOrderStart: 0
                                navigationNamePrefix: "PaperMode"

                                model: [
                                    { value: true, title: qsTrc("appshell/preferences", "Color") },
                                    { value: false, title: qsTrc("appshell/preferences", "Wallpaper") }
                                ]

                                onActivated: function(val) {
                                    appearanceModel.foregroundUseColor = val
                                }
                            }

                            ColorPicker {
                                anchors.verticalCenter: parent.verticalCenter
                                visible: appearanceModel.foregroundUseColor
                                width: 96
                                color: appearanceModel.foregroundColor

                                navigation.name: "PaperColorPicker"
                                navigation.panel: canvasPaperCard.navigation
                                navigation.row: 2
                                navigation.column: 2

                                onNewColorSelected: function(newColor) {
                                    appearanceModel.foregroundColor = newColor
                                }
                            }
                        }
                    }

                    FilePicker {
                        width: parent.width
                        visible: !appearanceModel.foregroundUseColor
                        pathFieldWidth: 0

                        dialogTitle: qsTrc("appshell/preferences", "Choose notepaper")
                        dir: appearanceModel.wallpapersDir()
                        filter: appearanceModel.wallpaperPathFilter()
                        path: appearanceModel.foregroundWallpaperPath

                        navigation: canvasPaperCard.navigation
                        navigationRowOrderStart: 3
                        navigationColumnOrderStart: 0

                        onPathEdited: function(newPath) {
                            appearanceModel.foregroundWallpaperPath = newPath
                        }
                    }
                }

                AtDivider {
                    orientation: Qt.Horizontal
                    sideMargin: 2
                    width: parent.width
                }

                PrefSwitchRow {
                    width: parent.width

                    text: qsTrc("appshell/preferences", "Invert score")
                    checked: appearanceModel.scoreInversionEnabled

                    navigationName: "ScoreInversionBox"
                    navigationPanel: canvasPaperCard.navigation
                    navigationRow: 4

                    onToggled: {
                        appearanceModel.scoreInversionEnabled = !appearanceModel.scoreInversionEnabled
                    }
                }

                AtDivider {
                    orientation: Qt.Horizontal
                    sideMargin: 2
                    width: parent.width
                }

                PrefRow {
                    title: qsTrc("appshell/preferences", "Reset to default")
                    description: qsTrc("appshell/preferences", "Restore default themes, glass style, fonts, and score canvas")

                    AtOutlineButton {
                        pill: true
                        shape: "reset"
                        text: qsTrc("appshell/preferences", "Reset to default")

                        navigation.name: "ResetButton"
                        navigation.panel: canvasPaperCard.navigation
                        navigation.row: 5

                        onClicked: {
                            appearanceModel.resetAppearancePreferencesToDefault()
                        }
                    }
                }
            }
        }

        // ---------- Legacy Background / Paper / Additional Options (default & dorico skins) ----------

        Loader {
            width: parent.width
            active: !root.atelierStyle
            visible: active

            sourceComponent: Column {
                width: parent.width
                spacing: root.sectionsSpacing

                SeparatorLine {}

                ColorAndWallpaperSection {
                    id: backgroundSettings

                    sectionKey: "background"
                    width: parent.width

                    title: qsTrc("appshell/preferences", "Background")
                    wallpaperDialogTitle: qsTrc("appshell/preferences", "Choose background wallpaper")
                    useColor: appearanceModel.backgroundUseColor
                    color: appearanceModel.backgroundColor
                    wallpaperPath: appearanceModel.backgroundWallpaperPath
                    wallpapersDir: appearanceModel.wallpapersDir()
                    wallpaperFilter: appearanceModel.wallpaperPathFilter()

                    navigation.section: root.navigationSection
                    navigation.order: root.navigationOrderStart + 5

                    onUseColorChangeRequested: function(newValue) {
                        appearanceModel.backgroundUseColor = newValue
                    }

                    onColorChangeRequested: function(newColor) {
                        appearanceModel.backgroundColor = newColor
                    }

                    onWallpaperPathChangeRequested: function(newWallpaperPath) {
                        appearanceModel.backgroundWallpaperPath = newWallpaperPath
                    }

                    onFocusChanged: {
                        if (activeFocus) {
                            root.ensureContentVisibleRequested(Qt.rect(x, y, width, height))
                        }
                    }
                }

                SeparatorLine {}

                ColorAndWallpaperSection {
                    id: paperSettings

                    sectionKey: "paper"
                    width: parent.width

                    enabled: !appearanceModel.scoreInversionEnabled
                    opacityOverride: paperSettings.enabled ? 1.0 : 0.6

                    title: qsTrc("appshell/preferences", "Paper")
                    wallpaperDialogTitle: qsTrc("appshell/preferences", "Choose notepaper")
                    useColor: appearanceModel.foregroundUseColor
                    color: appearanceModel.foregroundColor
                    wallpaperPath: appearanceModel.foregroundWallpaperPath
                    wallpapersDir: appearanceModel.wallpapersDir()
                    wallpaperFilter: appearanceModel.wallpaperPathFilter()

                    navigation.section: root.navigationSection
                    navigation.order: root.navigationOrderStart + 6

                    onUseColorChangeRequested: function(newValue) {
                        appearanceModel.foregroundUseColor = newValue
                    }

                    onColorChangeRequested: function(newColor) {
                        appearanceModel.foregroundColor = newColor
                    }

                    onWallpaperPathChangeRequested: function(newWallpaperPath) {
                        appearanceModel.foregroundWallpaperPath = newWallpaperPath
                    }

                    onFocusChanged: {
                        if (activeFocus) {
                            root.ensureContentVisibleRequested(Qt.rect(x, y, width, height))
                        }
                    }
                }

                SeparatorLine {}

                ThemeAdditionalOptionsSection {
                    scoreInversionEnabled: appearanceModel.scoreInversionEnabled

                    navigation.section: root.navigationSection
                    navigation.order: root.navigationOrderStart + 7

                    onResetThemeToDefaultRequested: {
                        appearanceModel.resetAppearancePreferencesToDefault()
                    }

                    onFocusChanged: {
                        if (activeFocus) {
                            root.ensureContentVisibleRequested(Qt.rect(x, y, width, height))
                        }
                    }

                    onScoreInversionEnableChangeRequested: function(enable) {
                        appearanceModel.scoreInversionEnabled = enable
                    }
                }
            }
        }
    }
}
