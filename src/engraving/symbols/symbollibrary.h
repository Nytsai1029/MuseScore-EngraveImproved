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

#include <map>
#include <set>
#include <vector>

#include "global/async/notification.h"
#include "global/types/string.h"

#include "symboldefinition.h"

namespace mu::engraving {
class EngravingItem;
class Score;

//! The definitions a score knows. It belongs to the master score, its parts share it.
//! Changes of the user go through Score::undo(new ChangeSymbolDefinition(…)), so that the items follow
class SymbolLibrary
{
public:
    //! Nothing if it is unknown
    SymbolDefinitionPtr definition(const String& id) const;
    std::vector<SymbolDefinitionPtr> definitions() const;
    bool isEmpty() const { return m_definitions.empty(); }

    //! Adds the definition, or puts it in the place of the one with the same id
    void setDefinition(const SymbolDefinitionPtr& definition);
    void removeDefinition(const String& id);

    //! The definitions with these ids and the lines they refer to
    std::vector<SymbolDefinitionPtr> withReferences(const std::set<String>& ids) const;

    //! Adds definitions of another score, or of the library of the user. One that is there already is used
    //! as it is; one with the id of a different definition is added under an id of its own, so nothing that is
    //! in the score changes. Returns the id here for each id there
    std::map<String, String> merge(const std::vector<SymbolDefinitionPtr>& definitions);

    muse::async::Notification changed() const { return m_changed; }

    //! The ids the items of a score refer to
    static std::set<String> usedIds(Score* score);

private:
    String mergeOne(const SymbolDefinitionPtr& definition);

    std::map<String, SymbolDefinitionPtr> m_definitions;
    muse::async::Notification m_changed;
};

//! What an item of the score refers to
SymbolDefinitionPtr symbolDefinitionOf(const EngravingItem* item);
String symbolDefinitionIdOf(const EngravingItem* item);
//! What the user has not set on the item itself follows its definition. Either of them can be missing
void symbolDefinitionChanged(EngravingItem* item, const SymbolDefinitionPtr& before, const SymbolDefinitionPtr& after);
}
