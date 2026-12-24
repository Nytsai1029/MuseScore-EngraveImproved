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
#include "symbollibrarymodel.h"

#include <algorithm>
#include <map>

#include "engraving/iengravingfont.h"
#include "engraving/dom/masterscore.h"
#include "engraving/symbols/symboldefinitionrw.h"
#include "notation/inotation.h"
#include "translation.h"

#include "../internal/glyphsymbols.h"
#include "../internal/symbolnames.h"
#include "symbolgroups.h"

using namespace mu::symbols;
using namespace mu::engraving;
using namespace muse;

static const QString SCORE_GROUP("score");
static const QString RECENT_GROUP("recent");
static const QString OWN_GROUP("own");
static const QString FOUND_GROUP("found");
static const QString GLYPHS_GROUP("glyphs");

//! While music is being entered, the symbols of the score are not collected after each note
static constexpr int SCORE_DELAY = 400; // ms

static constexpr int MAX_RECENT_SHOWN = 6;

static constexpr int DELETE_BUTTON = static_cast<int>(IInteractive::Button::CustomButton) + 1;

SymbolLibraryModel::SymbolLibraryModel(QObject* parent)
    : QAbstractListModel(parent), Injectable(iocCtxForQmlObject(this))
{
    m_scoreTimer.setSingleShot(true);
    m_scoreTimer.setInterval(SCORE_DELAY);
    connect(&m_scoreTimer, &QTimer::timeout, this, [this]() {
        m_isFinderValid = false;
        updateGroups();
    });
}

void SymbolLibraryModel::load()
{
    library()->changed().onNotify(this, [this]() {
        m_isFinderValid = false;
        updateGroups();
    });
    globalContext()->currentNotationChanged().onNotify(this, [this]() {
        listenToNotation();
        setError(QString());
        m_isFinderValid = false;
        updateGroups();
    });
    listenToNotation();
    updateGroups();
    setError(library()->problem());
}

void SymbolLibraryModel::listenToNotation()
{
    const notation::INotationPtr notation = globalContext()->currentNotation();
    if (!notation) {
        return;
    }
    notation->undoStack()->changesChannel().onReceive(this, [this](const auto&) { m_scoreTimer.start(); },
                                                      async::Asyncable::AsyncMode::AsyncSetRepeat);
    notation->interaction()->selectionChanged().onNotify(this, [this]() { setError(QString()); },
                                                          async::Asyncable::AsyncMode::AsyncSetRepeat);
}

//---------------------------------------------------------
//   Groups and rows
//---------------------------------------------------------

void SymbolLibraryModel::updateFinder()
{
    if (m_isFinderValid) {
        return;
    }
    m_finder.setDefinitions({ library()->inScore(), library()->own(), library()->builtIn() }); // as changed in the score
    if (!m_finder.hasGlyphs()) {
        m_finder.setGlyphs(GlyphSymbols::glyphsOf({ engravingFonts()->fallbackFont() }));
    }
    std::vector<String> recent;
    for (const SymbolDefinitionPtr& definition : library()->recent()) {
        recent.push_back(definition->id);
    }
    m_finder.setRecent(recent);
    m_isFinderValid = true;
}

void SymbolLibraryModel::updateGroups()
{
    if (!m_isActive) {
        m_isUpdateNeeded = true;
        return;
    }
    m_isUpdateNeeded = false;

    std::vector<Group> groups;
    auto add = [&groups](const QString& id, const QString& title, const SymbolDefinitions& definitions) {
        if (!definitions.empty()) {
            groups.push_back({ id, title, symbolItems(definitions, id) });
        }
    };

    if (!m_searchText.isEmpty()) {
        updateFinder();
        add(FOUND_GROUP, muse::qtrc("symbols", "Symbols"), m_finder.symbols(m_searchText));
        add(GLYPHS_GROUP, muse::qtrc("symbols", "Music font"), m_finder.glyphs(m_searchText));
    } else {
        SymbolDefinitions recent = library()->recent();
        recent.resize(std::min(recent.size(), size_t(MAX_RECENT_SHOWN)));
        add(SCORE_GROUP, muse::qtrc("symbols", "In this score"), library()->inScore());
        add(RECENT_GROUP, muse::qtrc("symbols", "Recent"), recent);
        SymbolDefinitions own = library()->own();
        own.erase(std::remove_if(own.begin(), own.end(), [this](const SymbolDefinitionPtr& definition) {
            return library()->isChangedBuiltIn(definition->id); // it is shown where it was
        }), own.end());
        add(OWN_GROUP, muse::qtrc("symbols", "My symbols"), own);

        std::map<String, SymbolDefinitions> categories;
        for (const SymbolDefinitionPtr& definition : library()->builtInAsChanged()) {
            categories[definition->category].push_back(definition);
        }
        for (const QString& category : SymbolNames::categories()) {
            add(category, SymbolNames::displayCategory(category), categories[category]);
        }
    }

    // Nothing blinks when a note is entered
    const bool isSame = std::equal(groups.cbegin(), groups.cend(), m_groups.cbegin(), m_groups.cend(), [](const Group& a, const Group& b) {
        return a.id == b.id && a.items.size() == b.items.size()
               && std::equal(a.items.cbegin(), a.items.cend(), b.items.cbegin(), [](const QVariant& x, const QVariant& y) {
            return x.toMap()["definition"].value<SymbolDefinitionPtr>() == y.toMap()["definition"].value<SymbolDefinitionPtr>();
        });
    });
    if (!isSame) {
        beginResetModel(); // rowKey is still asked for the old rows
        m_groups = std::move(groups);
        fillRows();
        endResetModel();
        emit rowsChanged();
    }
}

void SymbolLibraryModel::updateRows()
{
    beginResetModel();
    fillRows();
    endResetModel();
    emit rowsChanged();
}

void SymbolLibraryModel::fillRows()
{
    m_rows.clear();
    for (size_t i = 0; i < m_groups.size(); ++i) {
        m_rows.push_back({ i, -1 });
        if (m_closedGroups.contains(m_groups.at(i).id)) {
            continue;
        }
        for (int first = 0; first < m_groups.at(i).items.size(); first += m_columns) {
            m_rows.push_back({ i, first });
        }
    }
}

void SymbolLibraryModel::toggleGroup(const QString& group)
{
    if (!m_closedGroups.remove(group)) {
        m_closedGroups.insert(group);
    }
    updateRows();
}

QString SymbolLibraryModel::rowKey(int row) const
{
    if (row < 0 || row >= rowCount()) {
        return QString();
    }
    const Row& shown = m_rows.at(row);
    return m_groups.at(shown.group).id + ":" + QString::number(shown.first);
}

int SymbolLibraryModel::rowOf(const QString& key) const
{
    // With another number of columns, its first tile is somewhere within a row
    const QString group = key.section(':', 0, -2);
    const int first = key.section(':', -1).toInt();
    int found = -1;
    for (int row = 0; row < rowCount(); ++row) {
        if (m_groups.at(m_rows.at(row).group).id == group && m_rows.at(row).first <= first) {
            found = row;
        }
    }
    return found;
}

int SymbolLibraryModel::rowCount(const QModelIndex&) const
{
    return static_cast<int>(m_rows.size());
}

QVariant SymbolLibraryModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= rowCount()) {
        return QVariant();
    }
    const Row& row = m_rows.at(index.row());
    const Group& group = m_groups.at(row.group);
    switch (role) {
    case IsTitleRole: return row.first < 0;
    case GroupRole: return group.id;
    case TitleRole: return group.title;
    case IsOpenRole: return !m_closedGroups.contains(group.id);
    case ItemsRole: return row.first < 0 ? QVariantList() : group.items.mid(row.first, m_columns);
    default: return QVariant();
    }
}

QHash<int, QByteArray> SymbolLibraryModel::roleNames() const
{
    return { { IsTitleRole, "isTitle" }, { GroupRole, "group" }, { TitleRole, "title" }, { IsOpenRole, "isOpen" }, { ItemsRole, "items" } };
}

QString SymbolLibraryModel::searchText() const
{
    return m_searchText;
}

void SymbolLibraryModel::setSearchText(const QString& text)
{
    if (m_searchText != text) {
        m_searchText = text;
        emit searchTextChanged();
        updateGroups();
    }
}

int SymbolLibraryModel::columns() const
{
    return m_columns;
}

void SymbolLibraryModel::setColumns(int columns)
{
    columns = std::max(1, columns);
    if (m_columns != columns) {
        m_columns = columns;
        emit columnsChanged();
        updateRows();
    }
}

bool SymbolLibraryModel::isActive() const
{
    return m_isActive;
}

void SymbolLibraryModel::setActive(bool active)
{
    if (m_isActive == active) {
        return;
    }
    m_isActive = active;
    emit activeChanged();
    if (m_isActive && m_isUpdateNeeded) {
        updateGroups();
    }
}

QString SymbolLibraryModel::error() const
{
    return m_error;
}

void SymbolLibraryModel::setError(const QString& error)
{
    if (m_error != error) {
        m_error = error;
        emit errorChanged();
    }
}

void SymbolLibraryModel::showResult(const Ret& ret)
{
    setError(ret ? QString() : QString::fromStdString(ret.text()));
}

//---------------------------------------------------------
//   What can be done with a symbol
//---------------------------------------------------------

static SymbolDefinitionPtr definitionOf(const QVariantMap& item)
{
    return item["definition"].value<SymbolDefinitionPtr>();
}

void SymbolLibraryModel::insert(const QVariantMap& item)
{
    if (const SymbolDefinitionPtr definition = definitionOf(item)) {
        showResult(inserter()->insert({ { definition } }));
    }
}

QVariantList SymbolLibraryModel::menuItems(const QVariantMap& item) const
{
    const SymbolDefinitionPtr definition = definitionOf(item);
    if (!definition) {
        return {};
    }
    auto entry = [](const QString& id, const QString& title) {
        return QVariantMap { { "id", id }, { "title", title }, { "enabled", true } };
    };

    const SymbolSource source = library()->source(definition->id);
    const bool isInScoreGroup = item["group"].toString() == SCORE_GROUP;
    const bool isChangedBuiltIn = library()->isChangedBuiltIn(definition->id);

    QVariantList items;
    if (source != SymbolSource::Glyph || isInScoreGroup) {
        items << entry("edit", muse::qtrc("symbols", "Edit…"));
    }
    if (!isInScoreGroup && (source == SymbolSource::Glyph || source == SymbolSource::BuiltIn || isChangedBuiltIn)) {
        items << entry("editCopy", muse::qtrc("symbols", "Edit a copy…"));
    }
    if (source == SymbolSource::Own) {
        items << entry("duplicate", muse::qtrc("symbols", "Duplicate"));
    } else {
        items << entry("save", muse::qtrc("symbols", "Save to My symbols"));
    }
    items << entry("export", muse::qtrc("symbols", "Export…"));
    if (definition->kind == SymbolKind::Notehead && inserter()->isDrumSelected()) {
        items << entry("", "") << entry("drum", muse::qtrc("symbols", "Use for all notes of this drum"));
    }
    if (source == SymbolSource::Own && !isInScoreGroup) {
        items << entry("", "") << (isChangedBuiltIn ? entry("reset", muse::qtrc("symbols", "Reset to original"))
                                   : entry("delete", muse::qtrc("symbols", "Delete")));
    }
    return items;
}

void SymbolLibraryModel::handleMenuItem(const QString& menuId, const QVariantMap& item)
{
    const SymbolDefinitionPtr definition = definitionOf(item);
    if (!definition) {
        return;
    }

    if (menuId == "edit") {
        openEditor(definition->id, item["group"].toString() == SCORE_GROUP);
    } else if (menuId == "editCopy") {
        library()->setDraft(*definition);
        openEditor(QString(), false);
    } else if (menuId == "duplicate") {
        showResult(library()->duplicate(definition).ret);
    } else if (menuId == "save") {
        // One that comes with the app gets an id of its own, the others keep theirs and so stay the same symbol
        const bool isShared = library()->source(definition->id) == SymbolSource::Score;
        showResult(isShared ? library()->save(definition) : library()->duplicate(definition).ret);
    } else if (menuId == "drum") {
        showResult(inserter()->setDrumNotehead(definition));
    } else if (menuId == "export") {
        exportSymbols({ definition }, SymbolNames::displayName(*definition));
    } else if (menuId == "reset") {
        showResult(library()->remove(definition->id));
    } else if (menuId == "delete") {
        const std::string question = muse::qtrc("symbols", "Delete “%1” from My symbols?").arg(definition->name.toQString()).toStdString();
        const SymbolDefinitions& own = library()->own();
        const int users = static_cast<int>(std::count_if(own.cbegin(), own.cend(), [&definition](const SymbolDefinitionPtr& other) {
            return other->durationLine == definition->id || other->transitionLine == definition->id
                   || other->shape.continuationLine == definition->id;
        }));
        std::string text = muse::trc("symbols", "Scores that use it keep it.");
        if (users > 0) {
            text += "\n" + muse::qtrc("symbols", "%n of My symbols use(s) this line and will get a plain one.", nullptr, users).toStdString();
        }
        const IInteractive::Result result = interactive()->warningSync(
            question, text,
            { interactive()->buttonData(IInteractive::Button::Cancel),
              IInteractive::ButtonData(DELETE_BUTTON, muse::trc("symbols", "Delete"), true) }, DELETE_BUTTON);
        if (result.button() == DELETE_BUTTON) {
            showResult(library()->remove(definition->id));
        }
    }
}

void SymbolLibraryModel::openEditor(const QString& id, bool isFromScore, int kind)
{
    UriQuery uri("musescore://symbols/editor");
    uri.addParam("symbolId", Val(id.toStdString()));
    uri.addParam("isFromScore", Val(isFromScore));
    uri.addParam("newKind", Val(kind));
    interactive()->open(uri);
}

void SymbolLibraryModel::addPerformanceNotes()
{
    showResult(inserter()->addPerformanceNotes());
}

void SymbolLibraryModel::create(int kind)
{
    openEditor(QString(), false, kind);
}

static std::vector<std::string> fileFilter()
{
    return { muse::trc("symbols", "Symbols") + " (*." + SymbolDefinitionRW::FILE_SUFFIX + ")" };
}

void SymbolLibraryModel::importFile()
{
    const io::path_t path = interactive()->selectOpeningFileSync(muse::trc("symbols", "Import symbols"), "", fileFilter());
    if (!path.empty()) {
        showResult(library()->importFile(path).ret);
    }
}

bool SymbolLibraryModel::hasOwn() const
{
    return !library()->own().empty();
}

void SymbolLibraryModel::exportOwn()
{
    exportSymbols(library()->own(), muse::qtrc("symbols", "My symbols"));
}

void SymbolLibraryModel::exportSymbols(const SymbolDefinitions& definitions, const QString& name)
{
    QString fileName = name;
    fileName.replace('/', '-').replace(':', '-');
    const io::path_t path = interactive()->selectSavingFileSync(muse::trc("symbols", "Export symbols"),
                                                                fileName + "." + SymbolDefinitionRW::FILE_SUFFIX, fileFilter());
    if (!path.empty()) {
        showResult(library()->exportFile(path, definitions));
    }
}
