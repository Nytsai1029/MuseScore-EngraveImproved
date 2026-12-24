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

#include "modularity/imoduleinterface.h"
#include "types/ret.h"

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

    //! The symbol that is selected, if it is the only thing selected and has a definition
    virtual SymbolDefinitionPtr selected() const = 0;
    //! The selected symbol becomes another one, at the same place
    virtual muse::Ret replaceSelected(const SymbolDefinitionPtr& definition) = 0;

    //! Changes the definition in the current score, and so everything there that refers to it.
    //! Does nothing if the score does not have it
    virtual void changeDefinition(const SymbolDefinitionPtr& definition) = 0;
};
}
