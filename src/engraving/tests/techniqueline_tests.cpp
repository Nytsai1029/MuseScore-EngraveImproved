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

#include <cmath>
#include <memory>

#include "draw/utils/pathrecorder.h"
#include "global/io/buffer.h"

#include "dom/anchors.h"
#include "dom/chord.h"
#include "dom/factory.h"
#include "dom/image.h"
#include "dom/masterscore.h"
#include "dom/measure.h"
#include "dom/mscore.h"
#include "dom/note.h"
#include "dom/noteline.h"
#include "dom/segment.h"
#include "dom/stafftext.h"
#include "dom/symbol.h"
#include "dom/system.h"
#include "dom/textline.h"
#include "dom/undo.h"
#include "infrastructure/mscwriter.h"
#include "officialexport/layoutsnapshot.h"
#include "officialexport/officiallayoutbaker.h"
#include "rendering/single/singledraw.h"
#include "rendering/single/singlelayout.h"
#include "rw/mscsaver.h"
#include "rw/rwregister.h"
#include "rw/xmlreader.h"
#include "style/defaultstyle.h"
#include "symbols/symbolinsertion.h"
#include "symbols/symbollibrary.h"
#include "symbols/symbolpath.h"

#include "utils/scorerw.h"
#include "utils/testutils.h"

using namespace muse;
using namespace muse::draw;
using namespace mu::engraving;

static const String SCORE(u"symbols_data/twoParts.mscx"); // four measures of four quarters in each of two systems

class Engraving_TechniqueLineTests : public ::testing::Test
{
protected:
    void SetUp() override
    {
        m_useRead302 = MScore::useRead302InTestMode;
        MScore::useRead302InTestMode = false;
        m_score.reset(ScoreRW::readScore(SCORE));
        ASSERT_TRUE(m_score);
        m_spatium = m_score->style().spatium();
    }

    void TearDown() override
    {
        MScore::useRead302InTestMode = m_useRead302;
    }

    Symbol* addSymbol(const SymbolDefinition& definition, int beat)
    {
        m_score->symbolLibrary()->merge({ std::make_shared<const SymbolDefinition>(definition) });
        Segment* segment = m_score->tick2segment(Fraction(beat, 4), false, SegmentType::ChordRest);
        Symbol* symbol = Factory::createSymbol(segment);
        symbol->setDefinitionId(definition.id);
        symbol->setTrack(0);
        symbol->setParent(segment);
        change([&]() { m_score->undoAddElement(symbol); });
        return symbol;
    }

    TextLine* addLine(const SymbolDefinition& definition, int from, int to)
    {
        m_score->symbolLibrary()->merge({ std::make_shared<const SymbolDefinition>(definition) });
        TextLine* line = Factory::createTextLine(m_score->dummy());
        line->setProperty(Pid::SYMBOL_DEFINITION, definition.id);
        line->setTrack(0);
        line->setTrack2(0);
        line->setTick(Fraction(from, 4));
        line->setTick2(Fraction(to, 4));
        change([&]() { m_score->undoAddElement(line); });
        return line;
    }

    template<typename Func>
    void change(Func func)
    {
        m_score->startCmd(TranslatableString::untranslatable("Technique line tests"));
        func();
        m_score->endCmd();
    }

    const Note* noteAt(int beat) const
    {
        return toChord(m_score->tick2segment(Fraction(beat, 4), false, SegmentType::ChordRest)->element(0))->upNote();
    }

    std::unique_ptr<MasterScore> m_score;
    double m_spatium = 0.0;

private:
    bool m_useRead302 = false;
};

//---------------------------------------------------------
//   Helpers
//---------------------------------------------------------

static SymbolDefinition textSymbol(const String& text)
{
    SymbolDefinition definition;
    definition.id = text;
    definition.name = text;
    SymbolLayer layer;
    layer.type = SymbolLayer::Type::Text;
    layer.text = text;
    definition.layers = { layer };
    return definition;
}

static SymbolDefinition lineDefinition(SymbolLineBody::Type body = SymbolLineBody::Type::Single,
                                       SymbolLineCap::Type endCap = SymbolLineCap::Type::Arrow)
{
    SymbolDefinition definition;
    definition.id = u"line";
    definition.name = u"Line";
    definition.kind = SymbolKind::Line;
    definition.body.type = body;
    definition.endCap.type = endCap;
    return definition;
}

static RectF boxOf(const EngravingItem* item)
{
    return item->ldata()->bbox().translated(item->pagePos());
}

static const TextLineBaseSegment* segmentOf(const SLine* line, size_t index = 0)
{
    return static_cast<const TextLineBaseSegment*>(line->spannerSegments().at(index));
}

static std::string xmlOf(Score* score)
{
    io::Buffer buffer;
    buffer.open(io::IODevice::WriteOnly);
    rw::RWRegister::writer(score->iocContext())->writeScore(score, &buffer);
    const ByteArray data = buffer.data();
    return std::string(data.constChar(), data.size());
}

static std::unique_ptr<MasterScore> saveAndReopen(MasterScore* score, const String& fileName)
{
    MscWriter::Params params;
    params.filePath = fileName;
    params.mode = MscIoMode::Zip;
    MscWriter writer(params);
    EXPECT_TRUE(writer.open());
    EXPECT_TRUE(MscSaver(score->iocContext()).writeMscz(score, writer, false));
    writer.close();
    return std::unique_ptr<MasterScore>(ScoreRW::readScore(fileName, true));
}

static TextLine* firstLine(Score* score)
{
    for (const auto& pair : score->spanner()) {
        if (pair.second->isTextLine()) {
            return toTextLine(pair.second);
        }
    }
    return nullptr;
}

//---------------------------------------------------------
//   The thickness of a band
//---------------------------------------------------------

TEST_F(Engraving_TechniqueLineTests, thicknessFollowsTheProfile)
{
    const std::vector<PointF> wedge { PointF(0.0, 0.0), PointF(1.0, 2.0) };
    EXPECT_DOUBLE_EQ(SymbolLineBody::thicknessAt(wedge, 0.25), 0.5);
    EXPECT_DOUBLE_EQ(SymbolLineBody::thicknessAt(wedge, 7.0), 2.0);
    EXPECT_DOUBLE_EQ(SymbolLineBody::thicknessAt({}, 0.5), 0.0);

    // Through every point, and never beyond the two around it
    const std::vector<PointF> curve { PointF(0.0, 0.2), PointF(0.3, 2.0), PointF(0.35, 2.0), PointF(0.7, 0.1), PointF(1.0, 1.0) };
    for (size_t i = 0; i < curve.size(); ++i) {
        EXPECT_NEAR(SymbolLineBody::thicknessAt(curve, curve[i].x()), curve[i].y(), 1e-9);
    }
    for (size_t i = 0; i + 1 < curve.size(); ++i) {
        for (int step = 1; step < 20; ++step) {
            const double x = curve[i].x() + (curve[i + 1].x() - curve[i].x()) * step / 20.0;
            const double y = SymbolLineBody::thicknessAt(curve, x);
            EXPECT_GE(y, std::min(curve[i].y(), curve[i + 1].y()) - 1e-9);
            EXPECT_LE(y, std::max(curve[i].y(), curve[i + 1].y()) + 1e-9);
        }
    }
}

//---------------------------------------------------------
//   Layout
//---------------------------------------------------------

TEST_F(Engraving_TechniqueLineTests, lineRunsFromSymbolToSymbol)
{
    const Symbol* pont = addSymbol(textSymbol(u"pont."), 0);
    const Symbol* tasto = addSymbol(textSymbol(u"tasto"), 5);
    const Symbol* ord = addSymbol(textSymbol(u"ord."), 10);
    const TextLine* first = addLine(lineDefinition(), 0, 5);
    const TextLine* second = addLine(lineDefinition(), 5, 10);

    const double gap = 0.5 * m_spatium;
    const double tolerance = 0.01 * m_spatium;
    EXPECT_NEAR(boxOf(segmentOf(first)).left(), boxOf(pont).right() + gap, tolerance);
    EXPECT_NEAR(boxOf(segmentOf(first)).right(), boxOf(tasto).left() - gap, tolerance);
    EXPECT_NEAR(boxOf(segmentOf(second)).left(), boxOf(tasto).right() + gap, tolerance);
    EXPECT_NEAR(boxOf(segmentOf(second)).right(), boxOf(ord).left() - gap, tolerance);

    // At one height, whatever is below each of them
    EXPECT_NEAR(pont->pagePos().y(), tasto->pagePos().y(), tolerance);
    EXPECT_NEAR(tasto->pagePos().y(), ord->pagePos().y(), tolerance);
    EXPECT_NEAR(segmentOf(first)->pagePos().y(), segmentOf(second)->pagePos().y(), tolerance);
    // And the line at the middle of the small letters
    EXPECT_LT(segmentOf(first)->pagePos().y(), pont->pagePos().y());
    EXPECT_GT(segmentOf(first)->pagePos().y(), boxOf(pont).top());
}

//! Without the lines each symbol goes where there is room: the test above would pass for nothing
TEST_F(Engraving_TechniqueLineTests, symbolsAloneDoNotLineUp)
{
    const Symbol* pont = addSymbol(textSymbol(u"pont."), 0);
    const Symbol* high = addSymbol(textSymbol(u"tasto"), 4); // over ledger lines
    EXPECT_GT(std::abs(pont->pagePos().y() - high->pagePos().y()), m_spatium);
}

TEST_F(Engraving_TechniqueLineTests, chainKeepsClearOfTheNotes)
{
    addSymbol(textSymbol(u"pont."), 0);
    const TextLine* line = addLine(lineDefinition(), 0, 7);
    addSymbol(textSymbol(u"tasto"), 7);
    for (int beat = 1; beat < 7; ++beat) {
        EXPECT_FALSE(boxOf(segmentOf(line)).intersects(boxOf(noteAt(beat)))) << beat;
    }
}

TEST_F(Engraving_TechniqueLineTests, noRoomForALineLeavesNone)
{
    const Symbol* a = addSymbol(textSymbol(u"molto sul ponticello"), 0);
    const Symbol* b = addSymbol(textSymbol(u"molto sul tasto"), 1);
    const TextLine* line = addLine(lineDefinition(), 0, 1);
    EXPECT_NEAR(segmentOf(line)->definedLine().length(), 0.0, 1e-9);
    EXPECT_FALSE(boxOf(a).intersects(boxOf(b)));
}

TEST_F(Engraving_TechniqueLineTests, hooksPointToTheStaff)
{
    for (const PlacementV placement : { PlacementV::ABOVE, PlacementV::BELOW }) {
        SymbolDefinition definition = lineDefinition(SymbolLineBody::Type::Single, SymbolLineCap::Type::Hook);
        definition.id = placement == PlacementV::ABOVE ? u"above" : u"below";
        definition.endCap.size = 1.5;
        definition.placement = placement;
        const TextLine* line = addLine(definition, 0, 3);
        EXPECT_EQ(line->placement(), placement);
        const RectF box = segmentOf(line)->ldata()->bbox();
        EXPECT_NEAR(placement == PlacementV::ABOVE ? box.bottom() : -box.top(), 1.5 * m_spatium, 0.1 * m_spatium);
    }
}

TEST_F(Engraving_TechniqueLineTests, linePartsAcrossSystemsAreOneWhole)
{
    SymbolDefinition definition = lineDefinition(SymbolLineBody::Type::Profile);
    definition.startCap.type = SymbolLineCap::Type::Hook;
    definition.body.profile = { PointF(0.0, 0.0), PointF(1.0, 2.0) };
    // From the middle of the first system to the middle of the second one: two of four measures in each
    const TextLine* line = addLine(definition, 8, 24);
    ASSERT_EQ(line->spannerSegments().size(), size_t(2));

    const SymbolLineGeometry& first = segmentOf(line, 0)->definedLine();
    const SymbolLineGeometry& second = segmentOf(line, 1)->definedLine();
    EXPECT_TRUE(first.hasStartCap && !first.hasEndCap);
    EXPECT_TRUE(!second.hasStartCap && second.hasEndCap);
    EXPECT_NEAR(first.from, 0.0, 1e-9);
    EXPECT_NEAR(first.to, 0.5, 1e-9);
    EXPECT_NEAR(second.from, 0.5, 1e-9);
    EXPECT_NEAR(second.to, 1.0, 1e-9);

    // Three systems, once there is a break in between
    change([&]() {
        m_score->tick2measure(Fraction(4, 1))->undoSetBreak(true, LayoutBreakType::LINE);
    });
    ASSERT_EQ(line->spannerSegments().size(), size_t(3));
    const SymbolLineGeometry& middle = segmentOf(line, 1)->definedLine();
    EXPECT_FALSE(middle.hasStartCap || middle.hasEndCap);
    EXPECT_NEAR(middle.from, 0.5, 1e-9);
    EXPECT_NEAR(middle.to, 0.75, 1e-9);
}

TEST_F(Engraving_TechniqueLineTests, endsStayAtTheirBeats)
{
    const TextLine* line = addLine(lineDefinition(), 2, 13);
    const Symbol* end = addSymbol(textSymbol(u"x"), 13);
    auto expectAtBeats = [&]() {
        const Note* note = toChord(line->startSegment()->element(0))->upNote();
        EXPECT_NEAR(boxOf(segmentOf(line)).left(), note->pagePos().x(), 0.2 * m_spatium);
        const size_t last = line->spannerSegments().size() - 1; // the music may take a second system
        EXPECT_NEAR(boxOf(segmentOf(line, last)).right(), boxOf(end).left() - 0.5 * m_spatium, 0.01 * m_spatium);
    };
    expectAtBeats();
    change([&]() { m_score->firstMeasure()->undoChangeProperty(Pid::USER_STRETCH, 2.5); });
    expectAtBeats();
    change([&]() { m_score->insertMeasure(m_score->firstMeasure()); });
    EXPECT_EQ(line->tick(), Fraction(6, 4));
    expectAtBeats();
}

//---------------------------------------------------------
//   Changes
//---------------------------------------------------------

TEST_F(Engraving_TechniqueLineTests, changedDefinitionAndUndo)
{
    const TextLine* line = addLine(lineDefinition(), 0, 6);
    const RectF before = boxOf(segmentOf(line));

    SymbolDefinition changed = lineDefinition(SymbolLineBody::Type::Double);
    changed.body.gap = 3.0;
    changed.placement = PlacementV::BELOW;
    change([&]() {
        m_score->undo(new ChangeSymbolDefinition(m_score.get(), u"line", std::make_shared<const SymbolDefinition>(changed)));
    });
    EXPECT_EQ(line->placement(), PlacementV::BELOW);
    EXPECT_GT(boxOf(segmentOf(line)).height(), 3.0 * m_spatium);

    m_score->undoRedo(true, nullptr);
    EXPECT_EQ(line->placement(), PlacementV::ABOVE);
    const RectF after = boxOf(segmentOf(line));
    EXPECT_NEAR(after.y(), before.y(), 1e-6);
    EXPECT_NEAR(after.height(), before.height(), 1e-6);
}

TEST_F(Engraving_TechniqueLineTests, changedDistanceReachesTheLine)
{
    const TextLine* line = addLine(lineDefinition(), 3, 6); // over notes far above the staff
    const double before = boxOf(segmentOf(line)).bottom();
    SymbolDefinition changed = lineDefinition();
    changed.distance += 1.0;
    change([&]() {
        m_score->undo(new ChangeSymbolDefinition(m_score.get(), u"line", std::make_shared<const SymbolDefinition>(changed)));
    });
    const double after = boxOf(segmentOf(line)).bottom();
    EXPECT_NEAR(after, before - m_spatium, 0.05 * m_spatium);

    // As it is when the score is opened again
    const std::unique_ptr<MasterScore> reopened = saveAndReopen(m_score.get(), u"technique-lines-distance.mscz");
    EXPECT_NEAR(boxOf(segmentOf(firstLine(reopened.get()))).bottom(), after, 0.01);
    m_score->undoRedo(true, nullptr);
    EXPECT_NEAR(boxOf(segmentOf(line)).bottom(), before, 0.01);
}

TEST_F(Engraving_TechniqueLineTests, keysMoveTheEndWithItsSymbol)
{
    addSymbol(textSymbol(u"pont."), 0);
    Symbol* tasto = addSymbol(textSymbol(u"tasto"), 5);
    TextLine* line = addLine(lineDefinition(), 0, 5);
    ASSERT_EQ(line->frontSegment()->ldata()->itemSnappedAfter(), tasto);
    EditData ed;
    ed.curGrip = Grip::END;
    ed.key = Key_Right;
    ed.modifiers = ShiftModifier;
    change([&]() { static_cast<EngravingItem*>(line->frontSegment())->edit(ed); });
    EXPECT_GT(line->tick2(), Fraction(5, 4));
    EXPECT_EQ(tasto->tick(), line->tick2());
    EXPECT_EQ(line->frontSegment()->ldata()->itemSnappedAfter(), tasto);
    m_score->undoRedo(true, nullptr);
    EXPECT_EQ(line->tick2(), Fraction(5, 4));
    EXPECT_EQ(tasto->tick(), Fraction(5, 4));
}

TEST_F(Engraving_TechniqueLineTests, symbolMovesToOtherBeatsWithItsLines)
{
    addSymbol(textSymbol(u"pont."), 0);
    Symbol* tasto = addSymbol(textSymbol(u"tasto"), 5);
    addSymbol(textSymbol(u"ord."), 12);
    SymbolDefinition second = lineDefinition();
    second.id = u"second";
    TextLine* before = addLine(lineDefinition(), 0, 5);
    TextLine* after = addLine(second, 5, 12);
    ASSERT_TRUE(tasto->allowTimeAnchor());
    auto expectBeat = [&](const Fraction& tick) {
        EXPECT_EQ(tasto->tick(), tick);
        EXPECT_EQ(before->tick2(), tick);
        EXPECT_EQ(after->tick(), tick);
        EXPECT_EQ(after->tick2(), Fraction(12, 4));
        EXPECT_GT(boxOf(tasto).left(), boxOf(segmentOf(before)).right());
        EXPECT_LT(boxOf(tasto).right(), boxOf(segmentOf(after)).left());
    };
    expectBeat(Fraction(5, 4));

    // With the keys: to the next beat, and then to places without a note
    change([&]() { MoveElementAnchors::moveElementAnchors(tasto, Key_Right, ShiftModifier); });
    expectBeat(Fraction(6, 4));
    change([&]() { MoveElementAnchors::moveElementAnchors(tasto, Key_Right, ShiftModifier); });
    expectBeat(Fraction(13, 8));

    const std::unique_ptr<MasterScore> reopened = saveAndReopen(m_score.get(), u"technique-lines-moved.mscz");
    EXPECT_EQ(xmlOf(reopened.get()), xmlOf(saveAndReopen(reopened.get(), u"technique-lines-moved-again.mscz").get()));
    EXPECT_EQ(firstLine(reopened.get())->tick2(), Fraction(13, 8));

    m_score->undoRedo(true, nullptr);
    m_score->undoRedo(true, nullptr);
    expectBeat(Fraction(5, 4));

    // With the mouse
    const double distance = m_score->tick2segment(Fraction(6, 4), false, SegmentType::ChordRest)->pagePos().x()
                            - tasto->segment()->pagePos().x();
    const double x = boxOf(tasto).left();
    m_score->startCmd(TranslatableString::untranslatable("Technique line tests"));
    EditData ed;
    static_cast<EngravingItem*>(tasto)->startDrag(ed);
    for (int i = 0; i < 4; ++i) {
        ed.evtDelta = PointF(distance * 0.25, 0.0);
        ed.delta += ed.evtDelta;
        ed.moveDelta = ed.delta;
        static_cast<EngravingItem*>(tasto)->drag(ed);
        m_score->update();
    }
    static_cast<EngravingItem*>(tasto)->endDrag(ed);
    m_score->endCmd();
    EXPECT_EQ(tasto->tick(), Fraction(6, 4));
    EXPECT_NEAR(boxOf(tasto).left(), x + distance, 0.5 * m_spatium); // where the mouse has left it
}

TEST_F(Engraving_TechniqueLineTests, symbolStaysInsideTheScore)
{
    const Fraction end = m_score->endTick();
    Symbol* symbol = addSymbol(textSymbol(u"pont."), static_cast<int>((end * 4).toDouble()) - 1);
    TextLine* line = addLine(lineDefinition(), static_cast<int>((end * 4).toDouble()) - 1, static_cast<int>((end * 4).toDouble()));
    for (int i = 0; i < 6; ++i) {
        change([&]() { MoveElementAnchors::moveElementAnchors(symbol, Key_Right, ShiftModifier); });
        EXPECT_LT(symbol->tick(), end);
        EXPECT_EQ(line->tick(), symbol->tick());
        EXPECT_EQ(line->tick2(), end);
    }
    EXPECT_GT(symbol->tick(), end - Fraction(1, 4));

    m_score->startCmd(TranslatableString::untranslatable("Technique line tests"));
    EditData ed;
    static_cast<EngravingItem*>(symbol)->startDrag(ed);
    for (int i = 0; i < 4; ++i) {
        ed.evtDelta = PointF(5 * m_spatium, 0.0);
        ed.delta += ed.evtDelta;
        ed.moveDelta = ed.delta;
        static_cast<EngravingItem*>(symbol)->drag(ed);
        m_score->update();
    }
    static_cast<EngravingItem*>(symbol)->endDrag(ed);
    m_score->endCmd();
    EXPECT_LT(symbol->tick(), end);
    EXPECT_EQ(line->tick(), symbol->tick());

    const std::unique_ptr<MasterScore> reopened = saveAndReopen(m_score.get(), u"technique-lines-end.mscz");
    EXPECT_EQ(reopened->spanner().size(), m_score->spanner().size());
}

TEST_F(Engraving_TechniqueLineTests, symbolThatJumpsOverItsLinePushesIt)
{
    const int beats = static_cast<int>((m_score->endTick() * 4).toDouble());
    Symbol* symbol = addSymbol(textSymbol(u"pont."), beats - 4);
    TextLine* line = addLine(lineDefinition(), beats - 4, beats - 2);
    const double distance = m_score->tick2segment(Fraction(beats - 1, 4), false, SegmentType::ChordRest)->pagePos().x()
                            - symbol->segment()->pagePos().x();
    m_score->startCmd(TranslatableString::untranslatable("Technique line tests"));
    EditData ed;
    static_cast<EngravingItem*>(symbol)->startDrag(ed);
    ed.evtDelta = ed.delta = ed.moveDelta = PointF(distance, 0.0); // at once
    static_cast<EngravingItem*>(symbol)->drag(ed);
    m_score->update();
    static_cast<EngravingItem*>(symbol)->endDrag(ed);
    m_score->endCmd();
    EXPECT_EQ(symbol->tick(), Fraction(beats - 1, 4));
    EXPECT_EQ(line->tick(), symbol->tick());
    EXPECT_EQ(line->tick2(), m_score->endTick());
    m_score->undoRedo(true, nullptr);
    EXPECT_EQ(line->tick(), Fraction(beats - 4, 4));
    EXPECT_EQ(line->tick2(), Fraction(beats - 2, 4));
}

TEST_F(Engraving_TechniqueLineTests, placesBetweenBeatsComeBackOnUndo)
{
    // A place without a note is there for a while only, unless something was at it
    Symbol* symbol = addSymbol(textSymbol(u"x"), 5);
    Segment* beat = symbol->segment();
    StaffText* text = Factory::createStaffText(beat);
    text->setParent(beat);
    text->setTrack(0);
    text->setXmlText(u"text");
    change([&]() { m_score->undoAddElement(text); });

    for (EngravingItem* item : { static_cast<EngravingItem*>(symbol), static_cast<EngravingItem*>(text) }) {
        change([&]() { EditTimeTickAnchors::updateAnchors(item); });
        for (int i = 0; i < 2; ++i) {
            change([&]() { MoveElementAnchors::moveElementAnchors(item, Key_Right, ShiftModifier); });
        }
        ASSERT_EQ(item->tick(), Fraction(6, 4)); // over the place between
        m_score->hideAnchors(); // as when something else is selected
        ASSERT_FALSE(m_score->tick2segment(Fraction(13, 8), false, SegmentType::TimeTick));

        m_score->undoRedo(true, nullptr);
        EXPECT_EQ(item->tick(), Fraction(11, 8));
        m_score->hideAnchors();
        m_score->undoRedo(true, nullptr);
        EXPECT_EQ(item->tick(), Fraction(5, 4));
        m_score->hideAnchors();
        m_score->undoRedo(false, nullptr);
        EXPECT_EQ(item->tick(), Fraction(11, 8));
        m_score->undoRedo(true, nullptr);
    }

    // Something else that was done with such a place can be undone after it is gone
    change([&]() { EditTimeTickAnchors::updateAnchors(symbol); });
    Segment* between = m_score->tick2segment(Fraction(11, 8), false, SegmentType::TimeTick);
    ASSERT_TRUE(between);
    const Fraction tick = between->rtick();
    change([&]() { between->undoChangeProperty(Pid::TICK, PropertyValue::fromValue(tick + Fraction(1, 64))); });
    m_score->hideAnchors();
    m_score->undoRedo(true, nullptr);
    EXPECT_EQ(between->rtick(), tick);
}

TEST_F(Engraving_TechniqueLineTests, symbolsOnNotesStayThere)
{
    SymbolDefinition definition = textSymbol(u"x");
    definition.anchor = SymbolDefinition::Anchor::Note;
    m_score->symbolLibrary()->merge({ std::make_shared<const SymbolDefinition>(definition) });
    Symbol* symbol = Factory::createSymbol(const_cast<Note*>(noteAt(0)));
    symbol->setDefinitionId(definition.id);
    EXPECT_FALSE(symbol->allowTimeAnchor());
    delete symbol;
}

TEST_F(Engraving_TechniqueLineTests, continuousViewKeepsThemTogether)
{
    Symbol* pont = addSymbol(textSymbol(u"pont."), 1);
    Symbol* tasto = addSymbol(textSymbol(u"tasto"), 6);
    TextLine* line = addLine(lineDefinition(), 1, 6);
    m_score->setLayoutMode(LayoutMode::LINE);
    m_score->doLayout();
    std::vector<RectF> before;
    const std::vector<const EngravingItem*> chain { pont, segmentOf(line), tasto };
    for (const EngravingItem* item : chain) {
        before.push_back(boxOf(item));
    }
    ASSERT_GT(before[1].left(), before[0].right());
    ASSERT_LT(before[1].right(), before[2].left());

    // Far away, within, and at one of the symbols
    for (const int beat : { 28, 4, 6 }) {
        Note* note = const_cast<Note*>(noteAt(beat));
        change([&]() { note->undoChangeProperty(Pid::PITCH, note->pitch() + 1); });
        const std::vector<const EngravingItem*> now { pont, segmentOf(line), tasto };
        for (size_t i = 0; i < now.size(); ++i) {
            EXPECT_NEAR(boxOf(now[i]).top(), before[i].top(), 0.01 * m_spatium) << beat << " " << i;
            EXPECT_NEAR(boxOf(now[i]).left(), before[i].left(), 2.0 * m_spatium) << beat << " " << i;
        }
        EXPECT_GT(boxOf(now[1]).left(), boxOf(now[0]).right()) << beat;
        EXPECT_LT(boxOf(now[1]).right(), boxOf(now[2]).left()) << beat;
        m_score->undoRedo(true, nullptr);
    }
}

TEST_F(Engraving_TechniqueLineTests, thicknessCanBeDragged)
{
    SymbolDefinition definition = lineDefinition(SymbolLineBody::Type::Profile, SymbolLineCap::Type::None);
    definition.body.profile = { PointF(0.0, 0.5), PointF(0.5, 1.0), PointF(1.0, 0.5) };
    TextLine* line = addLine(definition, 0, 6);
    TextLineBaseSegment* segment = static_cast<TextLineBaseSegment*>(line->frontSegment());
    ASSERT_EQ(segment->gripsCount(), 6);
    const std::vector<PointF> grips = segment->gripsPositions();
    ASSERT_EQ(grips.size(), size_t(6));
    EXPECT_NEAR(grips[4].y(), segment->pagePos().y() - 0.5 * m_spatium, 0.01 * m_spatium);

    EditData data;
    data.curGrip = Grip(4); // the point in the middle
    m_score->startCmd(TranslatableString::untranslatable("Technique line tests"));
    segment->startEdit(data);
    toEngravingItem(segment)->startEditDrag(data);
    data.evtDelta = PointF(0.0, -m_spatium);
    toEngravingItem(segment)->editDrag(data);
    toEngravingItem(segment)->endEditDrag(data);
    m_score->endCmd();

    EXPECT_NEAR(line->lineProfile()[1].y(), 3.0, 0.001);
    EXPECT_NEAR(line->lineProfile()[0].y(), 0.5, 0.001);
    // The definition is still what it was, and so are the other lines
    EXPECT_NEAR(line->definition()->body.profile[1].y(), 1.0, 1e-9);

    m_score->undoRedo(true, nullptr);
    EXPECT_NEAR(line->lineProfile()[1].y(), 1.0, 0.001);
}

//---------------------------------------------------------
//   Files
//---------------------------------------------------------

TEST_F(Engraving_TechniqueLineTests, linesSurviveSaving)
{
    TextLine* line = addLine(lineDefinition(SymbolLineBody::Type::Profile), 1, 20);
    change([&]() {
        line->undoChangeProperty(Pid::LINE_PROFILE, String(u"0 1 0.5 2.5 1 0"), PropertyFlags::NOSTYLE);
        line->undoChangeProperty(Pid::PLACEMENT, PlacementV::BELOW, PropertyFlags::UNSTYLED);
    });

    const std::unique_ptr<MasterScore> reopened = saveAndReopen(m_score.get(), u"technique-lines.mscz");
    ASSERT_TRUE(reopened);
    const TextLine* found = firstLine(reopened.get());
    ASSERT_TRUE(found && found->definition());
    EXPECT_EQ(found->definitionId(), String(u"line"));
    EXPECT_EQ(found->placement(), PlacementV::BELOW);
    ASSERT_EQ(found->lineProfile().size(), size_t(3));
    EXPECT_NEAR(found->lineProfile()[1].y(), 2.5, 1e-9);
    ASSERT_EQ(found->spannerSegments().size(), line->spannerSegments().size());
    for (size_t i = 0; i < line->spannerSegments().size(); ++i) {
        EXPECT_NEAR(boxOf(segmentOf(found, i)).x(), boxOf(segmentOf(line, i)).x(), 0.01);
        EXPECT_NEAR(boxOf(segmentOf(found, i)).y(), boxOf(segmentOf(line, i)).y(), 0.01);
        EXPECT_NEAR(boxOf(segmentOf(found, i)).width(), boxOf(segmentOf(line, i)).width(), 0.01);
    }

    const std::string once = xmlOf(reopened.get());
    const std::unique_ptr<MasterScore> again = saveAndReopen(reopened.get(), u"technique-lines-again.mscz");
    EXPECT_EQ(xmlOf(again.get()), once);
}

TEST_F(Engraving_TechniqueLineTests, partsHaveTheLinesToo)
{
    addSymbol(textSymbol(u"pont."), 0);
    addSymbol(textSymbol(u"tasto"), 6);
    TextLine* line = addLine(lineDefinition(), 0, 6);
    Score* part = TestUtils::createPart(m_score.get());
    ASSERT_TRUE(part);
    part->doLayout();
    TextLine* inPart = firstLine(part);
    ASSERT_TRUE(inPart && inPart->definition());
    EXPECT_GT(segmentOf(inPart)->definedLine().length(), 0.0);

    change([&]() { line->undoChangeProperty(Pid::LINE_PROFILE, String(u"0 1 1 2"), PropertyFlags::NOSTYLE); });
    EXPECT_EQ(inPart->lineProfile().size(), size_t(2));
}

//! A selection of single items: symbols and lines, without the notes
TEST_F(Engraving_TechniqueLineTests, chainCanBeCopied)
{
    Symbol* pont = addSymbol(textSymbol(u"pont."), 0);
    Symbol* tasto = addSymbol(textSymbol(u"tasto"), 5);
    TextLine* line = addLine(lineDefinition(), 0, 5);
    m_score->deselectAll();
    for (EngravingItem* item : std::vector<EngravingItem*> { pont, line->frontSegment(), tasto }) {
        m_score->select(item, SelectType::ADD);
    }
    ASSERT_EQ(m_score->selection().mimeType(), String::fromAscii(mimeSymbolListFormat));
    const ByteArray data = m_score->selection().mimeData();

    const std::unique_ptr<MasterScore> other(ScoreRW::readScore(SCORE));
    XmlReader reader(data);
    ChordRest* target = toChordRest(other->tick2segment(Fraction(17, 4), false, SegmentType::ChordRest)->element(0));
    other->startCmd(TranslatableString::untranslatable("Technique line tests"));
    rw::RWRegister::reader()->pasteSymbols(reader, target);
    other->endCmd();

    std::vector<Fraction> ticks;
    for (Segment* segment = other->firstSegment(SegmentType::ChordRest); segment; segment = segment->next1(SegmentType::ChordRest)) {
        for (const EngravingItem* item : segment->annotations()) {
            if (item->isSymbol() && toSymbol(item)->definition()) {
                ticks.push_back(item->tick());
            }
        }
    }
    EXPECT_EQ(ticks, (std::vector<Fraction> { Fraction(17, 4), Fraction(22, 4) }));
    const TextLine* pasted = firstLine(other.get());
    ASSERT_TRUE(pasted && pasted->definition());
    EXPECT_EQ(pasted->tick(), Fraction(17, 4));
    EXPECT_EQ(pasted->tick2(), Fraction(22, 4));
}

//! Any line whose definition is not there is drawn as an ordinary one
TEST_F(Engraving_TechniqueLineTests, singleLineCanBeCopied)
{
    TextLine* line = addLine(lineDefinition(), 0, 5);
    m_score->select(line->frontSegment());
    ByteArray data = m_score->selection().mimeData();

    // Into a score that does not know the definition, and near its end
    const std::unique_ptr<MasterScore> other(ScoreRW::readScore(SCORE));
    for (const int beat : { 8, 30 }) {
        ChordRest* target = toChordRest(other->tick2segment(Fraction(beat, 4), false, SegmentType::ChordRest)->element(VOICES));
        other->select(toChord(target)->upNote());
        other->startCmd(TranslatableString::untranslatable("Technique line tests"));
        other->cmdPasteSymbol(data, nullptr);
        other->endCmd();
    }
    ASSERT_EQ(other->spanner().size(), 2u);
    for (const auto& pair : other->spanner()) {
        const TextLine* pasted = toTextLine(pair.second);
        EXPECT_TRUE(pasted->definition());
        EXPECT_EQ(pasted->staffIdx(), 1u);
        EXPECT_EQ(pasted->tick2(), pasted->tick() == Fraction(2, 1) ? Fraction(13, 4) : Fraction(8, 1));
    }
}

TEST_F(Engraving_TechniqueLineTests, lineWithoutDefinitionIsAnOrdinaryOne)
{
    TextLine* line = addLine(lineDefinition(), 0, 6);
    change([&]() { m_score->undo(new ChangeSymbolDefinition(m_score.get(), u"line", nullptr)); });
    EXPECT_FALSE(line->definition());
    EXPECT_EQ(line->definitionId(), String(u"line"));
    EXPECT_EQ(segmentOf(line)->npoints(), 2);
}

TEST_F(Engraving_TechniqueLineTests, noteAnchoredLineFollowsItsNotes)
{
    m_score->symbolLibrary()->merge({ std::make_shared<const SymbolDefinition>(lineDefinition()) });
    Note* from = const_cast<Note*>(noteAt(0));
    Note* to = const_cast<Note*>(noteAt(3));
    NoteLine* line = Factory::createNoteLine(from);
    line->setAnchor(Spanner::Anchor::NOTE);
    line->setProperty(Pid::SYMBOL_DEFINITION, String(u"line"));
    line->setStartElement(from);
    line->setEndElement(to);
    line->setTick(from->tick());
    line->setTick2(to->tick());
    line->setTrack(0);
    line->setTrack2(0);
    line->setParent(from);
    change([&]() { m_score->undoAddElement(line); });

    ASSERT_EQ(line->spannerSegments().size(), size_t(1));
    const SymbolLineGeometry& geometry = segmentOf(line)->definedLine();
    EXPECT_LT(geometry.end.y(), -m_spatium); // up to the higher note
    EXPECT_GT(geometry.end.x(), m_spatium);
    EXPECT_GT(boxOf(segmentOf(line)).height(), m_spatium);
}

//---------------------------------------------------------
//   A text in the middle: 2″
//---------------------------------------------------------

static SymbolDefinition bracketDefinition(const String& text = u"2\u2033")
{
    SymbolDefinition definition = lineDefinition(SymbolLineBody::Type::Single, SymbolLineCap::Type::Hook);
    definition.id = u"bracket";
    definition.startCap.type = SymbolLineCap::Type::Hook;
    definition.body.setMiddleText(SymbolDrawing::middleText(text, SymbolDrawing::params(DefaultStyle::defaultStyle(), SPATIUM20)));
    return definition;
}

//! The parts of a segment from the left to the right: the hooks, the two pieces of the line and the text
static std::vector<RectF> partsOf(const TextLineBaseSegment* segment)
{
    std::vector<RectF> parts;
    const Shape shape = segment->shape();
    for (const ShapeElement& element : shape.elements()) {
        parts.push_back(element);
    }
    std::sort(parts.begin(), parts.end(), [](const RectF& a, const RectF& b) { return a.center().x() < b.center().x(); });
    return parts;
}

TEST_F(Engraving_TechniqueLineTests, primesAreTypedInManyWays)
{
    static const std::vector<std::pair<const char16_t*, const char16_t*> > CASES {
        { u"2''", u"2\u2033" }, { u"2\"", u"2\u2033" }, { u"2\u201D", u"2\u2033" }, { u"2\u2019\u2019", u"2\u2033" }, { u"2\u2033", u"2\u2033" },
        { u"2\u2032'", u"2\u2033" }, { u"2'", u"2\u2032" }, { u"1'30''", u"1\u203230\u2033" }, { u"1'30\"", u"1\u203230\u2033" },
        { u"ca. 5''", u"ca. 5\u2033" }, { u"5''-10''", u"5\u2033-10\u2033" }, { u"2\uFF02", u"2\u2033" },
        { u"", u"" }, { u"free", u"free" }, { u"don't", u"don't" }, { u"the 80's", u"the 80's" }, { u"\"free\"", u"\"free\"" }, { u"'", u"'" },
    };
    for (const auto& [typed, expected] : CASES) {
        EXPECT_EQ(SymbolLineBody::withPrimes(typed), String(expected)) << String(typed).toStdString();
        EXPECT_EQ(SymbolLineBody::withPrimes(expected), String(expected)); // once is enough
    }
}

TEST_F(Engraving_TechniqueLineTests, textStandsInTheMiddleOfTheLine)
{
    const TextLine* line = addLine(bracketDefinition(), 0, 4);
    const TextLineBaseSegment* segment = segmentOf(line);
    const SymbolLineGeometry& geometry = segment->definedLine();
    const std::vector<RectF> parts = partsOf(segment);
    ASSERT_EQ(parts.size(), size_t(5));

    const RectF text = parts.at(2);
    const RectF left = parts.at(1);
    const RectF right = parts.at(3);
    EXPECT_NEAR(text.center().x(), geometry.length() * 0.5, 0.01);
    EXPECT_NEAR(text.center().y(), 0.0, 0.15 * m_spatium); // level with the line
    EXPECT_NEAR(text.left() - left.right(), SymbolLineBody().middleGap * m_spatium, 0.01);
    EXPECT_NEAR(right.left() - text.right(), SymbolLineBody().middleGap * m_spatium, 0.01);
    EXPECT_NEAR(left.width(), right.width(), 0.01);
    EXPECT_GT(parts.front().bottom(), 0.9 * m_spatium); // the hooks go down on both sides
    EXPECT_NEAR(parts.back().bottom(), parts.front().bottom(), 0.01);

    // It is drawn as the shape says
    const PathRecorder::Items drawn = PathRecorder::record([&](Painter* painter) {
        SymbolDrawing::drawLine(*line->definition(), geometry, SymbolDrawing::params(segment), painter, Color::BLACK);
    }, DPI);
    EXPECT_GE(drawn.size(), 5u);
}

TEST_F(Engraving_TechniqueLineTests, eachBracketCanHaveItsOwnText)
{
    TextLine* first = addLine(bracketDefinition(), 0, 4);
    TextLine* second = addLine(bracketDefinition(), 4, 8);
    const double width = partsOf(segmentOf(second)).at(2).width();
    change([&]() { second->undoChangeProperty(Pid::BEGIN_TEXT, String(u"ca. 15\u2033"), PropertyFlags::NOSTYLE); });
    EXPECT_EQ(first->middleText(), String(u"2\u2033"));
    EXPECT_EQ(second->middleText(), String(u"ca. 15\u2033"));
    EXPECT_GT(partsOf(segmentOf(second)).at(2).width(), 2.0 * width);
    EXPECT_NEAR(partsOf(segmentOf(first)).at(2).width(), width, 0.01);

    // Another text in the definition reaches the one that has none of its own
    change([&]() {
        m_score->undo(new ChangeSymbolDefinition(m_score.get(), u"bracket",
                                                 std::make_shared<const SymbolDefinition>(bracketDefinition(u"free"))));
    });
    EXPECT_EQ(first->middleText(), String(u"free"));
    EXPECT_EQ(second->middleText(), String(u"ca. 15\u2033"));
    m_score->undoRedo(true, nullptr);

    const std::unique_ptr<MasterScore> reopened = saveAndReopen(m_score.get(), u"technique-lines-text.mscz");
    std::vector<String> texts;
    for (const auto& pair : reopened->spanner()) {
        texts.push_back(toTextLine(pair.second)->middleText());
        EXPECT_EQ(partsOf(segmentOf(toTextLine(pair.second))).size(), size_t(5));
    }
    EXPECT_EQ(texts, std::vector<String>({ u"2\u2033", u"ca. 15\u2033" }));
    EXPECT_EQ(xmlOf(reopened.get()), xmlOf(saveAndReopen(reopened.get(), u"technique-lines-text-again.mscz").get()));

    m_score->undoRedo(true, nullptr);
    EXPECT_EQ(second->middleText(), String(u"2\u2033"));
    EXPECT_NEAR(partsOf(segmentOf(second)).at(2).width(), width, 0.01);
}

TEST_F(Engraving_TechniqueLineTests, anyLineCanHaveATextOfItsOwn)
{
    for (const SymbolLineBody::Type type : { SymbolLineBody::Type::Single, SymbolLineBody::Type::Double, SymbolLineBody::Type::Glyphs,
                                             SymbolLineBody::Type::Profile }) {
        SymbolDefinition definition = lineDefinition(type);
        definition.id = u"line" + String::number(static_cast<int>(type));
        definition.body.glyph = u"wiggleTrill";
        definition.body.profile = { PointF(0.0, 0.5), PointF(1.0, 1.5) };
        TextLine* line = addLine(definition, 0, 4);
        const double width = boxOf(segmentOf(line)).width();
        change([&]() { line->undoChangeProperty(Pid::BEGIN_TEXT, String(u"accel."), PropertyFlags::NOSTYLE); });
        const SymbolLineGeometry& geometry = segmentOf(line)->definedLine();
        EXPECT_NEAR(boxOf(segmentOf(line)).width(), width, 0.01);

        // Nothing of the line is where the text is
        const double middle = geometry.length() * 0.5;
        double widest = 0.0;
        for (const RectF& part : partsOf(segmentOf(line))) {
            if (part.left() < middle && part.right() > middle - m_spatium) {
                EXPECT_LT(part.width(), 7.0 * m_spatium);
                widest = std::max(widest, part.width());
            }
        }
        EXPECT_GT(widest, 2.0 * m_spatium);
        change([&]() { m_score->undoRemoveElement(line); });
    }
}

TEST_F(Engraving_TechniqueLineTests, textWithoutRoomStandsBesideTheLine)
{
    TextLine* line = addLine(bracketDefinition(), 0, 1);
    change([&]() { line->undoChangeProperty(Pid::BEGIN_TEXT, String(u"as long as possible"), PropertyFlags::NOSTYLE); });
    for (const PlacementV placement : { PlacementV::ABOVE, PlacementV::BELOW }) {
        change([&]() { line->undoChangeProperty(Pid::PLACEMENT, placement, PropertyFlags::UNSTYLED); });
        const TextLineBaseSegment* segment = segmentOf(line);
        const double lineWidth = 0.15 * m_spatium;
        RectF text;
        bool isWhole = false;
        for (const RectF& part : partsOf(segment)) {
            text = part.width() > text.width() ? part : text;
            isWhole = isWhole || std::abs(part.width() - segment->definedLine().length()) < 0.01;
        }
        EXPECT_TRUE(isWhole);
        // On the other side than the hooks, and so than the staff
        EXPECT_TRUE(placement == PlacementV::ABOVE ? text.bottom() < -lineWidth : text.top() > lineWidth);
    }
}

TEST_F(Engraving_TechniqueLineTests, textStandsInOneSystemOnly)
{
    // Six measures: two in the first system, four in the second one
    const TextLine* line = addLine(bracketDefinition(), 8, 32);
    ASSERT_EQ(line->spannerSegments().size(), size_t(2));
    EXPECT_EQ(partsOf(segmentOf(line, 0)).size(), size_t(2)); // a hook and the line
    EXPECT_EQ(partsOf(segmentOf(line, 1)).size(), size_t(4)); // two pieces, the text and a hook

    // The middle is exactly where the system ends
    const TextLine* even = addLine(bracketDefinition(), 8, 24);
    EXPECT_EQ(partsOf(segmentOf(even, 0)).size() + partsOf(segmentOf(even, 1)).size(), size_t(6));
}

TEST_F(Engraving_TechniqueLineTests, partsAndCopiesHaveTheText)
{
    TextLine* line = addLine(bracketDefinition(), 0, 4);
    change([&]() { line->undoChangeProperty(Pid::BEGIN_TEXT, String(u"5\u2033"), PropertyFlags::NOSTYLE); });
    Score* part = TestUtils::createPart(m_score.get());
    ASSERT_TRUE(part);
    part->doLayout();
    ASSERT_TRUE(firstLine(part));
    EXPECT_EQ(firstLine(part)->middleText(), String(u"5\u2033"));
    change([&]() { line->undoChangeProperty(Pid::BEGIN_TEXT, String(u"7\u2033"), PropertyFlags::NOSTYLE); });
    EXPECT_EQ(firstLine(part)->middleText(), String(u"7\u2033"));

    m_score->select(line->frontSegment());
    ByteArray data = m_score->selection().mimeData();
    const std::unique_ptr<MasterScore> other(ScoreRW::readScore(SCORE));
    other->select(toChord(other->tick2segment(Fraction(2, 1), false, SegmentType::ChordRest)->element(VOICES))->upNote());
    other->startCmd(TranslatableString::untranslatable("Technique line tests"));
    other->cmdPasteSymbol(data, nullptr);
    other->endCmd();
    ASSERT_TRUE(firstLine(other.get()));
    EXPECT_EQ(firstLine(other.get())->middleText(), String(u"7\u2033"));

    // From beats to notes
    TextLineBase* onNotes = nullptr;
    change([&]() { onNotes = SymbolInsertion::attachLine(line, SymbolDefinition::Anchor::Note); });
    ASSERT_TRUE(onNotes && onNotes->isNoteLine());
    EXPECT_EQ(onNotes->middleText(), String(u"7\u2033"));
}

TEST_F(Engraving_TechniqueLineTests, highNotesKeepClearOfTheText)
{
    const TextLine* line = addLine(bracketDefinition(), 0, 4);
    const std::vector<RectF> parts = partsOf(segmentOf(line));
    ASSERT_EQ(parts.size(), size_t(5));
    for (int beat = 0; beat < 4; ++beat) {
        for (const RectF& part : parts) {
            EXPECT_FALSE(part.translated(segmentOf(line)->pagePos()).intersects(boxOf(noteAt(beat)))) << beat;
        }
    }
}

TEST_F(Engraving_TechniqueLineTests, officialGetsTheTextToo)
{
    // Official has no line with a text in its middle
    const RectF wanted = boxOf(segmentOf(addLine(bracketDefinition(), 0, 4)));
    const OfficialExportReport report = OfficialLayoutBaker::bake(m_score.get());
    EXPECT_EQ(report.dropped.at(DroppedFeature::SymbolsAsImages), 1);
    const std::unique_ptr<MasterScore> reopened = saveAndReopen(m_score.get(), u"technique-lines-official-text.mscz");
    ASSERT_TRUE(reopened);
    EXPECT_FALSE(firstLine(reopened.get()));
    reopened->setOfficialCompat(true);
    reopened->setLayoutAll();
    reopened->doLayout();
    size_t images = 0;
    for (const EngravingItem* item : LayoutSnapshot::laidOutItems(reopened.get())) {
        if (item->isImage()) {
            ++images;
            EXPECT_NEAR(boxOf(item).x(), wanted.x(), 0.05 * m_spatium);
            EXPECT_NEAR(boxOf(item).y(), wanted.y(), 0.05 * m_spatium);
        }
    }
    EXPECT_EQ(images, size_t(1));
}

//---------------------------------------------------------
//   Export for official MuseScore Studio
//---------------------------------------------------------

TEST_F(Engraving_TechniqueLineTests, paletteShowsTheLine)
{
    using namespace mu::engraving::rendering::single;
    const std::unique_ptr<TextLine> line(addLine(lineDefinition(SymbolLineBody::Type::Double), 0, 4)->clone());
    line->eraseSpannerSegments();
    SingleLayout::layoutItem(line.get()); // no music around it

    const EngravingItem* segment = line->frontSegment();
    EXPECT_GT(line->ldata()->bbox().width(), 5.0 * m_spatium);
    const PathRecorder::Items drawn = PathRecorder::record([segment](Painter* painter) { SingleDraw::drawItem(segment, painter); }, DPI);
    EXPECT_EQ(drawn.size(), 3u); // two lines and the head of the arrow
}

TEST_F(Engraving_TechniqueLineTests, officialGetsLinesOrImages)
{
    SymbolDefinition plain = lineDefinition(SymbolLineBody::Type::Single, SymbolLineCap::Type::Hook);
    plain.id = u"plain";
    plain.placement = PlacementV::BELOW;
    plain.body.dash = LineType::DASHED;
    addLine(plain, 0, 6);
    const TextLine* arrow = addLine(lineDefinition(), 9, 22);
    std::vector<RectF> wanted;
    for (const SpannerSegment* segment : arrow->spannerSegments()) {
        wanted.push_back(boxOf(segment));
    }
    ASSERT_EQ(wanted.size(), size_t(2));

    const OfficialExportReport report = OfficialLayoutBaker::bake(m_score.get());
    EXPECT_EQ(report.dropped.at(DroppedFeature::SymbolsAsImages), 1);
    EXPECT_EQ(report.unpinnedItems, 0);
    const std::string xml = xmlOf(m_score.get());
    for (const char* tag : { "<definition>", "SymbolDefinitions", "lineProfile" }) {
        EXPECT_EQ(xml.find(tag), std::string::npos) << tag;
    }

    const std::unique_ptr<MasterScore> reopened = saveAndReopen(m_score.get(), u"technique-lines-official.mscz");
    ASSERT_TRUE(reopened);
    reopened->setOfficialCompat(true);
    reopened->setLayoutAll();
    reopened->doLayout();
    const TextLine* line = firstLine(reopened.get());
    ASSERT_TRUE(line);
    EXPECT_EQ(line->lineStyle(), LineType::DASHED);
    EXPECT_EQ(line->endHookType(), HookType::HOOK_90);
    EXPECT_EQ(line->placement(), PlacementV::BELOW);

    std::vector<RectF> images;
    for (const EngravingItem* item : LayoutSnapshot::laidOutItems(reopened.get())) {
        if (item->isImage()) {
            images.push_back(boxOf(item));
        }
    }
    ASSERT_EQ(images.size(), wanted.size());
    for (size_t i = 0; i < images.size(); ++i) {
        EXPECT_NEAR(images[i].x(), wanted[i].x(), 0.05 * m_spatium);
        EXPECT_NEAR(images[i].y(), wanted[i].y(), 0.05 * m_spatium);
        EXPECT_NEAR(images[i].right(), wanted[i].right(), 0.05 * m_spatium);
    }
}
