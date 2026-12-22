/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited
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
#include "specialcharactersdialog.h"

#include <QLabel>
#include <QListWidget>
#include <QSplitter>
#include <QVBoxLayout>
#include <QWidget>

#include "palettewidget.h"
#include "../specialcharacters.h"

#include "translation.h"

#include "draw/fontmetrics.h"

#include "engraving/dom/masterscore.h"
#include "engraving/dom/score.h"
#include "engraving/dom/symbol.h"
#include "engraving/dom/textbase.h"
#include "engraving/infrastructure/smufl.h"
#include "engraving/style/styledef.h"
#include "engraving/types/symnames.h"

#include "notation/inotation.h"
#include "notation/inotationinteraction.h"
#include "notation/inotationstyle.h"

#include "ui/view/widgetstatestore.h"

static const QString SPECIAL_CHARACTERS_DIALOG_NAME("SpecialCharactersDialog");

using namespace mu::engraving;
using namespace mu::notation;
using namespace mu::palette;
using namespace muse;
using namespace muse::ui;

static constexpr int MUSIC_TEXT_RANGE_ALL = -1;
static constexpr int MUSIC_TEXT_RANGE_OTHER = -2;

static int unicodeRangeIndexForCode(char32_t code)
{
    for (int i = 0; i < UNICODE_RANGE_COUNT; ++i) {
        if (code >= unicodeRanges[i].first && code <= unicodeRanges[i].last) {
            return i;
        }
    }
    return MUSIC_TEXT_RANGE_OTHER;
}

//---------------------------------------------------------
//   SpecialCharactersDialog
//---------------------------------------------------------

SpecialCharactersDialog::SpecialCharactersDialog(QWidget* parent)
    : TopLevelDialog(parent)
{
    setObjectName(SPECIAL_CHARACTERS_DIALOG_NAME);
    setWindowFlags(Qt::Tool);
    setupUi(this);

    m_pCommon = new PaletteWidget;
    m_pCommon->setMag(0.8);
    m_pCommon->setGridSize(33, 60);
    m_pCommon->setReadOnly(true);

    m_pSmufl = new PaletteWidget;
    m_pSmufl->setMag(0.8);
    m_pSmufl->setGridSize(33, 60);
    m_pSmufl->setReadOnly(true);

    m_pUnicode = new PaletteWidget;
    m_pUnicode->setMag(0.8);
    m_pUnicode->setGridSize(33, 60);
    m_pUnicode->setReadOnly(true);

    m_pMusicText = new PaletteWidget;
    m_pMusicText->setMag(0.8);
    m_pMusicText->setGridSize(33, 60);
    m_pMusicText->setReadOnly(true);

    PaletteScrollArea* psa = new PaletteScrollArea(m_pCommon);
    psa->setRestrictHeight(false);

    tabWidget->clear();
    tabWidget->addTab(psa, muse::qtrc("palette", "Common symbols"));

    psa = new PaletteScrollArea(m_pSmufl);
    psa->setRestrictHeight(false);

    QSplitter* ws = new QSplitter;
    m_lws = new QListWidget;

    QStringList smuflRangeNames;
    for (const auto& pair: Smufl::smuflRanges()) {
        smuflRangeNames << pair.first.toQString();
    }

    m_lws->addItems(smuflRangeNames);
    m_lws->setCurrentRow(0);

    ws->addWidget(m_lws);
    ws->addWidget(psa);

    tabWidget->addTab(ws, muse::qtrc("palette", "Musical symbols"));

    QWidget* musicTextPage = new QWidget;
    QVBoxLayout* musicTextLayout = new QVBoxLayout(musicTextPage);
    musicTextLayout->setContentsMargins(6, 6, 6, 0);
    musicTextLayout->setSpacing(6);

    m_musicTextFontLabel = new QLabel;
    musicTextLayout->addWidget(m_musicTextFontLabel);

    PaletteScrollArea* pmt = new PaletteScrollArea(m_pMusicText);
    pmt->setRestrictHeight(false);

    QSplitter* wmt = new QSplitter;
    m_lwmt = new QListWidget;
    wmt->addWidget(m_lwmt);
    wmt->addWidget(pmt);
    musicTextLayout->addWidget(wmt, 1);

    tabWidget->addTab(musicTextPage, muse::qtrc("palette", "Music text"));

    psa = new PaletteScrollArea(m_pUnicode);
    psa->setRestrictHeight(false);

    QSplitter* wu = new QSplitter;
    m_lwu = new QListWidget;
    m_lwu->setSortingEnabled(true);

    int index = 0;
    for (const UnicodeRange& range : unicodeRanges) {
        QListWidgetItem* newItem = new QListWidgetItem(muse::qtrc("palette/unicodeRanges", range.name));
        newItem->setData(Qt::UserRole, index);
        m_lwu->addItem(newItem);
        if (index == 0) {
            m_lwu->setCurrentItem(newItem);
        }
        index++;
    }

    wu->addWidget(m_lwu);
    wu->addWidget(psa);

    tabWidget->addTab(wu, muse::qtrc("palette", "Unicode symbols"));

    connect(m_lws, &QListWidget::currentRowChanged, this, &SpecialCharactersDialog::populateSmufl);
    connect(m_lwu, &QListWidget::currentRowChanged, this, &SpecialCharactersDialog::populateUnicode);
    connect(m_lwmt, &QListWidget::currentRowChanged, this, &SpecialCharactersDialog::populateMusicText);

    // others are done in setFont
    populateSmufl();
    listenToMusicTextFontChanges();
    refreshMusicText();

    setFocusPolicy(Qt::NoFocus);

    INotationPtr notation = globalContext()->currentNotation();
    INotationInteractionPtr interaction = notation ? notation->interaction() : nullptr;

    if (interaction) {
        const TextBase* editedText = interaction->editedText();
        setFont(editedText->font());
    }
}

void SpecialCharactersDialog::showEvent(QShowEvent* event)
{
    WidgetStateStore::restoreGeometry(this);
    TopLevelDialog::showEvent(event);
    refreshMusicText();
}

void SpecialCharactersDialog::hideEvent(QHideEvent* event)
{
    WidgetStateStore::saveGeometry(this);
    QDialog::hideEvent(event);
}

//---------------------------------------------------------
//   populateCommon
//---------------------------------------------------------

void SpecialCharactersDialog::populateCommon()
{
    m_pCommon->clear();

    for (char32_t id : unicodeAccidentals) {
        std::shared_ptr<FSymbol> fs = std::make_shared<FSymbol>(gpaletteScore->dummy());
        fs->setCode(id);
        fs->setFont(m_font);
        m_pCommon->appendElement(fs, QString::fromUcs4(&id, 1));
    }

    for (SymId id : commonScoreSymbols) {
        std::shared_ptr<Symbol> s = std::make_shared<Symbol>(gpaletteScore->dummy());
        s->setSym(id, gpaletteScore->engravingFont());
        m_pCommon->appendElement(s, SymNames::translatedUserNameForSymId(id));
    }

    for (char32_t id : commonTextSymbols) {
        std::shared_ptr<FSymbol> fs = std::make_shared<FSymbol>(gpaletteScore->dummy());
        fs->setCode(id);
        fs->setFont(m_font);
        m_pCommon->appendElement(fs, QString::fromUcs4(&id, 1));
    }
}

//---------------------------------------------------------
//   populateSmufl
//---------------------------------------------------------

void SpecialCharactersDialog::populateSmufl()
{
    m_pSmufl->clear();

    int row = m_lws->currentRow();
    std::vector<SymId> symIds = std::next(Smufl::smuflRanges().begin(), row)->second;

    for (SymId symId : symIds) {
        std::shared_ptr<Symbol> s = std::make_shared<Symbol>(gpaletteScore->dummy());
        s->setSym(symId, gpaletteScore->engravingFont());
        m_pSmufl->appendElement(s, SymNames::translatedUserNameForSymId(symId));
    }
}

//---------------------------------------------------------
//   populateUnicode
//---------------------------------------------------------

void SpecialCharactersDialog::populateUnicode()
{
    int row = m_lwu->currentItem()->data(Qt::UserRole).toInt();
    const UnicodeRange& range = unicodeRanges[row];
    m_pUnicode->clear();
    for (char32_t code = range.first; code <= range.last; ++code) {
        std::shared_ptr<FSymbol> fs = std::make_shared<FSymbol>(gpaletteScore->dummy());
        fs->setCode(code);
        fs->setFont(m_font);
        m_pUnicode->appendElement(fs, QString("0x%1").arg(static_cast<int>(code), 5, 16, QLatin1Char('0')));
    }
}

void SpecialCharactersDialog::setFont(const muse::draw::Font& font)
{
    m_font = font;
    m_font.setPointSizeF(20);
    populateUnicode();
    populateCommon();
    update();
}

muse::draw::Font SpecialCharactersDialog::currentMusicTextFont() const
{
    String family(u"Leland Text");
    INotationPtr notation = globalContext()->currentNotation();
    if (notation && notation->style()) {
        const String styleFamily = notation->style()->styleValue(Sid::musicalTextFont).value<String>();
        if (!styleFamily.empty()) {
            family = styleFamily;
        }
    }

    muse::draw::Font font(family, muse::draw::Font::Type::MusicSymbolText);
    font.setPointSizeF(20);
    font.setNoFontMerging(true);
    return font;
}

void SpecialCharactersDialog::listenToMusicTextFontChanges()
{
    auto subscribeToStyle = [this]() {
        INotationPtr notation = globalContext()->currentNotation();
        if (notation && notation->style()) {
            notation->style()->styleChanged().onNotify(this, [this]() {
                refreshMusicText();
            });
        }
    };

    globalContext()->currentNotationChanged().onNotify(this, [this, subscribeToStyle]() {
        subscribeToStyle();
        refreshMusicText();
    });

    subscribeToStyle();
}

void SpecialCharactersDialog::refreshMusicText()
{
    m_musicTextFont = currentMusicTextFont();
    if (m_musicTextFontLabel) {
        m_musicTextFontLabel->setText(m_musicTextFont.family().id().toQString());
    }

    if (!m_lwmt) {
        return;
    }

    muse::draw::FontMetrics fm(m_musicTextFont);
    m_musicTextCodes = fm.characterCodes();

    QString previousRange;
    if (m_lwmt->currentItem()) {
        previousRange = m_lwmt->currentItem()->data(Qt::UserRole).toString();
    }

    std::vector<char> rangeHasGlyph(UNICODE_RANGE_COUNT, 0);
    bool hasOther = false;
    for (char32_t code : m_musicTextCodes) {
        const int index = unicodeRangeIndexForCode(code);
        if (index == MUSIC_TEXT_RANGE_OTHER) {
            hasOther = true;
        } else {
            rangeHasGlyph[index] = 1;
        }
    }

    m_lwmt->blockSignals(true);
    m_lwmt->clear();

    QListWidgetItem* itemToSelect = nullptr;
    auto addRangeItem = [this, &previousRange, &itemToSelect](const QString& name, int role) {
        QListWidgetItem* item = new QListWidgetItem(name);
        item->setData(Qt::UserRole, role);
        m_lwmt->addItem(item);
        if (QString::number(role) == previousRange) {
            itemToSelect = item;
        }
    };

    if (!m_musicTextCodes.empty()) {
        addRangeItem(muse::qtrc("palette", "All glyphs"), MUSIC_TEXT_RANGE_ALL);
    }

    for (int i = 0; i < UNICODE_RANGE_COUNT; ++i) {
        if (!rangeHasGlyph[i]) {
            continue;
        }
        addRangeItem(muse::qtrc("palette/unicodeRanges", unicodeRanges[i].name), i);
    }

    if (hasOther) {
        addRangeItem(muse::qtrc("palette", "Other"), MUSIC_TEXT_RANGE_OTHER);
    }

    if (!itemToSelect && m_lwmt->count() > 0) {
        itemToSelect = m_lwmt->item(0);
    }
    m_lwmt->setCurrentItem(itemToSelect);
    m_lwmt->blockSignals(false);

    populateMusicText();
}

void SpecialCharactersDialog::populateMusicText()
{
    m_pMusicText->clear();
    if (!m_lwmt || !m_lwmt->currentItem()) {
        return;
    }

    const int rangeIdx = m_lwmt->currentItem()->data(Qt::UserRole).toInt();
    for (char32_t code : m_musicTextCodes) {
        if (rangeIdx >= 0) {
            const UnicodeRange& range = unicodeRanges[rangeIdx];
            if (code < range.first || code > range.last) {
                continue;
            }
        } else if (rangeIdx == MUSIC_TEXT_RANGE_OTHER) {
            if (unicodeRangeIndexForCode(code) != MUSIC_TEXT_RANGE_OTHER) {
                continue;
            }
        }

        std::shared_ptr<FSymbol> fs = std::make_shared<FSymbol>(gpaletteScore->dummy());
        fs->setCode(code);
        fs->setFont(m_musicTextFont);
        m_pMusicText->appendElement(fs, musicTextGlyphName(code));
    }
}
