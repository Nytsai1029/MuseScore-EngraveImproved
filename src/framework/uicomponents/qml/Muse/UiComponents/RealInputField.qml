/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2025 MuseScore BVBA and others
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

TextInputField {

    id: root

    property real currentValue: 0.0

    property real max: 10000.0
    property real min: -10000.0
    property int decimals: 2

    QtObject {
        id: realPrv

        readonly property font tabularBodyFont: {
            var base = ui.theme.bodyFont
            if (ui.theme.skin !== "atelier") {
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

    inputField.font: realPrv.tabularBodyFont
    currentText: ui.df.formatReal(root.currentValue, root.decimals)

    validator: DoubleInputValidator {
        top: root.max
        bottom: root.min
        decimal: root.decimals
    }

    onTextEdited: function(newTextValue) {
        root.currentValue = parseFloat(newTextValue)
    }
}
