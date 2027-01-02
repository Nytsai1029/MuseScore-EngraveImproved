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
#include "engraving/symbols/symbolinsertion.h"
#include "modularity/ioc.h"

#include "../isymbolinserter.h"
#include "../isymbollibraryservice.h"

namespace mu::engraving {
class EngravingItem;
class MasterScore;
class Score;
}

namespace mu::symbols {
class SymbolInserter : public ISymbolInserter, public muse::Injectable
{
    muse::Inject<context::IGlobalContext> globalContext = { this };
    muse::Inject<ISymbolLibraryService> library = { this };

public:
    explicit SymbolInserter(const muse::modularity::ContextPtr& iocCtx);

    muse::Ret insert(const SymbolEntry& entry) override;

    std::optional<SymbolEntry> selected() const override;
    muse::Ret replaceSelected(const SymbolEntry& entry) override;

    bool isDrumSelected() const override;
    muse::Ret setDrumNotehead(const SymbolDefinitionPtr& head) override;

    muse::Ret addPerformanceNotes() override;

    muse::RetVal<SymbolDefinitionPtr> symbolOfSelection() const override;

    void changeDefinition(const SymbolDefinitionPtr& definition) override;
    void changeDefinitionOfSelected(const SymbolDefinitionPtr& definition) override;

    //! What is selected and is drawn after this definition
    static std::vector<mu::engraving::EngravingItem*> selectedWith(const mu::engraving::Score* score, const mu::engraving::String& id);

    //! Where a symbol goes for what is selected: notes, or the notes and rests at whose beats it stands (one for each
    //! beat and staff; for a range, only where it begins)
    static std::vector<mu::engraving::EngravingItem*> targets(mu::engraving::Score* score, SymbolDefinition::Anchor anchor);

    //! Adds the symbol to the score at these places. Has to be inside a change of the score
    static std::vector<mu::engraving::EngravingItem*> addSymbols(mu::engraving::Score* score, const mu::engraving::String& id,
                                                                 const std::vector<mu::engraving::EngravingItem*>& targets);

    //! Adds everything else to the score: lines, boxes, noteheads, and symbols that turn into one another or last.
    //! The definitions are those of the score. Returns what was added
    static std::vector<mu::engraving::EngravingItem*> addEntry(mu::engraving::Score* score, const mu::engraving::SymbolInsertion::Place& place,
                                                               const SymbolEntry& entry, const SymbolDefinitions& plainLines = {});

    //! Whether the item can become this one, instead of giving way to it
    static bool canChangeItem(const mu::engraving::EngravingItem* item, const SymbolEntry& entry);
    static void changeItem(mu::engraving::EngravingItem* item, const SymbolEntry& entry);

private:
    muse::Ret insertSymbol(mu::engraving::Score* score, const SymbolDefinitionPtr& definition);
    muse::Ret insertOther(mu::engraving::Score* score, const SymbolEntry& entry, mu::engraving::EngravingItem* replaced = nullptr);

    //! Brings the definitions and the lines they refer to into the score, and returns them as they are there
    SymbolDefinitions bringIntoScore(mu::engraving::Score* score, const SymbolDefinitions& definitions) const;

    mu::engraving::Score* score() const;
    static mu::engraving::EngravingItem* selectedItem(const mu::engraving::Score* score);

    //! A text that is being typed is finished first, or it would take the change into its own
    void endTextEditing() const;
    void beginChange(const muse::TranslatableString& name) const;
    void endChange(const std::vector<mu::engraving::EngravingItem*>& toSelect) const;
};
}
