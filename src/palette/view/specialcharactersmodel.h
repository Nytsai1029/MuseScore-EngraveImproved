/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore BVBA and others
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
#include <QFont>

#include <vector>

#include "async/asyncable.h"
#include "modularity/ioc.h"
#include "context/iglobalcontext.h"
#include "draw/types/font.h"
#include "engraving/iengravingfontsprovider.h"
#include "engraving/types/symid.h"
#include "ui/imainwindow.h"

namespace mu::palette {
//! NOTE The characters and symbols which can be put into the edited text, by categories.
//! A search goes through the names and the codes of all of them
class SpecialCharactersModel : public QAbstractListModel, public muse::async::Asyncable
{
    Q_OBJECT

    INJECT(context::IGlobalContext, globalContext)
    INJECT(engraving::IEngravingFontsProvider, engravingFonts)
    INJECT(muse::ui::IMainWindow, mainWindow)

    //! NOTE Each group is { "title", "detail", "categories": [ { "title", "id" } ] }
    Q_PROPERTY(QVariantList groups READ groups NOTIFY groupsChanged)
    Q_PROPERTY(int currentCategory READ currentCategory WRITE setCurrentCategory NOTIFY currentCategoryChanged)
    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    explicit SpecialCharactersModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QVariantList groups() const;

    int currentCategory() const;
    void setCurrentCategory(int category);

    QString searchText() const;
    void setSearchText(const QString& text);

    Q_INVOKABLE void load();

    //! NOTE { "text", "font", "name", "code" }, empty if there is no such row
    Q_INVOKABLE QVariantMap character(int row) const;
    Q_INVOKABLE void insert(int row);

signals:
    void groupsChanged();
    void currentCategoryChanged();
    void searchTextChanged();
    void countChanged();

private:
    enum Roles {
        RoleText = Qt::UserRole + 1,
        RoleFont,
        RoleName,
        RoleCode
    };

    enum class FontKind : unsigned char {
        Symbol, // the music font of the score
        Text,   // the font of the edited text
        MusicText // the musical text font of the score
    };

    struct Character {
        engraving::SymId symId = engraving::SymId::noSym;
        char32_t code = 0;
        FontKind font = FontKind::Text;
    };

    using Characters = std::vector<Character>;

    void updateFonts();
    void listenToStyle();
    void updateCharacters();

    Characters commonCharacters() const;
    Characters charactersOfCategory(int category) const;
    Characters foundCharacters(const QString& text) const;

    char32_t codeOf(const Character& character) const;
    QFont fontOf(const Character& character) const;
    QString nameOf(const Character& character) const;

    muse::draw::Font m_symbolFont;
    muse::draw::Font m_fallbackSymbolFont;
    muse::draw::Font m_textFont;
    muse::draw::Font m_musicTextFont;
    std::vector<char32_t> m_musicTextCodes;

    int m_currentCategory = 0;
    QString m_searchText;
    Characters m_characters;
};
}
