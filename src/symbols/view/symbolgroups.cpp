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
#include "symbolgroups.h"

#include "../internal/symbolnames.h"

using namespace mu::symbols;

QVariantMap mu::symbols::symbolItem(const SymbolDefinition& definition, const SymbolDefinitionPtr& pointer, const QString& group)
{
    return {
        { "id", definition.id.toQString() },
        { "name", SymbolNames::displayName(definition) },
        { "definition", QVariant::fromValue(pointer) },
        { "group", group },
    };
}

QVariantList mu::symbols::symbolItems(const SymbolDefinitions& definitions, const QString& group)
{
    QVariantList items;
    for (const SymbolDefinitionPtr& definition : definitions) {
        items << symbolItem(*definition, definition, group);
    }
    return items;
}
