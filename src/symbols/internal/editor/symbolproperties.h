/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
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
#pragma once

#include <QStringList>
#include <QVariantMap>

#include "symboleditordocument.h"

namespace mu::symbols {
//! The settings of the edited definition by name, for the controls of the editor: "name", "line.width", "shape.padding",
//! "layer.angle" (of the selected layers). The choices are numbers, as in the enumerations
class SymbolProperties
{
public:
    static QVariantMap read(const SymbolEditorDocument& document);

    //! Whether there is such a setting. What is out of range is brought back into it.
    //! Changes of the same setting that follow each other are one step to undo
    static bool write(SymbolEditorDocument& document, const QString& name, const QVariant& value);

    //! Whether it is as in something new of this kind, so that it need not be looked at
    static bool isUsual(const SymbolEditorDocument& document, const QString& name);

    static QStringList names();
};
}
