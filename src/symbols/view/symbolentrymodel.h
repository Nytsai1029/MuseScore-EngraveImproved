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

#include <QAbstractListModel>
#include <QRectF>
#include <QTransform>

#include "actions/actionable.h"
#include "actions/iactionsdispatcher.h"
#include "async/asyncable.h"
#include "context/iglobalcontext.h"
#include "engraving/iengravingfontsprovider.h"
#include "modularity/ioc.h"

#include "../internal/symbolfinder.h"
#include "../isymbolinserter.h"
#include "../isymbollibraryservice.h"

namespace mu::symbols {
//! The entry box: what is typed, and what it can mean. It opens at the selection, with the text of a symbol
//! that is selected
class SymbolEntryModel : public QAbstractListModel, public muse::Injectable, public muse::async::Asyncable,
    public muse::actions::Actionable
{
    Q_OBJECT

    Q_PROPERTY(bool isOpen READ isOpen NOTIFY isOpenChanged)
    Q_PROPERTY(QString text READ text WRITE setText NOTIFY textChanged)
    Q_PROPERTY(int currentRow READ currentRow WRITE setCurrentRow NOTIFY currentRowChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)

    //! Of the view of the score (NotationPaintView), and where the selection is in it. Empty if nothing is selected
    Q_PROPERTY(QVariant viewMatrix READ viewMatrix WRITE setViewMatrix NOTIFY viewMatrixChanged)
    Q_PROPERTY(QRectF selectionRect READ selectionRect NOTIFY selectionRectChanged)

    muse::Inject<ISymbolLibraryService> library = { this };
    muse::Inject<ISymbolInserter> inserter = { this };
    muse::Inject<context::IGlobalContext> globalContext = { this };
    muse::Inject<engraving::IEngravingFontsProvider> engravingFonts = { this };
    muse::Inject<muse::actions::IActionsDispatcher> dispatcher = { this };

public:
    explicit SymbolEntryModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void load();
    Q_INVOKABLE void close();
    Q_INVOKABLE void moveCurrent(int delta);
    //! Puts the current row into the score. The box stays open if that is not possible
    Q_INVOKABLE void accept();

    bool isOpen() const;
    QString text() const;
    void setText(const QString& text);
    int currentRow() const;
    void setCurrentRow(int row);
    QString error() const;
    QVariant viewMatrix() const;
    void setViewMatrix(const QVariant& matrix);
    QRectF selectionRect() const;

signals:
    void isOpenChanged();
    void textChanged();
    void currentRowChanged();
    void countChanged();
    void errorChanged();
    void viewMatrixChanged();
    void selectionRectChanged();

private:
    enum Roles {
        StepsRole = Qt::UserRole + 1, // { "name", "definition" } for each
        TitleRole,
        DetailRole
    };

    static constexpr size_t MAX_ROWS = 60;

    //! \p isRetyped: with what is selected, to change it
    void open(bool isRetyped);
    void putFirst(const SymbolEntry& entry);
    void updateFinder();
    void updateEntries();
    void setError(const QString& error);

    bool m_isOpen = false;
    bool m_isReplacing = false;
    QString m_text;
    int m_currentRow = -1;
    QString m_error;
    std::vector<SymbolEntry> m_entries;
    SymbolFinder m_finder;
    bool m_isFinderValid = false;
    QTransform m_viewMatrix;
};
}
