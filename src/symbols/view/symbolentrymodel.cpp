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
#include "symbolentrymodel.h"

#include <algorithm>

#include "engraving/dom/engravingitem.h"
#include "engraving/iengravingfont.h"
#include "engraving/symbols/symboldrawing.h"
#include "notation/inotation.h"
#include "translation.h"

#include "../internal/glyphsymbols.h"
#include "../internal/symbolnames.h"
#include "scorestyle.h"

using namespace mu::symbols;
using namespace mu::engraving;
using namespace muse;

SymbolEntryModel::SymbolEntryModel(QObject* parent)
    : QAbstractListModel(parent), Injectable(iocCtxForQmlObject(this))
{
}

void SymbolEntryModel::load()
{
    dispatcher()->reg(this, "symbol-entry", [this]() { m_isOpen ? close() : open(false); });
    dispatcher()->reg(this, "symbol-retype", [this]() { open(true); });
    library()->changed().onNotify(this, [this]() { m_isFinderValid = false; });
    globalContext()->currentNotationChanged().onNotify(this, [this]() {
        m_isFinderValid = false;
        close();
    });
}

//---------------------------------------------------------
//   Opening and closing
//---------------------------------------------------------

bool SymbolEntryModel::isOpen() const
{
    return m_isOpen;
}

void SymbolEntryModel::open(bool isRetyped)
{
    if (!globalContext()->currentNotation()) {
        return;
    }
    m_isFinderValid = false; // the score has other symbols than last time
    updateFinder();

    const std::optional<SymbolEntry> selected = isRetyped ? inserter()->selected() : std::nullopt;
    m_isReplacing = selected.has_value();
    setError(QString());
    m_text = selected ? m_finder.textOf(*selected) : QString();
    emit textChanged();
    updateEntries();
    if (selected) {
        putFirst(*selected);
    }

    m_isOpen = true;
    emit selectionRectChanged();
    emit isOpenChanged();
}

void SymbolEntryModel::close()
{
    if (m_isOpen) {
        m_isOpen = false;
        emit isOpenChanged();
    }
}

QVariant SymbolEntryModel::viewMatrix() const
{
    return m_viewMatrix;
}

void SymbolEntryModel::setViewMatrix(const QVariant& matrix)
{
    const QTransform value = matrix.value<QTransform>();
    if (m_viewMatrix != value) {
        m_viewMatrix = value;
        emit viewMatrixChanged();
        emit selectionRectChanged();
    }
}

QRectF SymbolEntryModel::selectionRect() const
{
    const notation::INotationPtr notation = globalContext()->currentNotation();
    if (!notation || notation->interaction()->selection()->isNone()) {
        return QRectF();
    }
    return m_viewMatrix.mapRect(notation->interaction()->selection()->canvasBoundingRect().toQRectF());
}

//---------------------------------------------------------
//   Looking for symbols
//---------------------------------------------------------

void SymbolEntryModel::updateFinder()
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

void SymbolEntryModel::updateEntries()
{
    updateFinder();

    beginResetModel();
    if (m_text.trimmed().isEmpty()) {
        // What was used last is what is needed next
        m_entries.clear();
        for (const SymbolDefinitionPtr& definition : library()->recent()) {
            m_entries.push_back({ { definition } });
        }
    } else {
        m_entries = m_finder.entries(m_text);
        m_entries.resize(std::min(m_entries.size(), MAX_ROWS));
    }
    endResetModel();

    emit countChanged();
    // Nothing was typed: Return must not add anything
    m_currentRow = m_entries.empty() || m_text.trimmed().isEmpty() ? -1 : 0;
    emit currentRowChanged();
}

//! Return alone changes nothing, whatever else is called alike
void SymbolEntryModel::putFirst(const SymbolEntry& entry)
{
    beginResetModel();
    m_entries.erase(std::remove_if(m_entries.begin(), m_entries.end(), [&entry](const SymbolEntry& other) {
        return other.steps == entry.steps;
    }), m_entries.end());
    m_entries.insert(m_entries.begin(), entry);
    endResetModel();
    emit countChanged();
    m_currentRow = 0;
    emit currentRowChanged();
}

QString SymbolEntryModel::text() const
{
    return m_text;
}

void SymbolEntryModel::setText(const QString& text)
{
    if (m_text != text) {
        m_text = text;
        emit textChanged();
        setError(QString());
        updateEntries();
    }
}

int SymbolEntryModel::currentRow() const
{
    return m_currentRow;
}

void SymbolEntryModel::setCurrentRow(int row)
{
    if (m_currentRow != row && row >= 0 && row < rowCount()) {
        m_currentRow = row;
        emit currentRowChanged();
    }
}

void SymbolEntryModel::moveCurrent(int delta)
{
    if (rowCount() > 0) {
        setCurrentRow(std::clamp(m_currentRow + delta, 0, rowCount() - 1));
    }
}

int SymbolEntryModel::rowCount(const QModelIndex&) const
{
    return static_cast<int>(m_entries.size());
}

QVariant SymbolEntryModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= rowCount()) {
        return QVariant();
    }
    const SymbolEntry& entry = m_entries.at(index.row());
    switch (role) {
    case StepsRole: {
        QVariantList steps;
        for (const SymbolDefinitionPtr& definition : entry.steps) {
            SymbolDefinitionPtr shown = definition;
            if (!entry.text.empty()) {
                SymbolDefinition line = *definition;
                line.body.setMiddleText(SymbolDrawing::middleText(entry.text, SymbolDrawing::params(currentScoreStyle(globalContext().get()),
                                                                                                   SPATIUM20)));
                shown = std::make_shared<const SymbolDefinition>(line);
            }
            steps << QVariantMap { { "name", SymbolNames::displayName(*definition) }, { "definition", QVariant::fromValue(shown) } };
        }
        return steps;
    }
    case TitleRole: {
        QStringList names;
        for (const SymbolDefinitionPtr& definition : entry.steps) {
            names << SymbolNames::displayName(*definition);
        }
        return names.join(QString::fromUtf8(" → ")) + (entry.isOpenEnd || entry.measures > 0 ? QString::fromUtf8(" →") : QString());
    }
    case DetailRole: {
        if (entry.measures > 0) {
            return muse::qtrc("symbols", "%n measure(s)", nullptr, entry.measures);
        }
        if (entry.isOpenEnd) {
            return muse::qtrc("symbols", "To the end of the selection");
        }
        const SymbolDefinition& definition = *entry.steps.back();
        if (SymbolNames::isBuiltIn(definition.id)) {
            return SymbolNames::displayCategory(definition.category);
        }
        if (GlyphSymbols::glyphOf(definition.id) != SymId::noSym) {
            return muse::qtrc("symbols", "Music font");
        }
        return library()->source(definition.id) == SymbolSource::Own ? muse::qtrc("symbols", "My symbols")
               : muse::qtrc("symbols", "In this score");
    }
    default:
        return QVariant();
    }
}

QHash<int, QByteArray> SymbolEntryModel::roleNames() const
{
    return { { StepsRole, "steps" }, { TitleRole, "title" }, { DetailRole, "detail" } };
}

//---------------------------------------------------------
//   Putting it into the score
//---------------------------------------------------------

QString SymbolEntryModel::error() const
{
    return m_error;
}

void SymbolEntryModel::setError(const QString& error)
{
    if (m_error != error) {
        m_error = error;
        emit errorChanged();
    }
}

void SymbolEntryModel::accept()
{
    if (m_text.trimmed().isEmpty() && m_currentRow < 0) {
        close();
        return;
    }
    if (m_currentRow < 0 || m_currentRow >= rowCount()) {
        setError(muse::qtrc("symbols", "There is no symbol of this name."));
        return;
    }

    const SymbolEntry entry = m_entries.at(m_currentRow);
    const Ret ret = m_isReplacing ? inserter()->replaceSelected(entry) : inserter()->insert(entry);
    if (!ret) {
        setError(QString::fromStdString(ret.text()));
        return;
    }
    close();
}
