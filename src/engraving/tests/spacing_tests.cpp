/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited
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
#include <vector>

#include "dom/columndrag.h"
#include "dom/masterscore.h"
#include "dom/measure.h"
#include "dom/mscore.h"
#include "dom/note.h"
#include "dom/segment.h"

#include "rendering/score/horizontalspacing.h"

#include "style/styledef.h"

#include "utils/scorerw.h"

using namespace mu;
using namespace mu::engraving;

static const String SPACING_DATA_DIR(u"spacing_data/");

static constexpr track_idx_t RIGHT_HAND = 0;
static constexpr track_idx_t LEFT_HAND = 4;

class Engraving_SpacingTests : public ::testing::Test
{
protected:
    void SetUp() override
    {
        m_useRead302 = MScore::useRead302InTestMode;
        MScore::useRead302InTestMode = false;
    }

    void TearDown() override
    {
        MScore::useRead302InTestMode = m_useRead302;
    }

private:
    bool m_useRead302 = false;
};

// The stretch that equal-duration spacing gives a segment of this length
static double durationStretch(const MasterScore* score, const Fraction& ticks)
{
    return std::pow(score->style().styleD(Sid::measureSpacing), std::log2((ticks / Fraction(1, 4)).toDouble()));
}

// The stretch of each chord/rest of a voice: the sum over the segments it sounds through
static std::vector<double> noteStretches(const Measure* measure, track_idx_t track)
{
    std::vector<double> stretches;
    for (const Segment* segment = measure->first(SegmentType::ChordRest); segment;
         segment = segment->next(SegmentType::ChordRest)) {
        if (segment->element(track)) {
            stretches.push_back(0.0);
        }
        if (!stretches.empty()) {
            stretches.back() += segment->stretch();
        }
    }
    return stretches;
}

static void expectEven(const std::vector<double>& values, size_t count, const char* what)
{
    ASSERT_EQ(values.size(), count) << what;
    for (size_t i = 1; i < values.size(); ++i) {
        EXPECT_NEAR(values[i], values.front(), 1e-9) << what << ", note " << i;
    }
}

// Equal-duration spacing gave every segment the width of its own length. Where the notes of two voices cross, the
// segments cut notes into pieces that added up to more than a whole note, so equal notes came out uneven.
TEST_F(Engraving_SpacingTests, equalNotesStayEvenInCrossRhythms)
{
    MasterScore* score = ScoreRW::readScore(SPACING_DATA_DIR + u"crossRhythms.mscx");
    ASSERT_TRUE(score);
    score->style().set(Sid::keepEqualDurationSpacing, true);
    score->setLayoutAll();
    score->doLayout();

    const double sixteenth = durationStretch(score, Fraction(1, 16));

    // 9:6 tuplet against sixteenths: the tuplet is the denser voice and keeps the width of its notes
    Measure* measure = score->firstMeasure();
    ASSERT_TRUE(measure);
    std::vector<double> leftHand = noteStretches(measure, LEFT_HAND);
    expectEven(leftHand, 9, "9:6 tuplet");
    EXPECT_NEAR(leftHand.front(), durationStretch(score, Fraction(1, 24)), 1e-9);
    expectEven(noteStretches(measure, RIGHT_HAND), 6, "sixteenths against the 9:6 tuplet");

    // eighth triplets against sixteenths: the sixteenths are denser and keep their width, the triplets widen evenly
    measure = measure->nextMeasure();
    ASSERT_TRUE(measure);
    expectEven(noteStretches(measure, LEFT_HAND), 6, "eighth triplets against sixteenths");
    std::vector<double> rightHand = noteStretches(measure, RIGHT_HAND);
    expectEven(rightHand, 8, "sixteenths against eighth triplets");
    EXPECT_NEAR(rightHand.front(), sixteenth, 1e-9);

    // eighth triplets against dotted eighth and sixteenth
    measure = measure->nextMeasure();
    ASSERT_TRUE(measure);
    expectEven(noteStretches(measure, LEFT_HAND), 6, "eighth triplets against dotted rhythms");
    rightHand = noteStretches(measure, RIGHT_HAND);
    ASSERT_EQ(rightHand.size(), 4u);
    EXPECT_NEAR(rightHand[1], sixteenth, 1e-9);
    EXPECT_NEAR(rightHand[3], sixteenth, 1e-9);

    // even eighths against dotted eighth and sixteenth
    measure = measure->nextMeasure();
    ASSERT_TRUE(measure);
    expectEven(noteStretches(measure, LEFT_HAND), 4, "eighths against dotted rhythms");
    rightHand = noteStretches(measure, RIGHT_HAND);
    ASSERT_EQ(rightHand.size(), 4u);
    EXPECT_NEAR(rightHand[1], sixteenth, 1e-9);
    EXPECT_NEAR(rightHand[3], sixteenth, 1e-9);

    // sixteenths inside even eighths, a syncopation and triplets under quarters keep the width of their own length
    for (int i = 0; i < 3; ++i) {
        measure = measure->nextMeasure();
        ASSERT_TRUE(measure);
        for (const Segment* segment = measure->first(SegmentType::ChordRest); segment;
             segment = segment->next(SegmentType::ChordRest)) {
            EXPECT_NEAR(segment->stretch(), durationStretch(score, segment->ticks()), 1e-9)
                << "measure " << measure->no() + 1 << ", tick " << segment->rtick().toString().toStdString();
        }
    }

    delete score;
}

// The first system holds the 9:6 tuplet alone and is stretched to the full width: its notes sit evenly
TEST_F(Engraving_SpacingTests, tupletAgainstSixteenthsIsEvenlyPlaced)
{
    MasterScore* score = ScoreRW::readScore(SPACING_DATA_DIR + u"crossRhythms.mscx");
    ASSERT_TRUE(score);
    score->style().set(Sid::keepEqualDurationSpacing, true);
    score->setLayoutAll();
    score->doLayout();

    Measure* measure = score->firstMeasure();
    ASSERT_TRUE(measure);
    ASSERT_TRUE(measure->system());
    ASSERT_NE(measure->system(), measure->nextMeasure()->system());

    std::vector<double> positions;
    for (const Segment* segment = measure->first(SegmentType::ChordRest); segment;
         segment = segment->next(SegmentType::ChordRest)) {
        if (segment->element(LEFT_HAND)) {
            positions.push_back(measure->x() + segment->x());
        }
    }
    ASSERT_EQ(positions.size(), 9u);

    const double gap = positions[1] - positions[0];
    EXPECT_GT(gap, 0.0);
    for (size_t i = 2; i < positions.size(); ++i) {
        EXPECT_NEAR(positions[i] - positions[i - 1], gap, 1e-6 * gap) << "note " << i;
    }

    delete score;
}

// The distances from stem to stem under each beam of a voice
static std::vector<std::vector<double> > stemDistances(const Measure* measure, track_idx_t track)
{
    std::vector<std::vector<double> > beams;
    const Beam* beam = nullptr;
    double previous = 0.0;
    for (const Segment* segment = measure->first(SegmentType::ChordRest); segment;
         segment = segment->next(SegmentType::ChordRest)) {
        const EngravingItem* item = segment->element(track);
        if (!item || !item->isChord()) {
            continue;
        }
        const Chord* chord = toChord(item);
        const double x = segment->x() + rendering::score::HorizontalSpacing::stemCenterX(chord);
        if (chord->beam() == beam) {
            beams.back().push_back(x - previous);
        } else {
            beam = chord->beam();
            beams.push_back({});
        }
        previous = x;
    }
    return beams;
}

static MasterScore* readCrossStaffBeams(bool evenStems)
{
    MasterScore* score = ScoreRW::readScore(SPACING_DATA_DIR + u"crossStaffBeams.mscx");
    if (score) {
        score->style().set(Sid::crossStaffBeamEvenStems, evenStems);
        score->setLayoutAll();
        score->doLayout();
    }
    return score;
}

// The other voices of the measures: a short note under each beam, a clef change in the middle of a beam,
// and shorter notes within one step of it. None of them may keep the stems from standing evenly
TEST_F(Engraving_SpacingTests, stemsOfCrossStaffBeamsAreEven)
{
    MasterScore* score = readCrossStaffBeams(true);
    ASSERT_TRUE(score);
    const double sp = score->style().spatium();

    int measureNumber = 1;
    for (Measure* measure = score->firstMeasure(); measureNumber <= 3; measure = measure->nextMeasure(), ++measureNumber) {
        ASSERT_TRUE(measure);
        const std::vector<std::vector<double> > beams = stemDistances(measure, LEFT_HAND);
        ASSERT_EQ(beams.size(), 2u);
        for (const std::vector<double>& distances : beams) {
            ASSERT_EQ(distances.size(), 3u);
            EXPECT_GT(distances.front(), sp) << "measure " << measureNumber;
            for (double distance : distances) {
                EXPECT_NEAR(distance, distances.front(), 0.001 * sp) << "measure " << measureNumber;
            }
        }
    }
    delete score;

    // It is a choice: without it, the short note keeps the first distance from being corrected
    score = readCrossStaffBeams(false);
    ASSERT_TRUE(score);
    const std::vector<double> distances = stemDistances(score->firstMeasure(), LEFT_HAND).front();
    EXPECT_GT(std::abs(distances[0] - distances[1]), 0.5 * sp);
    delete score;
}

// Close together, and the last system not stretched to the width of the page
static void spaceClosely(MasterScore* score)
{
    score->style().set(Sid::spacingDensity, 2.5);
    score->style().set(Sid::lastSystemFillLimit, 1.0);
    score->style().set(Sid::minMeasureWidth, Spatium(4.0));
    score->setLayoutAll();
    score->doLayout();
}

// An accidental which needs more room widens the distance it is in. The others stay as they are
TEST_F(Engraving_SpacingTests, onlyTheStepWithTheAccidentalGetsWider)
{
    MasterScore* score = readCrossStaffBeams(true);
    ASSERT_TRUE(score);
    const double sp = score->style().spatium();

    spaceClosely(score);

    const std::vector<std::vector<double> > beams = stemDistances(score->lastMeasure(), LEFT_HAND);
    ASSERT_EQ(beams.size(), 2u);
    const double plain = beams.back().front();
    EXPECT_NEAR(beams.back()[1], plain, 0.001 * sp);
    EXPECT_NEAR(beams.back()[2], plain, 0.001 * sp);

    EXPECT_GT(beams.front()[0], plain + 0.2 * sp);
    EXPECT_NEAR(beams.front()[1], plain, 0.001 * sp);
    EXPECT_NEAR(beams.front()[2], plain, 0.001 * sp);

    delete score;
}

// Turning auto-place off leaves everything where it is, and moving the note then moves nothing else
TEST_F(Engraving_SpacingTests, noteWithoutAutoplaceLeavesTheOthersAlone)
{
    for (bool evenStems : { false, true }) {
        MasterScore* score = readCrossStaffBeams(evenStems);
        ASSERT_TRUE(score);
        const double sp = score->style().spatium();
        Measure* measure = score->firstMeasure();

        auto columns = [measure]() {
            std::vector<double> positions;
            for (const Segment* segment = measure->first(SegmentType::ChordRest); segment;
                 segment = segment->next(SegmentType::ChordRest)) {
                positions.push_back(segment->x());
            }
            positions.push_back(measure->width());
            return positions;
        };

        const std::vector<double> before = columns();
        ASSERT_EQ(before.size(), 9u);

        Segment* moved = measure->first(SegmentType::ChordRest)->next(SegmentType::ChordRest)->next(SegmentType::ChordRest);
        Note* note = toChord(moved->element(LEFT_HAND))->upNote();
        score->startCmd(TranslatableString::untranslatable("test"));
        note->undoChangeProperty(Pid::AUTOPLACE, false);
        score->endCmd();
        std::vector<double> after = columns();
        for (size_t i = 0; i < before.size(); ++i) {
            EXPECT_NEAR(after[i], before[i], 1e-6) << "column " << i;
        }

        score->startCmd(TranslatableString::untranslatable("test"));
        EXPECT_TRUE(note->nudgeLeadingSpace(Spatium(-0.75)));
        score->endCmd();
        after = columns();
        for (size_t i = 0; i < before.size(); ++i) {
            EXPECT_NEAR(after[i], i == 2 ? before[i] - 0.75 * sp : before[i], 1e-6) << "column " << i;
        }

        // It is saved
        ASSERT_TRUE(ScoreRW::saveScore(score, u"crossStaffBeams-moved.mscx"));
        MasterScore* reopened = ScoreRW::readScore(u"crossStaffBeams-moved.mscx", true);
        ASSERT_TRUE(reopened);
        const Segment* column = reopened->firstMeasure()->first(SegmentType::ChordRest)
                                ->next(SegmentType::ChordRest)->next(SegmentType::ChordRest);
        EXPECT_NEAR(column->columnOffset().val(), -0.75, 1e-9);
        delete reopened;

        // Auto-place brings it back
        score->startCmd(TranslatableString::untranslatable("test"));
        note->undoChangeProperty(Pid::AUTOPLACE, true);
        score->endCmd();
        after = columns();
        for (size_t i = 0; i < before.size(); ++i) {
            EXPECT_NEAR(after[i], before[i], 1e-6) << "column " << i;
        }

        delete score;
    }
}

// The space a note gets in a justified system is taken from the notes before it too, so it has to get more than the
// pointer has moved. The first system is stretched to the width of the page
TEST_F(Engraving_SpacingTests, draggedNoteStaysUnderThePointer)
{
    for (int index : { 1, 4, 7 }) {
        MasterScore* score = readCrossStaffBeams(true);
        ASSERT_TRUE(score);
        const double sp = score->style().spatium();
        Segment* segment = score->firstMeasure()->first(SegmentType::ChordRest);
        for (int i = 0; i < index; ++i) {
            segment = segment->next(SegmentType::ChordRest);
        }

        ColumnDrag drag(segment);
        const double start = segment->pageX();
        score->startCmd(TranslatableString::untranslatable("test"));
        for (int step = 1; step <= 20; ++step) {
            drag.moveTo(0.1 * step * sp, ColumnMove::ThisAndFollowing, Spatium(0.0));
            score->doLayout();
            EXPECT_NEAR(segment->pageX(), start + 0.1 * step * sp, 0.25 * sp) << "column " << index << ", step " << step;
        }
        drag.moveTo(2.0 * sp, ColumnMove::ThisAndFollowing, Spatium(0.0));
        score->endCmd();
        EXPECT_NEAR(segment->pageX(), start + 2.0 * sp, 0.02 * sp) << "column " << index;

        delete score;
    }
}

// Turning auto-place off used to take the distances to the notes beside away. A score saved then keeps its layout,
// also when it is saved again, until the spacing there is reset
TEST_F(Engraving_SpacingTests, scoreFromBeforeFormat2KeepsItsSpacing)
{
    auto columns = [](MasterScore* score) {
        std::vector<double> positions;
        spaceClosely(score);
        for (const Segment* segment = score->lastMeasure()->first(SegmentType::ChordRest); segment;
             segment = segment->next(SegmentType::ChordRest)) {
            positions.push_back(segment->x());
        }
        return positions;
    };

    MasterScore* plain = readCrossStaffBeams(false);
    MasterScore* score = ScoreRW::readScore(SPACING_DATA_DIR + u"autoplaceOffFormat1.mscx");
    ASSERT_TRUE(plain && score);
    EXPECT_EQ(score->forkFormatVersion(), 1);
    const std::vector<double> spaced = columns(plain);
    const std::vector<double> before = columns(score);
    ASSERT_EQ(before.size(), spaced.size());

    // The accidental does not keep the note away from the one before it
    Segment* segment = score->lastMeasure()->first(SegmentType::ChordRest)->next(SegmentType::ChordRest);
    EXPECT_TRUE(segment->ignoresCollisions());
    EXPECT_FALSE(segment->next(SegmentType::ChordRest)->ignoresCollisions());
    EXPECT_GT((spaced[1] - spaced[0]) - (before[1] - before[0]), 0.5 * score->style().spatium());

    ASSERT_TRUE(ScoreRW::saveScore(score, u"autoplaceOffFormat2.mscx"));
    MasterScore* reopened = ScoreRW::readScore(u"autoplaceOffFormat2.mscx", true);
    ASSERT_TRUE(reopened);
    const std::vector<double> after = columns(reopened);
    ASSERT_EQ(after.size(), before.size());
    for (size_t i = 0; i < before.size(); ++i) {
        EXPECT_NEAR(after[i], before[i], 1e-6) << "column " << i;
    }
    delete reopened;

    score->startCmd(TranslatableString::untranslatable("test"));
    segment->undoResetSpacing();
    score->endCmd();
    const std::vector<double> reset = columns(score);
    for (size_t i = 0; i < reset.size(); ++i) {
        EXPECT_NEAR(reset[i], spaced[i], 1e-6) << "column " << i;
    }

    delete score;
    delete plain;
}
