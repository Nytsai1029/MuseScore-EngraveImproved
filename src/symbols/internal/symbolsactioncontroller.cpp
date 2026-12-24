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
#include "symbolsactioncontroller.h"

#include "types/uri.h"

using namespace mu::symbols;
using namespace muse;

SymbolsActionController::SymbolsActionController(const modularity::ContextPtr& iocCtx)
    : Injectable(iocCtx)
{
}

void SymbolsActionController::init()
{
    dispatcher()->reg(this, "symbol-edit", this, &SymbolsActionController::editSelected);
    dispatcher()->reg(this, "symbol-save-selection", this, &SymbolsActionController::saveSelection);
    dispatcher()->reg(this, "symbol-performance-notes", this, &SymbolsActionController::addPerformanceNotes);
}

void SymbolsActionController::editSelected()
{
    if (const std::optional<SymbolEntry> selected = inserter()->selected()) {
        openEditor(selected->steps.front()->id, true);
    }
}

void SymbolsActionController::saveSelection()
{
    const RetVal<SymbolDefinitionPtr> symbol = inserter()->symbolOfSelection();
    if (symbol.ret) {
        library()->setDraft(*symbol.val);
        openEditor(mu::engraving::String(), false);
    } else {
        showError(symbol.ret);
    }
}

void SymbolsActionController::addPerformanceNotes()
{
    showError(inserter()->addPerformanceNotes());
}

void SymbolsActionController::openEditor(const mu::engraving::String& id, bool isFromScore)
{
    UriQuery uri("musescore://symbols/editor");
    uri.addParam("symbolId", Val(id.toStdString()));
    uri.addParam("isFromScore", Val(isFromScore));
    interactive()->open(uri);
}

void SymbolsActionController::showError(const Ret& ret)
{
    if (!ret && !ret.text().empty()) {
        interactive()->info(ret.text(), std::string());
    }
}
