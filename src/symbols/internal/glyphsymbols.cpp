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
#include "glyphsymbols.h"

#include <algorithm>

#include "engraving/iengravingfont.h"
#include "engraving/types/symnames.h"

using namespace mu::symbols;
using namespace mu::engraving;

SymbolDefinitionPtr GlyphSymbols::definitionOf(SymId id)
{
    const String glyph = String::fromAscii(SymNames::nameForSymId(id).ascii());

    auto definition = std::make_shared<SymbolDefinition>();
    definition->id = PREFIX + glyph;
    definition->name = SymNames::userNameForSymId(id).str;
    if (definition->name.empty()) {
        definition->name = glyph;
    }

    SymbolLayer layer;
    layer.type = SymbolLayer::Type::Glyph;
    layer.glyph = glyph;
    definition->layers = { layer };
    return definition;
}

SymId GlyphSymbols::glyphOf(const String& id)
{
    static const String PREFIX_STRING(PREFIX);
    return id.startsWith(PREFIX_STRING) ? SymNames::symIdByName(id.mid(PREFIX_STRING.size())) : SymId::noSym;
}

QStringList GlyphSymbols::wordsOf(SymId id)
{
    const QString glyph = QString::fromLatin1(SymNames::nameForSymId(id).ascii());

    QString parts; // "strings bow behind bridge"
    for (const QChar ch : glyph) {
        const bool isStart = !parts.isEmpty() && (ch.isUpper() || (ch.isDigit() && !parts.back().isDigit()));
        parts += isStart ? QString(" ") + ch : QString(ch);
    }
    return { SymNames::translatedUserNameForSymId(id).toQString(), SymNames::userNameForSymId(id).str.toQString(), parts, glyph };
}

std::vector<SymId> GlyphSymbols::glyphsOf(const std::vector<std::shared_ptr<IEngravingFont> >& fonts)
{
    std::vector<SymId> glyphs;
    for (size_t i = 1; i < static_cast<size_t>(SymId::lastSym); ++i) {
        const SymId id = static_cast<SymId>(i);
        const bool isThere = std::any_of(fonts.cbegin(), fonts.cend(), [id](const std::shared_ptr<IEngravingFont>& font) {
            return font && font->isValid(id);
        });
        if (isThere) {
            glyphs.push_back(id);
        }
    }
    return glyphs;
}

void GlyphSymbols::fill(SymbolSearch& search, const std::vector<SymId>& glyphs)
{
    for (SymId id : glyphs) {
        search.add(definitionOf(id), wordsOf(id));
    }
}
