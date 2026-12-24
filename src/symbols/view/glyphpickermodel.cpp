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
#include "glyphpickermodel.h"

#include <algorithm>
#include <set>

#include "engraving/iengravingfont.h"
#include "engraving/infrastructure/smufl.h"
#include "engraving/types/symnames.h"

#include "../internal/glyphsymbols.h"
#include "../internal/symbolnames.h"

using namespace mu::symbols;
using namespace mu::engraving;
using namespace muse;

GlyphPickerModel::GlyphPickerModel(QObject* parent)
    : QAbstractListModel(parent), Injectable(iocCtxForQmlObject(this))
{
}

void GlyphPickerModel::load()
{
    const std::vector<SymId> glyphs = GlyphSymbols::glyphsOf({ engravingFonts()->fallbackFont() });
    const std::set<SymId> isThere(glyphs.cbegin(), glyphs.cend());

    // Range by range, as in the specification of SMuFL
    std::set<SymId> known;
    m_all.clear();
    for (const auto& [name, range] : Smufl::smuflRanges()) {
        for (SymId id : range) {
            if (name != Smufl::SMUFL_ALL_SYMBOLS && isThere.count(id) && known.insert(id).second) {
                m_all.push_back(id);
            }
        }
    }

    known.clear();
    m_common.clear();
    for (const SymbolDefinitionPtr& definition : library()->builtIn()) {
        std::vector<const SymbolLayers*> drawings { &definition->layers };
        for (const engraving::SymbolHead& head : definition->heads) {
            drawings.push_back(&head.layers);
        }
        for (const SymbolLayers* layers : drawings) {
            for (const SymbolLayer& layer : *layers) {
                const SymId id = SymNames::symIdByName(layer.glyph);
                if (layer.type == SymbolLayer::Type::Glyph && isThere.count(id) && known.insert(id).second) {
                    m_common.push_back(id);
                }
            }
        }
    }

    // A glyph is also found by what the symbol made of it is called
    m_finder.setDefinitions({ library()->builtIn() });
    m_finder.setGlyphs(m_all);
    update();
}

void GlyphPickerModel::update()
{
    beginResetModel();
    m_shown.clear();
    if (m_searchText.isEmpty()) {
        for (SymId id : m_showsAll ? m_all : m_common) {
            m_shown.push_back(GlyphSymbols::definitionOf(id));
        }
    } else {
        std::set<String> known;
        auto add = [this, &known](const String& glyph) {
            const SymId id = SymNames::symIdByName(glyph);
            if (id != SymId::noSym && known.insert(glyph).second) {
                m_shown.push_back(GlyphSymbols::definitionOf(id));
            }
        };
        for (const SymbolDefinitionPtr& definition : m_finder.symbols(m_searchText)) {
            for (const SymbolLayer& layer : definition->layers) {
                add(layer.glyph);
            }
            // The black head is what is needed first
            for (NoteHeadType type : { NoteHeadType::HEAD_QUARTER, NoteHeadType::HEAD_HALF, NoteHeadType::HEAD_WHOLE,
                                       NoteHeadType::HEAD_BREVIS }) {
                for (const SymbolLayer& layer : definition->heads.at(static_cast<size_t>(type)).layers) {
                    add(layer.glyph);
                }
            }
        }
        for (const SymbolDefinitionPtr& definition : m_finder.glyphs(m_searchText)) {
            add(definition->layers.front().glyph);
        }
    }
    endResetModel();
    emit countChanged();
}

int GlyphPickerModel::rowCount(const QModelIndex&) const
{
    return static_cast<int>(m_shown.size());
}

QVariant GlyphPickerModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= rowCount()) {
        return QVariant();
    }
    const SymbolDefinitionPtr& definition = m_shown.at(index.row());
    switch (role) {
    case NameRole: return SymbolNames::displayName(*definition);
    case GlyphRole: return definition->layers.front().glyph.toQString();
    case DefinitionRole: return QVariant::fromValue(definition);
    default: return QVariant();
    }
}

QHash<int, QByteArray> GlyphPickerModel::roleNames() const
{
    return { { NameRole, "name" }, { GlyphRole, "glyph" }, { DefinitionRole, "definition" } };
}

QString GlyphPickerModel::searchText() const
{
    return m_searchText;
}

void GlyphPickerModel::setSearchText(const QString& text)
{
    if (m_searchText != text) {
        m_searchText = text;
        emit searchTextChanged();
        update();
    }
}

bool GlyphPickerModel::showsAll() const
{
    return m_showsAll;
}

void GlyphPickerModel::setShowsAll(bool all)
{
    if (m_showsAll != all) {
        m_showsAll = all;
        emit showsAllChanged();
        update();
    }
}
