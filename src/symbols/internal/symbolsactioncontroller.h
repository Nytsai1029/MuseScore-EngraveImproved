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

#include "actions/actionable.h"
#include "actions/iactionsdispatcher.h"
#include "async/asyncable.h"
#include "iinteractive.h"
#include "modularity/ioc.h"

#include "../isymbolinserter.h"
#include "../isymbollibraryservice.h"

namespace mu::symbols {
class SymbolsActionController : public muse::actions::Actionable, public muse::Injectable, public muse::async::Asyncable
{
    muse::Inject<muse::actions::IActionsDispatcher> dispatcher = { this };
    muse::Inject<muse::IInteractive> interactive = { this };
    muse::Inject<ISymbolInserter> inserter = { this };
    muse::Inject<ISymbolLibraryService> library = { this };

public:
    explicit SymbolsActionController(const muse::modularity::ContextPtr& iocCtx);

    void init();

private:
    void editSelected();
    void saveSelection();
    void addPerformanceNotes();

    void openEditor(const mu::engraving::String& id, bool isFromScore);
    void showError(const muse::Ret& ret);
};
}
