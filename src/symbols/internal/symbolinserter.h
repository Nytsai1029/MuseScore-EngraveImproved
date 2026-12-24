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
#include <vector>

#include "context/iglobalcontext.h"
#include "modularity/ioc.h"

#include "../isymbolinserter.h"
#include "../isymbollibraryservice.h"

namespace mu::engraving {
class ChordRest;
class EngravingItem;
class MasterScore;
class Score;
class Symbol;
}

namespace mu::symbols {
class SymbolInserter : public ISymbolInserter, public muse::Injectable
{
    muse::Inject<context::IGlobalContext> globalContext = { this };
    muse::Inject<ISymbolLibraryService> library = { this };

public:
    explicit SymbolInserter(const muse::modularity::ContextPtr& iocCtx);

    muse::Ret insert(const SymbolEntry& entry) override;

    SymbolDefinitionPtr selected() const override;
    muse::Ret replaceSelected(const SymbolDefinitionPtr& definition) override;

    void changeDefinition(const SymbolDefinitionPtr& definition) override;

    //! Where a symbol goes for what is selected: notes, or the notes and rests at whose beats it stands (one for each
    //! beat and staff; for a range, only where it begins)
    static std::vector<mu::engraving::EngravingItem*> targets(mu::engraving::Score* score, SymbolDefinition::Anchor anchor);

    //! Adds the symbol to the score at these places. Has to be inside a change of the score
    static std::vector<mu::engraving::EngravingItem*> addSymbols(mu::engraving::Score* score, const mu::engraving::String& id,
                                                                 const std::vector<mu::engraving::EngravingItem*>& targets);

private:
    muse::Ret insertSymbol(mu::engraving::Score* score, const SymbolDefinitionPtr& definition);
    muse::Ret insertOther(mu::engraving::Score* score, const SymbolEntry& entry);

    SymbolDefinitions linesOf(const SymbolDefinition& definition) const;

    //! Brings the definitions and the lines they refer to into the score. Returns their ids there
    std::map<mu::engraving::String, mu::engraving::String> bringIntoScore(mu::engraving::Score* score,
                                                                          const SymbolDefinitions& definitions) const;

    mu::engraving::Score* score() const;
    static mu::engraving::Symbol* selectedSymbol(const mu::engraving::Score* score);
};
}
