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

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <memory>

#include "draw/utils/pathrecorder.h"
#include "global/io/buffer.h"

#include "dom/accidental.h"
#include "dom/chord.h"
#include "dom/dynamic.h"
#include "dom/excerpt.h"
#include "dom/factory.h"
#include "dom/ledgerline.h"
#include "dom/masterscore.h"
#include "dom/measure.h"
#include "dom/mscore.h"
#include "dom/mscoreview.h"
#include "dom/musicshape.h"
#include "dom/note.h"
#include "dom/part.h"
#include "dom/segment.h"
#include "dom/staff.h"
#include "dom/stafftext.h"
#include "dom/stem.h"
#include "dom/system.h"
#include "dom/undo.h"
#include "infrastructure/mscwriter.h"
#include "officialexport/layoutsnapshot.h"
#include "officialexport/officiallayoutbaker.h"
#include "rendering/score/horizontalspacing.h"
#include "rendering/single/singledraw.h"
#include "rendering/single/singlelayout.h"
#include "rw/mscsaver.h"
#include "rw/rwregister.h"
#include "rw/xmlreader.h"
#include "symbols/symbollibrary.h"

#include "utils/scorerw.h"
#include "utils/testutils.h"

using namespace muse;
using namespace muse::draw;
using namespace mu::engraving;

static const String SCORE(u"symbols_data/twoParts.mscx"); // four measures of four quarters in each of two systems

class Engraving_MusicShapeTests : public ::testing::Test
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

    template<typename Func>
    void change(Func func)
    {
        m_score->startCmd(TranslatableString::untranslatable("Music shape tests"));
        func();
        m_score->endCmd();
    }

    MusicShape* addShape(const SymbolShapeStyle& style, int from, int to, int boxBeats = 0, track_idx_t track2 = 0)
    {
        SymbolDefinition definition;
        definition.id = u"shape" + String::number(int(m_score->symbolLibrary()->definitions().size()));
        definition.name = u"Shape";
        definition.kind = SymbolKind::Shape;
        definition.shape = style;
        m_score->symbolLibrary()->setDefinition(std::make_shared<const SymbolDefinition>(definition));

        MusicShape* shape = Factory::createMusicShape(m_score->dummy());
        shape->setProperty(Pid::SYMBOL_DEFINITION, definition.id);
        shape->setBoxTicks(Fraction(boxBeats, 4));
        shape->setTrack(0);
        shape->setTrack2(track2);
        shape->setTick(Fraction(from, 4));
        shape->setTick2(Fraction(to, 4));
        change([&]() { m_score->undoAddElement(shape); });
        return shape;
    }

    Segment* segmentAt(int beat) const { return m_score->tick2segment(Fraction(beat, 4), false, SegmentType::ChordRest); }

    const Chord* chordAt(int beat, track_idx_t track = 0) const
    {
        EngravingItem* element = segmentAt(beat)->element(track);
        return element && element->isChord() ? toChord(element) : nullptr;
    }

    //! The box, on the page
    RectF boxOf(const MusicShape* shape, size_t index = 0) const
    {
        const MusicShapeSegment* segment = toMusicShapeSegment(shape->spannerSegments().at(index));
        return segment->geometry().box.translated(segment->pagePos());
    }

    std::unique_ptr<MasterScore> m_score;
    double m_spatium = 0.0;

private:
    bool m_useRead302 = false;
};

//---------------------------------------------------------
//   Helpers
//---------------------------------------------------------

static RectF boundsOf(const EngravingItem* item)
{
    return item->ldata()->bbox().translated(item->pagePos());
}

static RectF boundsOf(const Chord* chord)
{
    RectF box;
    for (const Note* note : chord->notes()) {
        box.unite(boundsOf(static_cast<const EngravingItem*>(note)));
    }
    if (chord->stem()) {
        box.unite(boundsOf(static_cast<const EngravingItem*>(chord->stem())));
    }
    return box;
}

static SymbolShapeStyle contourStyle(const std::vector<PointF>& points, bool isCurved = false)
{
    SymbolShapeStyle style;
    style.type = SymbolShapeStyle::Type::Contour;
    style.points = points;
    style.curved = isCurved;
    return style;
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

static std::vector<MusicShape*> shapesOf(const Score* score)
{
    std::vector<MusicShape*> shapes;
    for (const auto& pair : score->spanner()) {
        if (pair.second->isMusicShape()) {
            shapes.push_back(toMusicShape(pair.second));
        }
    }
    return shapes;
}

//! Drags as the mouse does in the app: in several steps, with a layout after each of them
class Mouse : public MuseScoreView
{
public:
    using Grip = MusicShapeSegment::BoxGrip;

    void drag(EngravingItem* item, int grip, const PointF& delta, int steps = 5)
    {
        run(item, grip, [&](EditData& data) {
            data.evtDelta = delta * (1.0 / steps);
            for (int i = 0; i < steps; ++i) {
                m_item->editDrag(data);
                item->score()->update();
            }
        });
    }

    //! Like an arrow key: without a layout in between
    void nudge(EngravingItem* item, int grip, const PointF& delta)
    {
        run(item, grip, [&](EditData& data) {
            data.evtDelta = delta;
            m_item->editDrag(data);
        });
    }

    //! All of it
    void dragItem(EngravingItem* item, const PointF& grabbedAt, const PointF& delta, int steps = 5)
    {
        m_item = item;
        Score* score = item->score();
        score->startCmd(TranslatableString::untranslatable("Music shape tests"));
        EditData data(this);
        item->startDrag(data);
        for (int i = 1; i <= steps; ++i) {
            data.moveDelta = delta * (double(i) / steps);
            data.evtDelta = delta * (1.0 / steps);
            data.pos = grabbedAt + data.moveDelta;
            item->drag(data);
            score->update();
        }
        item->endDrag(data);
        score->endCmd();
    }

    EngravingItem* item() const { return m_item; }

    void changeEditElement(EngravingItem* item) override { m_item = item; }
    void dataChanged(const RectF&) override {}
    void updateAll() override {}
    void drawBackground(Painter*, const RectF&) const override {}

private:
    template<typename Func>
    void run(EngravingItem* item, int grip, Func func)
    {
        m_item = item;
        Score* score = item->score();
        score->startCmd(TranslatableString::untranslatable("Music shape tests"));
        EditData data(this);
        data.curGrip = ::mu::engraving::Grip(grip);
        item->startEdit(data);
        item->startEditDrag(data);
        func(data);
        m_item->endEditDrag(data);
        m_item->endEdit(data);
        score->endCmd();
    }

    EngravingItem* m_item = nullptr;
};

//---------------------------------------------------------
//   Boxes
//---------------------------------------------------------

TEST_F(Engraving_MusicShapeTests, boxHoldsItsNotesAndNoOthers)
{
    const MusicShape* shape = addShape(SymbolShapeStyle(), 1, 7);
    ASSERT_EQ(shape->spannerSegments().size(), size_t(1));
    const RectF box = boxOf(shape);
    const double padding = 0.75 * m_spatium;

    for (int beat = 1; beat < 7; ++beat) {
        const RectF notes = boundsOf(chordAt(beat));
        EXPECT_GE(notes.left() - box.left(), padding - 0.01) << beat;
        EXPECT_GE(box.right() - notes.right(), padding - 0.01) << beat;
        EXPECT_GE(notes.top() - box.top(), padding - 0.01) << beat;
        EXPECT_GE(box.bottom() - notes.bottom(), padding - 0.01) << beat;
    }
    EXPECT_FALSE(boundsOf(chordAt(0)).intersects(box));
    EXPECT_FALSE(boundsOf(chordAt(7)).intersects(box));
    // And the whole staff
    EXPECT_LE(box.top(), m_score->systems().front()->staffYpage(0) - padding + 0.1);
}

TEST_F(Engraving_MusicShapeTests, boxHoldsAccidentalsAndLedgerLines)
{
    const MusicShape* shape = addShape(SymbolShapeStyle(), 5, 8);
    const double padding = 0.75 * m_spatium;
    for (const AccidentalType type : { AccidentalType::NONE, AccidentalType::SHARP, AccidentalType::FLAT2 }) {
        for (const int beat : { 5, 7 }) { // the last one has a ledger line
            change([&]() { m_score->changeAccidental(chordAt(beat)->upNote(), type); });
            const Note* note = chordAt(beat)->upNote();
            RectF all = boundsOf(chordAt(beat));
            if (note->accidental()) {
                all.unite(boundsOf(static_cast<const EngravingItem*>(note->accidental())));
            }
            for (const LedgerLine* line : note->chord()->ledgerLines()) {
                all.unite(boundsOf(static_cast<const EngravingItem*>(line)));
            }
            EXPECT_GE(all.left() - boxOf(shape).left(), padding - 0.01) << beat << " " << int(type);
            EXPECT_GE(boxOf(shape).right() - all.right(), padding - 0.01) << beat << " " << int(type);
        }
        const bool hasAccidental = type != AccidentalType::NONE;
        const double first = hasAccidental ? boundsOf(static_cast<const EngravingItem*>(chordAt(5)->upNote()->accidental())).left()
                             : boundsOf(chordAt(5)).left();
        EXPECT_NEAR(boxOf(shape).left(), first - padding, 0.5 * m_spatium) << int(type); // and is not further away
        EXPECT_LT(boundsOf(chordAt(4)).right(), boxOf(shape).left());
    }
}

TEST_F(Engraving_MusicShapeTests, boxTakesAllOfAnEmptyMeasure)
{
    for (const staff_idx_t staff : { staff_idx_t(0), staff_idx_t(1) }) {
        for (const int measure : { 1, 2 }) {
            m_score->select(m_score->tick2measure(Fraction(measure, 1)), SelectType::SINGLE, staff);
            m_score->cmdDeleteSelection();
        }
    }
    for (const auto& [from, to] : std::vector<std::pair<int, int> > { { 1, 2 }, { 1, 3 }, { 2, 3 } }) {
        const MusicShape* shape = addShape(SymbolShapeStyle(), 4 * from, 4 * to);
        const Measure* first = m_score->tick2measure(Fraction(from, 1));
        const Measure* last = m_score->tick2measure(Fraction(to - 1, 1));
        const double start = boxOf(shape).left() - first->pagePos().x();
        const double end = last->pagePos().x() + last->width() - boxOf(shape).right();
        EXPECT_GT(start, 0.0) << from << " " << to;
        EXPECT_LT(start, 2.0 * m_spatium) << from << " " << to;
        EXPECT_NEAR(start, end, 0.25 * m_spatium) << from << " " << to;
        m_score->undoRedo(true, nullptr);
    }
}

TEST_F(Engraving_MusicShapeTests, boxStaysAtHiddenRests)
{
    const MusicShape* shape = addShape(SymbolShapeStyle(), 5, 7);
    auto beats = [&]() { return RectF(PointF(segmentAt(5)->pagePos().x(), 0.0), PointF(segmentAt(7)->pagePos().x(), 1.0)); };
    m_score->select(segmentAt(5)->element(0));
    m_score->select(segmentAt(6)->element(0), SelectType::ADD);
    m_score->cmdDeleteSelection();
    change([&]() {
        for (const Segment* segment : { segmentAt(5), segmentAt(6) }) {
            ASSERT_TRUE(segment->element(0)->isRest());
            segment->element(0)->undoChangeProperty(Pid::VISIBLE, false);
        }
    });
    EXPECT_NEAR(boxOf(shape).left(), beats().left(), 1.5 * m_spatium);
    EXPECT_LT(boxOf(shape).right(), beats().right());
    EXPECT_GT(boxOf(shape).right(), segmentAt(6)->pagePos().x());
}

TEST_F(Engraving_MusicShapeTests, boxMakesRoomForItsEdges)
{
    using rendering::score::HorizontalSpacing;
    auto minDistances = [this]() {
        std::vector<double> distances;
        for (int beat = 0; beat < 11; ++beat) {
            distances.push_back(HorizontalSpacing::minHorizontalDistance(segmentAt(beat), segmentAt(beat)->nextActive(), 1.0));
        }
        return distances;
    };
    const std::vector<double> before = minDistances();
    addShape(SymbolShapeStyle(), 5, 7);
    addShape(SymbolShapeStyle(), 7, 10);
    const std::vector<double> after = minDistances();
    const double edge = (0.75 + 0.065) * m_spatium;
    for (int beat = 0; beat < 11; ++beat) {
        // One edge before the first box, one of each box between them, one after the last of the second one
        const double wanted = beat == 4 ? edge : beat == 6 ? 2.0 * edge : beat == 9 ? edge : 0.0;
        EXPECT_NEAR(after[beat] - before[beat], wanted, 1e-6) << beat;
    }
}

TEST_F(Engraving_MusicShapeTests, boxGrowsWithWhatItHolds)
{
    const MusicShape* shape = addShape(SymbolShapeStyle(), 0, 4);
    auto bottom = [&]() { return toMusicShapeSegment(shape->spannerSegments().front())->geometry().box.bottom(); };
    const double before = bottom();

    Dynamic* dynamic = Factory::createDynamic(segmentAt(1));
    dynamic->setDynamicType(DynamicType::FF);
    dynamic->setTrack(0);
    dynamic->setParent(segmentAt(1));
    change([&]() { m_score->undoAddElement(dynamic); });
    EXPECT_GT(bottom(), before + 0.2 * m_spatium);
    EXPECT_TRUE(boxOf(shape).contains(boundsOf(static_cast<const EngravingItem*>(dynamic))));

    // Text comes to stand outside of it
    StaffText* text = Factory::createStaffText(segmentAt(1));
    text->setPlainText(u"repeat ad lib.");
    text->setTrack(0);
    text->setParent(segmentAt(1));
    change([&]() { m_score->undoAddElement(text); });
    EXPECT_LE(boundsOf(static_cast<const EngravingItem*>(text)).bottom(), boxOf(shape).top());
}

TEST_F(Engraving_MusicShapeTests, boxStaysAtItsBeats)
{
    const MusicShape* shape = addShape(SymbolShapeStyle(), 5, 12);
    auto expectAround = [&](int first, int last) {
        const RectF box = boxOf(shape);
        const double edge = (0.75 + 0.065) * m_spatium;
        EXPECT_NEAR(box.left(), boundsOf(chordAt(first)).left() - edge, 0.6 * m_spatium); // ledger lines count too
        EXPECT_NEAR(box.right(), boundsOf(chordAt(last)).right() + edge, 0.6 * m_spatium);
    };
    expectAround(5, 11);
    change([&]() { m_score->firstMeasure()->nextMeasure()->undoChangeProperty(Pid::USER_STRETCH, 1.6); });
    expectAround(5, 11);
    change([&]() { m_score->firstMeasure()->nextMeasure()->undoChangeProperty(Pid::USER_STRETCH, 1.0); });
    change([&]() { m_score->insertMeasure(m_score->firstMeasure()); });
    EXPECT_EQ(shape->tick(), Fraction(9, 4));
    m_score->undoRedo(true, nullptr);
    EXPECT_EQ(shape->tick(), Fraction(5, 4));
    expectAround(5, 11);
}

TEST_F(Engraving_MusicShapeTests, boxIsOpenWhereItGoesOn)
{
    const MusicShape* shape = addShape(SymbolShapeStyle(), 13, 19);
    ASSERT_EQ(shape->spannerSegments().size(), size_t(2));
    const SymbolShapeGeometry& first = toMusicShapeSegment(shape->spannerSegments()[0])->geometry();
    const SymbolShapeGeometry& second = toMusicShapeSegment(shape->spannerSegments()[1])->geometry();
    EXPECT_TRUE(first.hasBox && first.hasLeft && !first.hasRight);
    EXPECT_TRUE(second.hasBox && !second.hasLeft && second.hasRight);
    EXPECT_TRUE(boxOf(shape, 0).contains(boundsOf(chordAt(13))) && boxOf(shape, 0).contains(boundsOf(chordAt(15))));
    EXPECT_TRUE(boxOf(shape, 1).contains(boundsOf(chordAt(16))) && boxOf(shape, 1).contains(boundsOf(chordAt(18))));
    EXPECT_FALSE(boxOf(shape, 1).intersects(boundsOf(chordAt(19))));

    change([&]() { m_score->tick2measure(Fraction(4, 1))->undoSetBreak(true, LayoutBreakType::LINE); });
    EXPECT_EQ(shape->spannerSegments().size(), size_t(2)); // it ends within that measure
    change([&]() { m_score->tick2measure(Fraction(3, 1))->undoSetBreak(false, LayoutBreakType::LINE); });
    change([&]() { m_score->undoRedo(true, nullptr); });
}

TEST_F(Engraving_MusicShapeTests, continuationTellsHowLongToRepeat)
{
    // Three beats in the box, then a line through the next system
    const MusicShape* shape = addShape(SymbolShapeStyle(), 9, 24, 3);
    ASSERT_EQ(shape->spannerSegments().size(), size_t(2));
    EXPECT_EQ(shape->boxEnd(), Fraction(12, 4));
    EXPECT_TRUE(shape->hasContinuation());

    const SymbolShapeGeometry& first = toMusicShapeSegment(shape->spannerSegments()[0])->geometry();
    const SymbolShapeGeometry& second = toMusicShapeSegment(shape->spannerSegments()[1])->geometry();
    EXPECT_TRUE(first.hasBox && first.hasRight && first.hasContinuation);
    EXPECT_NEAR(first.continuation.start.x(), first.box.right(), 1e-6); // they are one object
    EXPECT_FALSE(first.continuation.hasEndCap);
    EXPECT_TRUE(!second.hasBox && second.hasContinuation && second.continuation.hasEndCap);
    EXPECT_GT(second.continuation.length(), 4.0 * m_spatium);
    // It ends before the first note after it
    const MusicShapeSegment* last = toMusicShapeSegment(shape->spannerSegments()[1]);
    EXPECT_LT(last->pagePos().x() + second.continuation.end.x(), boundsOf(chordAt(24)).left());
}

TEST_F(Engraving_MusicShapeTests, boxDrawsItsOwnLine)
{
    MusicShape* shape = addShape(SymbolShapeStyle(), 4, 8, 2);
    const SymbolDefinitionPtr plain = shape->definition();
    EXPECT_EQ(shape->continuationLine(), SymbolDrawing::plainContinuation());
    auto look = [&](const std::function<void(SymbolDefinition&)>& func) {
        SymbolDefinition definition = *plain;
        func(definition);
        change([&]() {
            m_score->undo(new ChangeSymbolDefinition(m_score.get(), definition.id, std::make_shared<const SymbolDefinition>(definition)));
        });
    };
    auto heightOfTheLine = [&]() {
        double height = 0.0;
        const Shape outline = shape->frontSegment()->shape();
        for (const ShapeElement& element : outline.elements()) {
            if (element.left() > boxOf(shape).center().x() - shape->frontSegment()->pagePos().x()
                && element.right() > boxOf(shape).right() - shape->frontSegment()->pagePos().x() + m_spatium) {
                height = std::max(height, element.height());
            }
        }
        return height / m_spatium;
    };
    const double arrow = heightOfTheLine();
    look([](SymbolDefinition& definition) {
        definition.shape.hasOwnLine = true;
        definition.body.type = SymbolLineBody::Type::Double;
        definition.body.gap = 4.0;
    });
    EXPECT_EQ(shape->continuationLine(), shape->definition());
    EXPECT_GT(heightOfTheLine(), arrow + 1.0);

    // Saved, reopened and undone
    const std::unique_ptr<MasterScore> reopened = saveAndReopen(m_score.get(), u"music-shapes-own-line.mscz");
    ASSERT_EQ(shapesOf(reopened.get()).size(), 1u);
    EXPECT_EQ(shapesOf(reopened.get()).front()->continuationLine()->body.gap, 4.0);
    m_score->undoRedo(true, nullptr);
    EXPECT_NEAR(heightOfTheLine(), arrow, 1e-6);

    // As it was saved before: it names a line
    SymbolDefinition line;
    line.id = u"line";
    line.kind = SymbolKind::Line;
    line.body.type = SymbolLineBody::Type::Double;
    line.body.gap = 3.0;
    m_score->symbolLibrary()->setDefinition(std::make_shared<const SymbolDefinition>(line));
    look([](SymbolDefinition& definition) { definition.shape.continuationLine = u"line"; });
    EXPECT_EQ(shape->continuationLine()->id, String(u"line"));
    look([](SymbolDefinition& definition) { definition.shape.continuationLine = u"gone"; });
    EXPECT_EQ(shape->continuationLine(), SymbolDrawing::plainContinuation());
}

TEST_F(Engraving_MusicShapeTests, continuationCanBeCountedInMeasures)
{
    MusicShape* shape = addShape(SymbolShapeStyle(), 1, 3); // within the first measure
    EXPECT_EQ(shape->continuationMeasures(), 0);
    for (const auto& [measures, end] : std::vector<std::pair<int, int> > { { 1, 4 }, { 3, 12 }, { 2, 8 }, { 0, 3 }, { 8, 32 } }) {
        change([&, count = measures]() { shape->undoSetContinuationMeasures(count); });
        EXPECT_EQ(shape->tick2(), Fraction(end, 4));
        EXPECT_EQ(shape->boxEnd(), Fraction(3, 4)); // the frame stays
        EXPECT_EQ(shape->hasContinuation(), measures > 0);
        EXPECT_EQ(shape->continuationMeasures(), measures);
    }
    m_score->undoRedo(true, nullptr);
    EXPECT_EQ(shape->continuationMeasures(), 0);
    EXPECT_EQ(shape->tick2(), Fraction(3, 4));
}

TEST_F(Engraving_MusicShapeTests, boxOverTwoStavesReachesDown)
{
    const MusicShape* shape = addShape(SymbolShapeStyle(), 1, 4, 0, VOICES);
    EXPECT_EQ(shape->staffIdx2(), staff_idx_t(1));
    for (const track_idx_t track : { track_idx_t(0), track_idx_t(VOICES) }) {
        for (int beat = 1; beat < 4; ++beat) {
            EXPECT_TRUE(boxOf(shape).contains(boundsOf(chordAt(beat, track)))) << track << " " << beat;
        }
    }
    const RectF before = boxOf(shape);
    m_score->setLayoutAll();
    m_score->doLayout();
    EXPECT_NEAR(boxOf(shape).bottom(), before.bottom(), 0.01); // no matter how often
}

TEST_F(Engraving_MusicShapeTests, fixedHeightDoesNotFollowTheNotes)
{
    MusicShape* shape = addShape(SymbolShapeStyle(), 3, 6); // over high notes
    change([&]() {
        shape->undoChangeProperty(Pid::SHAPE_AUTO_HEIGHT, false);
        shape->undoChangeProperty(Pid::SHAPE_TOP, Spatium(-1.0));
        shape->undoChangeProperty(Pid::SHAPE_BOTTOM, Spatium(5.0));
    });
    const double staffTop = m_score->systems().front()->staffYpage(0);
    EXPECT_NEAR(boxOf(shape).top(), staffTop - m_spatium, 0.01);
    EXPECT_NEAR(boxOf(shape).bottom(), staffTop + 5.0 * m_spatium, 0.01);
}

//---------------------------------------------------------
//   Dragging
//---------------------------------------------------------

static PointF gripOf(const MusicShape* shape, MusicShapeSegment::BoxGrip grip, bool isLast = false)
{
    const SpannerSegment* segment = isLast ? shape->backSegment() : shape->frontSegment();
    return segment->gripsPositions().at(size_t(grip)) - segment->pagePos() + segment->canvasPos();
}

TEST_F(Engraving_MusicShapeTests, edgesStayUnderTheMouse)
{
    using Grip = MusicShapeSegment::BoxGrip;
    for (const double mag : { 1.0, 0.6 }) {
        change([&]() { m_score->staff(0)->undoChangeProperty(Pid::MAG, mag); });
        for (const int boxBeats : { 0, 3 }) {
            MusicShape* shape = addShape(SymbolShapeStyle(), 4, boxBeats > 0 ? 9 : 7, boxBeats);
            const std::string before = xmlOf(m_score.get());
            std::vector<Grip> grips { Grip::Start, Grip::End };
            if (boxBeats > 0) {
                grips.push_back(Grip::BoxEnd);
            }
            for (const Grip grip : grips) {
                ASSERT_EQ(shape->frontSegment()->gripsCount(), boxBeats > 0 ? 5 : 4);
                const double most = grip == Grip::BoxEnd ? 6.0 : 14.0; // not over the next edge
                const double sign = grip == Grip::Start ? -1.0 : 1.0;
                for (const double sp : { 0.05, 0.3, 1.0, 2.7, 6.0, 11.3, 14.0, -0.3, -1.0, -4.4, -7.0 }) {
                    if (sp > most) {
                        continue;
                    }
                    const PointF from = gripOf(shape, grip);
                    Mouse().drag(shape->frontSegment(), int(grip), PointF(sign * sp * m_spatium, 0.0));
                    EXPECT_NEAR(gripOf(shape, grip).x() - from.x(), sign * sp * m_spatium, 0.01 * m_spatium)
                        << int(grip) << " " << sp << " " << boxBeats << " " << mag;
                    // And stays there
                    m_score->setLayoutAll();
                    m_score->doLayout();
                    EXPECT_NEAR(gripOf(shape, grip).x() - from.x(), sign * sp * m_spatium, 0.01 * m_spatium);
                    EXPECT_EQ(shape->hasContinuation(), boxBeats > 0);

                    m_score->undoRedo(true, nullptr); // one step
                    EXPECT_EQ(xmlOf(m_score.get()), before);
                }
            }
            m_score->undoRedo(true, nullptr);
        }
    }
}

TEST_F(Engraving_MusicShapeTests, notesBelongToTheBoxOnceItsEdgePassesThem)
{
    using Grip = MusicShapeSegment::BoxGrip;
    MusicShape* shape = addShape(SymbolShapeStyle(), 4, 7);
    auto dragTo = [&](Grip grip, double x) {
        Mouse().drag(shape->frontSegment(), int(grip), PointF(x - gripOf(shape, grip).x(), 0.0));
    };
    auto middle = [&](int beat) {
        const Note* note = chordAt(beat)->upNote();
        return note->canvasPos().x() + 0.5 * m_score->noteHeadWidth();
    };
    for (const auto& [sp, end] : std::vector<std::pair<double, int> > { { -0.2, 8 }, { 0.2, 9 } }) {
        dragTo(Grip::End, middle(8) + sp * m_spatium);
        EXPECT_EQ(shape->tick2(), Fraction(end, 4)) << sp;
    }
    for (const auto& [sp, start] : std::vector<std::pair<double, int> > { { 0.2, 3 }, { -0.2, 2 } }) {
        dragTo(Grip::Start, middle(2) + sp * m_spatium);
        EXPECT_EQ(shape->tick(), Fraction(start, 4)) << sp;
    }
    // One note stays in it, and it does not turn inside out
    dragTo(Grip::Start, middle(8) + 20.0 * m_spatium);
    EXPECT_EQ(shape->tick(), Fraction(8, 4));
    EXPECT_EQ(shape->tick2(), Fraction(9, 4));
    EXPECT_GE(boxOf(shape).width(), 0.99 * m_spatium);
}

TEST_F(Engraving_MusicShapeTests, movedEdgesFollowTheMusic)
{
    using Grip = MusicShapeSegment::BoxGrip;
    MusicShape* shape = addShape(SymbolShapeStyle(), 5, 11, 2);
    Mouse().drag(shape->frontSegment(), int(Grip::Start), PointF(-1.5 * m_spatium, 0.0));
    Mouse().drag(shape->frontSegment(), int(Grip::BoxEnd), PointF(1.2 * m_spatium, 0.0));
    Mouse().drag(shape->frontSegment(), int(Grip::End), PointF(-1.7 * m_spatium, 0.0));
    const Fraction start = shape->tick();
    const Fraction boxEnd = shape->boxEnd();
    const Fraction end = shape->tick2();
    auto distances = [&]() {
        const SymbolShapeGeometry& geometry = toMusicShapeSegment(shape->frontSegment())->geometry();
        const double x = shape->frontSegment()->pagePos().x();
        return std::array<double, 3> { x + geometry.box.left() - segmentAt(5)->pagePos().x(),
                                       x + geometry.box.right() - segmentAt(6)->pagePos().x(),
                                       x + geometry.continuation.end.x() - m_score->tick2segment(end)->pagePos().x() };
    };
    const std::array<double, 3> before = distances();
    change([&]() { m_score->tick2measure(Fraction(1, 1))->undoChangeProperty(Pid::USER_STRETCH, 2.0); });
    for (size_t i = 0; i < before.size(); ++i) {
        EXPECT_NEAR(distances()[i], before[i], 0.02 * m_spatium) << i;
    }
    change([&]() { m_score->insertMeasure(m_score->firstMeasure()); });
    EXPECT_EQ(shape->tick(), start + Fraction(1, 1));
    EXPECT_EQ(shape->boxEnd(), boxEnd + Fraction(1, 1));
    EXPECT_NEAR(shape->left().val(), -1.5, 0.01);
}

TEST_F(Engraving_MusicShapeTests, arrowCanBeMoved)
{
    using Grip = MusicShapeSegment::BoxGrip;
    MusicShape* shape = addShape(SymbolShapeStyle(), 4, 9, 2);
    auto geometry = [&]() -> const SymbolShapeGeometry& { return toMusicShapeSegment(shape->frontSegment())->geometry(); };
    const RectF box = geometry().box;
    const PointF end = geometry().continuation.end;

    // To the side, by a hand that is not quite steady
    Mouse().drag(shape->frontSegment(), int(Grip::End), PointF(4.4, 0.6) * m_spatium);
    EXPECT_NEAR(geometry().continuation.end.x() - end.x(), 4.4 * m_spatium, 0.01 * m_spatium);
    EXPECT_NEAR(geometry().continuation.end.y(), end.y(), 1e-6);
    // Up: the whole line, which stays level and at the box
    Mouse().drag(shape->frontSegment(), int(Grip::End), PointF(0.0, -3.3) * m_spatium);
    EXPECT_NEAR(geometry().continuation.end.x() - end.x(), 4.4 * m_spatium, 0.01 * m_spatium);
    EXPECT_NEAR(geometry().continuation.end.y() - end.y(), -3.3 * m_spatium, 0.01 * m_spatium);
    EXPECT_NEAR(geometry().continuation.start.y(), geometry().continuation.end.y(), 1e-6);
    EXPECT_NEAR(geometry().continuation.start.x(), geometry().box.right(), 1e-6);
    // By the line itself
    const PointF onLine = shape->frontSegment()->canvasPos() + (geometry().continuation.start + geometry().continuation.end) * 0.5;
    Mouse().dragItem(shape->frontSegment(), onLine, PointF(-2.0, 4.0) * m_spatium);
    EXPECT_NEAR(geometry().continuation.end.x() - end.x(), 2.4 * m_spatium, 0.01 * m_spatium);
    EXPECT_NEAR(geometry().continuation.end.y() - end.y(), 0.7 * m_spatium, 0.01 * m_spatium);
    EXPECT_NEAR(geometry().box.left(), box.left(), 0.01 * m_spatium);
    EXPECT_NEAR(geometry().box.right(), box.right(), 0.01 * m_spatium);
    // Not away with it: it is as short as it gets
    Mouse().drag(shape->frontSegment(), int(Grip::End), PointF(-60.0, 0.0) * m_spatium);
    EXPECT_TRUE(shape->hasContinuation());
    EXPECT_EQ(shape->boxEnd(), Fraction(6, 4));
    EXPECT_NEAR(geometry().continuation.length(), 0.0, 0.01 * m_spatium);

    for (int i = 0; i < 4; ++i) {
        m_score->undoRedo(true, nullptr);
    }
    EXPECT_NEAR(geometry().continuation.end.x(), end.x(), 0.01 * m_spatium);
    EXPECT_NEAR(geometry().continuation.end.y(), end.y(), 1e-6);
}

TEST_F(Engraving_MusicShapeTests, heightCanBeDragged)
{
    using Grip = MusicShapeSegment::BoxGrip;
    MusicShape* shape = addShape(SymbolShapeStyle(), 1, 6);
    const RectF before = boxOf(shape);
    Mouse().drag(shape->frontSegment(), int(Grip::Bottom), PointF(3.0, 2.0) * m_spatium);
    Mouse().drag(shape->frontSegment(), int(Grip::Top), PointF(3.0, -1.5) * m_spatium);
    EXPECT_NEAR(boxOf(shape).bottom(), before.bottom() + 2.0 * m_spatium, 0.01 * m_spatium);
    EXPECT_NEAR(boxOf(shape).top(), before.top() - 1.5 * m_spatium, 0.01 * m_spatium);
    EXPECT_NEAR(boxOf(shape).left(), before.left(), 0.01 * m_spatium);
    Mouse().drag(shape->frontSegment(), int(Grip::Top), PointF(0.0, 60.0) * m_spatium);
    EXPECT_NEAR(boxOf(shape).height(), MusicShape::MIN_BOX_SIZE * m_spatium, 0.01 * m_spatium);
    m_score->undoRedo(true, nullptr);
    m_score->undoRedo(true, nullptr);
    m_score->undoRedo(true, nullptr);
    EXPECT_NEAR(shape->bottom().val(), 0.0, 1e-9);
    EXPECT_NEAR(boxOf(shape).top(), before.top(), 0.01 * m_spatium);
}

TEST_F(Engraving_MusicShapeTests, edgesReachOtherSystems)
{
    using Grip = MusicShapeSegment::BoxGrip;
    const double systems = segmentAt(16)->system()->pagePos().y() - segmentAt(0)->system()->pagePos().y();
    auto xOf = [&](int beat) { return chordAt(beat)->upNote()->canvasPos().x() - 0.5 * m_spatium; };
    for (const int boxBeats : { 0, 2 }) {
        MusicShape* shape = addShape(SymbolShapeStyle(), 5, 9, boxBeats);
        const std::string before = xmlOf(m_score.get());

        // Down into the next one, and the handle goes with the mouse
        Mouse mouse;
        const PointF from = gripOf(shape, Grip::End);
        mouse.drag(shape->frontSegment(), int(Grip::End), PointF(xOf(19) - from.x(), systems));
        ASSERT_EQ(shape->spannerSegments().size(), size_t(2)) << boxBeats;
        EXPECT_EQ(mouse.item(), shape->backSegment());
        EXPECT_EQ(shape->tick2(), Fraction(19, 4));
        EXPECT_NEAR(gripOf(shape, Grip::End, true).x(), xOf(19), 0.01 * m_spatium);
        if (boxBeats > 0) {
            EXPECT_EQ(shape->boxEnd(), Fraction(7, 4));
            EXPECT_NEAR(shape->lineY().val(), 0.0, 0.05); // at the same height in its own system
        }

        // And back
        mouse.drag(shape->backSegment(), int(Grip::End), PointF(xOf(11) - xOf(19), -systems));
        ASSERT_EQ(shape->spannerSegments().size(), size_t(1));
        EXPECT_EQ(mouse.item(), shape->frontSegment());
        EXPECT_EQ(shape->tick2(), Fraction(11, 4));
        EXPECT_NEAR(gripOf(shape, Grip::End).x(), xOf(11), 0.01 * m_spatium);

        m_score->undoRedo(true, nullptr);
        m_score->undoRedo(true, nullptr);
        EXPECT_EQ(xmlOf(m_score.get()), before);

        // An undo leaves nothing behind
        EXPECT_EQ(shape->spannerSegments().size(), size_t(1));
        const PointF there = gripOf(shape, Grip::Start);
        mouse.dragItem(shape->frontSegment(), PointF(), PointF(2.0 * m_spatium, 0.0));
        EXPECT_NEAR(gripOf(shape, Grip::Start).x() - there.x(), 2.0 * m_spatium, 0.01 * m_spatium);
        m_score->undoRedo(true, nullptr);
        m_score->undoRedo(true, nullptr);
    }
}

TEST_F(Engraving_MusicShapeTests, movedBoxBelongsToTheNotesThere)
{
    MusicShape* shape = addShape(SymbolShapeStyle(), 4, 9, 2);
    const std::string xml = xmlOf(m_score.get());
    const RectF box = boxOf(shape);
    auto end = [&]() {
        return shape->frontSegment()->pagePos().x() + toMusicShapeSegment(shape->frontSegment())->geometry().continuation.end.x();
    };
    const double arrow = end();
    const double dx = chordAt(8)->upNote()->pagePos().x() - chordAt(4)->upNote()->pagePos().x();

    Mouse().dragItem(shape->frontSegment(), shape->frontSegment()->canvasPos() + PointF(box.left(), box.center().y()),
                     PointF(dx, 0.4 * m_spatium));
    EXPECT_EQ(shape->tick(), Fraction(8, 4));
    EXPECT_EQ(shape->boxEnd(), Fraction(10, 4));
    EXPECT_NEAR(boxOf(shape).left() - box.left(), dx, 0.01 * m_spatium);
    EXPECT_NEAR(boxOf(shape).width(), box.width(), 0.01 * m_spatium);
    EXPECT_NEAR(end() - arrow, dx, 0.01 * m_spatium);
    EXPECT_TRUE(shape->frontSegment()->offset().isNull());
    EXPECT_NEAR(shape->top().val(), 0.0, 1e-9); // it is around these notes
    EXPECT_TRUE(boxOf(shape).contains(boundsOf(chordAt(8))));

    // Down, on purpose
    const RectF there = boxOf(shape);
    Mouse().dragItem(shape->frontSegment(), PointF(), PointF(0.0, 2.5 * m_spatium));
    EXPECT_NEAR(boxOf(shape).top() - there.top(), 2.5 * m_spatium, 0.01 * m_spatium);
    EXPECT_NEAR(boxOf(shape).bottom() - there.bottom(), 2.5 * m_spatium, 0.01 * m_spatium);
    EXPECT_NEAR(boxOf(shape).left(), there.left(), 0.01 * m_spatium);

    m_score->undoRedo(true, nullptr);
    m_score->undoRedo(true, nullptr);
    EXPECT_EQ(xmlOf(m_score.get()), xml);
}

TEST_F(Engraving_MusicShapeTests, boxMovesToAnotherStaffAndSystem)
{
    TestUtils::createParts(m_score.get(), 2);
    m_score->setLayoutAll();
    m_score->doLayout();
    // Where the staves are while nothing has to make room for the box
    const std::array<std::array<double, 2>, 2> staves {
        std::array<double, 2> { segmentAt(0)->system()->staffYpage(0), segmentAt(0)->system()->staffYpage(1) },
        std::array<double, 2> { segmentAt(16)->system()->staffYpage(0), segmentAt(16)->system()->staffYpage(1) }
    };
    MusicShape* shape = addShape(SymbolShapeStyle(), 4, 7);
    auto countIn = [&](size_t part) { return shapesOf(m_score->excerpts().at(part)->excerptScore()).size(); };
    ASSERT_EQ(countIn(0), 1u);
    ASSERT_EQ(countIn(1), 0u);

    const double y = segmentAt(0)->system()->staffYpage(0);
    const double x = chordAt(20)->upNote()->canvasPos().x() - chordAt(4)->upNote()->canvasPos().x();
    struct Case {
        PointF delta;
        staff_idx_t staff;
        int tick;
    };
    const std::vector<Case> cases {
        { PointF(0.0, staves[0][1] - y + 1.4 * m_spatium), 1, 4 },
        { PointF(x, staves[1][0] - y - 1.4 * m_spatium), 0, 20 },
        { PointF(x, staves[1][1] - y + 1.4 * m_spatium), 1, 20 },
    };
    for (const Case& test : cases) {
        const RectF box = boxOf(shape);
        Mouse mouse;
        mouse.dragItem(shape->frontSegment(), PointF(), test.delta);
        const std::vector<MusicShape*> shapes = shapesOf(m_score.get());
        ASSERT_EQ(shapes.size(), 1u);
        const MusicShape* moved = shapes.front();
        EXPECT_EQ(moved->staffIdx(), test.staff);
        EXPECT_EQ(moved->staffIdx2(), test.staff);
        EXPECT_EQ(moved->tick(), Fraction(test.tick, 4));
        EXPECT_NEAR(boxOf(moved).left() - box.left(), test.delta.x(), 0.01 * m_spatium);
        EXPECT_NEAR(moved->top().val(), 0.0, 1e-9);
        EXPECT_TRUE(boxOf(moved).contains(boundsOf(chordAt(test.tick, staff2track(test.staff)))));
        EXPECT_EQ(countIn(0), test.staff == 0 ? 1u : 0u);
        EXPECT_EQ(countIn(1), test.staff == 1 ? 1u : 0u);
        ASSERT_EQ(m_score->selection().elements().size(), test.staff == 0 ? 0u : 1u); // another box is there
        if (test.staff == 1) {
            EXPECT_EQ(m_score->selection().element(), moved->frontSegment());
            EXPECT_EQ(mouse.item(), moved->frontSegment());
        }
        m_score->undoRedo(true, nullptr);
        m_score->deselectAll();
        ASSERT_EQ(shapesOf(m_score.get()), std::vector<MusicShape*> { shape });
        EXPECT_EQ(shape->tick(), Fraction(1, 1));
        EXPECT_EQ(shape->staffIdx(), 0u);
        EXPECT_NEAR(boxOf(shape).left(), box.left(), 0.01 * m_spatium);
        EXPECT_EQ(countIn(0), 1u);
        EXPECT_EQ(countIn(1), 0u);
    }

    // Over both staves there is no other place for it in a system
    MusicShape* tall = addShape(SymbolShapeStyle(), 8, 10, 0, VOICES);
    Mouse().dragItem(tall->frontSegment(), PointF(), PointF(0.0, 9.0 * m_spatium));
    EXPECT_EQ(tall->staffIdx(), 0u);
    EXPECT_EQ(tall->staffIdx2(), 1u);
}

TEST_F(Engraving_MusicShapeTests, boxWithHiddenStavesStaysOnItsStaves)
{
    MusicShape* shape = addShape(SymbolShapeStyle(), 0, 4, 0, VOICES);
    for (const size_t hidden : { 0, 1 }) {
        m_score->parts().at(hidden)->setShow(false);
        m_score->setLayoutAll();
        m_score->doLayout();
        const RectF box = boxOf(shape);
        Mouse().dragItem(shape->frontSegment(), PointF(), PointF(6.0, 0.0) * m_spatium);
        EXPECT_EQ(shapesOf(m_score.get()).front(), shape);
        EXPECT_EQ(shape->staffIdx(), 0u) << hidden;
        EXPECT_EQ(shape->staffIdx2(), 1u) << hidden;
        EXPECT_NEAR(boxOf(shape).left() - box.left(), 6.0 * m_spatium, 0.01 * m_spatium);
        EXPECT_NEAR(boxOf(shape).height(), box.height(), 6.0 * m_spatium);
        m_score->undoRedo(true, nullptr);
        m_score->parts().at(hidden)->setShow(true);
    }
}

TEST_F(Engraving_MusicShapeTests, boxOverTwoSystemsMovesWithBothEnds)
{
    MusicShape* shape = addShape(SymbolShapeStyle(), 12, 19);
    ASSERT_EQ(shape->spannerSegments().size(), size_t(2));
    const double left = boxOf(shape, 0).left();
    const double right = boxOf(shape, 1).right();
    Mouse().dragItem(shape->backSegment(), PointF(), PointF(-5.0 * m_spatium, 0.0));
    EXPECT_NEAR(boxOf(shape, 0).left() - left, -5.0 * m_spatium, 0.01 * m_spatium);
    EXPECT_NEAR(boxOf(shape, 1).right() - right, -5.0 * m_spatium, 0.01 * m_spatium);
    ASSERT_EQ(shape->spannerSegments().size(), size_t(2));
}

TEST_F(Engraving_MusicShapeTests, keysNudgeAndReset)
{
    using Grip = MusicShapeSegment::BoxGrip;
    MusicShape* shape = addShape(SymbolShapeStyle(), 4, 11, 3);
    const std::array<Grip, 3> grips { Grip::Start, Grip::End, Grip::BoxEnd };
    const std::array<Pid, 3> pids { Pid::SHAPE_LEFT, Pid::SHAPE_END, Pid::SHAPE_RIGHT };
    for (size_t i = 0; i < grips.size(); ++i) {
        Mouse().nudge(shape->frontSegment(), int(grips[i]), PointF(0.1 * m_spatium, 0.0));
        Mouse().nudge(shape->frontSegment(), int(grips[i]), PointF(0.1 * m_spatium, 0.0));
        EXPECT_NEAR(shape->getProperty(pids[i]).value<Spatium>().val(), 0.2, 0.001) << i;
    }
    Mouse().nudge(shape->frontSegment(), int(Grip::End), PointF(0.0, 0.1 * m_spatium));
    EXPECT_NEAR(shape->lineY().val(), 0.1, 0.001);

    // Without a handle, all of it
    EXPECT_EQ(shape->frontSegment()->defaultGrip(), mu::engraving::Grip::NO_GRIP);
    const RectF box = boxOf(shape);
    for (const PointF& delta : { PointF(0.1, 0.0), PointF(0.0, -0.1), PointF(0.0, -0.1) }) {
        Mouse().nudge(shape->frontSegment(), int(mu::engraving::Grip::NO_GRIP), delta * m_spatium);
    }
    EXPECT_NEAR(boxOf(shape).left() - box.left(), 0.1 * m_spatium, 0.01 * m_spatium);
    EXPECT_NEAR(boxOf(shape).right() - box.right(), 0.1 * m_spatium, 0.01 * m_spatium);
    EXPECT_NEAR(boxOf(shape).top() - box.top(), -0.2 * m_spatium, 0.01 * m_spatium);
    EXPECT_NEAR(shape->lineY().val(), -0.1, 0.001);
    for (int i = 0; i < 3; ++i) {
        m_score->undoRedo(true, nullptr);
    }

    // From beat to beat, where the edge stands as if it was never moved
    auto press = [&](Grip grip, int key) {
        Mouse mouse;
        EditData data(&mouse);
        data.curGrip = mu::engraving::Grip(int(grip));
        data.key = key;
        data.modifiers = ShiftModifier;
        change([&]() {
            EngravingItem* segment = shape->frontSegment();
            segment->startEdit(data);
            EXPECT_TRUE(segment->edit(data));
        });
    };
    press(Grip::BoxEnd, Key_Right);
    EXPECT_EQ(shape->boxEnd(), Fraction(8, 4));
    EXPECT_NEAR(shape->right().val(), 0.0, 1e-9);
    press(Grip::Start, Key_Left);
    EXPECT_LT(shape->tick(), Fraction(4, 4));
    EXPECT_NEAR(shape->left().val(), 0.0, 1e-9);
    EXPECT_EQ(shape->boxEnd(), Fraction(8, 4));
    press(Grip::End, Key_Left);
    EXPECT_LT(shape->tick2(), Fraction(11, 4));
    EXPECT_NEAR(shape->lineEnd().val(), 0.0, 1e-9);
    EXPECT_NEAR(shape->lineY().val(), 0.1, 0.001);

    // Reset position
    for (const Pid pid : { Pid::SHAPE_LEFT, Pid::SHAPE_RIGHT, Pid::SHAPE_END, Pid::SHAPE_LINE_Y, Pid::SHAPE_TOP, Pid::SHAPE_BOTTOM }) {
        change([&, id = pid]() { shape->undoChangeProperty(id, Spatium(1.5)); });
    }
    const Fraction boxEnd = shape->boxEnd();
    change([&]() { shape->frontSegment()->reset(); });
    for (const Pid pid : { Pid::SHAPE_LEFT, Pid::SHAPE_RIGHT, Pid::SHAPE_END, Pid::SHAPE_LINE_Y, Pid::SHAPE_TOP, Pid::SHAPE_BOTTOM }) {
        EXPECT_NEAR(shape->getProperty(pid).value<Spatium>().val(), 0.0, 1e-9) << int(pid);
    }
    EXPECT_EQ(shape->boxEnd(), boxEnd);
    change([&]() {
        shape->undoChangeProperty(Pid::SHAPE_AUTO_HEIGHT, false);
        shape->undoChangeProperty(Pid::SHAPE_BOTTOM, Spatium(5.0));
    });
    change([&]() { shape->frontSegment()->reset(); });
    EXPECT_NEAR(shape->bottom().val(), 5.0, 1e-9); // this is its height
}

TEST_F(Engraving_MusicShapeTests, boxMovedByItsOffsetIsAvoidedWhereItIs)
{
    // As it was done before
    MusicShape* shape = addShape(SymbolShapeStyle(), 5, 7);
    change([&]() { shape->frontSegment()->undoChangeProperty(Pid::OFFSET, PointF(0.0, -6.0 * m_spatium)); });
    StaffText* text = Factory::createStaffText(segmentAt(5));
    text->setPlainText(u"ad lib.");
    text->setTrack(0);
    text->setParent(segmentAt(5));
    change([&]() { m_score->undoAddElement(text); });
    EXPECT_LE(boundsOf(static_cast<const EngravingItem*>(text)).bottom(), boxOf(shape).top());

    // Its edges are dragged from where they are, and once it is moved the offset is gone
    using Grip = MusicShapeSegment::BoxGrip;
    const PointF grip = gripOf(shape, Grip::End);
    Mouse().drag(shape->frontSegment(), int(Grip::End), PointF(3.0 * m_spatium, 0.0));
    EXPECT_NEAR(gripOf(shape, Grip::End).x() - grip.x(), 3.0 * m_spatium, 0.01 * m_spatium);
    const RectF box = boxOf(shape);
    Mouse().dragItem(shape->frontSegment(), PointF(), PointF(2.0 * m_spatium, 0.0));
    EXPECT_TRUE(shape->frontSegment()->offset().isNull());
    EXPECT_NEAR(boxOf(shape).left() - box.left(), 2.0 * m_spatium, 0.01 * m_spatium);
}

//---------------------------------------------------------
//   Contours
//---------------------------------------------------------

TEST_F(Engraving_MusicShapeTests, curveGoesThroughItsPoints)
{
    const std::vector<PointF> points { PointF(0.0, 0.0), PointF(1.0, 3.0), PointF(2.5, -2.0), PointF(4.0, 1.0) };
    for (const bool isClosed : { false, true }) {
        const std::vector<PointF> curve = SymbolDrawing::contourCurve(points, isClosed, true);
        for (const PointF& point : points) {
            const bool isOnCurve = std::any_of(curve.cbegin(), curve.cend(), [&](const PointF& other) {
                return std::hypot(point.x() - other.x(), point.y() - other.y()) < 1e-9;
            });
            EXPECT_TRUE(isOnCurve);
        }
        EXPECT_EQ(curve.front() == curve.back(), isClosed);
    }
}

TEST_F(Engraving_MusicShapeTests, linesAreCutAtTheEdges)
{
    const std::vector<PointF> zigzag { PointF(0.0, 0.0), PointF(4.0, 4.0), PointF(0.0, 8.0) };
    const auto pieces = SymbolDrawing::cutToRange(zigzag, 1.0, 3.0);
    ASSERT_EQ(pieces.size(), size_t(2));
    EXPECT_NEAR(pieces[0].front().x(), 1.0, 1e-9);
    EXPECT_NEAR(pieces[0].back().x(), 3.0, 1e-9);
    EXPECT_NEAR(pieces[0].back().y(), 3.0, 1e-9);
    EXPECT_NEAR(pieces[1].front().y(), 5.0, 1e-9);
    EXPECT_TRUE(SymbolDrawing::cutToRange(zigzag, 5.0, 9.0).empty());
    EXPECT_EQ(SymbolDrawing::cutToRange(zigzag, -1.0, 9.0).size(), size_t(1));

    const std::vector<PointF> square { PointF(0.0, 0.0), PointF(4.0, 0.0), PointF(4.0, 4.0), PointF(0.0, 4.0) };
    const std::vector<PointF> half = SymbolDrawing::cutAreaToRange(square, 1.0, 3.0);
    ASSERT_EQ(half.size(), size_t(4));
    for (const PointF& point : half) {
        EXPECT_TRUE(RealIsEqual(point.x(), 1.0) || RealIsEqual(point.x(), 3.0));
    }
}

TEST_F(Engraving_MusicShapeTests, contourPointsStandOnTheirBeats)
{
    MusicShape* shape = addShape(contourStyle({ PointF(0.0, 4.0), PointF(1.0, 0.0) }), 0, 14);
    change([&]() { shape->undoChangeProperty(Pid::SHAPE_POINTS, String(u"0 4 5 -2 13 6")); });
    auto expectOnBeats = [&]() {
        const MusicShapeSegment* segment = toMusicShapeSegment(shape->frontSegment());
        const std::vector<PointF>& points = segment->geometry().points;
        ASSERT_EQ(points.size(), size_t(3));
        const double staffTop = m_score->systems().front()->staffYpage(0);
        const std::vector<std::pair<int, double> > wanted { { 0, 4.0 }, { 5, -2.0 }, { 13, 6.0 } };
        for (size_t i = 0; i < wanted.size(); ++i) {
            const Note* note = chordAt(wanted[i].first)->upNote();
            EXPECT_NEAR(segment->pagePos().x() + points[i].x(), note->pagePos().x() + note->headBodyWidth() * 0.5, 0.05 * m_spatium);
            EXPECT_NEAR(segment->pagePos().y() + points[i].y(), staffTop + wanted[i].second * m_spatium, 0.01 * m_spatium);
        }
    };
    expectOnBeats();
    change([&]() { m_score->firstMeasure()->undoChangeProperty(Pid::USER_STRETCH, 1.8); });
    expectOnBeats();
}

TEST_F(Engraving_MusicShapeTests, contourGoesOnInTheNextSystem)
{
    const SymbolShapeStyle style = contourStyle({ PointF(0.0, 0.0), PointF(1.0, 8.0) });
    const MusicShape* shape = addShape(style, 8, 24);
    ASSERT_EQ(shape->spannerSegments().size(), size_t(2));
    const SymbolShapeGeometry& first = toMusicShapeSegment(shape->spannerSegments()[0])->geometry();
    const SymbolShapeGeometry& second = toMusicShapeSegment(shape->spannerSegments()[1])->geometry();
    ASSERT_FALSE(first.strokes.empty() || second.strokes.empty());
    // Half of the way in each of them, and at the same height where it breaks
    EXPECT_NEAR(first.strokes.front().front().y(), 0.0, 1e-6);
    EXPECT_NEAR(first.strokes.front().back().y(), 4.0 * m_spatium, 0.01 * m_spatium);
    EXPECT_NEAR(second.strokes.front().front().y(), 4.0 * m_spatium, 0.01 * m_spatium);
    EXPECT_NEAR(second.strokes.front().back().y(), 8.0 * m_spatium, 0.01 * m_spatium);
}

TEST_F(Engraving_MusicShapeTests, contourPointsCanBeDragged)
{
    MusicShape* shape = addShape(contourStyle({ PointF(0.0, 2.0), PointF(0.5, 0.0), PointF(1.0, 2.0) }), 0, 8);
    EngravingItem* segment = shape->frontSegment();
    ASSERT_EQ(segment->gripsCount(), 3);
    const PointF from = segment->gripsPositions().at(1);
    EditData data;
    data.curGrip = Grip(1);
    m_score->startCmd(TranslatableString::untranslatable("Music shape tests"));
    segment->startEdit(data);
    segment->startEditDrag(data);
    data.evtDelta = PointF(0.0, -3.0 * m_spatium);
    segment->editDrag(data);
    segment->endEditDrag(data);
    m_score->endCmd();
    EXPECT_NEAR(shape->frontSegment()->gripsPositions().at(1).y(), from.y() - 3.0 * m_spatium, 0.01 * m_spatium);
    EXPECT_NEAR(shape->shapeStyle().points[1].y(), 0.0, 1e-9); // only this one
    m_score->undoRedo(true, nullptr);
    EXPECT_NEAR(shape->frontSegment()->gripsPositions().at(1).y(), from.y(), 0.01 * m_spatium);
}

TEST_F(Engraving_MusicShapeTests, contourPointsStayUnderTheMouse)
{
    // Over a barline and notes at uneven distances
    change([&]() { m_score->tick2measure(Fraction(1, 1))->undoChangeProperty(Pid::USER_STRETCH, 2.0); });
    MusicShape* shape = addShape(contourStyle({ PointF(0.0, 2.0), PointF(0.5, 0.0), PointF(1.0, 2.0) }), 1, 9);
    auto grip = [&](size_t index) {
        const SpannerSegment* segment = shape->frontSegment();
        return segment->gripsPositions().at(index) - segment->pagePos() + segment->canvasPos();
    };
    for (const PointF& delta : { PointF(3.0, 1.0), PointF(-4.0, -2.5), PointF(14.0, 0.0), PointF(-0.3, 0.2) }) {
        const PointF from = grip(1);
        Mouse().drag(shape->frontSegment(), 1, delta * m_spatium);
        EXPECT_NEAR(grip(1).x() - from.x(), delta.x() * m_spatium, 0.01 * m_spatium) << delta.x();
        const bool isLevel = std::abs(delta.y()) < 0.1;
        EXPECT_NEAR(grip(1).y() - from.y(), isLevel ? 0.0 : delta.y() * m_spatium, 0.01 * m_spatium) << delta.x();
    }
}

TEST_F(Engraving_MusicShapeTests, filledShapesCanBeClickedOnTheirArea)
{
    SymbolShapeStyle contour = contourStyle({ PointF(0.0, 2.0), PointF(0.5, -4.0), PointF(1.0, 2.0), PointF(0.5, 8.0) });
    contour.closed = true;
    SymbolShapeStyle box;
    for (SymbolShapeStyle style : { contour, box }) {
        for (const double opacity : { 0.0, 0.2 }) {
            style.fillOpacity = opacity;
            const MusicShape* shape = addShape(style, 1, 7);
            const SpannerSegment* segment = shape->frontSegment();
            const RectF bounds = segment->ldata()->bbox();
            const PointF middle = bounds.center() + PointF(0.0, 0.3 * m_spatium) + segment->pagePos();
            const PointF corner = bounds.topLeft() + PointF(0.4, 0.4) * m_spatium + segment->pagePos();
            const bool isBox = style.type == SymbolShapeStyle::Type::Box;
            EXPECT_EQ(segment->hitShapeContains(middle), opacity > 0.0) << isBox;
            EXPECT_EQ(segment->hitShapeContains(corner), isBox && opacity > 0.0) << isBox; // outside of the contour
            m_score->undoRedo(true, nullptr);
        }
    }
}

TEST_F(Engraving_MusicShapeTests, movedContourBelongsToItsNewBeats)
{
    MusicShape* shape = addShape(contourStyle({ PointF(0.0, 4.0), PointF(0.4, -1.0), PointF(1.0, 2.0) }), 1, 5);
    const std::string xml = xmlOf(m_score.get());
    auto points = [&]() {
        std::vector<PointF> result;
        const MusicShapeSegment* segment = toMusicShapeSegment(shape->frontSegment());
        for (const PointF& point : segment->geometry().points) {
            result.push_back(point + segment->pagePos());
        }
        return result;
    };
    const std::vector<PointF> before = points();
    const PointF delta(18.3 * m_spatium, 2.5 * m_spatium);
    Mouse().dragItem(shape->frontSegment(), PointF(), delta);
    EXPECT_GE(shape->tick(), Fraction(3, 4));
    EXPECT_TRUE(shape->frontSegment()->offset().isNull());
    for (size_t i = 0; i < before.size(); ++i) {
        EXPECT_NEAR(points()[i].x() - before[i].x(), delta.x(), 0.01 * m_spatium) << i;
        EXPECT_NEAR(points()[i].y() - before[i].y(), delta.y(), 0.01 * m_spatium) << i;
    }
    m_score->undoRedo(true, nullptr);
    EXPECT_EQ(xmlOf(m_score.get()), xml);

    // Onto the other staff in the next system
    const double x = chordAt(20)->upNote()->canvasPos().x() - chordAt(4)->upNote()->canvasPos().x();
    const double y = segmentAt(16)->system()->staffYpage(1) - segmentAt(0)->system()->staffYpage(0);
    Mouse().dragItem(shape->frontSegment(), PointF(), PointF(x, y));
    ASSERT_EQ(shapesOf(m_score.get()).size(), 1u);
    const MusicShape* moved = shapesOf(m_score.get()).front();
    EXPECT_EQ(moved->staffIdx(), 1u);
    EXPECT_GE(moved->tick(), Fraction(4, 1));
    const MusicShapeSegment* segment = toMusicShapeSegment(moved->frontSegment());
    for (size_t i = 1; i < before.size(); ++i) { // the first one would be before the first beat of the system
        EXPECT_NEAR(segment->pagePos().x() + segment->geometry().points[i].x() - before[i].x(), x, 0.01 * m_spatium) << i;
    }
    m_score->undoRedo(true, nullptr);

    // In two systems all points move by the same time
    MusicShape* across = addShape(contourStyle({ PointF(0.0, 0.0), PointF(1.0, 8.0) }), 12, 20);
    ASSERT_EQ(across->spannerSegments().size(), size_t(2));
    const std::vector<PointF> beats = across->contourPoints();
    Mouse().dragItem(across->frontSegment(), PointF(), PointF(-4.0 * m_spatium, 0.0));
    EXPECT_LT(across->contourPoints()[0].x(), beats[0].x() - 0.2);
    EXPECT_NEAR(across->contourPoints()[0].x() - beats[0].x(), across->contourPoints()[1].x() - beats[1].x(), 1e-3);
}

//---------------------------------------------------------
//   Files, parts, clipboard
//---------------------------------------------------------

static const std::vector<std::pair<Pid, Spatium> > MOVED_EDGES {
    { Pid::SHAPE_LEFT, Spatium(-0.75) }, { Pid::SHAPE_RIGHT, Spatium(1.125) }, { Pid::SHAPE_END, Spatium(-2.5) },
    { Pid::SHAPE_LINE_Y, Spatium(3.0) }
};

TEST_F(Engraving_MusicShapeTests, shapesSurviveSaving)
{
    MusicShape* box = addShape(SymbolShapeStyle(), 1, 22, 3, VOICES);
    MusicShape* contour = addShape(contourStyle({ PointF(0.0, 0.0), PointF(1.0, 4.0) }, true), 3, 9);
    change([&]() {
        box->undoChangeProperty(Pid::SHAPE_TOP, Spatium(-1.5));
        for (const auto& [pid, value] : MOVED_EDGES) {
            box->undoChangeProperty(pid, value);
        }
        contour->undoChangeProperty(Pid::SHAPE_POINTS, String(u"0 1 2.5 -3.25 6 4"));
    });

    const std::unique_ptr<MasterScore> reopened = saveAndReopen(m_score.get(), u"music-shapes.mscz");
    ASSERT_TRUE(reopened);
    const std::vector<MusicShape*> shapes = shapesOf(m_score.get());
    const std::vector<MusicShape*> found = shapesOf(reopened.get());
    ASSERT_EQ(found.size(), shapes.size());
    for (size_t i = 0; i < shapes.size(); ++i) {
        EXPECT_EQ(found[i]->tick(), shapes[i]->tick());
        EXPECT_EQ(found[i]->tick2(), shapes[i]->tick2());
        EXPECT_EQ(found[i]->staffIdx2(), shapes[i]->staffIdx2());
        EXPECT_EQ(found[i]->boxTicks(), shapes[i]->boxTicks());
        EXPECT_EQ(found[i]->top(), shapes[i]->top());
        for (const auto& [pid, value] : MOVED_EDGES) {
            EXPECT_EQ(found[i]->getProperty(pid), shapes[i]->getProperty(pid)) << int(pid);
        }
        EXPECT_EQ(found[i]->contourPoints(), shapes[i]->contourPoints());
        EXPECT_EQ(found[i]->z(), shapes[i]->z());
        ASSERT_EQ(found[i]->spannerSegments().size(), shapes[i]->spannerSegments().size());
        for (size_t j = 0; j < shapes[i]->spannerSegments().size(); ++j) {
            const RectF a = boundsOf(shapes[i]->spannerSegments()[j]);
            const RectF b = boundsOf(found[i]->spannerSegments()[j]);
            EXPECT_NEAR(a.x(), b.x(), 0.02);
            EXPECT_NEAR(a.y(), b.y(), 0.02);
            EXPECT_NEAR(a.right(), b.right(), 0.02);
            EXPECT_NEAR(a.bottom(), b.bottom(), 0.02);
        }
    }
    const std::string once = xmlOf(reopened.get());
    const std::unique_ptr<MasterScore> again = saveAndReopen(reopened.get(), u"music-shapes-again.mscz");
    EXPECT_EQ(xmlOf(again.get()), once);
}

TEST_F(Engraving_MusicShapeTests, partsAndCopiesHaveThem)
{
    MusicShape* box = addShape(SymbolShapeStyle(), 1, 7, 3);
    Score* part = TestUtils::createPart(m_score.get());
    ASSERT_TRUE(part);
    ASSERT_EQ(shapesOf(part).size(), size_t(1));
    change([&]() {
        box->undoChangeProperty(Pid::BOX_TICKS, Fraction(1, 4));
        for (const auto& [pid, value] : MOVED_EDGES) {
            box->undoChangeProperty(pid, value);
        }
    });
    EXPECT_EQ(shapesOf(part).front()->boxTicks(), Fraction(1, 4));
    // The part has an edge of its own once it was moved there
    part->setLayoutAll();
    part->doLayout();
    EXPECT_EQ(shapesOf(part).front()->left(), box->left());
    Mouse().drag(shapesOf(part).front()->frontSegment(), int(MusicShapeSegment::BoxGrip::Start), PointF(-0.5 * m_spatium, 0.0));
    EXPECT_NEAR(shapesOf(part).front()->left().val(), -1.25, 0.001);
    EXPECT_NEAR(box->left().val(), -0.75, 0.001);
    const MusicShape* later = addShape(SymbolShapeStyle(), 9, 11);
    EXPECT_EQ(shapesOf(part).size(), size_t(2));
    EXPECT_TRUE(later->links());

    // Two measures into another score
    m_score->deselectAll();
    m_score->select(m_score->firstMeasure(), SelectType::SINGLE, 0);
    m_score->select(m_score->firstMeasure()->nextMeasure(), SelectType::RANGE, 0);
    const ByteArray data = m_score->selection().mimeData();
    const std::unique_ptr<MasterScore> other(ScoreRW::readScore(SCORE));
    XmlReader reader(data);
    other->startCmd(TranslatableString::untranslatable("Music shape tests"));
    EXPECT_TRUE(rw::RWRegister::reader()->pasteStaff(reader, other->tick2segment(Fraction(4, 1), false, SegmentType::ChordRest), 0,
                                                     Fraction(1, 1)));
    other->endCmd();
    const std::vector<MusicShape*> pasted = shapesOf(other.get());
    ASSERT_EQ(pasted.size(), size_t(1));
    EXPECT_EQ(pasted[0]->tick(), Fraction(17, 4));
    EXPECT_EQ(pasted[0]->tick2(), Fraction(23, 4));
    EXPECT_EQ(pasted[0]->boxTicks(), Fraction(1, 4));
    for (const auto& [pid, value] : MOVED_EDGES) {
        EXPECT_EQ(pasted[0]->getProperty(pid).value<Spatium>(), value) << int(pid);
    }
    EXPECT_FALSE(pasted[0]->definition()->id.empty());
}

TEST_F(Engraving_MusicShapeTests, boxOverStavesIsInEachPart)
{
    // One box before the parts are made, and one after that
    const auto stavesOf = [](const MusicShape* shape) { return std::make_pair(shape->staffIdx(), shape->staffIdx2()); };
    using Staves = std::pair<staff_idx_t, staff_idx_t>;
    addShape(SymbolShapeStyle(), 0, 4, 0, VOICES);
    TestUtils::createParts(m_score.get(), 2);
    addShape(SymbolShapeStyle(), 8, 12, 0, VOICES);

    ASSERT_EQ(m_score->excerpts().size(), 2u);
    for (const Excerpt* excerpt : m_score->excerpts()) {
        const std::vector<MusicShape*> shapes = shapesOf(excerpt->excerptScore());
        ASSERT_EQ(shapes.size(), 2u) << excerpt->name().toStdString();
        for (const MusicShape* shape : shapes) {
            EXPECT_EQ(stavesOf(shape), Staves(0, 0)); // over the staff the part has
            EXPECT_EQ(shape->track2(), 0u);
        }
    }
    for (const MusicShape* shape : shapesOf(m_score.get())) {
        EXPECT_EQ(stavesOf(shape), Staves(0, 1));
    }

    m_score->undoRedo(true, nullptr);
    for (const Excerpt* excerpt : m_score->excerpts()) {
        EXPECT_EQ(shapesOf(excerpt->excerptScore()).size(), 1u);
    }
}

TEST_F(Engraving_MusicShapeTests, boxFollowsItsStaves)
{
    const MusicShape* shape = addShape(SymbolShapeStyle(), 0, 4, 0, VOICES);
    auto expectStaves = [&](staff_idx_t first, staff_idx_t last) {
        EXPECT_EQ(shape->staffIdx(), first);
        EXPECT_EQ(shape->track2(), staff2track(last));
    };
    auto insertStaff = [&](size_t part, staff_idx_t index) {
        change([&]() {
            Staff* staff = Factory::createStaff(m_score->parts().at(part));
            m_score->undoInsertStaff(staff, index);
        });
    };

    insertStaff(0, 1); // between the two
    expectStaves(0, 2);
    insertStaff(1, 1); // below
    expectStaves(0, 2);
    insertStaff(0, 0); // above
    expectStaves(1, 3);
    change([&]() { m_score->undo(new SortStaves(m_score.get(), { 3, 1, 0, 2, 4 })); });
    expectStaves(0, 1);
    m_score->undoRedo(true, nullptr);
    expectStaves(1, 3);
    m_score->undoRedo(true, nullptr);
    m_score->undoRedo(true, nullptr);
    m_score->undoRedo(true, nullptr);
    expectStaves(0, 1);

    for (const staff_idx_t removed : { 0, 1 }) {
        change([&]() { m_score->undoRemoveStaff(m_score->staff(removed)); });
        ASSERT_EQ(shapesOf(m_score.get()).size(), 1u);
        expectStaves(0, 0); // over the one that is left
        m_score->undoRedo(true, nullptr);
        expectStaves(0, 1);
    }
}

TEST_F(Engraving_MusicShapeTests, frameStaysWithItsMusic)
{
    // Beats 4 to 11 in the frame, and a line up to beat 16
    MusicShape* shape = addShape(SymbolShapeStyle(), 4, 16, 8);
    auto expectBeats = [&](int start, int boxEnd, int end) {
        EXPECT_EQ(shape->tick(), Fraction(start, 4));
        EXPECT_EQ(shape->boxEnd(), Fraction(boxEnd, 4));
        EXPECT_EQ(shape->tick2(), Fraction(end, 4));
    };
    auto insertBefore = [&](int measure) {
        change([&]() { static_cast<Score*>(m_score.get())->insertMeasure(ElementType::MEASURE, m_score->tick2measure(Fraction(measure, 1))); });
    };
    auto removeMeasure = [&](int number) {
        Measure* measure = m_score->tick2measure(Fraction(number, 1));
        change([&]() { m_score->deleteMeasures(measure, measure); });
    };
    struct Case {
        std::function<void()> edit;
        std::array<int, 3> beats;
    };
    const std::vector<Case> cases {
        { [&]() { insertBefore(1); }, { 8, 16, 20 } },  // before all of it
        { [&]() { insertBefore(2); }, { 4, 16, 20 } },  // within the frame
        { [&]() { insertBefore(3); }, { 4, 12, 20 } },  // where the line begins
        { [&]() { removeMeasure(0); }, { 0, 8, 12 } },
        { [&]() { removeMeasure(1); }, { 4, 8, 12 } },  // the first half of the frame
        { [&]() { removeMeasure(2); }, { 4, 8, 12 } },  // the second half
        { [&]() { removeMeasure(3); }, { 4, 12, 12 } }, // all of the line
    };
    for (const Case& test : cases) {
        test.edit();
        expectBeats(test.beats[0], test.beats[1], test.beats[2]);
        m_score->undoRedo(true, nullptr);
        expectBeats(4, 12, 16);
    }

    // Nothing is left to repeat
    change([&]() { m_score->deleteMeasures(m_score->tick2measure(Fraction(1, 1)), m_score->tick2measure(Fraction(2, 1))); });
    EXPECT_TRUE(shapesOf(m_score.get()).empty());
    m_score->undoRedo(true, nullptr);
    ASSERT_EQ(shapesOf(m_score.get()).size(), 1u);
}

TEST_F(Engraving_MusicShapeTests, contourPointsStayWithTheirMusic)
{
    MusicShape* shape = addShape(contourStyle({ PointF(0.0, 0.0), PointF(1.0, 0.0) }), 4, 12);
    change([&]() { shape->undoChangeProperty(Pid::SHAPE_POINTS, String(u"0 0 1 2 6 4 8 0")); });
    auto quarters = [&]() {
        std::vector<double> x;
        for (const PointF& point : shape->contourPoints()) {
            x.push_back(point.x() + shape->tick().toDouble() * 4.0);
        }
        return x;
    };
    ASSERT_EQ(quarters(), std::vector<double>({ 4.0, 5.0, 10.0, 12.0 }));
    change([&]() { static_cast<Score*>(m_score.get())->insertMeasure(ElementType::MEASURE, m_score->tick2measure(Fraction(2, 1))); });
    EXPECT_EQ(quarters(), std::vector<double>({ 4.0, 5.0, 14.0, 16.0 }));
    m_score->undoRedo(true, nullptr);
    for (const int measure : { 0, 1 }) { // before it, right before it
        change([&]() { static_cast<Score*>(m_score.get())->insertMeasure(ElementType::MEASURE, m_score->tick2measure(Fraction(measure, 1))); });
        EXPECT_EQ(quarters(), std::vector<double>({ 8.0, 9.0, 14.0, 16.0 }));
        m_score->undoRedo(true, nullptr);
    }
    change([&]() { m_score->deleteMeasures(m_score->tick2measure(Fraction(1, 1)), m_score->tick2measure(Fraction(1, 1))); });
    EXPECT_EQ(quarters(), std::vector<double>({ 4.0, 4.0, 6.0, 8.0 }));
    m_score->undoRedo(true, nullptr);
    EXPECT_EQ(quarters(), std::vector<double>({ 4.0, 5.0, 10.0, 12.0 }));

    // The first and the last can be dragged beyond the ends. Nothing around the contour pulls at them
    const String beyond(u"-0.5 0 1 2 6 4 8.5 0");
    change([&]() { shape->undoChangeProperty(Pid::SHAPE_POINTS, beyond); });
    auto points = [&]() { return shape->getProperty(Pid::SHAPE_POINTS).value<String>(); };
    auto measureAt = [&](int number) { return m_score->tick2measure(Fraction(number, 1)); };
    const std::vector<std::function<void()> > edits {
        [&]() { static_cast<Score*>(m_score.get())->insertMeasure(ElementType::MEASURE, measureAt(0)); },
        [&]() { static_cast<Score*>(m_score.get())->insertMeasure(ElementType::MEASURE, measureAt(1)); },
        [&]() { static_cast<Score*>(m_score.get())->insertMeasure(ElementType::MEASURE, measureAt(3)); },
        [&]() { m_score->deleteMeasures(measureAt(0), measureAt(0)); },
        [&]() { m_score->deleteMeasures(measureAt(3), measureAt(3)); },
        [&]() { m_score->cmdSplitMeasure(toChordRest(segmentAt(2)->element(0))); },
        [&]() { m_score->cmdSplitMeasure(toChordRest(segmentAt(14)->element(0))); },
        [&]() { m_score->cmdSplitMeasure(toChordRest(segmentAt(10)->element(0))); },
        [&]() { m_score->cmdJoinMeasure(measureAt(3), measureAt(4)); },
    };
    for (size_t i = 0; i < edits.size(); ++i) {
        change(edits[i]);
        EXPECT_EQ(points().toStdString(), beyond.toStdString()) << i;
        m_score->undoRedo(true, nullptr);
        EXPECT_EQ(points().toStdString(), beyond.toStdString()) << i;
    }
}

TEST_F(Engraving_MusicShapeTests, splitAndJoinedMeasuresKeepTheBeats)
{
    // In the part as well as in the score
    const Score* part = TestUtils::createPart(m_score.get());
    ASSERT_TRUE(part);

    const String points(u"0 0 2 2 6 4 7 0");
    struct Beats {
        int start;
        int boxTicks;
        int end;
    };
    // From before the measures at beat 4 and 8, from their start, from within; to the end of them, and further
    for (const Beats beats : { Beats { 0, 6, 16 }, Beats { 0, 8, 16 }, Beats { 0, 12, 16 }, Beats { 0, 6, 12 }, Beats { 0, 6, 8 },
                               Beats { 4, 2, 16 }, Beats { 4, 8, 16 }, Beats { 5, 4, 16 }, Beats { 7, 2, 11 }, Beats { 9, 2, 14 } }) {
        const String box = addShape(SymbolShapeStyle(), beats.start, beats.end, beats.boxTicks)->definitionId();
        MusicShape* contour = addShape(contourStyle({ PointF(0.0, 0.0), PointF(1.0, 0.0) }), beats.start, beats.end);
        change([&]() { contour->undoChangeProperty(Pid::SHAPE_POINTS, points); });
        auto expectBeats = [&]() {
            for (const Score* score : { static_cast<const Score*>(m_score.get()), static_cast<const Score*>(part) }) {
                const std::vector<MusicShape*> shapes = shapesOf(score);
                ASSERT_EQ(shapes.size(), 2u);
                for (const MusicShape* shape : shapes) {
                    EXPECT_EQ(shape->tick(), Fraction(beats.start, 4));
                    EXPECT_EQ(shape->tick2(), Fraction(beats.end, 4));
                    if (shape->definitionId() == box) {
                        EXPECT_EQ(shape->boxTicks(), Fraction(beats.boxTicks, 4));
                    } else {
                        EXPECT_EQ(shape->getProperty(Pid::SHAPE_POINTS).value<String>(), points);
                    }
                }
            }
        };
        expectBeats();
        change([&]() { m_score->cmdSplitMeasure(toChordRest(segmentAt(6)->element(0))); });
        expectBeats();
        m_score->undoRedo(true, nullptr);
        expectBeats();
        change([&]() { m_score->cmdJoinMeasure(m_score->tick2measure(Fraction(1, 1)), m_score->tick2measure(Fraction(2, 1))); });
        expectBeats();
        m_score->undoRedo(true, nullptr);
        expectBeats();
        change([&]() {
            for (MusicShape* shape : shapesOf(m_score.get())) {
                m_score->undoRemoveElement(shape);
            }
        });
    }
}

TEST_F(Engraving_MusicShapeTests, deletedNotesLeaveTheBox)
{
    // The measures under the line are emptied: the line is what fills them
    MusicShape* shape = addShape(SymbolShapeStyle(), 0, 12, 4);
    m_score->select(segmentAt(4)->element(0), SelectType::SINGLE);
    m_score->select(segmentAt(11)->element(0), SelectType::RANGE);
    change([&]() { m_score->cmdDeleteSelection(); });
    ASSERT_EQ(shapesOf(m_score.get()).size(), 1u);
    EXPECT_EQ(shape->tick2(), Fraction(12, 4));
    EXPECT_EQ(shape->boxEnd(), Fraction(4, 4));
}

TEST_F(Engraving_MusicShapeTests, keysMoveOnlyOneEdge)
{
    MusicShape* shape = addShape(SymbolShapeStyle(), 4, 16, 4);
    EditData ed;
    ed.curGrip = Grip::START;
    ed.key = Key_Right;
    ed.modifiers = ShiftModifier;
    change([&]() { EXPECT_TRUE(static_cast<EngravingItem*>(shape->frontSegment())->edit(ed)); });
    EXPECT_GT(shape->tick(), Fraction(4, 4));
    EXPECT_EQ(shape->boxEnd(), Fraction(8, 4));
    EXPECT_EQ(shape->tick2(), Fraction(16, 4));
}

TEST_F(Engraving_MusicShapeTests, measuresOfTheBoxAreNoMultimeasureRest)
{
    m_score->select(segmentAt(4)->element(0), SelectType::SINGLE);
    m_score->select(segmentAt(27)->element(VOICES), SelectType::RANGE);
    change([&]() { m_score->cmdDeleteSelection(); }); // measures 2 to 7 are empty
    auto countRests = [&]() {
        change([&]() { m_score->undoChangeStyleVal(Sid::createMultiMeasureRests, true); });
        int count = 0;
        for (const Measure* measure = m_score->firstMeasureMM(); measure; measure = measure->nextMeasureMM()) {
            count += measure->isMMRest() ? measure->mmRestCount() : 0;
        }
        m_score->undoRedo(true, nullptr);
        return count;
    };
    ASSERT_EQ(countRests(), 6);
    addShape(SymbolShapeStyle(), 0, 16, 4);
    EXPECT_EQ(countRests(), 3); // only what comes after the line
}

TEST_F(Engraving_MusicShapeTests, boxIsAroundTheStavesThatAreShown)
{
    const MusicShape* shape = addShape(SymbolShapeStyle(), 0, 4, 0, VOICES);
    auto expectAround = [&](staff_idx_t staff) {
        const RectF box = boxOf(shape);
        const SysStaff* sysStaff = m_score->systems().front()->staff(staff);
        const double y = m_score->systems().front()->pagePos().y() + sysStaff->y();
        EXPECT_LT(box.top(), y) << staff;
        EXPECT_GT(box.bottom(), y + 4.0 * m_spatium) << staff;
        EXPECT_LT(box.height(), 14.0 * m_spatium) << staff; // of one staff
        EXPECT_TRUE(box.contains(boundsOf(chordAt(1, staff2track(staff))).center())) << staff;
    };
    for (const size_t hidden : { 0, 1 }) {
        m_score->parts().at(hidden)->setShow(false);
        m_score->setLayoutAll();
        m_score->doLayout();
        ASSERT_EQ(shape->spannerSegments().size(), 1u);
        expectAround(1 - hidden);
        m_score->parts().at(hidden)->setShow(true);
    }
    m_score->setLayoutAll();
    m_score->doLayout();
    EXPECT_TRUE(boxOf(shape).contains(boundsOf(chordAt(1, 0)).center()));
    EXPECT_TRUE(boxOf(shape).contains(boundsOf(chordAt(1, VOICES)).center()));
}

TEST_F(Engraving_MusicShapeTests, boxesInOneAnother)
{
    // Around the high notes at the end of the first measure and the beginning of the second one
    const MusicShape* outer = addShape(SymbolShapeStyle(), 0, 8);
    const MusicShape* inner = addShape(SymbolShapeStyle(), 1, 6);
    EXPECT_TRUE(boxOf(outer).contains(boxOf(inner)));
    // In whatever order they come
    const MusicShape* same = addShape(SymbolShapeStyle(), 1, 3);
    EXPECT_TRUE(boxOf(inner).contains(boxOf(same)));
    EXPECT_TRUE(boxOf(outer).contains(boxOf(inner)));
}

TEST_F(Engraving_MusicShapeTests, continuousView)
{
    const MusicShape* two = addShape(SymbolShapeStyle(), 0, 4, 0, VOICES);
    const MusicShape* one = addShape(SymbolShapeStyle(), 5, 11);
    m_score->setLayoutMode(LayoutMode::LINE);
    m_score->doLayout();
    ASSERT_EQ(two->spannerSegments().size(), 1u);
    EXPECT_TRUE(boxOf(two).contains(boundsOf(chordAt(1, VOICES)).center())); // over both staves

    // A change far away, for which only the measures around it are laid out
    const RectF boxTwo = boxOf(two);
    const RectF boxOne = boxOf(one);
    ASSERT_LT(boxOne.top(), boundsOf(chordAt(5)).top());
    auto lowestOfLowerStaff = [&]() {
        double lowest = 0.0;
        for (const ShapeElement& element : m_score->systems().front()->staff(1)->skyline().south().elements()) {
            if (element.left() < boxTwo.right()) {
                lowest = std::max(lowest, element.bottom());
            }
        }
        return lowest;
    };
    const double lowest = lowestOfLowerStaff();
    Note* far = toChord(segmentAt(28)->element(0))->upNote();
    change([&]() { far->undoChangeProperty(Pid::PITCH, far->pitch() + 1); });
    for (const auto& [shape, before] : { std::pair { two, boxTwo }, std::pair { one, boxOne } }) {
        EXPECT_NEAR(boxOf(shape).top(), before.top(), 0.01 * m_spatium);
        EXPECT_NEAR(boxOf(shape).bottom(), before.bottom(), 0.01 * m_spatium);
        EXPECT_NEAR(boxOf(shape).left(), before.left(), 0.01 * m_spatium);
    }

    // What is below the lower staff keeps its distance too
    EXPECT_NEAR(lowestOfLowerStaff(), lowest, 0.01 * m_spatium);

    // And one at its end: all of the box is laid out again
    Note* near = toChord(segmentAt(9)->element(0))->upNote();
    change([&]() { near->undoChangeProperty(Pid::PITCH, near->pitch() + 1); });
    EXPECT_NEAR(boxOf(one).top(), boxOne.top(), 0.01 * m_spatium);
}

TEST_F(Engraving_MusicShapeTests, singleBoxIsCopiedWithItsStaves)
{
    MusicShape* shape = addShape(SymbolShapeStyle(), 0, 4, 0, VOICES);
    m_score->select(shape->frontSegment());
    ByteArray data = m_score->selection().mimeData();
    m_score->select(static_cast<EngravingItem*>(toChord(segmentAt(8)->element(0))->upNote()));
    change([&]() { m_score->cmdPasteSymbol(data, nullptr); });
    ASSERT_EQ(shapesOf(m_score.get()).size(), 2u);
    for (const MusicShape* copy : shapesOf(m_score.get())) {
        EXPECT_EQ(copy->staffIdx2(), 1u);
        EXPECT_EQ(copy->ticks(), Fraction(1, 1));
    }
}

TEST_F(Engraving_MusicShapeTests, addAndRemoveRestoreTheLayout)
{
    std::vector<double> before;
    auto positions = [&]() {
        std::vector<double> x;
        for (int beat = 0; beat < 32; ++beat) {
            x.push_back(segmentAt(beat)->pagePos().x());
        }
        return x;
    };
    before = positions();
    addShape(SymbolShapeStyle(), 1, 6);
    EXPECT_TRUE(m_score->hasMusicShapes());
    m_score->undoRedo(true, nullptr);
    EXPECT_FALSE(m_score->hasMusicShapes());
    const std::vector<double> after = positions();
    for (size_t i = 0; i < before.size(); ++i) {
        EXPECT_NEAR(after[i], before[i], 1e-6);
    }
}

TEST_F(Engraving_MusicShapeTests, paletteShowsThem)
{
    using namespace mu::engraving::rendering::single;
    SymbolShapeStyle filled = contourStyle({ PointF(0.0, 1.0), PointF(0.5, 3.0), PointF(1.0, 1.0) });
    filled.fillOpacity = 0.5;
    struct Case {
        SymbolShapeStyle style;
        double height;
        size_t parts;
    };
    for (const Case& test : { Case { SymbolShapeStyle(), 4.0, 1 }, Case { filled, 2.0, 2 } }) {
        const std::unique_ptr<MusicShape> shape(addShape(test.style, 0, 4)->clone());
        shape->eraseSpannerSegments();
        SingleLayout::layoutItem(shape.get()); // no music around it

        ASSERT_EQ(shape->spannerSegments().size(), 1u);
        const EngravingItem* segment = shape->frontSegment();
        EXPECT_NEAR(shape->ldata()->bbox().height(), (test.height + test.style.strokeWidth) * m_spatium, 0.02 * m_spatium);
        EXPECT_GT(shape->ldata()->bbox().width(), 5.0 * m_spatium);
        const PathRecorder::Items drawn = PathRecorder::record([segment](Painter* painter) { SingleDraw::drawItem(segment, painter); }, DPI);
        EXPECT_EQ(drawn.size(), test.parts);
        EXPECT_NEAR(PathRecorder::boundingRect(drawn).height(), shape->ldata()->bbox().height(), 0.1 * m_spatium);
    }
}

TEST_F(Engraving_MusicShapeTests, officialGetsImages)
{
    addShape(SymbolShapeStyle(), 9, 22, 3, VOICES);
    SymbolShapeStyle style = contourStyle({ PointF(0.0, 0.0), PointF(0.5, 6.0), PointF(1.0, 1.0) }, true);
    addShape(style, 1, 6);
    std::vector<RectF> wanted;
    for (const MusicShape* shape : shapesOf(m_score.get())) {
        for (const SpannerSegment* segment : shape->spannerSegments()) {
            wanted.push_back(boundsOf(segment));
        }
    }
    ASSERT_EQ(wanted.size(), size_t(3));

    const OfficialExportReport report = OfficialLayoutBaker::bake(m_score.get());
    EXPECT_EQ(report.dropped.at(DroppedFeature::SymbolsAsImages), 2);
    EXPECT_EQ(report.unpinnedItems, 0);
    EXPECT_EQ(xmlOf(m_score.get()).find("MusicShape"), std::string::npos);

    const std::unique_ptr<MasterScore> reopened = saveAndReopen(m_score.get(), u"music-shapes-official.mscz");
    ASSERT_TRUE(reopened);
    reopened->setOfficialCompat(true);
    reopened->setLayoutAll();
    reopened->doLayout();
    std::vector<RectF> images;
    for (const EngravingItem* item : LayoutSnapshot::laidOutItems(reopened.get())) {
        if (item->isImage()) {
            images.push_back(boundsOf(item));
        }
    }
    ASSERT_EQ(images.size(), wanted.size());
    std::string wantedText;
    for (const RectF& box : wanted) {
        wantedText += "\n  wanted " + std::to_string(box.x() / m_spatium) + " " + std::to_string(box.y() / m_spatium) + " "
                      + std::to_string(box.width() / m_spatium) + " " + std::to_string(box.height() / m_spatium);
    }
    for (const RectF& image : images) {
        const bool isThere = std::any_of(wanted.cbegin(), wanted.cend(), [&](const RectF& box) {
            return std::abs(image.x() - box.x()) < 0.1 * m_spatium && std::abs(image.y() - box.y()) < 0.1 * m_spatium
                   && std::abs(image.right() - box.right()) < 0.1 * m_spatium && std::abs(image.bottom() - box.bottom()) < 0.1 * m_spatium;
        });
        EXPECT_TRUE(isThere) << image.x() / m_spatium << " " << image.y() / m_spatium << " " << image.width() / m_spatium << " "
                             << image.height() / m_spatium << wantedText;
    }
}
