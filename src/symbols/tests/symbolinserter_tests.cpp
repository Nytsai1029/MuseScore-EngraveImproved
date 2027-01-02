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
#include "engraving/dom/factory.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/musicshape.h"
#include "engraving/dom/note.h"
#include "engraving/dom/segment.h"
#include "engraving/dom/spanner.h"
#include "engraving/dom/stem.h"
#include "engraving/dom/symbol.h"
#include "engraving/dom/textline.h"
#include "engraving/dom/undo.h"
#include "engraving/symbols/symbolcapture.h"
#include "engraving/symbols/symboldefinitionrw.h"
#include "engraving/symbols/symboldrawing.h"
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

TEST_F(Symbols_InserterTests, previewIsWhatTheScoreShows)
{
    SymbolPreviewScore preview(muse::modularity::globalCtx());
    const SymbolDefinitions all = SymbolLibraryService::loadBuiltIn();
    struct Case {
        String id;
        size_t items;
        ElementType type;
    };
    for (const Case& test : { Case { u"builtin.upBow", 2, ElementType::SYMBOL }, Case { u"builtin.line.arrow", 1, ElementType::TEXTLINE },
                              Case { u"builtin.shape.box", 1, ElementType::MUSIC_SHAPE },
                              Case { u"builtin.shape.cloud", 1, ElementType::MUSIC_SHAPE },
                              Case { u"builtin.head.cluster", 12, ElementType::NOTE } }) {
        const SymbolDefinitionPtr definition = SymbolLibraryService::find(all, test.id);
        ASSERT_TRUE(definition) << test.id.toStdString();
        preview.setDefinition(*definition, m_score->style());
        EXPECT_EQ(preview.items().size(), test.items) << test.id.toStdString();
        for (const EngravingItem* item : preview.items()) {
            ASSERT_TRUE(item);
            EXPECT_EQ(item->type(), test.type) << test.id.toStdString();
        }
    }
    const MusicShape* box = nullptr;
    preview.setDefinition(*SymbolLibraryService::find(all, u"builtin.shape.box"), m_score->style());
    box = toMusicShape(preview.items().front());
    EXPECT_TRUE(box->hasContinuation());
}

//---------------------------------------------------------
//   Lines, boxes, noteheads
//---------------------------------------------------------

TEST_F(Symbols_InserterTests, everyKindGoesIntoTheScore)
{
    const SymbolDefinitions all = SymbolLibraryService::loadBuiltIn();
    auto add = [&](const SymbolEntry& typed) {
        SymbolEntry entry = typed;
        for (SymbolDefinitionPtr& step : entry.steps) {
            step = m_score->symbolLibrary()->definition(m_score->symbolLibrary()->merge({ step }).at(step->id));
        }
        m_score->select(m_score->firstMeasure(), SelectType::RANGE, 0);
        const SymbolInsertion::Place place = SymbolInsertion::placeOfSelection(m_score.get()).value();
        m_score->startCmd(muse::TranslatableString::untranslatable("test"));
        const std::vector<EngravingItem*> added = SymbolInserter::addEntry(m_score.get(), place, entry);
        m_score->endCmd();
        return added;
    };
    auto undo = [&]() {
        EditData editData;
        m_score->undoRedo(true, &editData);
    };
    auto builtIn = [&](const char16_t* id) { return SymbolLibraryService::find(all, id); };

    // sul pont. -> sul tasto ->
    std::vector<EngravingItem*> added = add({ { builtIn(u"builtin.sulPonticello"), builtIn(u"builtin.sulTasto") }, true, 0 });
    ASSERT_EQ(added.size(), size_t(4)); // two symbols and two lines
    undo();

    // sul pont. -> 2: for two measures
    added = add({ { builtIn(u"builtin.sulPonticello") }, false, 2 });
    ASSERT_EQ(added.size(), size_t(2));
    EXPECT_EQ(toSpanner(added.back())->tick2(), Fraction(2, 1));
    undo();

    added = add({ { builtIn(u"builtin.line.arrow") } });
    ASSERT_EQ(added.size(), size_t(1));
    EXPECT_EQ(toSpanner(added.back())->tick2(), Fraction(1, 1));
    undo();

    added = add({ { builtIn(u"builtin.shape.box") }, false, 1 });
    ASSERT_EQ(added.size(), size_t(1));
    MusicShape* box = toMusicShape(added.back());
    EXPECT_EQ(box->boxEnd(), Fraction(1, 1));
    EXPECT_EQ(box->continuationMeasures(), 1);

    // The box becomes another one, without its line
    const SymbolEntry rounded { { m_score->symbolLibrary()->definition(
                                      m_score->symbolLibrary()->merge({ builtIn(u"builtin.shape.roundedBox") }).at(u"builtin.shape.roundedBox")) } };
    EXPECT_TRUE(SymbolInserter::canChangeItem(box, rounded));
    EXPECT_FALSE(SymbolInserter::canChangeItem(box, { { builtIn(u"builtin.sulTasto") } }));
    m_score->startCmd(muse::TranslatableString::untranslatable("test"));
    SymbolInserter::changeItem(box, rounded);
    m_score->endCmd();
    EXPECT_EQ(box->definitionId(), rounded.steps.front()->id);
    EXPECT_FALSE(box->hasContinuation());
    undo();
    EXPECT_EQ(box->continuationMeasures(), 1);
    undo();

    EXPECT_TRUE(add({ { builtIn(u"builtin.head.cluster") } }).empty()); // nothing new to select
    EXPECT_TRUE(m_chords.at(0)->upNote()->headDefinition());
    EXPECT_FALSE(m_chords.at(4)->upNote()->headDefinition());
}

TEST_F(Symbols_InserterTests, somethingElseOverASelectedLine)
{
    // What was just added is selected, and the next one goes to the same place
    const SymbolDefinitionPtr line = builtIn(u"builtin.line.arrow");
    const String id = m_score->symbolLibrary()->merge({ line }).at(line->id);
    m_score->select(m_score->firstMeasure(), SelectType::RANGE, 0);
    SymbolInsertion::Place place = SymbolInsertion::placeOfSelection(m_score.get()).value();
    m_score->startCmd(muse::TranslatableString::untranslatable("test"));
    EngravingItem* added = SymbolInserter::addEntry(m_score.get(), place, { { m_score->symbolLibrary()->definition(id) } }).front();
    m_score->endCmd();

    m_score->select(toSpanner(added)->frontSegment());
    place = SymbolInsertion::placeOfSelection(m_score.get()).value();
    EXPECT_EQ(place.beats.size(), size_t(3));
    EXPECT_EQ(place.end, Fraction(1, 1));
    ASSERT_EQ(SymbolInserter::targets(m_score.get(), Anchor::Beat).size(), size_t(1));
    EXPECT_EQ(SymbolInserter::targets(m_score.get(), Anchor::Beat).front(), m_chords.at(0));
}

TEST_F(Symbols_InserterTests, bracketGetsTheTextThatWasTyped)
{
    auto inScore = [&](const char16_t* id) {
        return m_score->symbolLibrary()->definition(m_score->symbolLibrary()->merge({ builtIn(id) }).at(id));
    };
    m_score->select(m_score->firstMeasure(), SelectType::RANGE, 0);
    const SymbolInsertion::Place place = SymbolInsertion::placeOfSelection(m_score.get()).value();
    const SymbolDefinitionPtr bracket = inScore(u"builtin.line.timeBracket");
    ASSERT_EQ(bracket->body.middleText(), String(u"2\u2033"));
    auto change = [&](auto func) {
        m_score->startCmd(muse::TranslatableString::untranslatable("test"));
        func();
        m_score->endCmd();
    };

    TextLineBase* line = nullptr;
    change([&]() { line = toTextLineBase(SymbolInserter::addEntry(m_score.get(), place, { { bracket }, false, 0, u"5\u2033" }).front()); });
    EXPECT_EQ(line->middleText(), String(u"5\u2033"));
    EXPECT_EQ(line->tick2(), Fraction(1, 1));
    change([&]() { SymbolInserter::changeItem(line, { { bracket }, false, 0, u"8\u2033" }); });
    EXPECT_EQ(line->middleText(), String(u"8\u2033"));
    change([&]() { SymbolInserter::changeItem(line, { { bracket }, false, 0, u"2\u2033" }); });
    EXPECT_EQ(line->beginText(), String(u"2\u2033")); // it stays so if the definition gets another one
    change([&]() { SymbolInserter::changeItem(line, { { inScore(u"builtin.line.dashed") }, false, 0, u"accel." }); });
    EXPECT_EQ(line->middleText(), String(u"accel."));
    change([&]() { SymbolInserter::changeItem(line, { { inScore(u"builtin.line.wavy") } }); });
    EXPECT_TRUE(line->middleText().empty());
    m_score->undoRedo(true, nullptr);
    EXPECT_EQ(line->middleText(), String(u"accel."));
}

TEST_F(Symbols_InserterTests, retypingTheSameKeepsItsShape)
{
    const SymbolDefinitions all = SymbolLibraryService::loadBuiltIn();
    auto inScore = [&](const char16_t* id) {
        return m_score->symbolLibrary()->definition(m_score->symbolLibrary()->merge({ SymbolLibraryService::find(all, id) }).at(id));
    };
    m_score->select(m_score->firstMeasure(), SelectType::RANGE, 0);
    const SymbolInsertion::Place place = SymbolInsertion::placeOfSelection(m_score.get()).value();
    m_score->startCmd(muse::TranslatableString::untranslatable("test"));
    EngravingItem* contour = SymbolInserter::addEntry(m_score.get(), place, { { inScore(u"builtin.shape.contour") } }).front();
    contour->undoChangeProperty(Pid::SHAPE_POINTS, String(u"0 0 1 5 4 0"));
    SymbolInserter::changeItem(contour, { { inScore(u"builtin.shape.contour") } });
    EXPECT_FALSE(contour->getProperty(Pid::SHAPE_POINTS).value<String>().empty());
    SymbolInserter::changeItem(contour, { { inScore(u"builtin.shape.cloud") } });
    EXPECT_TRUE(contour->getProperty(Pid::SHAPE_POINTS).value<String>().empty()); // another one has its own shape
    m_score->endCmd();
}

TEST_F(Symbols_InserterTests, retypingTheSameKeepsTheEndOfTheLine)
{
    const auto boxDefinition = builtIn(u"builtin.shape.box");
    const SymbolDefinitionPtr definition
        = m_score->symbolLibrary()->definition(m_score->symbolLibrary()->merge({ boxDefinition }).at(boxDefinition->id));
    m_score->select(m_chords.at(0), SelectType::SINGLE);
    const SymbolInsertion::Place place = SymbolInsertion::placeOfSelection(m_score.get()).value();
    m_score->startCmd(muse::TranslatableString::untranslatable("test"));
    MusicShape* box = toMusicShape(SymbolInserter::addEntry(m_score.get(), place, { { definition }, 1 }).front());
    box->undoChangeProperty(Pid::SPANNER_TICKS, Fraction(2, 4)); // dragged to a beat within the measure
    ASSERT_EQ(box->continuationMeasures(), 1);

    SymbolEntry entry;
    entry.steps = { definition };
    entry.measures = 1;
    SymbolInserter::changeItem(box, entry);
    EXPECT_EQ(box->ticks(), Fraction(2, 4));
    entry.measures = 2;
    SymbolInserter::changeItem(box, entry);
    EXPECT_EQ(box->tick2(), m_score->lastMeasure()->endTick());
    entry.measures = 0;
    SymbolInserter::changeItem(box, entry);
    EXPECT_FALSE(box->hasContinuation());
    m_score->endCmd();
}

TEST_F(Symbols_InserterTests, whatIsNotPrintedIsNotInTheSymbol)
{
    Note* note = m_chords.at(0)->upNote();
    Stem* stem = m_chords.at(0)->stem();
    ASSERT_TRUE(stem);
    const SymbolLayers both = SymbolCapture::layersOf({ note, stem });
    stem->setVisible(false);
    EXPECT_TRUE(SymbolCapture::layersOf({ stem }).empty());
    const SymbolLayers head = SymbolCapture::layersOf({ note, stem });
    const SymbolDrawing::Params params = SymbolDrawing::params(m_score->style(), m_score->style().spatium());
    EXPECT_LT(SymbolDrawing::shape(head, params).bbox().height(), 0.5 * SymbolDrawing::shape(both, params).bbox().height());
}

TEST_F(Symbols_InserterTests, selectionFarDownThePageIsReadAgainAsItWas)
{
    m_score->style().set(Sid::pageOddTopMargin, 9.0); // inches
    m_score->doLayout();
    Note* note = m_chords.at(1)->upNote();
    ASSERT_GT(note->pagePos().y(), 100.0 * m_score->style().spatium());

    SymbolDefinition symbol;
    symbol.id = u"symbol";
    symbol.name = u"Symbol";
    symbol.layers = SymbolCapture::layersOf({ note, m_chords.at(1)->stem() });
    EXPECT_TRUE(SymbolDefinitionRW::isWithinLimits(symbol));
    symbol.layers.front().path.translate(2000.0, 0.0);
    EXPECT_FALSE(SymbolDefinitionRW::isWithinLimits(symbol));

    // What is only written in another way is no reason to refuse it
    symbol.layers = { SymbolLayer() };
    symbol.layers.front().type = SymbolLayer::Type::Text;
    symbol.description = u" ";
    EXPECT_TRUE(SymbolDefinitionRW::isWithinLimits(symbol));
}

TEST_F(Symbols_InserterTests, turnedSymbolIsCapturedAsItStands)
{
    SymbolDefinition definition;
    definition.id = u"turned";
    definition.name = u"Turned";
    definition.layers = { SymbolLayer() };
    definition.layers.front().glyph = u"stringsUpBow";
    definition.layers.front().angle = 90.0;
    m_score->symbolLibrary()->setDefinition(std::make_shared<const SymbolDefinition>(definition));
    m_score->startCmd(muse::TranslatableString::untranslatable("test"));
    EngravingItem* symbol = SymbolInserter::addSymbols(m_score.get(), definition.id, { m_chords.at(1) }).front();
    symbol->undoChangeProperty(Pid::SYMBOL_ANGLE, 300.0);
    m_score->endCmd();
    EXPECT_NEAR(SymbolCapture::layersOf({ symbol }).front().angle, 30.0, 0.001);
}

TEST_F(Symbols_InserterTests, selectionBecomesASymbol)
{
    // A symbol with its note
    const SymbolDefinitionPtr definition = builtIn(u"builtin.upBow");
    const String id = m_score->symbolLibrary()->merge({ definition }).at(definition->id);
    m_score->startCmd(muse::TranslatableString::untranslatable("test"));
    EngravingItem* bow = SymbolInserter::addSymbols(m_score.get(), id, { m_chords.at(1) }).front();
    m_score->endCmd();
    Note* note = m_chords.at(1)->upNote();

    const SymbolLayers layers = SymbolCapture::layersOf({ bow, note });
    ASSERT_EQ(layers.size(), size_t(2));
    EXPECT_EQ(layers.at(0).type, SymbolLayer::Type::Glyph); // still a glyph, which follows the font
    EXPECT_EQ(layers.at(0).glyph, definition->layers.front().glyph);
    EXPECT_EQ(layers.at(1).type, SymbolLayer::Type::Path);

    // As far apart as in the score, with the lower end on the axis
    const double spatium = m_score->style().spatium();
    const SymbolDrawing::Params params = SymbolDrawing::params(m_score->style(), spatium);
    const muse::RectF first = SymbolDrawing::layerBBox(layers.at(0), params);
    const muse::RectF second = SymbolDrawing::layerBBox(layers.at(1), params);
    auto bounds = [](const EngravingItem* item) { return item->ldata()->bbox().translated(item->pagePos()); };
    EXPECT_NEAR(second.center().y() - first.center().y(), bounds(note).center().y() - bounds(bow).center().y(), 0.05 * spatium);
    EXPECT_NEAR(second.width(), bounds(note).width(), 0.05 * spatium);
    EXPECT_NEAR(first.united(second).bottom(), 0.0, 0.01 * spatium);
    EXPECT_NEAR(first.united(second).center().x(), 0.0, 0.01 * spatium);
}

TEST_F(Symbols_InserterTests, onlyWhatIsSelectedGetsADefinitionOfItsOwn)
{
    const SymbolDefinitionPtr arrow = builtIn(u"builtin.line.arrow");
    m_score->masterScore()->symbolLibrary()->merge({ arrow });
    std::vector<TextLine*> lines;
    for (const int beat : { 0, 2, 4 }) {
        TextLine* line = Factory::createTextLine(m_score->dummy());
        line->setProperty(Pid::SYMBOL_DEFINITION, arrow->id);
        line->setTrack(0);
        line->setTrack2(0);
        line->setTick(Fraction(beat, 4));
        line->setTick2(Fraction(beat + 1, 4));
        m_score->startCmd(muse::TranslatableString::untranslatable("test"));
        m_score->undoAddElement(line);
        m_score->endCmd();
        lines.push_back(line);
    }
    m_score->select(lines.at(0)->frontSegment());
    m_score->select(lines.at(2)->frontSegment(), SelectType::ADD);
    m_score->select(m_chords.at(0)->upNote(), SelectType::ADD);
    EXPECT_EQ(SymbolInserter::selectedWith(m_score.get(), arrow->id), std::vector<EngravingItem*>({ lines.at(0), lines.at(2) }));
    EXPECT_TRUE(SymbolInserter::selectedWith(m_score.get(), u"other").empty());

    // A changed definition with the same id comes into the score as another one
    SymbolDefinition own = *arrow;
    own.endCap.notch = 0.5;
    const String id = m_score->masterScore()->symbolLibrary()->merge({ std::make_shared<const SymbolDefinition>(own) }).at(arrow->id);
    EXPECT_NE(id, arrow->id);
    m_score->startCmd(muse::TranslatableString::untranslatable("test"));
    for (EngravingItem* item : SymbolInserter::selectedWith(m_score.get(), arrow->id)) {
        item->undoChangeProperty(Pid::SYMBOL_DEFINITION, id);
    }
    m_score->endCmd();
    EXPECT_EQ(lines.at(0)->definition()->endCap.notch, 0.5);
    EXPECT_EQ(lines.at(1)->definition()->endCap.notch, 0.0);
    EXPECT_EQ(lines.at(2)->definition()->endCap.notch, 0.5);
    EXPECT_NE(lines.at(0)->definition()->name, lines.at(1)->definition()->name);
    m_score->undoRedo(true, nullptr);
    EXPECT_EQ(lines.at(0)->definition()->endCap.notch, 0.0);
}
