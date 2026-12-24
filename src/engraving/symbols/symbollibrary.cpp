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
#include "symbollibrary.h"

#include <algorithm>

#include "../dom/drumset.h"
#include "../dom/engravingitem.h"
#include "../dom/instrument.h"
#include "../dom/masterscore.h"
#include "../dom/part.h"
#include "../dom/utils.h"

#include "symboldefinitionrw.h"

using namespace mu::engraving;

SymbolDefinitionPtr SymbolLibrary::definition(const String& id) const
{
    const auto it = m_definitions.find(id);
    return it != m_definitions.cend() ? it->second : nullptr;
}

std::vector<SymbolDefinitionPtr> SymbolLibrary::definitions() const
{
    std::vector<SymbolDefinitionPtr> result;
    result.reserve(m_definitions.size());
    for (const auto& pair : m_definitions) {
        result.push_back(pair.second);
    }
    return result;
}

void SymbolLibrary::setDefinition(const SymbolDefinitionPtr& definition)
{
    if (!definition || definition->id.empty()) {
        return;
    }
    m_definitions[definition->id] = definition;
    m_changed.notify();
}

void SymbolLibrary::removeDefinition(const String& id)
{
    if (m_definitions.erase(id) > 0) {
        m_changed.notify();
    }
}

std::vector<SymbolDefinitionPtr> SymbolLibrary::withReferences(const std::set<String>& ids) const
{
    std::set<String> all = ids;
    for (const String& id : ids) {
        if (const SymbolDefinitionPtr found = definition(id)) {
            all.insert({ found->durationLine, found->transitionLine, found->shape.continuationLine });
        }
    }

    std::vector<SymbolDefinitionPtr> result;
    for (const String& id : all) {
        if (const SymbolDefinitionPtr found = definition(id)) {
            result.push_back(found);
        }
    }
    return result;
}

std::map<String, String> SymbolLibrary::merge(const std::vector<SymbolDefinitionPtr>& definitions)
{
    // Lines first: the others refer to them, by an id which may be another one here
    std::vector<SymbolDefinitionPtr> ordered = definitions;
    std::stable_partition(ordered.begin(), ordered.end(), [](const SymbolDefinitionPtr& definition) {
        return definition->kind == SymbolKind::Line;
    });

    std::map<String, String> ids;
    auto idHere = [&ids](const String& id) {
        const auto it = ids.find(id);
        return it != ids.cend() ? it->second : id;
    };

    for (const SymbolDefinitionPtr& definition : ordered) {
        SymbolDefinition own = *definition;
        own.durationLine = idHere(own.durationLine);
        own.transitionLine = idHere(own.transitionLine);
        own.shape.continuationLine = idHere(own.shape.continuationLine);
        ids[definition->id] = mergeOne(std::make_shared<const SymbolDefinition>(std::move(own)));
    }
    return ids;
}

String SymbolLibrary::mergeOne(const SymbolDefinitionPtr& definition)
{
    const SymbolDefinitionPtr known = this->definition(definition->id);
    if (!known) {
        setDefinition(definition);
        return definition->id;
    }
    if (SymbolDefinitionRW::isSameLook(*known, *definition)) {
        return known->id;
    }

    // It may have come here before
    for (const auto& pair : m_definitions) {
        if (pair.second->copyOf == definition->id && SymbolDefinitionRW::isSameLook(*pair.second, *definition)) {
            return pair.first;
        }
    }

    auto nameIsUsed = [this](const String& name) {
        return std::any_of(m_definitions.cbegin(), m_definitions.cend(), [&name](const auto& pair) {
            return pair.second->name == name;
        });
    };

    SymbolDefinition copy = *definition;
    copy.id = SymbolDefinition::newId();
    copy.copyOf = definition->id;
    for (int number = 2; nameIsUsed(copy.name); ++number) {
        copy.name = definition->name + u" " + String::number(number);
    }
    setDefinition(std::make_shared<const SymbolDefinition>(copy));
    return copy.id;
}

std::set<String> SymbolLibrary::usedIds(Score* score)
{
    std::set<String> ids;
    forEachItem(score, [&ids](EngravingItem* item) {
        const String id = symbolDefinitionIdOf(item);
        if (!id.empty()) {
            ids.insert(id);
        }
    });
    for (const Part* part : score->parts()) {
        for (const auto& pair : part->instruments()) {
            const Drumset* drumset = pair.second->useDrumset() ? pair.second->drumset() : nullptr;
            for (int pitch = 0; drumset && pitch < DRUM_INSTRUMENTS; ++pitch) {
                if (drumset->isValid(pitch) && !drumset->headDefinitionId(pitch).empty()) {
                    ids.insert(drumset->headDefinitionId(pitch));
                }
            }
        }
    }
    return ids;
}

String mu::engraving::symbolDefinitionIdOf(const EngravingItem* item)
{
    switch (item->type()) {
    case ElementType::SYMBOL:
    case ElementType::TEXTLINE:
    case ElementType::NOTELINE:
    case ElementType::MUSIC_SHAPE:
    case ElementType::NOTE:
        return item->getProperty(Pid::SYMBOL_DEFINITION).value<String>();
    default:
        return String();
    }
}

SymbolDefinitionPtr mu::engraving::symbolDefinitionOf(const EngravingItem* item)
{
    const String id = symbolDefinitionIdOf(item);
    if (id.empty() || !item->score()) {
        return nullptr;
    }
    return item->score()->masterScore()->symbolLibrary()->definition(id);
}
