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

#include <optional>

#include "modularity/imoduleinterface.h"
#include "types/retval.h"

#include "symbolstypes.h"

namespace mu::symbols {
//! Puts symbols into the current score, where something is selected
class ISymbolInserter : MODULE_EXPORT_INTERFACE
{
    INTERFACE_ID(ISymbolInserter)

public:
    virtual ~ISymbolInserter() = default;

    //! Adds it at the selection and selects it, as one step to undo. The text of the result is for the user
    virtual muse::Ret insert(const SymbolEntry& entry) = 0;

    //! The symbol, line, box or contour that is selected, if it is the only thing selected. Nothing otherwise
    virtual std::optional<SymbolEntry> selected() const = 0;
    //! It becomes another one, at the same place
    virtual muse::Ret replaceSelected(const SymbolEntry& entry) = 0;

    //! Whether a selected note is one of a drum, so that its notehead can be the one of the drum
    virtual bool isDrumSelected() const = 0;
    virtual muse::Ret setDrumNotehead(const SymbolDefinitionPtr& head) = 0;

    //! Adds what the score uses to its performance notes, which are before the music
    virtual muse::Ret addPerformanceNotes() = 0;

    //! What is selected, as one new symbol
    virtual muse::RetVal<SymbolDefinitionPtr> symbolOfSelection() const = 0;

    //! Changes the definition in the current score, and so everything there that refers to it.
    //! Does nothing if the score does not have it
    virtual void changeDefinition(const SymbolDefinitionPtr& definition) = 0;
    //! Changes only what is selected of that which refers to the definition: it gets a copy of its own
    virtual void changeDefinitionOfSelected(const SymbolDefinitionPtr& definition) = 0;
};
}
