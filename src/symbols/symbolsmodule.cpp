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
#include "symbolsmodule.h"

#include <QQmlEngine>

#include "modularity/ioc.h"
#include "ui/iinteractiveuriregister.h"
#include "ui/iuiactionsregister.h"
#include "ui/iuiengine.h"

#include "internal/symbolinserter.h"
#include "internal/symbollibraryservice.h"
#include "internal/symbolsactioncontroller.h"
#include "internal/symbolsuiactions.h"
#include "view/glyphpickermodel.h"
#include "view/symbolcanvas.h"
#include "view/symboleditormodel.h"
#include "view/symbolentrymodel.h"
#include "view/symbollibrarymodel.h"
#include "view/symbolpreview.h"
#include "view/symbolview.h"

using namespace mu::symbols;
using namespace muse;

static void symbols_init_qrc()
{
    Q_INIT_RESOURCE(symbols);
}

std::string SymbolsModule::moduleName() const
{
    return "symbols";
}

void SymbolsModule::registerExports()
{
    m_library = std::make_shared<SymbolLibraryService>(iocContext());
    m_inserter = std::make_shared<SymbolInserter>(iocContext());
    m_uiActions = std::make_shared<SymbolsUiActions>(iocContext());
    m_actionController = std::make_shared<SymbolsActionController>(iocContext());

    ioc()->registerExport<ISymbolLibraryService>(moduleName(), m_library);
    ioc()->registerExport<ISymbolInserter>(moduleName(), m_inserter);
}

void SymbolsModule::resolveImports()
{
    if (auto ar = ioc()->resolve<ui::IUiActionsRegister>(moduleName())) {
        ar->reg(m_uiActions);
    }
    if (auto ir = ioc()->resolve<ui::IInteractiveUriRegister>(moduleName())) {
        ir->registerQmlUri(Uri("musescore://symbols/editor"), "MuseScore/Symbols/SymbolEditorDialog.qml");
    }
}

void SymbolsModule::registerResources()
{
    symbols_init_qrc();
}

void SymbolsModule::registerUiTypes()
{
    qmlRegisterType<SymbolView>("MuseScore.Symbols", 1, 0, "SymbolView");
    qmlRegisterType<SymbolPreview>("MuseScore.Symbols", 1, 0, "SymbolPreview");
    qmlRegisterType<SymbolCanvas>("MuseScore.Symbols", 1, 0, "SymbolCanvas");
    qmlRegisterType<SymbolEditorModel>("MuseScore.Symbols", 1, 0, "SymbolEditorModel");
    qmlRegisterType<SymbolLibraryModel>("MuseScore.Symbols", 1, 0, "SymbolLibraryModel");
    qmlRegisterType<SymbolEntryModel>("MuseScore.Symbols", 1, 0, "SymbolEntryModel");
    qmlRegisterType<GlyphPickerModel>("MuseScore.Symbols", 1, 0, "GlyphPickerModel");

    ioc()->resolve<ui::IUiEngine>(moduleName())->addSourceImportPath(symbols_QML_IMPORT);
}

void SymbolsModule::onInit(const IApplication::RunMode& mode)
{
    if (mode != IApplication::RunMode::GuiApp) {
        return;
    }
    m_library->init();
    m_uiActions->init();
    m_actionController->init();
}

void SymbolsModule::onDeinit()
{
    ioc()->unregisterIfRegistered<ISymbolLibraryService>(moduleName(), m_library);
    ioc()->unregisterIfRegistered<ISymbolInserter>(moduleName(), m_inserter);
    m_library.reset();
    m_inserter.reset();
    m_uiActions.reset();
    m_actionController.reset();
}
