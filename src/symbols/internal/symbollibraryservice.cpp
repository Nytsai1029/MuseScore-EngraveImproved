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
#include "symbollibraryservice.h"

#include <algorithm>

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>

#include "engraving/dom/masterscore.h"
#include "engraving/symbols/symboldefinitionrw.h"
#include "engraving/symbols/symbolinsertion.h"
#include "engraving/symbols/symbollibrary.h"
#include "io/file.h"
#include "multiinstances/resourcelockguard.h"
#include "notation/imasternotation.h"
#include "notation/inotationelements.h"
#include "translation.h"

#include "glyphsymbols.h"
#include "symbolnames.h"

#include "log.h"

using namespace mu::symbols;
using namespace mu::engraving;
using namespace muse;

static const std::string LIBRARY_RESOURCE("SYMBOL_LIBRARY");
static const io::path_t BUILT_IN_FILE(":/symbols/starter.msym");

SymbolLibraryService::SymbolLibraryService(const modularity::ContextPtr& iocCtx)
    : Injectable(iocCtx)
{
}

void SymbolLibraryService::init()
{
    init(globalConfiguration()->userAppDataPath() + "/symbols");

    if (multiInstancesProvider()) {
        multiInstancesProvider()->resourceChanged().onReceive(this, [this](const std::string& name) {
            if (name != LIBRARY_RESOURCE) {
                return;
            }
            if (std::optional<SymbolDefinitions> own = readOwn()) {
                m_own = std::move(*own);
                m_changed.notify();
            }
        });
    }
}

void SymbolLibraryService::init(const io::path_t& folder)
{
    m_folder = folder;
    m_own = readOwn().value_or(SymbolDefinitions());
    readRecent();
}

io::path_t SymbolLibraryService::libraryPath() const
{
    return m_folder + "/library." + SymbolDefinitionRW::FILE_SUFFIX;
}

io::path_t SymbolLibraryService::recentPath() const
{
    return m_folder + "/recent.json";
}

//---------------------------------------------------------
//   Reading
//---------------------------------------------------------

SymbolDefinitions SymbolLibraryService::loadBuiltIn()
{
    ByteArray data;
    if (!io::File::readFile(BUILT_IN_FILE, data)) {
        LOGE() << "the symbols that come with the app are missing";
        return {};
    }
    return SymbolDefinitionRW::fromData(data).value_or(SymbolDefinitions());
}

const SymbolDefinitions& SymbolLibraryService::builtIn() const
{
    if (m_builtIn.empty()) {
        m_builtIn = loadBuiltIn();
    }
    return m_builtIn;
}

Ret SymbolLibraryService::putAside(const io::path_t& path, bool isMoved) const
{
    ByteArray data;
    fileSystem()->readFile(path, data);

    for (int number = 1; number < 1000; ++number) {
        const std::string suffix = number == 1 ? std::string() : "-" + std::to_string(number);
        const io::path_t aside = m_folder + "/library-damaged" + suffix + "." + SymbolDefinitionRW::FILE_SUFFIX;
        if (fileSystem()->exists(aside)) {
            ByteArray known;
            if (!isMoved && fileSystem()->readFile(aside, known) && known == data) {
                return make_ok(); // the same file as last time
            }
            continue;
        }
        LOGW() << "the library of symbols is damaged, it is kept as " << aside;
        m_problem = muse::qtrc("symbols", "The file of My symbols was damaged. It is kept as %1.").arg(aside.toQString());
        return isMoved ? fileSystem()->move(path, aside) : fileSystem()->copy(path, aside);
    }
    return make_ret(Ret::Code::UnknownError);
}

std::optional<SymbolDefinitions> SymbolLibraryService::readOwn() const
{
    m_problem = QString();
    const io::path_t path = libraryPath();
    if (!fileSystem()->exists(path)) {
        return SymbolDefinitions();
    }

    ByteArray data;
    if (!fileSystem()->readFile(path, data)) {
        m_problem = muse::qtrc("symbols", "The library of symbols can not be read.");
        return std::nullopt;
    }
    if (SymbolDefinitionRW::isOfLaterVersion(data)) {
        m_problem = muse::qtrc("symbols", "My symbols were saved by a later version of the app, which is needed to open them.");
        return std::nullopt;
    }
    const std::optional<SymbolDefinitions> definitions = SymbolDefinitionRW::fromData(data);
    if (!definitions) {
        return putAside(path, true) ? std::make_optional(SymbolDefinitions()) : std::nullopt;
    }

    // Damaged symbols are left out: the next time the library is written, they would be gone
    const qsizetype written = data.toQByteArrayNoCopy().count("<Definition ");
    if (static_cast<size_t>(written) != definitions->size() && !putAside(path, false)) {
        return std::nullopt;
    }
    return definitions;
}

void SymbolLibraryService::readRecent()
{
    m_recent.clear();
    ByteArray data;
    if (!fileSystem()->exists(recentPath()) || !fileSystem()->readFile(recentPath(), data)) {
        return;
    }
    const QJsonArray ids = QJsonDocument::fromJson(data.toQByteArrayNoCopy()).array();
    for (const QJsonValue& id : ids) {
        if (id.isString() && m_recent.size() < MAX_RECENT) {
            m_recent.push_back(id.toString());
        }
    }
}

//---------------------------------------------------------
//   Writing
//---------------------------------------------------------

Ret SymbolLibraryService::writeSafely(const io::path_t& path, const ByteArray& data)
{
    // Written beside the old file, which it replaces only when all of it is there
    QSaveFile file(path.toQString());
    if (!file.open(QIODevice::WriteOnly)
        || file.write(data.toQByteArrayNoCopy()) != static_cast<qint64>(data.size())
        || !file.commit()) {
        return make_ret(Ret::Code::UnknownError, file.errorString().toStdString());
    }
    return make_ok();
}

Ret SymbolLibraryService::change(const std::function<void(SymbolDefinitions&)>& func)
{
    mi::WriteResourceLockGuard guard(multiInstancesProvider(), LIBRARY_RESOURCE);

    std::optional<SymbolDefinitions> definitions = readOwn();
    if (!definitions) {
        return make_ret(Ret::Code::UnknownError, m_problem.toStdString());
    }

    func(*definitions);

    Ret ret = fileSystem()->makePath(m_folder);
    if (ret) {
        ret = writeSafely(libraryPath(), SymbolDefinitionRW::toData(*definitions));
    }
    if (!ret) {
        LOGE() << "failed to write the library of symbols: " << ret.toString();
        return ret;
    }

    m_own = std::move(*definitions);
    m_changed.notify();
    return ret;
}

String SymbolLibraryService::uniqueName(const SymbolDefinitions& definitions, const String& name)
{
    auto isUsed = [&definitions](const String& candidate) {
        return std::any_of(definitions.cbegin(), definitions.cend(), [&candidate](const SymbolDefinitionPtr& definition) {
            return definition->name == candidate;
        });
    };

    String unique = name;
    for (int number = 2; isUsed(unique); ++number) {
        unique = name + u" " + String::number(number);
    }
    return unique;
}

Ret SymbolLibraryService::save(const SymbolDefinitionPtr& definition)
{
    IF_ASSERT_FAILED(definition && !definition->id.empty()) {
        return make_ret(Ret::Code::InternalError);
    }

    return change([&definition](SymbolDefinitions& definitions) {
        const auto it = std::find_if(definitions.begin(), definitions.end(), [&definition](const SymbolDefinitionPtr& other) {
            return other->id == definition->id;
        });
        if (it != definitions.end()) {
            *it = definition;
        } else {
            definitions.push_back(definition);
        }
    });
}

QString SymbolLibraryService::problem() const
{
    return m_problem;
}

SymbolDefinition SymbolLibraryService::copyOf(const SymbolDefinition& definition)
{
    SymbolDefinition copy = definition;
    copy.id = SymbolDefinition::newId();
    copy.copyOf = String();
    copy.name = SymbolNames::displayName(definition);
    copy.words.clear();
    return copy;
}

void SymbolLibraryService::setDraft(const SymbolDefinition& definition)
{
    SymbolDefinition draft = copyOf(definition);
    draft.name = uniqueName(m_own, draft.name);
    m_draft = std::make_shared<const SymbolDefinition>(draft);
}

SymbolDefinitionPtr SymbolLibraryService::takeDraft()
{
    return std::exchange(m_draft, nullptr);
}

RetVal<SymbolDefinitionPtr> SymbolLibraryService::duplicate(const SymbolDefinitionPtr& definition)
{
    SymbolDefinition copy = copyOf(*definition);

    SymbolDefinitionPtr result;
    const Ret ret = change([&copy, &result](SymbolDefinitions& definitions) {
        copy.name = uniqueName(definitions, copy.name);
        result = std::make_shared<const SymbolDefinition>(copy);
        definitions.push_back(result);
    });
    return ret ? RetVal<SymbolDefinitionPtr>::make_ok(result) : RetVal<SymbolDefinitionPtr>(ret);
}

Ret SymbolLibraryService::remove(const String& id)
{
    return change([&id](SymbolDefinitions& definitions) {
        definitions.erase(std::remove_if(definitions.begin(), definitions.end(), [&id](const SymbolDefinitionPtr& definition) {
            return definition->id == id;
        }), definitions.end());
    });
}

RetVal<SymbolDefinitions> SymbolLibraryService::importFile(const io::path_t& path)
{
    ByteArray data;
    Ret ret = fileSystem()->readFile(path, data);
    if (!ret) {
        return ret;
    }

    const std::optional<SymbolDefinitions> imported = SymbolDefinitionRW::fromData(data);
    if (!imported || imported->empty()) {
        return make_ret(Ret::Code::UnknownError, muse::trc("symbols", "There are no symbols in this file that can be read."));
    }

    SymbolDefinitions result;
    ret = change([&](SymbolDefinitions& definitions) {
        SymbolLibrary library;
        for (const SymbolDefinitionPtr& definition : definitions) {
            library.setDefinition(definition);
        }
        const std::map<String, String> ids = library.merge(*imported);
        for (const SymbolDefinitionPtr& definition : *imported) {
            const SymbolDefinitionPtr here = library.definition(ids.at(definition->id));
            result.push_back(here);
            if (!find(definitions, here->id)) {
                definitions.push_back(here);
            }
        }
    });
    return ret ? RetVal<SymbolDefinitions>::make_ok(result) : RetVal<SymbolDefinitions>(ret);
}

SymbolDefinitions SymbolLibraryService::linesOf(const SymbolDefinitions& definitions) const
{
    SymbolDefinitions lines;
    for (const SymbolDefinitionPtr& definition : definitions) {
        for (const String& id : { definition->durationLine, definition->transitionLine, definition->shape.continuationLine }) {
            const SymbolDefinitionPtr line = id.empty() || find(lines, id) ? nullptr : this->definition(id);
            if (line) {
                lines.push_back(line);
            }
        }
    }
    return lines;
}

Ret SymbolLibraryService::exportFile(const io::path_t& path, const SymbolDefinitions& definitions) const
{
    SymbolDefinitions all = definitions;
    for (const SymbolDefinitionPtr& line : linesOf(definitions)) {
        // Those that come with the app are there everywhere
        if (!SymbolNames::isBuiltIn(line->id) && !find(all, line->id)) {
            all.push_back(line);
        }
    }
    return writeSafely(path, SymbolDefinitionRW::toData(all));
}

void SymbolLibraryService::markUsed(const String& id)
{
    m_recent.erase(std::remove(m_recent.begin(), m_recent.end(), id), m_recent.end());
    m_recent.insert(m_recent.begin(), id);
    m_recent.resize(std::min(m_recent.size(), MAX_RECENT));

    QJsonArray ids;
    for (const String& recent : m_recent) {
        ids << recent.toQString();
    }
    fileSystem()->makePath(m_folder);
    const Ret ret = writeSafely(recentPath(), ByteArray::fromQByteArray(QJsonDocument(ids).toJson(QJsonDocument::Compact)));
    if (!ret) {
        LOGW() << "failed to write the symbols used last: " << ret.toString();
    }
    m_changed.notify();
}

async::Notification SymbolLibraryService::changed() const
{
    return m_changed;
}

//---------------------------------------------------------
//   Looking up
//---------------------------------------------------------

SymbolDefinitionPtr SymbolLibraryService::find(const SymbolDefinitions& definitions, const String& id)
{
    const auto it = std::find_if(definitions.cbegin(), definitions.cend(), [&id](const SymbolDefinitionPtr& definition) {
        return definition->id == id;
    });
    return it != definitions.cend() ? *it : nullptr;
}

const SymbolDefinitions& SymbolLibraryService::own() const
{
    return m_own;
}

bool SymbolLibraryService::isChangedBuiltIn(const String& id) const
{
    return find(m_own, id) && (find(builtIn(), id) || SymbolInsertion::isPlainLine(id));
}

SymbolDefinitions SymbolLibraryService::builtInAsChanged() const
{
    SymbolDefinitions definitions = builtIn();
    for (SymbolDefinitionPtr& definition : definitions) {
        if (const SymbolDefinitionPtr changed = find(m_own, definition->id)) {
            definition = changed;
        }
    }
    return definitions;
}

SymbolDefinitions SymbolLibraryService::plainLines() const
{
    return { definition(SymbolInsertion::PLAIN_TRANSITION), definition(SymbolInsertion::PLAIN_DURATION) };
}

static MasterScore* currentMasterScore(const mu::context::IGlobalContext* context)
{
    const mu::notation::IMasterNotationPtr master = context ? context->currentMasterNotation() : nullptr;
    const mu::notation::INotationPtr notation = master ? master->notation() : nullptr;
    Score* score = notation ? notation->elements()->msScore() : nullptr;
    return score ? score->masterScore() : nullptr;
}

SymbolDefinitions SymbolLibraryService::inScore() const
{
    MasterScore* score = currentMasterScore(globalContext().get());
    if (!score || score->symbolLibrary()->isEmpty()) {
        return {};
    }

    SymbolDefinitions definitions;
    for (const String& id : SymbolLibrary::usedIds(score)) {
        if (const SymbolDefinitionPtr definition = score->symbolLibrary()->definition(id)) {
            definitions.push_back(definition);
        }
    }
    return definitions;
}

SymbolDefinitions SymbolLibraryService::recent() const
{
    const MasterScore* score = currentMasterScore(globalContext().get());
    SymbolDefinitions definitions;
    for (const String& id : m_recent) {
        // As it is in the score, if it was changed there
        const SymbolDefinitionPtr inScore = score ? score->symbolLibrary()->definition(id) : nullptr;
        if (const SymbolDefinitionPtr definition = inScore ? inScore : this->definition(id)) {
            definitions.push_back(definition);
        }
    }
    return definitions;
}

SymbolDefinitionPtr SymbolLibraryService::definition(const String& id) const
{
    if (const SymbolDefinitionPtr definition = find(m_own, id)) {
        return definition;
    }
    if (const SymbolDefinitionPtr definition = find(builtIn(), id)) {
        return definition;
    }
    if (const SymbolDefinitionPtr definition = SymbolInsertion::plainLine(id)) {
        return definition;
    }
    if (const MasterScore* score = currentMasterScore(globalContext().get())) {
        if (const SymbolDefinitionPtr definition = score->symbolLibrary()->definition(id)) {
            return definition;
        }
    }
    const SymId glyph = GlyphSymbols::glyphOf(id);
    return glyph != SymId::noSym ? GlyphSymbols::definitionOf(glyph) : nullptr;
}

SymbolSource SymbolLibraryService::source(const String& id) const
{
    if (find(m_own, id)) {
        return SymbolSource::Own;
    }
    if (find(builtIn(), id) || SymbolInsertion::isPlainLine(id)) {
        return SymbolSource::BuiltIn;
    }
    if (GlyphSymbols::glyphOf(id) != SymId::noSym) {
        return SymbolSource::Glyph;
    }
    return definition(id) ? SymbolSource::Score : SymbolSource::Unknown;
}
