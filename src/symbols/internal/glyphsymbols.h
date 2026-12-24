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

#include <memory>
#include <vector>

#include <QStringList>

#include "engraving/types/symid.h"

#include "../symbolstypes.h"
#include "symbolsearch.h"

namespace mu::engraving {
class IEngravingFont;
}

namespace mu::symbols {
//! All the glyphs of SMuFL as symbols, so that what is not in the library can be used as well
class GlyphSymbols
{
public:
    static constexpr char16_t PREFIX[] = u"glyph.";

    static SymbolDefinitionPtr definitionOf(mu::engraving::SymId id);
    //! Nothing for other ids than those of definitionOf
    static mu::engraving::SymId glyphOf(const mu::engraving::String& id);

    //! What a glyph is found by: its names, and the parts of its SMuFL name
    static QStringList wordsOf(mu::engraving::SymId id);

    //! Those that one of the fonts has
    static std::vector<mu::engraving::SymId> glyphsOf(const std::vector<std::shared_ptr<mu::engraving::IEngravingFont> >& fonts);
    static void fill(SymbolSearch& search, const std::vector<mu::engraving::SymId>& glyphs);
};
}
