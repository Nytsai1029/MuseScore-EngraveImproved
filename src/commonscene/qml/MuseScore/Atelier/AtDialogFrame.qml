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
import QtQuick.Window 2.15

import Muse.Ui 1.0
import Muse.UiComponents 1.0

//! NOTE: the layout of a dialog with a sidebar. The content reaches the edges of the window (Z0), and the sidebar
//! and a capsule with the buttons float over it as glass (Z1). The dialog has the Custom chrome and gives itself here
Item {
    id: root

    required property var dialog

    property int sidebarWidth: 224

    //! NOTE: true while the content moves under the glass, so that the glass follows it
    property bool contentMoving: false

    default property alias contentData: contentHost.data
    property alias sidebarData: sidebarContent.data
    property alias footerData: footerContent.data
    property bool footerVisible: true

    //! NOTE: the glass of macOS itself, behind the window; the glass of the app is used where there is none
    readonly property bool useNativeSidebarGlass: root.dialog.nativeGlassActive
                                                  && !AtStyle.highContrastEffective
                                                  && !AtStyle.reduceTransparency

    readonly property real shownSidebarWidth: sidebarSpring.value
    readonly property real contentLeft: root.useNativeSidebarGlass
                                        ? root.shownSidebarWidth
                                        : AtStyle.windowMargin + root.shownSidebarWidth + AtStyle.chromeGap

    //! NOTE: the window is dragged by this part, no control should be there
    readonly property int titleInset: root.dialog.titleBarMerged ? 40 : 0

    readonly property int footerHeight: 50
    readonly property int footerClearance: root.footerVisible ? root.footerHeight + 12 + 14 : 0

    property alias backdrop: glassBackdrop

    function markContentDirty() {
        glassBackdrop.dirtyRevision++
    }

    AtSpring {
        id: sidebarSpring

        target: root.sidebarWidth
        preset: AtStyle.springSmooth
        epsilon: AtStyle.springPixelEpsilon
        enabled: !AtStyle.reduceMotion
    }

    Item {
        id: z0Backdrop

        anchors.fill: parent

        Rectangle {
            x: root.useNativeSidebarGlass ? root.contentLeft : 0
            width: Math.max(0, parent.width - x)
            height: parent.height
            color: AtStyle.homeSurface
        }

        // A faint wash, so that the glass of the app has something to show behind the sidebar
        Rectangle {
            visible: !root.useNativeSidebarGlass
                     && !AtStyle.highContrastEffective
                     && !AtStyle.reduceTransparency
            width: root.contentLeft
            height: parent.height
            gradient: Gradient {
                GradientStop {
                    position: 0.0
                    color: Utils.colorWithAlpha(AtStyle.accent, AtStyle.dark ? 0.10 : 0.07)
                }
                GradientStop { position: 1.0; color: "transparent" }
            }
        }

        Item {
            id: contentHost

            x: root.contentLeft
            width: Math.max(0, parent.width - x)
            height: parent.height

            clip: true
        }

        Rectangle {
            visible: root.useNativeSidebarGlass
            x: root.contentLeft
            width: 1
            height: parent.height
            color: AtStyle.dividerHairline
        }
    }

    AtGlassBackdrop {
        id: glassBackdrop

        anchors.fill: parent
        sourceItem: z0Backdrop
        continuousLive: root.contentMoving || sidebarSpring.running
    }

    Item {
        id: z1Chrome

        anchors.fill: parent

        Item {
            id: sidebarHost

            x: root.useNativeSidebarGlass ? 0 : AtStyle.windowMargin
            y: x
            width: root.shownSidebarWidth
            height: Math.max(0, parent.height - 2 * y)

            Rectangle {
                anchors.fill: parent
                visible: root.useNativeSidebarGlass

                gradient: Gradient {
                    GradientStop {
                        position: 0.0
                        color: AtStyle.dark ? Qt.rgba(32 / 255, 34 / 255, 42 / 255, AtStyle.isTinted ? 0.26 : 0.09)
                                            : Qt.rgba(1, 1, 1, AtStyle.isTinted ? 0.26 : 0.10)
                    }
                    GradientStop {
                        position: 1.0
                        color: AtStyle.dark ? Qt.rgba(22 / 255, 24 / 255, 30 / 255, AtStyle.isTinted ? 0.30 : 0.13)
                                            : Qt.rgba(246 / 255, 248 / 255, 252 / 255, AtStyle.isTinted ? 0.22 : 0.08)
                    }
                }
            }

            Loader {
                anchors.fill: parent
                active: !root.useNativeSidebarGlass

                sourceComponent: AtGlassSurface {
                    tier: "pane"
                    backdrop: glassBackdrop
                    radius: AtStyle.paneRadius
                }
            }

            Item {
                id: sidebarContent

                anchors.fill: parent
                anchors.topMargin: root.titleInset
                clip: true
            }
        }

        AtGlassSurface {
            x: root.contentLeft + 20
            y: Math.max(0, parent.height - height - 12)
            width: Math.max(0, parent.width - root.contentLeft - 40)
            height: root.footerHeight

            visible: root.footerVisible
            tier: "pill"
            backdrop: glassBackdrop
            clipCorners: false

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons
                onWheel: function(wheel) { wheel.accepted = true }
            }

            Item {
                id: footerContent

                anchors.fill: parent
                anchors.leftMargin: 20
                anchors.rightMargin: 10
            }
        }
    }
}
