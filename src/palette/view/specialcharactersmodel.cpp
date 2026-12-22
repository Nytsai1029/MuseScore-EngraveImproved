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
#include "specialcharactersmodel.h"

#include <QWindow>

#include "specialcharacters.h"

#include "draw/fontmetrics.h"

#include "engraving/dom/masterscore.h"
#include "engraving/dom/symbol.h"
#include "engraving/dom/textbase.h"
#include "engraving/style/styledef.h"

#include "notation/inotation.h"
#include "notation/inotationinteraction.h"
#include "notation/inotationstyle.h"

using namespace mu::engraving;
using namespace mu::notation;
using namespace mu::palette;
using namespace muse;

// The categories of a group follow each other from here
static constexpr int COMMON_CATEGORY = 0;
static constexpr int SMUFL_CATEGORIES = 1000;
static constexpr int MUSIC_TEXT_CATEGORIES = 2000;
static constexpr int UNICODE_CATEGORIES = 3000;

static constexpr int GLYPH_POINT_SIZE = 20;

static bool isVisibleCharacter(char32_t code)
{
    return QChar::isPrint(code) || QChar::category(code) == QChar::Other_PrivateUse;
}

static QString codeTitle(char32_t code)
{
    return QString("U+%1").arg(QString::number(static_cast<uint>(code), 16).toUpper().rightJustified(4, QLatin1Char('0')));
}

SpecialCharactersModel::SpecialCharactersModel(QObject* parent)
    : QAbstractListModel(parent)
{
}

void SpecialCharactersModel::load()
{
    listenToStyle();

    globalContext()->currentNotationChanged().onNotify(this, [this]() {
        listenToStyle();
        updateFonts();
    });

    updateFonts();
}

void SpecialCharactersModel::listenToStyle()
{
    const INotationPtr notation = globalContext()->currentNotation();
    if (!notation || !notation->style()) {
        return;
    }

    notation->style()->styleChanged().onNotify(this, [this]() {
        updateFonts();
    });
}

void SpecialCharactersModel::updateFonts()
{
    const auto symbolFont = [](const std::string& family) {
        draw::Font font(String::fromStdString(family), draw::Font::Type::MusicSymbol);
        font.setPointSizeF(GLYPH_POINT_SIZE);
        font.setNoFontMerging(true);
        return font;
    };

    m_symbolFont = symbolFont(gpaletteScore->engravingFont()->family());
    m_fallbackSymbolFont = symbolFont(engravingFonts()->fallbackFont()->family());

    const INotationPtr notation = globalContext()->currentNotation();

    const TextBase* editedText = notation ? notation->interaction()->editedText() : nullptr;
    if (editedText) {
        m_textFont = editedText->font();
    }
    m_textFont.setPointSizeF(GLYPH_POINT_SIZE);

    String musicTextFamily(u"Leland Text");
    if (notation && notation->style()) {
        const String styleFamily = notation->style()->styleValue(Sid::musicalTextFont).value<String>();
        if (!styleFamily.empty()) {
            musicTextFamily = styleFamily;
        }
    }

    if (m_musicTextFont.family().id() != musicTextFamily) {
        m_musicTextFont = draw::Font(musicTextFamily, draw::Font::Type::MusicSymbolText);
        m_musicTextFont.setPointSizeF(GLYPH_POINT_SIZE);
        m_musicTextFont.setNoFontMerging(true);
        m_musicTextCodes = draw::FontMetrics(m_musicTextFont).characterCodes();

        emit groupsChanged();
    }

    updateCharacters();
}

QVariantList SpecialCharactersModel::groups() const
{
    const auto category = [](const QString& title, int id) {
        return QVariantMap { { "title", title }, { "id", id } };
    };

    const auto unicodeTitle = [](int range) {
        return muse::qtrc("palette/unicodeRanges", unicodeRanges[range].name);
    };

    QVariantList smuflCategories;
    int id = SMUFL_CATEGORIES;
    for (const auto& pair : Smufl::smuflRanges()) {
        smuflCategories << category(pair.first.toQString(), id++);
    }

    QVariantList musicTextCategories { category(muse::qtrc("palette", "All glyphs"), MUSIC_TEXT_CATEGORIES) };
    QVariantList unicodeCategories;
    for (int i = 0; i < UNICODE_RANGE_COUNT; ++i) {
        const UnicodeRange& range = unicodeRanges[i];
        const bool isInMusicText = std::any_of(m_musicTextCodes.cbegin(), m_musicTextCodes.cend(), [&range](char32_t code) {
            return code >= range.first && code <= range.last;
        });
        if (isInMusicText) {
            musicTextCategories << category(unicodeTitle(i), MUSIC_TEXT_CATEGORIES + 1 + i);
        }
        unicodeCategories << category(unicodeTitle(i), UNICODE_CATEGORIES + i);
    }

    const auto group = [](const QString& title, const QString& detail, const QVariantList& categories) {
        return QVariantMap { { "title", title }, { "detail", detail }, { "categories", categories } };
    };

    return {
        group(muse::qtrc("palette", "Common symbols"), QString(),
              { category(muse::qtrc("palette", "Common symbols"), COMMON_CATEGORY) }),
        group(muse::qtrc("palette", "Musical symbols"), m_symbolFont.family().id().toQString(), smuflCategories),
        group(muse::qtrc("palette", "Music text"), m_musicTextFont.family().id().toQString(), musicTextCategories),
        group(muse::qtrc("palette", "Unicode symbols"), m_textFont.family().id().toQString(), unicodeCategories)
    };
}

int SpecialCharactersModel::currentCategory() const
{
    return m_currentCategory;
}

void SpecialCharactersModel::setCurrentCategory(int category)
{
    if (m_currentCategory == category) {
        return;
    }

    m_currentCategory = category;
    emit currentCategoryChanged();

    updateCharacters();
}

QString SpecialCharactersModel::searchText() const
{
    return m_searchText;
}

void SpecialCharactersModel::setSearchText(const QString& text)
{
    if (m_searchText == text) {
        return;
    }

    m_searchText = text;
    emit searchTextChanged();

    updateCharacters();
}

void SpecialCharactersModel::updateCharacters()
{
    beginResetModel();
    m_characters = m_searchText.isEmpty() ? charactersOfCategory(m_currentCategory) : foundCharacters(m_searchText);
    endResetModel();

    emit countChanged();
}

SpecialCharactersModel::Characters SpecialCharactersModel::commonCharacters() const
{
    Characters result;

    for (char32_t code : unicodeAccidentals) {
        result.push_back({ SymId::noSym, code, FontKind::Text });
    }
    for (SymId id : commonScoreSymbols) {
        result.push_back({ id, 0, FontKind::Symbol });
    }
    for (char32_t code : commonTextSymbols) {
        result.push_back({ SymId::noSym, code, FontKind::Text });
    }

    return result;
}

SpecialCharactersModel::Characters SpecialCharactersModel::charactersOfCategory(int category) const
{
    Characters result;

    if (category >= UNICODE_CATEGORIES) {
        const UnicodeRange& range = unicodeRanges[category - UNICODE_CATEGORIES];
        for (char32_t code = range.first; code <= range.last; ++code) {
            if (isVisibleCharacter(code)) {
                result.push_back({ SymId::noSym, code, FontKind::Text });
            }
        }
    } else if (category >= MUSIC_TEXT_CATEGORIES) {
        const int range = category - MUSIC_TEXT_CATEGORIES - 1; // -1 for all of them
        for (char32_t code : m_musicTextCodes) {
            const bool isInRange = range < 0 || (code >= unicodeRanges[range].first && code <= unicodeRanges[range].last);
            if (isInRange && isVisibleCharacter(code)) {
                result.push_back({ SymId::noSym, code, FontKind::MusicText });
            }
        }
    } else if (category >= SMUFL_CATEGORIES) {
        for (SymId id : std::next(Smufl::smuflRanges().begin(), category - SMUFL_CATEGORIES)->second) {
            result.push_back({ id, 0, FontKind::Symbol });
        }
    } else {
        result = commonCharacters();
    }

    return result;
}

SpecialCharactersModel::Characters SpecialCharactersModel::foundCharacters(const QString& text) const
{
    Characters result;

    // One character is looked for itself, and "U+E262", "0xE262" or "E262" by its code
    const QList<uint> typed = text.toUcs4();
    if (typed.size() == 1) {
        result.push_back({ SymId::noSym, typed.front(), FontKind::Text });
    }

    QString hex = text;
    if (hex.startsWith("U+", Qt::CaseInsensitive) || hex.startsWith("0x", Qt::CaseInsensitive)) {
        hex = hex.mid(2);
    }
    bool isCode = false;
    const char32_t code = hex.size() >= 4 ? hex.toUInt(&isCode, 16) : 0;
    if (isCode && code <= QChar::LastValidCodePoint && isVisibleCharacter(code) && symIdForSmuflCode(code) == SymId::noSym) {
        result.push_back({ SymId::noSym, code, FontKind::Text });
    }

    for (size_t i = 1; i < size_t(SymId::lastSym); ++i) {
        const Character character { static_cast<SymId>(i), 0, FontKind::Symbol };
        const char32_t symbolCode = codeOf(character);
        if (!symbolCode) {
            continue;
        }

        if ((isCode && symbolCode == code)
            || nameOf(character).contains(text, Qt::CaseInsensitive)
            || QString::fromLatin1(SymNames::nameForSymId(character.symId).ascii()).contains(text, Qt::CaseInsensitive)) {
            result.push_back(character);
        }
    }

    return result;
}

char32_t SpecialCharactersModel::codeOf(const Character& character) const
{
    if (character.font != FontKind::Symbol) {
        return character.code;
    }

    const IEngravingFontPtr font = gpaletteScore->engravingFont();
    return font->isValid(character.symId) ? font->symCode(character.symId)
           : engravingFonts()->fallbackFont()->symCode(character.symId);
}

QFont SpecialCharactersModel::fontOf(const Character& character) const
{
    switch (character.font) {
    case FontKind::Symbol:
        return gpaletteScore->engravingFont()->isValid(character.symId) ? m_symbolFont.toQFont() : m_fallbackSymbolFont.toQFont();
    case FontKind::MusicText:
        return m_musicTextFont.toQFont();
    case FontKind::Text:
        break;
    }

    return m_textFont.toQFont();
}

QString SpecialCharactersModel::nameOf(const Character& character) const
{
    const SymId id = character.font == FontKind::Symbol ? character.symId : symIdForSmuflCode(character.code);
    return id == SymId::noSym ? QString() : SymNames::translatedUserNameForSymId(id).toQString();
}

int SpecialCharactersModel::rowCount(const QModelIndex&) const
{
    return static_cast<int>(m_characters.size());
}

QVariant SpecialCharactersModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= rowCount()) {
        return QVariant();
    }

    const Character& character = m_characters.at(index.row());

    switch (role) {
    case RoleText: {
        const char32_t code = codeOf(character);
        return QString::fromUcs4(&code, 1);
    }
    case RoleFont: return fontOf(character);
    case RoleName: return nameOf(character);
    case RoleCode: return codeTitle(codeOf(character));
    default: break;
    }

    return QVariant();
}

QHash<int, QByteArray> SpecialCharactersModel::roleNames() const
{
    return {
        { RoleText, "glyphText" },
        { RoleFont, "glyphFont" },
        { RoleName, "glyphName" },
        { RoleCode, "glyphCode" }
    };
}

QVariantMap SpecialCharactersModel::character(int row) const
{
    if (row < 0 || row >= rowCount()) {
        return QVariantMap();
    }

    const QModelIndex idx = index(row);
    return {
        { "text", data(idx, RoleText) },
        { "font", data(idx, RoleFont) },
        { "name", data(idx, RoleName) },
        { "code", data(idx, RoleCode) }
    };
}

void SpecialCharactersModel::insert(int row)
{
    const INotationPtr notation = globalContext()->currentNotation();
    if (!notation || row < 0 || row >= rowCount()) {
        return;
    }

    const Character character = m_characters.at(row);

    if (character.font == FontKind::Symbol) {
        const auto symbol = std::make_shared<Symbol>(gpaletteScore->dummy());
        symbol->setSym(character.symId, gpaletteScore->engravingFont());
        notation->interaction()->applyPaletteElement(symbol.get());
    } else {
        const auto symbol = std::make_shared<FSymbol>(gpaletteScore->dummy());
        symbol->setCode(character.code);
        symbol->setFont(character.font == FontKind::MusicText ? m_musicTextFont : m_textFont);
        notation->interaction()->applyPaletteElement(symbol.get());
    }

    //! NOTE The typing goes on in the score, the window of the characters stays over it
    if (QWindow* window = mainWindow()->qWindow()) {
        window->requestActivate();
    }
}
