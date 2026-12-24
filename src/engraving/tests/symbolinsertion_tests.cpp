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

#include <functional>
#include <memory>

#include "dom/chord.h"
#include "dom/drumset.h"
#include "dom/instrument.h"
#include "dom/masterscore.h"
#include "dom/measure.h"
#include "dom/mscore.h"
#include "dom/musicshape.h"
#include "dom/note.h"
#include "dom/part.h"
#include "dom/rest.h"
#include "dom/segment.h"
#include "dom/slur.h"
#include "dom/staff.h"
#include "dom/stem.h"
#include "dom/symbol.h"
#include "dom/textline.h"
#include "dom/undo.h"
#include "symbols/symbolinsertion.h"
#include "symbols/symbollegend.h"
#include "symbols/symbollibrary.h"

#include "utils/scorerw.h"
#include "utils/testutils.h"

using namespace muse;
using namespace mu::engraving;

static const String SCORE(u"symbols_data/twoParts.mscx"); // eight measures of four quarters, two staves

class Engraving_SymbolInsertionTests : public ::testing::Test
{
protected:
    void SetUp() override
    {
        m_useRead302 = MScore::useRead302InTestMode;
        MScore::useRead302InTestMode = false;
        m_score.reset(ScoreRW::readScore(SCORE));
        ASSERT_TRUE(m_score);
    }

    void TearDown() override
    {
        MScore::useRead302InTestMode = m_useRead302;
    }

    template<typename Func>
    void change(Func func)
    {
        m_score->startCmd(TranslatableString::untranslatable("Symbol insertion tests"));
        func();
        m_score->endCmd();
    }

    void undo() { m_score->undoRedo(true, nullptr); }

    SymbolDefinitionPtr define(const String& id, SymbolKind kind, PlacementV placement = PlacementV::ABOVE,
                               const std::function<void(SymbolDefinition&)>& more = nullptr)
    {
        SymbolDefinition definition;
        definition.id = id;
        definition.name = id;
        definition.kind = kind;
        definition.placement = placement;
        SymbolLayer layer;
        layer.glyph = u"stringsDownBow";
        definition.layers = { layer };
        definition.heads[size_t(NoteHeadType::HEAD_QUARTER)].layers = { layer };
        if (more) {
            more(definition);
        }
        m_score->symbolLibrary()->setDefinition(std::make_shared<const SymbolDefinition>(definition));
        return m_score->symbolLibrary()->definition(id);
    }

    ChordRest* chordRestAt(int beat, staff_idx_t staff = 0) const
    {
        return toChordRest(m_score->tick2segment(Fraction(beat, 4), false, SegmentType::ChordRest)->element(staff2track(staff)));
    }

    Note* noteAt(int beat, staff_idx_t staff = 0) const { return toChord(chordRestAt(beat, staff))->upNote(); }

    SymbolInsertion::Place select(int first, int last, staff_idx_t firstStaff = 0, staff_idx_t lastStaff = 0)
    {
        m_score->deselectAll();
        m_score->select(chordRestAt(first, firstStaff), SelectType::SINGLE);
        m_score->select(chordRestAt(last, lastStaff), SelectType::RANGE);
        return SymbolInsertion::placeOfSelection(m_score.get()).value();
    }

    //! "0-3 id": what lines and shapes there are, from beat to beat
    std::vector<String> spanners() const
    {
        std::vector<String> result;
        for (const auto& pair : m_score->spanner()) {
            const Spanner* spanner = pair.second;
            result.push_back(String::number(beatOf(spanner->tick())) + u"-" + String::number(beatOf(spanner->tick2())) + u" "
                             + symbolDefinitionIdOf(spanner));
        }
        std::sort(result.begin(), result.end());
        return result;
    }

    //! "0 id"
    std::vector<String> symbols() const
    {
        std::vector<String> result;
        for (const Segment* segment = m_score->firstSegment(SegmentType::ChordRest); segment;
             segment = segment->next1(SegmentType::ChordRest)) {
            for (const EngravingItem* item : segment->annotations()) {
                if (item->isSymbol()) {
                    result.push_back(String::number(beatOf(segment->tick())) + u" " + toSymbol(item)->definitionId());
                }
            }
        }
        return result;
    }

    static int beatOf(const Fraction& tick) { return tick.ticks() / Constants::DIVISION; }

    std::unique_ptr<MasterScore> m_score;

private:
    bool m_useRead302 = false;
};

using Strings = std::vector<String>;

//---------------------------------------------------------
//   Where
//---------------------------------------------------------

TEST_F(Engraving_SymbolInsertionTests, placeOfARange)
{
    const SymbolInsertion::Place place = select(1, 5, 0, 1);

    ASSERT_EQ(place.beats.size(), 5u);
    EXPECT_EQ(place.beats.front(), Fraction(1, 4));
    EXPECT_EQ(place.end, Fraction(6, 4));
    EXPECT_EQ(place.track, 0u);
    EXPECT_EQ(place.lastStaff, 1u);
    EXPECT_FALSE(place.notes.empty());
}

TEST_F(Engraving_SymbolInsertionTests, placeOfSingleNotes)
{
    m_score->select(noteAt(6), SelectType::SINGLE);
    m_score->select(noteAt(2), SelectType::ADD);
    SymbolInsertion::Place place = SymbolInsertion::placeOfSelection(m_score.get()).value();
    EXPECT_EQ(place.beats, std::vector<Fraction>({ Fraction(2, 4), Fraction(6, 4) })); // in order
    EXPECT_EQ(place.notes, std::vector<Note*>({ noteAt(2), noteAt(6) }));

    // A part of a note stands for its beat, but not for its head
    m_score->select(toChord(chordRestAt(3))->stem(), SelectType::SINGLE);
    place = SymbolInsertion::placeOfSelection(m_score.get()).value();
    EXPECT_EQ(place.beats, std::vector<Fraction>({ Fraction(3, 4) }));
    EXPECT_TRUE(place.notes.empty());

    m_score->deselectAll();
    EXPECT_FALSE(SymbolInsertion::placeOfSelection(m_score.get()).has_value());
}

TEST_F(Engraving_SymbolInsertionTests, placeOfAGraceNote)
{
    change([&]() { m_score->setGraceNote(toChord(chordRestAt(2)), 72, NoteType::ACCIACCATURA, Constants::DIVISION / 2); });
    Note* grace = toChord(chordRestAt(2))->graceNotes().at(0)->upNote();
    m_score->select(grace, SelectType::SINGLE);

    const SymbolInsertion::Place place = SymbolInsertion::placeOfSelection(m_score.get()).value();
    EXPECT_EQ(place.beats, std::vector<Fraction>({ Fraction(2, 4) }));
    EXPECT_EQ(place.end, Fraction(3, 4));
    EXPECT_EQ(place.notes, std::vector<Note*>({ grace }));
}

//---------------------------------------------------------
//   Symbols that turn into one another
//---------------------------------------------------------

TEST_F(Engraving_SymbolInsertionTests, chainIsSpreadOverTheSelection)
{
    const SymbolDefinitionPtr a = define(u"a", SymbolKind::Symbol);
    const SymbolDefinitionPtr b = define(u"b", SymbolKind::Symbol);
    const SymbolDefinitionPtr c = define(u"c", SymbolKind::Symbol);

    struct Case {
        int last;
        std::vector<SymbolDefinitionPtr> chain;
        bool lasts;
        Strings symbols;
        Strings lines;
    };
    const std::vector<Case> cases {
        { 3, { a }, false, { u"0 a" }, {} },
        { 3, { a }, true, { u"0 a" }, { u"0-4 plain.duration" } },
        { 3, { a, b }, false, { u"0 a", u"3 b" }, { u"0-3 plain.transition" } },
        { 3, { a, b }, true, { u"0 a", u"2 b" }, { u"0-2 plain.transition", u"2-4 plain.duration" } },
        { 4, { a, b, c }, false, { u"0 a", u"2 b", u"4 c" }, { u"0-2 plain.transition", u"2-4 plain.transition" } },
        { 5, { a, b, c }, true, { u"0 a", u"2 b", u"4 c" },
          { u"0-2 plain.transition", u"2-4 plain.transition", u"4-6 plain.duration" } },
        // One beat is too few, so the next ones are used
        { 0, { a, b, a }, false, { u"0 a", u"1 b", u"2 a" }, { u"0-1 plain.transition", u"1-2 plain.transition" } },
        { 0, { a, b }, true, { u"0 a", u"1 b" }, { u"0-1 plain.transition", u"1-2 plain.duration" } },
    };
    for (const Case& test : cases) {
        const SymbolInsertion::Place place = select(0, test.last);
        size_t added = 0;
        change([&]() { added = SymbolInsertion::addSymbols(m_score.get(), place, test.chain, test.lasts).size(); });
        EXPECT_EQ(symbols(), test.symbols) << test.last << " " << test.chain.size();
        EXPECT_EQ(spanners(), test.lines) << test.last << " " << test.chain.size();
        EXPECT_EQ(added, test.symbols.size() + test.lines.size());
        undo();
        EXPECT_TRUE(symbols().empty());
        EXPECT_TRUE(spanners().empty());
    }
}

TEST_F(Engraving_SymbolInsertionTests, chainAtTheEndOfTheScore)
{
    const SymbolDefinitionPtr a = define(u"a", SymbolKind::Symbol);
    const SymbolInsertion::Place place = select(31, 31);
    change([&]() { SymbolInsertion::addSymbols(m_score.get(), place, { a, a, a }, true); });
    EXPECT_EQ(symbols(), Strings({ u"31 a", u"31 a", u"31 a" })); // no beats left: nothing is lost, and no line
    EXPECT_EQ(spanners(), Strings({ u"31-32 plain.duration" }));
}

TEST_F(Engraving_SymbolInsertionTests, ownPlainLinesAreUsedAndOldOnesStay)
{
    const SymbolDefinitionPtr technique = define(u"a", SymbolKind::Symbol);
    SymbolDefinition own = *SymbolInsertion::plainLine(SymbolInsertion::PLAIN_DURATION);
    own.body.width = 0.5;
    const std::vector<SymbolDefinitionPtr> plainLines { std::make_shared<const SymbolDefinition>(own) };
    auto widths = [this]() {
        std::vector<double> found;
        for (const auto& pair : m_score->spanner()) {
            found.push_back(symbolDefinitionOf(pair.second)->body.width);
        }
        return found;
    };

    change([&]() { SymbolInsertion::addSymbols(m_score.get(), select(0, 3), { technique }, true); });
    const std::vector<double> before = widths();
    ASSERT_EQ(before.size(), size_t(1));
    EXPECT_NE(before.front(), 0.5);
    for (int i = 0; i < 2; ++i) { // the second time it is there already
        const SymbolInsertion::Place place = select(8 + 4 * i, 11 + 4 * i);
        change([&]() { SymbolInsertion::addSymbols(m_score.get(), place, { technique }, true, plainLines); });
    }
    EXPECT_EQ(widths(), std::vector<double>({ before.front(), 0.5, 0.5 }));
    EXPECT_EQ(SymbolLibrary::usedIds(m_score.get()).size(), size_t(3)); // the technique and two lines

    // Neither of them needs an explanation
    EXPECT_EQ(SymbolLegend::missing(m_score.get()).size(), size_t(1));
}

TEST_F(Engraving_SymbolInsertionTests, plainLinesHaveTranslatedNames)
{
    const SymbolDefinitionPtr technique = define(u"a", SymbolKind::Symbol);
    const SymbolInsertion::Place place = select(0, 3);
    change([&]() { SymbolInsertion::addSymbols(m_score.get(), place, { technique, technique }, true); });
    for (const char16_t* id : { u"plain.transition", u"plain.duration" }) {
        const SymbolDefinitionPtr line = m_score->symbolLibrary()->definition(id);
        ASSERT_TRUE(line);
        EXPECT_TRUE(SymbolInsertion::isPlainLine(id));
        EXPECT_TRUE(line->displayName().isTranslatable());
    }
}

TEST_F(Engraving_SymbolInsertionTests, linesOfTheTechniqueAreUsed)
{
    define(u"wavy", SymbolKind::Line);
    define(u"wedge", SymbolKind::Line);
    const SymbolDefinitionPtr a = define(u"a", SymbolKind::Symbol, PlacementV::BELOW, [](SymbolDefinition& definition) {
        definition.transitionLine = u"wedge";
        definition.durationLine = u"wavy";
    });
    const SymbolInsertion::Place place = select(0, 3);
    std::vector<EngravingItem*> added;
    change([&]() { added = SymbolInsertion::addSymbols(m_score.get(), place, { a, a }, true); });
    EXPECT_EQ(spanners(), Strings({ u"0-2 wedge", u"2-4 wavy" }));
    for (const EngravingItem* item : added) {
        EXPECT_EQ(item->placement(), PlacementV::BELOW) << item->typeName(); // all on the side of the technique
    }
}

TEST_F(Engraving_SymbolInsertionTests, symbolsOnNotesHaveNoLines)
{
    const SymbolDefinitionPtr a = define(u"a", SymbolKind::Symbol, PlacementV::ABOVE, [](SymbolDefinition& definition) {
        definition.anchor = SymbolDefinition::Anchor::Note;
    });
    const SymbolInsertion::Place place = select(0, 1);
    std::vector<EngravingItem*> added;
    change([&]() { added = SymbolInsertion::addSymbols(m_score.get(), place, { a, a }, true); });
    ASSERT_EQ(added.size(), 2u);
    EXPECT_EQ(added[0]->parentItem(), noteAt(0));
    EXPECT_EQ(added[1]->parentItem(), noteAt(1));
    EXPECT_TRUE(spanners().empty());
}

TEST_F(Engraving_SymbolInsertionTests, lineLastsAsLongAsTheSelection)
{
    const SymbolDefinitionPtr line = define(u"line", SymbolKind::Line, PlacementV::BELOW);
    const SymbolInsertion::Place place = select(2, 6, 1, 1);
    EngravingItem* added = nullptr;
    change([&]() { added = SymbolInsertion::addLine(m_score.get(), place, line); });
    ASSERT_TRUE(added);
    EXPECT_EQ(spanners(), Strings({ u"2-7 line" }));
    EXPECT_EQ(added->staffIdx(), 1u);
    EXPECT_EQ(added->placement(), PlacementV::BELOW);
    EXPECT_EQ(added->propertyFlags(Pid::PLACEMENT), PropertyFlags::STYLED); // goes where its definition says
    EXPECT_EQ(added->accessibleInfo(), String(u"Line: line"));
}

TEST_F(Engraving_SymbolInsertionTests, lineCanChangeWhatItIsAttachedTo)
{
    const SymbolDefinitionPtr definition = define(u"line", SymbolKind::Line);
    const SymbolInsertion::Place place = select(0, 3);
    TextLineBase* line = nullptr;
    change([&]() {
        line = toTextLine(SymbolInsertion::addLine(m_score.get(), place, definition));
        line->undoChangeProperty(Pid::COLOR, PropertyValue::fromValue(Color::RED));
    });

    using Anchor = SymbolDefinition::Anchor;
    EXPECT_EQ(SymbolInsertion::attachLine(line, Anchor::Beat), line); // nothing to do

    change([&]() { line = SymbolInsertion::attachLine(line, Anchor::Note); });
    ASSERT_TRUE(line && line->isNoteLine());
    EXPECT_EQ(line->startElement(), noteAt(0));
    EXPECT_EQ(line->endElement(), noteAt(3));
    EXPECT_EQ(line->definition(), definition);
    EXPECT_EQ(line->lineColor(), Color::RED);
    EXPECT_EQ(line->spannerSegments().size(), 1u);
    EXPECT_TRUE(spanners().empty()); // the other one is gone

    change([&]() { line = SymbolInsertion::attachLine(line, Anchor::Beat); });
    ASSERT_TRUE(line && line->isTextLine());
    EXPECT_EQ(spanners(), Strings({ u"0-4 line" })); // as it was
    EXPECT_EQ(line->definition(), definition);
    EXPECT_EQ(line->lineColor(), Color::RED);
    EXPECT_TRUE(noteAt(0)->spannerFor().empty());

    undo();
    EXPECT_TRUE(spanners().empty());
    EXPECT_EQ(noteAt(0)->spannerFor().size(), 1u);
    undo();
    EXPECT_EQ(spanners(), Strings({ u"0-4 line" }));
    EXPECT_TRUE(noteAt(0)->spannerFor().empty());
}

TEST_F(Engraving_SymbolInsertionTests, lineOverOneNoteStaysAtItsBeats)
{
    const SymbolDefinitionPtr definition = define(u"line", SymbolKind::Line);
    const SymbolInsertion::Place place = select(1, 1);
    change([&]() {
        TextLine* line = toTextLine(SymbolInsertion::addLine(m_score.get(), place, definition));
        EXPECT_FALSE(SymbolInsertion::attachLine(line, SymbolDefinition::Anchor::Note));
    });
    EXPECT_EQ(spanners(), Strings({ u"1-2 line" }));
}

TEST_F(Engraving_SymbolInsertionTests, selectedSlurReachesItsLastNote)
{
    Slur* slur = nullptr;
    change([&]() { slur = m_score->addSlur(chordRestAt(1), chordRestAt(2), nullptr); });
    ASSERT_TRUE(slur);
    m_score->select(slur->frontSegment());
    const auto place = SymbolInsertion::placeOfSelection(m_score.get());
    ASSERT_TRUE(place);
    change([&]() { SymbolInsertion::addShape(m_score.get(), *place, define(u"box", SymbolKind::Shape)); });
    EXPECT_EQ(spanners(), Strings({ u"1-2 ", u"1-3 box" })); // the slur ends at the chord, the box after it
}

//---------------------------------------------------------
//   Boxes
//---------------------------------------------------------

TEST_F(Engraving_SymbolInsertionTests, boxGoesOnForMeasures)
{
    const SymbolDefinitionPtr box = define(u"box", SymbolKind::Shape);
    struct Case {
        int last;
        int measures;
        int end;
        int boxBeats;
    };
    const std::vector<Case> cases {
        { 3, 0, 4, 0 },   // only the box
        { 3, 1, 8, 4 },   // it ends with the measure: one more
        { 3, 3, 16, 4 },
        { 1, 1, 4, 2 },   // the rest of the measure is one
        { 1, 2, 8, 2 },
        { 3, 99, 32, 4 }, // no further than the score
    };
    for (const Case& test : cases) {
        const SymbolInsertion::Place place = select(0, test.last);
        MusicShape* shape = nullptr;
        change([&]() { shape = SymbolInsertion::addShape(m_score.get(), place, box, test.measures); });
        ASSERT_TRUE(shape);
        EXPECT_EQ(beatOf(shape->tick()), 0);
        EXPECT_EQ(beatOf(shape->tick2()), test.end) << test.last << " " << test.measures;
        EXPECT_EQ(beatOf(shape->boxTicks()), test.boxBeats) << test.last << " " << test.measures;
        undo();
        EXPECT_TRUE(spanners().empty());
    }
}

TEST_F(Engraving_SymbolInsertionTests, contourHasNoContinuation)
{
    const SymbolDefinitionPtr contour = define(u"contour", SymbolKind::Shape, PlacementV::ABOVE, [](SymbolDefinition& definition) {
        definition.shape.type = SymbolShapeStyle::Type::Contour;
        definition.shape.points = { PointF(0.0, 0.0), PointF(1.0, 4.0) };
    });
    const SymbolInsertion::Place place = select(0, 3, 0, 1);
    MusicShape* shape = nullptr;
    change([&]() { shape = SymbolInsertion::addShape(m_score.get(), place, contour, 2); });
    ASSERT_TRUE(shape);
    EXPECT_EQ(shape->tick2(), Fraction(1, 1));
    EXPECT_EQ(shape->boxTicks(), Fraction(0, 1));
}

TEST_F(Engraving_SymbolInsertionTests, restsUnderTheArrowAreHidden)
{
    const SymbolDefinitionPtr box = define(u"box", SymbolKind::Shape);
    change([&]() {
        for (staff_idx_t staff = 0; staff < 2; ++staff) {
            m_score->select(chordRestAt(4, staff), SelectType::SINGLE);
            m_score->select(chordRestAt(7, staff), SelectType::RANGE);
            m_score->cmdDeleteSelection();
        }
    });
    auto isRestVisible = [&](int beat, staff_idx_t staff) {
        const ChordRest* rest = chordRestAt(beat, staff);
        EXPECT_TRUE(rest->isRest());
        return rest->visible();
    };
    ASSERT_TRUE(isRestVisible(4, 0));

    for (const bool isHidden : { true, false }) {
        const SymbolInsertion::Place place = select(0, 3);
        change([&]() { SymbolInsertion::addShape(m_score.get(), place, box, 1, isHidden); });
        EXPECT_EQ(isRestVisible(4, 0), !isHidden);
        EXPECT_TRUE(isRestVisible(4, 1)); // the other staff is not in the box
        undo();
        EXPECT_TRUE(isRestVisible(4, 0));
    }
}

TEST_F(Engraving_SymbolInsertionTests, boxOverTwoStaves)
{
    const SymbolDefinitionPtr box = define(u"box", SymbolKind::Shape);
    const SymbolInsertion::Place place = select(0, 3, 0, 1);
    MusicShape* shape = nullptr;
    change([&]() { shape = SymbolInsertion::addShape(m_score.get(), place, box); });
    ASSERT_TRUE(shape);
    EXPECT_EQ(track2staff(shape->track()), 0u);
    EXPECT_EQ(track2staff(shape->track2()), 1u);
}

//---------------------------------------------------------
//   Noteheads
//---------------------------------------------------------

TEST_F(Engraving_SymbolInsertionTests, noteheadsOfTheSelection)
{
    const SymbolDefinitionPtr head = define(u"head", SymbolKind::Notehead);
    SymbolInsertion::Place place = select(0, 1);
    change([&]() { SymbolInsertion::setNoteheads(m_score.get(), place, head); });
    EXPECT_EQ(noteAt(0)->headDefinition(), head);
    EXPECT_EQ(noteAt(1)->headDefinition(), head);
    EXPECT_FALSE(noteAt(2)->headDefinition());

    place = select(0, 0);
    change([&]() { SymbolInsertion::setNoteheads(m_score.get(), place, nullptr); });
    EXPECT_FALSE(noteAt(0)->headDefinition());
    EXPECT_TRUE(noteAt(1)->headDefinition());
    undo();
    EXPECT_TRUE(noteAt(0)->headDefinition());
}

TEST_F(Engraving_SymbolInsertionTests, noteheadOfADrum)
{
    const SymbolDefinitionPtr head = define(u"head", SymbolKind::Notehead);
    SymbolInsertion::Place place = select(0, 0);
    bool isDone = true;
    change([&]() { isDone = SymbolInsertion::setDrumNoteheads(m_score.get(), place, head); });
    EXPECT_FALSE(isDone); // not a drum

    Instrument* instrument = m_score->parts().front()->instrument();
    instrument->setUseDrumset(true);
    Drumset drums;
    drums.setDrum(noteAt(0)->pitch(), DrumInstrument(u"Drum", NoteHeadGroup::HEAD_NORMAL, 4, DirectionV::UP));
    instrument->setDrumset(&drums);
    m_score->staff(0)->setStaffType(Fraction(0, 1), *StaffType::getDefaultPreset(StaffGroup::PERCUSSION));
    m_score->doLayout();
    ASSERT_TRUE(m_score->staff(0)->isDrumStaff(Fraction(0, 1)));

    place = select(0, 0);
    change([&]() { isDone = SymbolInsertion::setDrumNoteheads(m_score.get(), place, head); });
    EXPECT_TRUE(isDone);
    EXPECT_TRUE(noteAt(0)->getProperty(Pid::SYMBOL_DEFINITION).value<String>().empty()); // the note has none itself
    EXPECT_EQ(noteAt(0)->headDefinition(), head);
    undo();
    EXPECT_FALSE(noteAt(0)->headDefinition());
}

TEST_F(Engraving_SymbolInsertionTests, noteheadOfADrumIsInThePartsToo)
{
    const SymbolDefinitionPtr head = define(u"head", SymbolKind::Notehead);
    Instrument* instrument = m_score->parts().front()->instrument();
    instrument->setUseDrumset(true);
    Drumset drums;
    drums.setDrum(noteAt(0)->pitch(), DrumInstrument(u"Drum", NoteHeadGroup::HEAD_NORMAL, 4, DirectionV::UP));
    instrument->setDrumset(&drums);
    m_score->staff(0)->setStaffType(Fraction(0, 1), *StaffType::getDefaultPreset(StaffGroup::PERCUSSION));
    m_score->doLayout();
    const Score* part = TestUtils::createPart(m_score.get());

    const SymbolInsertion::Place place = select(0, 0);
    change([&]() { SymbolInsertion::setDrumNoteheads(m_score.get(), place, head); });
    const Note* inPart = toChord(part->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest)->element(0))->upNote();
    EXPECT_EQ(noteAt(0)->headDefinition(), head);
    EXPECT_EQ(inPart->headDefinition(), head);
    undo();
    EXPECT_FALSE(inPart->headDefinition());
}
