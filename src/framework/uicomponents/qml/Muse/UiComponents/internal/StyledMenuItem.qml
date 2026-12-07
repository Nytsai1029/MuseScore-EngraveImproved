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
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

import Muse.Ui 1.0
import Muse.UiComponents 1.0

ListItemBlank {
    id: root

    property var modelData: null
    property var menuAnchorItem: null

    property var parentWindow: null

    enum IconAndCheckMarkMode {
        None,
        ShowOne,
        ShowBoth
    }

    property int iconAndCheckMarkMode: StyledMenuItem.ShowOne
    property bool reserveSpaceForShortcutsOrSubmenuIndicator: itemPrv.hasShortcuts || root.hasSubMenu

    property int padding: 0

    property bool subMenuShowed: false
    property bool hasSubMenu: Boolean(modelData) && Boolean(modelData.subitems) && modelData.subitems.length > 0
    property var subMenuItems: hasSubMenu ? modelData.subitems : null

    signal handleMenuItem(string itemId)

    signal openSubMenuRequested(bool byHover)
    signal closeSubMenuRequested()
    signal subMenuShowed(var menu)
    signal subMenuClosed()

    signal requestParentItemActive()

    implicitHeight: itemPrv.isAtelierMenu ? 28 : 32
    radius: itemPrv.isAtelierMenu ? 8 : 0
    useCustomStates: itemPrv.isAtelierMenu

    background.anchors.leftMargin: itemPrv.isAtelierMenu ? 4 : 0
    background.anchors.rightMargin: itemPrv.isAtelierMenu ? 4 : 0
    background.color: {
        if (!itemPrv.isAtelierMenu) {
            return normalColor
        }
        if (itemPrv.isAtelierHighlighted) {
            if (mouseArea.pressed) {
                return Qt.darker(ui.theme.accentColor, 1.12)
            }
            return ui.colorWithAlphaF(ui.theme.accentColor, itemPrv.isAtelierMenuHighContrast ? 1.0 : 0.92)
        }
        if (itemPrv.isSelectable && itemPrv.isSelected) {
            return ui.colorWithAlphaF(ui.theme.accentColor, ui.theme.accentOpacityNormal)
        }
        return "transparent"
    }

    hoverHitColor: ui.theme.accentColor
    enabled: (Boolean(modelData) && modelData.enabled !== undefined) ? Boolean(modelData.enabled) : true // default true

    isSelected: subMenuShowed || (itemPrv.isSelectable && itemPrv.isSelected) || navigation.highlight

    navigation.name: itemPrv.id ?? titleLabel.text
    navigation.accessible.role: MUAccessible.MenuItem
    navigation.accessible.name: {
        var text = itemPrv.title
        if (itemPrv.isCheckable) {
            text += " " + (itemPrv.isChecked
                           //: Describes the 'on' state of a toggle-able ui item.
                           ? qsTrc("ui", "checked", "checkstate")
                           //: Describes the 'off' state of a toggle-able ui item.
                           : qsTrc("ui", "unchecked", "checkstate"))
        } else if (itemPrv.isSelectable) {
            text += " " + (itemPrv.isSelected
                           //: Describes the state of a ui item that is the chosen option in a list of options
                           ? qsTrc("ui", "selected", "selectedState")
                           //: Describes the state of a ui item that is not the chosen option in a list of options
                           : qsTrc("ui", "not selected", "selectedState"))
        }

        if (itemPrv.hasShortcuts) {
            text += " " + itemPrv.shortcuts
        }

        if (root.hasSubMenu) {
            //: a type of ui item
            text += " " + qsTrc("ui", "Menu")
        }

        return text
    }

    // https://github.com/musescore/MuseScore/pull/24644#issuecomment-2356235871
    // Since https://github.com/qt/qtdeclarative/commit/499828b855d125ac236917f6ed01d8f1e7d88505
    // (cherry-picked to Qt 6.2.5 as https://github.com/qt/qtdeclarative/commit/caf81fefbe3f5b8e2fb7892b40b4748db3230046)
    // hover events are not propagated anymore between siblings, only to ancestors.
    // For us, that means that they are not propagated anymore from the StyledTextLabel
    // with `textFormat: Text.RichText` (which accepts hover events) to the MouseArea,
    // which is not an ancestor of the StyledTextLabel.
    // The fact that the StyledTextLabel accepts hover events cannot be changed from
    // QML (there is no way to call `QQuickItem::setAcceptHoverEvents(false)`).
    // Making the MouseArea an ancestor of the StyledTextLabel is not possible either,
    // because the MouseArea is defined far away in FocusableControl (from which
    // ListItemBlank inherits).
    // As a workaround, we ensure that the MouseArea is on top of the StyledTextLabel,
    // so that it takes precedence.
    mouseArea.z: 1000

    QtObject {
        id: itemPrv

        property string id: root.modelData?.id ?? ""

        property string title: root.modelData?.title ?? ""
        property string titleWithMnemonicUnderline: modelData?.titleWithMnemonicUnderline ?? title

        property bool hasShortcuts: Boolean(modelData) && Boolean(modelData.shortcuts)
        property string shortcuts: hasShortcuts ? modelData.shortcuts : ""

        property bool isCheckable: Boolean(modelData) && Boolean(modelData.checkable)
        property bool isChecked: isCheckable && Boolean(modelData.checked)

        property bool isSelectable: Boolean(root.modelData?.selectable)
        property bool isSelected: isSelectable && Boolean(root.modelData?.selected)

        property bool hasIcon: Boolean(modelData) && Boolean(modelData.icon) && modelData.icon !== IconCode.NONE

        readonly property bool isAtelierMenu: ui.theme.skin === "atelier"
        readonly property bool isAtelierMenuDark: isAtelierMenu && ui.theme.isDark
        readonly property bool isAtelierMenuHighContrast: isAtelierMenu && (ui.theme.isHighContrast || ui.theme.increaseContrast)
        readonly property bool isAtelierHighlighted: isAtelierMenu && root.enabled
                                                     && (mouseArea.containsMouse || root.subMenuShowed || navigation.highlight)
        readonly property color atelierHighlightFg: isAtelierMenuHighContrast && isAtelierMenuDark ? "#000000" : "#FFFFFF"

        readonly property font shortcutFont: {
            var base = ui.theme.bodyFont
            if (!isAtelierMenu) {
                return base
            }
            var f = Qt.font({
                family: base.family,
                pixelSize: base.pixelSize,
                weight: base.weight
            })
            if (f.features !== undefined) {
                f.features = { "tnum": 1 }
            }
            return f
        }
    }

    function calculatedLeftPartWidth() {
        let result = 0

        result += rowLayout.anchors.leftMargin
        if (primaryIconLabel.visible) {
            result += Math.ceil(primaryIconLabel.Layout.preferredWidth)
            result += rowLayout.spacing
        }

        if (secondaryIconLabel.visible) {
            result += Math.ceil(secondaryIconLabel.Layout.preferredWidth)
            result += rowLayout.spacing
        }

        result += Math.ceil(titleLabel.implicitWidth)
        result += rowLayout.spacing // Should theoretically not be necessary, but in practice it is

        return result
    }

    function calculatedRightPartWidth() {
        let result = 0

        if (shortcutsLabel.visible) {
            result += rowLayout.spacing
            result += Math.ceil(shortcutsLabel.width)
        }

        if (submenuIndicator.visible) {
            result += rowLayout.spacing
            result += Math.ceil(submenuIndicator.width)
        }

        result += rowLayout.anchors.rightMargin

        return result
    }

    RowLayout {
        id: rowLayout

        anchors.verticalCenter: parent.verticalCenter
        anchors.left: parent.left
        anchors.leftMargin: 12
        anchors.right: parent.right
        anchors.rightMargin: submenuIndicator.visible ? (itemPrv.isAtelierMenu ? 10 : 6) : 12

        spacing: itemPrv.isAtelierMenu ? 8 : 12

        StyledIconLabel {
            id: primaryIconLabel
            Layout.alignment: Qt.AlignLeft
            Layout.preferredWidth: 16
            color: {
                if (itemPrv.isAtelierHighlighted) {
                    return itemPrv.atelierHighlightFg
                }
                if (itemPrv.isAtelierMenu && (itemPrv.isChecked || (itemPrv.isSelectable && itemPrv.isSelected))
                        && (root.iconAndCheckMarkMode === StyledMenuItem.ShowBoth || !itemPrv.hasIcon)) {
                    return ui.theme.accentColor
                }
                return ui.theme.fontPrimaryColor
            }
            iconCode: {
                if (root.iconAndCheckMarkMode !== StyledMenuItem.ShowBoth && itemPrv.hasIcon) {
                    return root.modelData?.icon ?? IconCode.NONE
                } else if (itemPrv.isCheckable) {
                    return itemPrv.isChecked ? IconCode.TICK_RIGHT_ANGLE : IconCode.NONE
                } else  if (itemPrv.isSelectable) {
                    return itemPrv.isSelected ? IconCode.TICK_RIGHT_ANGLE : IconCode.NONE
                }

                return IconCode.NONE
            }
            visible: !isEmpty || root.iconAndCheckMarkMode !== StyledMenuItem.None
        }

        StyledIconLabel {
            id: secondaryIconLabel
            Layout.alignment: Qt.AlignLeft
            Layout.preferredWidth: 16
            color: itemPrv.isAtelierHighlighted
                   ? itemPrv.atelierHighlightFg
                   : (root.modelData?.iconColor || ui.theme.fontPrimaryColor)
            iconCode: root.modelData?.icon ?? IconCode.NONE
            visible: root.iconAndCheckMarkMode === StyledMenuItem.ShowBoth
        }

        StyledTextLabel {
            id: titleLabel
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignLeft
            color: itemPrv.isAtelierHighlighted ? itemPrv.atelierHighlightFg : ui.theme.fontPrimaryColor

            text: itemPrv.titleWithMnemonicUnderline

            textFormat: Text.RichText
        }

        StyledTextLabel {
            id: shortcutsLabel
            Layout.alignment: Qt.AlignRight
            font: itemPrv.shortcutFont
            color: {
                if (!itemPrv.isAtelierMenu) {
                    return ui.theme.fontPrimaryColor
                }
                if (itemPrv.isAtelierHighlighted) {
                    return ui.colorWithAlphaF(itemPrv.atelierHighlightFg, 0.85)
                }
                if (itemPrv.isAtelierMenuHighContrast) {
                    return itemPrv.isAtelierMenuDark ? "#C8CCD8" : "#383C47"
                }
                return itemPrv.isAtelierMenuDark ? Qt.rgba(235 / 255, 237 / 255, 245 / 255, 0.56)
                                                 : Qt.rgba(18 / 255, 20 / 255, 26 / 255, 0.48)
            }
            text: itemPrv.shortcuts
            horizontalAlignment: Text.AlignRight
            visible: !itemPrv.hasShortcuts || (root.reserveSpaceForShortcutsOrSubmenuIndicator)
        }

        StyledIconLabel {
            id: submenuIndicator
            Layout.alignment: Qt.AlignRight
            width: 16
            color: itemPrv.isAtelierHighlighted
                   ? itemPrv.atelierHighlightFg
                   : (itemPrv.isAtelierMenu ? ui.colorWithAlphaF(ui.theme.fontPrimaryColor, 0.65) : ui.theme.fontPrimaryColor)
            iconCode: root.hasSubMenu ? IconCode.SMALL_ARROW_RIGHT : IconCode.NONE
            visible: !isEmpty || (root.reserveSpaceForShortcutsOrSubmenuIndicator && !shortcutsLabel.visible)
        }
    }

    onHovered: function(isHovered, mouseX, mouseY) {
        if (isHovered) {
            root.openSubMenuRequested(true)
        }
    }

    onClicked: {
        if (root.hasSubMenu) {
            root.openSubMenuRequested(false)
            return
        }

        root.handleMenuItem(modelData.id)
    }
}
