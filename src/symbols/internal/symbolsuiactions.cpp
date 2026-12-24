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
#include "symbolsuiactions.h"

#include "context/shortcutcontext.h"
#include "context/uicontext.h"
#include "types/translatablestring.h"

using namespace mu::symbols;
using namespace muse;
using namespace muse::actions;
using namespace muse::ui;

static const UiActionList ACTIONS {
    UiAction("symbol-entry",
             mu::context::UiCtxProjectOpened,
             mu::context::CTX_NOTATION_FOCUSED,
             TranslatableString("action", "Enter symbol…"),
             TranslatableString("action", "Enter a symbol by its name")
             ),
    UiAction("symbol-edit",
             mu::context::UiCtxProjectOpened,
             mu::context::CTX_NOTATION_OPENED,
             TranslatableString("action", "Edit symbol…")
             ),
    UiAction("symbol-save-selection",
             mu::context::UiCtxProjectOpened,
             mu::context::CTX_NOTATION_OPENED,
             TranslatableString("action", "Save selection as symbol…")
             ),
    UiAction("symbol-performance-notes",
             mu::context::UiCtxProjectOpened,
             mu::context::CTX_NOTATION_OPENED,
             TranslatableString("action", "Add performance notes"),
             TranslatableString("action", "Add the symbols of the score to a page before the music")
             ),
};

SymbolsUiActions::SymbolsUiActions(const modularity::ContextPtr& iocCtx)
    : Injectable(iocCtx)
{
}

void SymbolsUiActions::init()
{
    globalContext()->currentNotationChanged().onNotify(this, [this]() {
        ActionCodeList codes;
        for (const UiAction& action : ACTIONS) {
            codes.push_back(action.code);
        }
        m_enabledChanged.send(codes);
    });
}

const UiActionList& SymbolsUiActions::actionsList() const
{
    return ACTIONS;
}

bool SymbolsUiActions::actionEnabled(const UiAction&) const
{
    return globalContext()->currentNotation() && uiConfiguration()->currentSkin() == "atelier";
}

async::Channel<ActionCodeList> SymbolsUiActions::actionEnabledChanged() const
{
    return m_enabledChanged;
}

bool SymbolsUiActions::actionChecked(const UiAction&) const
{
    return false;
}

async::Channel<ActionCodeList> SymbolsUiActions::actionCheckedChanged() const
{
    return m_checkedChanged;
}
