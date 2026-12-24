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

#include "async/asyncable.h"
#include "context/iglobalcontext.h"
#include "global/iglobalconfiguration.h"
#include "io/ifilesystem.h"
#include "modularity/ioc.h"
#include "multiinstances/imultiinstancesprovider.h"

#include "../isymbollibraryservice.h"

namespace mu::symbols {
class SymbolLibraryService : public ISymbolLibraryService, public muse::Injectable, public muse::async::Asyncable
{
    muse::Inject<muse::IGlobalConfiguration> globalConfiguration = { this };
    muse::Inject<muse::io::IFileSystem> fileSystem = { this };
    muse::Inject<muse::mi::IMultiInstancesProvider> multiInstancesProvider = { this };
    muse::Inject<context::IGlobalContext> globalContext = { this };

public:
    static constexpr size_t MAX_RECENT = 24;

    explicit SymbolLibraryService(const muse::modularity::ContextPtr& iocCtx);

    void init();
    //! \p folder: where the library of the user is kept
    void init(const muse::io::path_t& folder);

    const SymbolDefinitions& builtIn() const override;
    const SymbolDefinitions& own() const override;
    bool isChangedBuiltIn(const mu::engraving::String& id) const override;
    SymbolDefinitions builtInAsChanged() const override;
    SymbolDefinitions plainLines() const override;
    SymbolDefinitions inScore() const override;
    SymbolDefinitions recent() const override;

    SymbolDefinitionPtr definition(const mu::engraving::String& id) const override;
    SymbolSource source(const mu::engraving::String& id) const override;
    SymbolDefinitions linesOf(const SymbolDefinitions& definitions) const override;

    muse::Ret save(const SymbolDefinitionPtr& definition) override;
    QString problem() const override;
    void setDraft(const SymbolDefinition& definition) override;
    SymbolDefinitionPtr takeDraft() override;
    muse::RetVal<SymbolDefinitionPtr> duplicate(const SymbolDefinitionPtr& definition) override;
    muse::Ret remove(const mu::engraving::String& id) override;

    muse::RetVal<SymbolDefinitions> importFile(const muse::io::path_t& path) override;
    muse::Ret exportFile(const muse::io::path_t& path, const SymbolDefinitions& definitions) const override;

    void markUsed(const mu::engraving::String& id) override;

    muse::async::Notification changed() const override;

    muse::io::path_t libraryPath() const;

    static SymbolDefinitions loadBuiltIn();
    static SymbolDefinitionPtr find(const SymbolDefinitions& definitions, const mu::engraving::String& id);

private:
    muse::io::path_t recentPath() const;

    //! Nothing if there is a file that can not be used, and could not be put aside
    std::optional<SymbolDefinitions> readOwn() const;
    muse::Ret putAside(const muse::io::path_t& path, bool isMoved) const;
    void readRecent();

    //! Reads what other windows of the app have written meanwhile, makes the change and writes it all
    muse::Ret change(const std::function<void(SymbolDefinitions&)>& func);
    static muse::Ret writeSafely(const muse::io::path_t& path, const muse::ByteArray& data);

    //! With an id of its own, and without the words that would find the original too
    static SymbolDefinition copyOf(const SymbolDefinition& definition);
    static mu::engraving::String uniqueName(const SymbolDefinitions& definitions, const mu::engraving::String& name);

    muse::io::path_t m_folder;
    mutable SymbolDefinitions m_builtIn;
    SymbolDefinitions m_own;
    mutable QString m_problem;
    SymbolDefinitionPtr m_draft;
    std::vector<mu::engraving::String> m_recent;
    muse::async::Notification m_changed;
};
}
