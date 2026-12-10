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

import MuseScore.FontDesign 1.0

//! NOTE: Font design workspace with full-bleed Z0 glyph canvas and detached Z1 Liquid Glass chrome
Item {
    id: root

    required property AtelierShellView shell

    readonly property Item backdropSourceItem: z0Backdrop
    readonly property var glassBackdrop: Boolean(root.shell) ? root.shell.glassBackdrop : null

    readonly property string pageUri: "musescore://fontdesign"

    readonly property string leftPaneName: "fontDesignGlyphBrowserPanel"
    readonly property string leftPaneTitle: qsTrc("appshell", "Glyphs")
    readonly property string rightPaneName: "fontDesignInspectorPanel"
    readonly property string rightPaneTitle: qsTrc("appshell", "Properties")

    readonly property var fontModel: central.model
    readonly property var glyphCanvas: central.glyphCanvas
    readonly property bool hasFont: Boolean(root.fontModel) && root.fontModel.hasProject

    readonly property bool leftPaneOpen: root.hasFont && root.isOpen(root.leftPaneName)
    readonly property bool rightPaneOpen: root.hasFont && root.isOpen(root.rightPaneName)

    readonly property real centerLeft: root.leftPaneOpen
                                       ? (AtStyle.windowMargin + leftPane.width + AtStyle.chromeGap)
                                       : AtStyle.windowMargin
    readonly property real centerRight: root.rightPaneOpen
                                        ? (AtStyle.windowMargin + rightPane.width + AtStyle.chromeGap)
                                        : AtStyle.windowMargin
    readonly property real centerWidth: Math.max(0, root.width - centerLeft - centerRight)

    //! NOTE: what the toolbar of the window shows for this page (hosted inside AtelierToolBar pills)
    readonly property string toolBarTitle: root.hasFont ? root.fontModel.projectTitle : qsTrc("appshell", "Font design")
    readonly property bool toolBarModified: root.hasFont && root.fontModel.isDirty
    readonly property string toolBarSubtitle: root.hasFont ? qsTrc("appshell", "Font design") : ""
    readonly property Component toolBarCenter: root.hasFont ? toolsComp : null
    readonly property Component toolBarRight: root.hasFont ? fileActionsComp : null

    function isOpen(name) {
        return root.shell.isPanelOpen(root.pageUri, name, root.shell.panelsRevision)
    }

    function markBackdropDirty(burstMs) {
        if (root.glassBackdrop) {
            root.glassBackdrop.markDirty(burstMs)
        }
    }

    onHasFontChanged: markBackdropDirty(260)

    Connections {
        target: root.glyphCanvas
        ignoreUnknownSignals: true

        function onPaintRevisionChanged() { root.markBackdropDirty(320) }
    }

    Binding {
        target: root.glyphCanvas
        property: "mipmapEnabled"
        value: Boolean(root.glassBackdrop) && root.glassBackdrop.active
        when: Boolean(root.glyphCanvas)
    }

    property NavigationSection toolsNavSec: NavigationSection {
        name: "FontDesignTools"
        enabled: root.visible
        order: 2
    }

    Component.onCompleted: {
        root.shell.declarePanel(root.pageUri, root.leftPaneName, true)
        root.shell.declarePanel(root.pageUri, root.rightPaneName, true)
    }

    // ---------- the tools (hosted inside AtelierToolBar center pill — zero nested glass) ----------

    Component {
        id: toolsComp

        Row {
            spacing: 2

            Repeater {
                //! NOTE: the values of GlyphCanvas.Tool
                model: [
                    { tool: 0, kind: "select", title: qsTrc("fontdesign", "Select / move (V)") },
                    { tool: 1, kind: "node", title: qsTrc("fontdesign", "Edit nodes (A)") },
                    { tool: 2, kind: "pen", title: qsTrc("fontdesign", "Pen — straight (P)") },
                    { tool: 5, kind: "curvepen", title: qsTrc("fontdesign", "Pen — curve (C)") },
                    { tool: 3, kind: "rect", title: qsTrc("fontdesign", "Rectangle (R)") },
                    { tool: 4, kind: "ellipse", title: qsTrc("fontdesign", "Ellipse (E)") }
                ]

                delegate: AtToolButton {
                    readonly property bool isCurrent: Boolean(root.glyphCanvas) && root.glyphCanvas.tool === modelData.tool

                    width: 32
                    height: AtStyle.toolbarButtonSize
                    pill: true

                    checked: isCurrent
                    checkedStyle: "raised"

                    toolTipTitle: modelData.title

                    navigation.name: "Tool_" + modelData.kind
                    navigation.accessible.name: modelData.title

                    onClicked: {
                        root.glyphCanvas.tool = modelData.tool
                        root.glyphCanvas.forceActiveFocus()
                    }

                    FontToolIcon {
                        anchors.centerIn: parent
                        kind: modelData.kind
                        strokeColor: parent.isCurrent ? AtStyle.text : AtStyle.text2
                    }
                }
            }
        }
    }

    // ---------- the history and the file (hosted inside AtelierToolBar right pill — zero nested glass) ----------

    Component {
        id: fileActionsComp

        Row {
            spacing: 2

            AtToolButton {
                anchors.verticalCenter: parent.verticalCenter
                pill: true

                shape: "undo"
                enabled: root.fontModel.canUndo

                toolTipTitle: qsTrc("fontdesign", "Undo")
                toolTipShortcut: "Ctrl+Z"

                onClicked: {
                    root.fontModel.undo()
                }
            }

            AtToolButton {
                anchors.verticalCenter: parent.verticalCenter
                pill: true

                shape: "redo"
                enabled: root.fontModel.canRedo

                toolTipTitle: qsTrc("fontdesign", "Redo")
                toolTipShortcut: "Ctrl+Shift+Z"

                onClicked: {
                    root.fontModel.redo()
                }
            }

            AtDivider {
                anchors.verticalCenter: parent.verticalCenter
                lineHeight: 16
                sideMargin: 4
            }

            AtToolButton {
                anchors.verticalCenter: parent.verticalCenter
                pill: true

                text: qsTrc("fontdesign", "Check font")
                textFont: AtStyle.font(12.5, Font.Medium)
                contentColor: AtStyle.text

                toolTipTitle: qsTrc("fontdesign", "Check font (SMuFL validation)")

                onClicked: {
                    root.fontModel.openLintDialog()
                }
            }

            AtToolButton {
                anchors.verticalCenter: parent.verticalCenter
                pill: true

                text: qsTrc("fontdesign", "Save")
                textFont: AtStyle.font(12.5, Font.Medium)
                contentColor: AtStyle.text

                toolTipTitle: qsTrc("fontdesign", "Save font")
                toolTipShortcut: "Ctrl+S"

                onClicked: {
                    root.fontModel.save()
                }
            }

            AtToolButton {
                anchors.verticalCenter: parent.verticalCenter
                pill: true

                text: qsTrc("fontdesign", "Export…")
                textFont: AtStyle.font(12.5, Font.Medium)
                contentColor: AtStyle.text

                toolTipTitle: qsTrc("fontdesign", "Export font as…")

                onClicked: {
                    root.fontModel.exportFontAs()
                }
            }

            Item {
                width: 4
                height: 1
            }

            AtToolButton {
                anchors.verticalCenter: parent.verticalCenter
                pill: true

                checked: true
                checkedStyle: "accentGlass"

                text: qsTrc("fontdesign", "Install")
                textFont: AtStyle.font(12.5, Font.DemiBold)

                toolTipTitle: qsTrc("fontdesign", "Install to MuseScore music fonts folder")

                onClicked: {
                    root.fontModel.installToMuseScore()
                }
            }
        }
    }

    // ---------- Z0: full-bleed non-glass glyph editing canvas ----------

    Item {
        id: z0Backdrop

        anchors.fill: parent

        Rectangle {
            anchors.fill: parent
            color: AtStyle.canvas
        }

        FontDesignCentral {
            id: central

            anchors.fill: parent
            chromeVisible: false
        }
    }

    // ---------- Z1: detached floating Liquid Glass chrome ----------

    Item {
        id: z1Chrome

        anchors.fill: parent
        z: 10

        // ----- top centered floating contour tool island -----

        AtGlassSurface {
            id: strip

            tier: "strip"
            backdrop: root.glassBackdrop
            radius: AtStyle.stripRadius

            readonly property real maxAllowedWidth: Math.max(120, root.centerWidth - 16)

            x: Math.round(root.centerLeft + (root.centerWidth - width) / 2)
            y: AtStyle.toolBarHeight
            z: 5
            width: Math.min(maxAllowedWidth, stripRow.implicitWidth + 16)
            height: 42

            visible: root.hasFont

            NavigationPanel {
                id: stripNavPanel
                name: "FontDesignStrip"
                section: root.toolsNavSec
                order: 1
                enabled: strip.visible
                accessible.name: qsTrc("appshell", "Font design tools")
            }

            component ShapeButton: AtToolButton {
                property string kind: ""

                width: 30
                height: 32
                radius: 12

                navigation.panel: stripNavPanel
                navigation.name: kind
                navigation.accessible.name: toolTipTitle

                FontPaletteIcon {
                    anchors.centerIn: parent
                    kind: parent.kind
                    strokeColor: AtStyle.text
                }
            }

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons

                onWheel: function(wheel) {
                    if (stripFlickable.contentWidth > stripFlickable.width) {
                        var delta = Math.abs(wheel.angleDelta.x) > Math.abs(wheel.angleDelta.y)
                                    ? wheel.angleDelta.x
                                    : wheel.angleDelta.y
                        var maxScroll = Math.max(0, stripFlickable.contentWidth - stripFlickable.width)
                        stripFlickable.contentX = Math.max(0, Math.min(maxScroll, stripFlickable.contentX - delta * 0.5))
                    }
                    wheel.accepted = true
                }
            }

            Flickable {
                id: stripFlickable

                anchors.fill: parent
                anchors.leftMargin: 8
                anchors.rightMargin: 8

                contentWidth: stripRow.implicitWidth
                contentHeight: height
                flickableDirection: Flickable.HorizontalFlick
                clip: true
                interactive: contentWidth > width
                boundsBehavior: Flickable.StopAtBounds

                Row {
                    id: stripRow

                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 1

                    Item {
                        width: snapChip.width
                        height: 32

                        AtChip {
                            id: snapChip

                            anchors.verticalCenter: parent.verticalCenter

                            text: qsTrc("fontdesign", "Snap")
                            checked: Boolean(root.glyphCanvas) && root.glyphCanvas.snapEnabled

                            toolTipTitle: qsTrc("fontdesign", "Snap to units, staff lines and advance")

                            navigation.panel: stripNavPanel
                            navigation.name: "Snap"
                            navigation.order: 1

                            onClicked: {
                                root.glyphCanvas.snapEnabled = !root.glyphCanvas.snapEnabled
                                root.glyphCanvas.forceActiveFocus()
                            }
                        }
                    }

                    AtDivider {
                        anchors.verticalCenter: parent.verticalCenter
                        lineHeight: 20
                        sideMargin: 7
                    }

                    ShapeButton {
                        kind: "union"
                        toolTipTitle: qsTrc("fontdesign", "Union — merge selected contours, or all when nothing is selected")
                        navigation.order: 2

                        onClicked: {
                            root.glyphCanvas.booleanUnion()
                            root.glyphCanvas.forceActiveFocus()
                        }
                    }

                    ShapeButton {
                        kind: "subtract"
                        toolTipTitle: qsTrc("fontdesign", "Subtract — cut the selected contours out of the rest")
                        navigation.order: 3

                        onClicked: {
                            root.glyphCanvas.booleanSubtract()
                            root.glyphCanvas.forceActiveFocus()
                        }
                    }

                    ShapeButton {
                        kind: "intersect"
                        toolTipTitle: qsTrc("fontdesign", "Intersect — keep the overlap of the selected contours and the rest")
                        navigation.order: 4

                        onClicked: {
                            root.glyphCanvas.booleanIntersect()
                            root.glyphCanvas.forceActiveFocus()
                        }
                    }

                    AtDivider {
                        anchors.verticalCenter: parent.verticalCenter
                        lineHeight: 20
                        sideMargin: 7
                    }

                    ShapeButton {
                        kind: "fliph"
                        toolTipTitle: qsTrc("fontdesign", "Flip horizontally")
                        navigation.order: 5

                        onClicked: {
                            root.glyphCanvas.flipHorizontally()
                            root.glyphCanvas.forceActiveFocus()
                        }
                    }

                    ShapeButton {
                        kind: "flipv"
                        toolTipTitle: qsTrc("fontdesign", "Flip vertically")
                        navigation.order: 6

                        onClicked: {
                            root.glyphCanvas.flipVertically()
                            root.glyphCanvas.forceActiveFocus()
                        }
                    }

                    ShapeButton {
                        kind: "direction"
                        toolTipTitle: qsTrc("fontdesign", "Correct path directions — make nested contours punch holes")
                        navigation.order: 7

                        onClicked: {
                            root.glyphCanvas.correctPathDirections()
                            root.glyphCanvas.forceActiveFocus()
                        }
                    }

                    AtDivider {
                        anchors.verticalCenter: parent.verticalCenter
                        lineHeight: 20
                        sideMargin: 7
                    }

                    AtToolButton {
                        width: 30
                        height: 32
                        radius: 12

                        icon: IconCode.IMAGE_MOUNTAINS
                        iconFont: ui.theme.toolbarIconsFont
                        contentColor: AtStyle.text

                        checked: Boolean(root.glyphCanvas) && root.glyphCanvas.hasReferenceImage
                        checkedStyle: "accent"

                        toolTipTitle: qsTrc("fontdesign", "Import reference image (Alt+drag to move, Alt+wheel to scale)")

                        navigation.panel: stripNavPanel
                        navigation.name: "ImportReferenceImage"
                        navigation.order: 8

                        onClicked: {
                            root.glyphCanvas.importReferenceImage()
                        }
                    }

                    AtToolButton {
                        width: 30
                        height: 32
                        radius: 12

                        icon: IconCode.FIT_SELECTION
                        iconFont: ui.theme.toolbarIconsFont
                        contentColor: AtStyle.text

                        toolTipTitle: qsTrc("fontdesign", "Fit glyph to view")

                        navigation.panel: stripNavPanel
                        navigation.name: "FitGlyph"
                        navigation.order: 9

                        onClicked: {
                            root.glyphCanvas.resetView()
                        }
                    }

                    AtToolButton {
                        width: 30
                        height: 32
                        radius: 12

                        shape: "plus"
                        contentColor: AtStyle.text

                        toolTipTitle: qsTrc("fontdesign", "Add glyph from another font…")

                        navigation.panel: stripNavPanel
                        navigation.name: "AddGlyph"
                        navigation.order: 10

                        onClicked: {
                            root.fontModel.openAddGlyphDialog()
                        }
                    }
                }
            }
        }

        // ----- left floating glass glyphs pane -----

        AtGlassSurface {
            id: leftPane

            AtSpring {
                id: fdLeftSpring
                target: root.leftPaneOpen ? 1.0 : 0.0
                preset: AtStyle.springSmooth
            }

            readonly property real openProgress: Math.max(0.0, Math.min(1.0, fdLeftSpring.value))
            readonly property real slideOffset: AtStyle.reduceMotion ? 0 : -(1.0 - fdLeftSpring.value) * 12

            tier: "pane"
            backdrop: root.glassBackdrop
            radius: AtStyle.paneRadius
            clipContent: true
            materialize: openProgress

            x: AtStyle.windowMargin + slideOffset
            y: AtStyle.toolBarHeight
            width: leftResizer.paneWidth
            height: Math.max(0, parent.height - AtStyle.toolBarHeight - AtStyle.windowMargin)

            visible: openProgress > 0.001
            enabled: root.leftPaneOpen

            transform: Scale {
                origin.x: 0
                origin.y: leftPane.height * 0.5
                xScale: AtStyle.reduceMotion ? 1.0 : (0.955 + 0.045 * fdLeftSpring.value)
                yScale: xScale
            }

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons
                onWheel: function(wheel) { wheel.accepted = true }
            }

            AtPaneHeader {
                id: glyphsHeader

                width: parent.width

                title: qsTrc("appshell", "Glyphs")
                leftPadding: 14
                separatorVisible: true
            }

            GlyphBrowserPanel {
                anchors.top: glyphsHeader.bottom
                anchors.bottom: parent.bottom
                width: parent.width
            }
        }

        // ----- right floating glass properties pane -----

        AtGlassSurface {
            id: rightPane

            AtSpring {
                id: fdRightSpring
                target: root.rightPaneOpen ? 1.0 : 0.0
                preset: AtStyle.springSmooth
            }

            readonly property real openProgress: Math.max(0.0, Math.min(1.0, fdRightSpring.value))
            readonly property real slideOffset: AtStyle.reduceMotion ? 0 : (1.0 - fdRightSpring.value) * 12

            tier: "pane"
            backdrop: root.glassBackdrop
            radius: AtStyle.paneRadius
            clipContent: true
            materialize: openProgress

            x: parent.width - width - AtStyle.windowMargin + slideOffset
            y: AtStyle.toolBarHeight
            width: rightResizer.paneWidth
            height: Math.max(0, parent.height - AtStyle.toolBarHeight - AtStyle.windowMargin)

            visible: openProgress > 0.001
            enabled: root.rightPaneOpen

            transform: Scale {
                origin.x: rightPane.width
                origin.y: rightPane.height * 0.5
                xScale: AtStyle.reduceMotion ? 1.0 : (0.955 + 0.045 * fdRightSpring.value)
                yScale: xScale
            }

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons
                onWheel: function(wheel) { wheel.accepted = true }
            }

            AtPaneHeader {
                id: propertiesHeader

                width: parent.width

                title: qsTrc("appshell", "Properties")
                separatorVisible: false
                scrolled: inspectorPanel.isScrolled
            }

            FontDesignInspectorPanel {
                id: inspectorPanel

                anchors.top: propertiesHeader.bottom
                anchors.bottom: parent.bottom
                width: parent.width
            }
        }

        // ----- bottom floating zoom pill -----

        AtGlassSurface {
            id: footer

            tier: "pill"
            backdrop: root.glassBackdrop

            x: Math.round(root.centerLeft + root.centerWidth - width)
            anchors.bottom: parent.bottom
            anchors.bottomMargin: AtStyle.windowMargin
            width: zoomRow.implicitWidth + 6
            height: AtStyle.statusBarHeight

            visible: root.hasFont

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons
                onWheel: function(wheel) { wheel.accepted = true }
            }

            Row {
                id: zoomRow

                anchors.centerIn: parent
                spacing: 2

                AtToolButton {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 24
                    height: 24
                    pill: true

                    shape: "minus"
                    toolTipTitle: qsTrc("notation", "Zoom out")

                    onClicked: {
                        root.glyphCanvas.zoomOut()
                    }
                }

                AtToolButton {
                    anchors.verticalCenter: parent.verticalCenter
                    height: 24
                    pill: true

                    //: A button which fits the glyph to the view
                    text: qsTrc("appshell", "Fit")
                    textFont: AtStyle.font(11.5, Font.Medium)
                    contentColor: AtStyle.text

                    toolTipTitle: qsTrc("fontdesign", "Fit glyph to view")

                    onClicked: {
                        root.glyphCanvas.resetView()
                    }
                }

                AtToolButton {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 24
                    height: 24
                    pill: true

                    shape: "plus"
                    toolTipTitle: qsTrc("notation", "Zoom in")

                    onClicked: {
                        root.glyphCanvas.zoomIn()
                    }
                }
            }
        }

        // ----- pane edge resizers -----

        AtelierPaneResizer {
            id: leftResizer

            z: 20
            shell: root.shell
            pane: leftPane
            edge: Qt.RightEdge

            pageUri: root.pageUri
            name: "leftPane"

            defaultWidth: AtStyle.libraryWidth
            minimumWidth: 220
            maximumWidth: Math.max(minimumWidth, Math.min(480, Math.floor((root.width - 420) / 2)))
        }

        AtelierPaneResizer {
            id: rightResizer

            z: 20
            shell: root.shell
            pane: rightPane
            edge: Qt.LeftEdge

            pageUri: root.pageUri
            name: "rightPane"

            defaultWidth: 320
            minimumWidth: 280
            maximumWidth: Math.max(minimumWidth, Math.min(480, Math.floor((root.width - 420) / 2)))
        }
    }
}
