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

#include <QString>
#include <QStringList>

#include "../symbolstypes.h"

namespace mu::symbols {
//! What symbols are called on the screen. Those that come with the app have English names in the score,
//! whatever the language of the interface is, and are shown in the language of the interface
class SymbolNames
{
public:
    static constexpr char16_t BUILT_IN_PREFIX[] = u"builtin.";

    static bool isBuiltIn(const mu::engraving::String& id);

    static QString displayName(const SymbolDefinition& definition);
    static QString displayCategory(const mu::engraving::String& category);

    //! The names and categories the translators know of, in the order of the library
    static QStringList translatableNames();
    static QStringList categories();
};
}
