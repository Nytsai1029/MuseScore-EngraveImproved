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
#include <QSet>
#include <QTimer>

#include "async/asyncable.h"
#include "context/iglobalcontext.h"
#include "engraving/iengravingfontsprovider.h"
#include "iinteractive.h"
#include "modularity/ioc.h"

#include "../internal/symbolfinder.h"
#include "../isymbolinserter.h"
#include "../isymbollibraryservice.h"

namespace mu::symbols {
//! The symbols of the library pane: titles of groups, and rows of tiles below them
class SymbolLibraryModel : public QAbstractListModel, public muse::Injectable, public muse::async::Asyncable
{
    Q_OBJECT

    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
    //! How many tiles there are in a row
    Q_PROPERTY(int columns READ columns WRITE setColumns NOTIFY columnsChanged)
    //! While the pane is not shown, the score is not looked through
    Q_PROPERTY(bool active READ isActive WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)

    muse::Inject<ISymbolLibraryService> library = { this };
    muse::Inject<ISymbolInserter> inserter = { this };
    muse::Inject<context::IGlobalContext> globalContext = { this };
    muse::Inject<engraving::IEngravingFontsProvider> engravingFonts = { this };
    muse::Inject<muse::IInteractive> interactive = { this };

public:
    explicit SymbolLibraryModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString searchText() const;
    void setSearchText(const QString& text);
    int columns() const;
    void setColumns(int columns);
    bool isActive() const;
    void setActive(bool active);
    QString error() const;

    Q_INVOKABLE void load();
    Q_INVOKABLE void toggleGroup(const QString& group);

    //! What a row shows, to find it again when the rows have changed
    Q_INVOKABLE QString rowKey(int row) const;
    Q_INVOKABLE int rowOf(const QString& key) const;

    // An item is what the roles give: { "id", "name", "definition", "group" }
    Q_INVOKABLE void insert(const QVariantMap& item);
    //! { "id", "title", "enabled" }
    Q_INVOKABLE QVariantList menuItems(const QVariantMap& item) const;
    Q_INVOKABLE void handleMenuItem(const QString& menuId, const QVariantMap& item);

    //! The kinds in the order of SymbolKind
    Q_INVOKABLE void create(int kind);
    Q_INVOKABLE void addPerformanceNotes();
    Q_INVOKABLE void importFile();
    Q_INVOKABLE void exportOwn();
    Q_INVOKABLE bool hasOwn() const;

signals:
    //! After modelReset, which the list may be told of after others
    void rowsChanged();
    void searchTextChanged();
    void columnsChanged();
    void activeChanged();
    void errorChanged();

private:
    enum Roles {
        IsTitleRole = Qt::UserRole + 1,
        GroupRole,
        TitleRole,
        IsOpenRole,
        ItemsRole
    };

    struct Group {
        QString id;
        QString title;
        QVariantList items;
    };

    struct Row {
        size_t group = 0;
        int first = -1; // of the tiles; -1: the title of the group
    };

    void listenToNotation();
    void updateGroups();
    void updateFinder();
    void updateRows();
    void fillRows();
    void setError(const QString& error);
    void showResult(const muse::Ret& ret);

    void openEditor(const QString& id, bool isFromScore, int kind = 0);
    void exportSymbols(const SymbolDefinitions& definitions, const QString& name);

    std::vector<Group> m_groups;
    std::vector<Row> m_rows;
    QSet<QString> m_closedGroups;
    SymbolFinder m_finder;
    bool m_isFinderValid = false;

    QString m_searchText;
    int m_columns = 3;
    bool m_isActive = false;
    bool m_isUpdateNeeded = true;
    QString m_error;
    QTimer m_scoreTimer;
};
}
