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
#include <gtest/gtest.h>

#include <QImage>
#include <QPainter>

#include "engraving/dom/chord.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/note.h"
#include "engraving/dom/segment.h"
#include "engraving/dom/symbol.h"
#include "engraving/symbols/symbollibrary.h"
#include "engraving/tests/utils/scorerw.h"
#include "modularity/ioc.h"

#include "symbols/internal/symbolinserter.h"
#include "symbols/internal/symbollibraryservice.h"
#include "symbols/internal/symbolpainter.h"
#include "symbols/internal/symbolpreviewscore.h"

using namespace mu::symbols;
using namespace mu::engraving;

using Anchor = SymbolDefinition::Anchor;

class Symbols_InserterTests : public ::testing::Test
{
protected:
    void SetUp() override
    {
        // The music of the preview: | B F D | A A C |
        m_score.reset(ScoreRW::readScore(u"../data/preview.mscx"));
        ASSERT_TRUE(m_score);
        for (Segment* segment = m_score->firstSegment(SegmentType::ChordRest); segment; segment = segment->next1(SegmentType::ChordRest)) {
            m_chords.push_back(toChord(segment->element(0)));
        }
        ASSERT_EQ(m_chords.size(), size_t(6));
    }

    static SymbolDefinitionPtr builtIn(const String& id)
    {
        return SymbolLibraryService::find(SymbolLibraryService::loadBuiltIn(), id);
    }

    std::unique_ptr<MasterScore> m_score;
    std::vector<Chord*> m_chords;
};

TEST_F(Symbols_InserterTests, symbolGoesWhereTheSelectionIs)
{
    m_score->select(m_chords.at(1)->upNote());
    ASSERT_EQ(SymbolInserter::targets(m_score.get(), Anchor::Beat).size(), size_t(1));
    EXPECT_EQ(SymbolInserter::targets(m_score.get(), Anchor::Beat).front(), m_chords.at(1));
    EXPECT_EQ(SymbolInserter::targets(m_score.get(), Anchor::Note).front(), m_chords.at(1)->upNote());

    m_score->select(m_chords.at(4)->upNote(), SelectType::ADD);
    EXPECT_EQ(SymbolInserter::targets(m_score.get(), Anchor::Beat).size(), size_t(2));

    m_score->deselectAll();
    EXPECT_TRUE(SymbolInserter::targets(m_score.get(), Anchor::Beat).empty());
}

TEST_F(Symbols_InserterTests, chordGetsOneSymbolAtItsBeat)
{
    m_score->startCmd(muse::TranslatableString::untranslatable("test"));
    m_score->addNote(m_chords.at(0), NoteVal(60));
    m_score->endCmd();
    ASSERT_EQ(m_chords.at(0)->notes().size(), size_t(2));
    m_score->deselectAll();
    for (Note* note : m_chords.at(0)->notes()) {
        m_score->select(note, SelectType::ADD);
    }
    EXPECT_EQ(SymbolInserter::targets(m_score.get(), Anchor::Beat).size(), size_t(1));
    EXPECT_EQ(SymbolInserter::targets(m_score.get(), Anchor::Note).size(), size_t(2));
}

TEST_F(Symbols_InserterTests, rangeGetsOneSymbolAtItsBeginning)
{
    m_score->select(m_score->firstMeasure(), SelectType::RANGE, 0);
    ASSERT_TRUE(m_score->selection().isRange());
    const std::vector<EngravingItem*> beats = SymbolInserter::targets(m_score.get(), Anchor::Beat);
    ASSERT_EQ(beats.size(), size_t(1));
    EXPECT_EQ(beats.front(), m_chords.at(0));
    EXPECT_EQ(SymbolInserter::targets(m_score.get(), Anchor::Note).size(), size_t(3));
}

TEST_F(Symbols_InserterTests, symbolIsAddedAndUndone)
{
    const SymbolDefinitionPtr definition = builtIn(u"builtin.sulPonticello");
    ASSERT_TRUE(definition);
    const String id = m_score->symbolLibrary()->merge({ definition }).at(definition->id);
    m_score->select(m_chords.at(1)->upNote());

    m_score->startCmd(muse::TranslatableString::untranslatable("test"));
    const std::vector<EngravingItem*> added
        = SymbolInserter::addSymbols(m_score.get(), id, SymbolInserter::targets(m_score.get(), definition->anchor));
    m_score->endCmd();

    ASSERT_EQ(added.size(), size_t(1));
    const Symbol* symbol = toSymbol(added.front());
    EXPECT_EQ(symbol->definition()->name, String(u"Sul ponticello"));
    EXPECT_EQ(symbol->parentItem(), m_chords.at(1)->segment());
    EXPECT_TRUE(symbol->placeAbove());
    EXPECT_LT(symbol->ldata()->bbox().translated(symbol->pagePos()).bottom(), m_chords.at(1)->upNote()->pagePos().y());
    EXPECT_EQ(SymbolLibrary::usedIds(m_score.get()).size(), size_t(1));

    // From the symbol the way leads back to its beat
    m_score->select(added.front());
    ASSERT_EQ(SymbolInserter::targets(m_score.get(), Anchor::Beat).size(), size_t(1));
    EXPECT_EQ(SymbolInserter::targets(m_score.get(), Anchor::Beat).front(), m_chords.at(1));

    EditData editData;
    m_score->undoRedo(true, &editData);
    EXPECT_TRUE(SymbolLibrary::usedIds(m_score.get()).empty());
}

//! Every definition that comes with the app draws something in the lists and in the preview
TEST_F(Symbols_InserterTests, everyKindIsDrawn)
{
    auto isBlank = [](const QImage& image) {
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                if (qAlpha(image.pixel(x, y)) > 20) {
                    return false;
                }
            }
        }
        return true;
    };

    SymbolPreviewScore preview(muse::modularity::globalCtx());
    QImage before;
    for (const SymbolDefinitionPtr& definition : SymbolLibraryService::loadBuiltIn()) {
        QImage picture(64, 40, QImage::Format_ARGB32_Premultiplied);
        picture.fill(Qt::transparent);
        {
            QPainter painter(&picture);
            SymbolPainter::drawIn(*definition, m_score->style(), &painter, QRectF(4, 4, 56, 32), Qt::black, 8.0);
        }
        EXPECT_FALSE(isBlank(picture)) << definition->id.toStdString();
        // And it stays within its place
        for (int x = 0; x < 64; ++x) {
            EXPECT_LT(qAlpha(picture.pixel(x, 0)), 20) << definition->id.toStdString();
            EXPECT_LT(qAlpha(picture.pixel(x, 39)), 20) << definition->id.toStdString();
        }

        preview.setDefinition(*definition, m_score->style());
        QImage music(240, 120, QImage::Format_ARGB32_Premultiplied);
        music.fill(Qt::transparent);
        {
            QPainter painter(&music);
            preview.paint(&painter, QRectF(0, 0, 240, 120), 9.0);
        }
        EXPECT_FALSE(isBlank(music)) << definition->id.toStdString();
        EXPECT_NE(music, before) << definition->id.toStdString();
        before = music;
    }
}

TEST_F(Symbols_InserterTests, clusterReachesFromNoteToNote)
{
    const SymbolHead head = builtIn(u"builtin.head.cluster")->heads.at(2);
    const SymbolHead stretched = SymbolPainter::stretched(head, 3.0);
    const muse::RectF before = head.layers.front().path.boundingRect();
    const muse::RectF after = stretched.layers.front().path.boundingRect().translated(stretched.layers.front().pos);
    EXPECT_NEAR(after.top(), before.top(), 1e-6);
    EXPECT_NEAR(after.bottom(), before.bottom() + 3.0, 1e-6);
    EXPECT_NEAR(stretched.stemDown.y(), head.stemDown.y() + 3.0, 1e-6);
}
