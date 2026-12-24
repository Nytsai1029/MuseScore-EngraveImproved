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
#include <cmath>
#include <memory>

#include "draw/utils/pathrecorder.h"
#include "global/io/buffer.h"

#include "dom/chord.h"
#include "dom/dynamic.h"
#include "dom/factory.h"
#include "dom/masterscore.h"
#include "dom/measure.h"
#include "dom/mscore.h"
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

TEST_F(Engraving_MusicShapeTests, edgesCanBeDragged)
{
    MusicShape* shape = addShape(SymbolShapeStyle(), 1, 6, 2);
    auto drag = [&](MusicShapeSegment::BoxGrip grip, const PointF& to) {
        EngravingItem* segment = shape->frontSegment();
        const PointF from = segment->gripsPositions().at(size_t(grip));
        EditData data;
        data.curGrip = Grip(int(grip));
        m_score->startCmd(TranslatableString::untranslatable("Music shape tests"));
        segment->startEdit(data);
        segment->startEditDrag(data);
        data.evtDelta = (to - from) * 0.5;
        segment->editDrag(data);
        segment->editDrag(data);
        segment->endEditDrag(data);
        m_score->endCmd();
    };
    using BoxGrip = MusicShapeSegment::BoxGrip;
    ASSERT_EQ(shape->frontSegment()->gripsCount(), 5);

    drag(BoxGrip::BoxEnd, boundsOf(chordAt(5)).center());
    EXPECT_EQ(shape->boxEnd(), Fraction(5, 4));
    EXPECT_EQ(shape->tick2(), Fraction(6, 4));
    drag(BoxGrip::End, boundsOf(chordAt(12)).center());
    EXPECT_EQ(shape->boxEnd(), Fraction(5, 4));
    EXPECT_EQ(shape->tick2(), Fraction(12, 4));
    drag(BoxGrip::Start, boundsOf(chordAt(3)).center());
    EXPECT_EQ(shape->tick(), Fraction(3, 4));
    EXPECT_EQ(shape->boxEnd(), Fraction(5, 4));
    EXPECT_EQ(shape->tick2(), Fraction(12, 4));

    const double bottom = boxOf(shape).bottom();
    drag(BoxGrip::Bottom, shape->frontSegment()->gripsPositions().at(3) + PointF(0.0, 2.0 * m_spatium));
    EXPECT_NEAR(boxOf(shape).bottom(), bottom + 2.0 * m_spatium, 0.01 * m_spatium);

    // One step back for each of them
    for (int i = 0; i < 4; ++i) {
        m_score->undoRedo(true, nullptr);
    }
    EXPECT_EQ(shape->tick(), Fraction(1, 4));
    EXPECT_EQ(shape->boxEnd(), Fraction(3, 4));
    EXPECT_EQ(shape->tick2(), Fraction(6, 4));
    EXPECT_NEAR(shape->bottom().val(), 0.0, 1e-9);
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

//---------------------------------------------------------
//   Files, parts, clipboard
//---------------------------------------------------------

TEST_F(Engraving_MusicShapeTests, shapesSurviveSaving)
{
    MusicShape* box = addShape(SymbolShapeStyle(), 1, 22, 3, VOICES);
    MusicShape* contour = addShape(contourStyle({ PointF(0.0, 0.0), PointF(1.0, 4.0) }, true), 3, 9);
    change([&]() {
        box->undoChangeProperty(Pid::SHAPE_TOP, Spatium(-1.5));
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
    change([&]() { box->undoChangeProperty(Pid::BOX_TICKS, Fraction(1, 4)); });
    EXPECT_EQ(shapesOf(part).front()->boxTicks(), Fraction(1, 4));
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
    EXPECT_FALSE(pasted[0]->definition()->id.empty());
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
