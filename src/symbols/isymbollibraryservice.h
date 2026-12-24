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

#include <vector>

#include "async/notification.h"
#include "io/path.h"
#include "modularity/imoduleinterface.h"
#include "types/retval.h"

#include "symbolstypes.h"

namespace mu::symbols {
//! All the symbols there are: the set that comes with the app, the library of the user, and what the
//! current score uses
class ISymbolLibraryService : MODULE_EXPORT_INTERFACE
{
    INTERFACE_ID(ISymbolLibraryService)

public:
    virtual ~ISymbolLibraryService() = default;

    virtual const SymbolDefinitions& builtIn() const = 0;
    virtual const SymbolDefinitions& own() const = 0;
    //! The user can change a built-in one: the library of the user has one with the same id then
    virtual bool isChangedBuiltIn(const mu::engraving::String& id) const = 0;
    //! The built-in ones as the user has changed them
    virtual SymbolDefinitions builtInAsChanged() const = 0;
    //! The lines of techniques without lines of their own, as the user has changed them (see SymbolInsertion)
    virtual SymbolDefinitions plainLines() const = 0;
    //! What the items of the current score refer to, by name
    virtual SymbolDefinitions inScore() const = 0;
    //! The last one used first
    virtual SymbolDefinitions recent() const = 0;

    //! The user's one, the built-in one, the one of the current score, or a glyph: the first that has this id
    virtual SymbolDefinitionPtr definition(const mu::engraving::String& id) const = 0;
    virtual SymbolSource source(const mu::engraving::String& id) const = 0;
    //! The lines the definitions refer to
    virtual SymbolDefinitions linesOf(const SymbolDefinitions& definitions) const = 0;

    //! Adds the definition to the library of the user, or puts it in the place of the one with the same id
    virtual muse::Ret save(const SymbolDefinitionPtr& definition) = 0;
    //! What is wrong with the file of the library, for the user. Empty: nothing
    virtual QString problem() const = 0;

    //! The next one that the editor opens: it is in no library yet. With an id and a name of its own
    virtual void setDraft(const SymbolDefinition& definition) = 0;
    virtual SymbolDefinitionPtr takeDraft() = 0;

    //! A copy in the library of the user, with an id and a name of its own
    virtual muse::RetVal<SymbolDefinitionPtr> duplicate(const SymbolDefinitionPtr& definition) = 0;
    virtual muse::Ret remove(const mu::engraving::String& id) = 0;

    //! Adds the symbols of a file to the library of the user and returns them as they are there. One with the id
    //! of a different one gets an id and a name of its own
    virtual muse::RetVal<SymbolDefinitions> importFile(const muse::io::path_t& path) = 0;
    //! Writes the symbols and the lines they refer to
    virtual muse::Ret exportFile(const muse::io::path_t& path, const SymbolDefinitions& definitions) const = 0;

    virtual void markUsed(const mu::engraving::String& id) = 0;

    //! The library of the user or what was used last has changed
    virtual muse::async::Notification changed() const = 0;
};
}
