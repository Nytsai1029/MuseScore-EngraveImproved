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

#include "engraving/iengravingfontsprovider.h"
#include "modularity/ioc.h"

#include "../internal/symbolfinder.h"
#include "../isymbollibraryservice.h"

namespace mu::symbols {
//! The glyphs of the music font to choose from: the ones that contemporary music uses most, or all of them
class GlyphPickerModel : public QAbstractListModel, public muse::Injectable
{
    Q_OBJECT

    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
    Q_PROPERTY(bool showsAll READ showsAll WRITE setShowsAll NOTIFY showsAllChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

    muse::Inject<ISymbolLibraryService> library = { this };
    muse::Inject<engraving::IEngravingFontsProvider> engravingFonts = { this };

public:
    explicit GlyphPickerModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void load();

    QString searchText() const;
    void setSearchText(const QString& text);
    bool showsAll() const;
    void setShowsAll(bool all);

signals:
    void searchTextChanged();
    void showsAllChanged();
    void countChanged();

private:
    enum Roles {
        NameRole = Qt::UserRole + 1,
        GlyphRole,
        DefinitionRole
    };

    void update();

    std::vector<engraving::SymId> m_all;
    std::vector<engraving::SymId> m_common;
    SymbolDefinitions m_shown;
    SymbolFinder m_finder;
    QString m_searchText;
    bool m_showsAll = false;
};
}
