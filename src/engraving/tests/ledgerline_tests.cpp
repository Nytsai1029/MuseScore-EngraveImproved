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

#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "dom/beam.h"
#include "dom/chord.h"
#include "dom/editdata.h"
#include "dom/ledgerline.h"
#include "dom/masterscore.h"
#include "dom/measure.h"
#include "dom/mscore.h"
#include "dom/note.h"
#include "dom/property.h"
#include "dom/segment.h"
#include "dom/stem.h"
#include "dom/system.h"
#include "dom/undo.h"

#include "style/styledef.h"

#include "utils/scorerw.h"

using namespace mu;
using namespace mu::engraving;

static const String LEDGERLINE_DATA_DIR("ledgerline_data/");

class Engraving_LedgerLineTests : public ::testing::Test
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

static Chord* firstChord(MasterScore* score)
{
    Measure* measure = score->firstMeasure();
    Segment* segment = measure ? measure->first(SegmentType::ChordRest) : nullptr;
    EngravingItem* item = segment ? segment->element(0) : nullptr;
    return item && item->isChord() ? toChord(item) : nullptr;
}

static LedgerLine* ledgerLineAt(const Chord* chord, int line)
{
    for (LedgerLine* ledgerLine : chord->ledgerLines()) {
        if (ledgerLine->line() == line) {
            return ledgerLine;
        }
    }
    return nullptr;
}

static void setOffsetLeft(MasterScore* score, LedgerLine* ledgerLine, double sp)
{
    score->startCmd(TranslatableString::untranslatable("Engraving ledger line tests"));
    ledgerLine->undoChangeProperty(Pid::LEDGER_LINE_LENGTH_OFFSET_LEFT, Spatium(sp));
    score->endCmd();
}

static void toggleVisible(MasterScore* score, LedgerLine* ledgerLine)
{
    score->startCmd(TranslatableString::untranslatable("Engraving ledger line tests"));
    score->select(ledgerLine, SelectType::SINGLE, 0);
    score->cmdToggleVisible();
    score->endCmd();
}

static void moveNote(MasterScore* score, Note* note, bool up)
{
    score->startCmd(TranslatableString::untranslatable("Engraving ledger line tests"));
    score->select(note, SelectType::SINGLE, 0);
    score->upDown(up, UpDownMode::DIATONIC);
    score->endCmd();
}

// Horizontal gaps between ledger lines that follow each other at the same height of the same system, smallest first
static std::vector<double> neighbourGaps(MasterScore* score)
{
    std::map<std::tuple<const System*, staff_idx_t, int>, std::vector<std::pair<double, double> > > rows;
    for (Measure* measure = score->firstMeasure(); measure; measure = measure->nextMeasure()) {
        for (Segment* segment = measure->first(SegmentType::ChordRest); segment;
             segment = segment->next(SegmentType::ChordRest)) {
            EngravingItem* item = segment->element(0);
            if (!item || !item->isChord()) {
                continue;
            }
            for (const LedgerLine* ledgerLine : toChord(item)->ledgerLines()) {
                const double x = ledgerLine->pageX();
                const auto row = std::make_tuple(measure->system(), ledgerLine->staffIdx(), ledgerLine->line());
                rows[row].emplace_back(x, x + ledgerLine->len());
            }
        }
    }

    std::vector<double> gaps;
    for (auto& row : rows) {
        std::vector<std::pair<double, double> >& extents = row.second;
        std::sort(extents.begin(), extents.end());
        for (size_t i = 0; i + 1 < extents.size(); ++i) {
            gaps.push_back(extents[i + 1].first - extents[i].second);
        }
    }
    // the rows come in the order of the system addresses, which is not the same from one layout to the next
    std::sort(gaps.begin(), gaps.end());
    return gaps;
}

static std::vector<double> chordRestSegmentPositions(MasterScore* score)
{
    std::vector<double> positions;
    for (Measure* measure = score->firstMeasure(); measure; measure = measure->nextMeasure()) {
        for (Segment* segment = measure->first(SegmentType::ChordRest); segment;
             segment = segment->next(SegmentType::ChordRest)) {
            positions.push_back(measure->x() + segment->x());
        }
    }
    return positions;
}

// Spacing does not count ledger lines, so those of neighbouring notes run into each other in tight spacing.
// Sid::ledgerLineAutoCut keeps them apart by shortening them, without moving a single note.
TEST_F(Engraving_LedgerLineTests, autoCutKeepsNeighboursApartWithoutMovingNotes)
{
    MasterScore* score = ScoreRW::readScore(LEDGERLINE_DATA_DIR + u"tightSixteenths.mscx");
    ASSERT_TRUE(score);
    score->doLayout();

    // off by default: scores keep the layout they had
    EXPECT_FALSE(score->style().styleB(Sid::ledgerLineAutoCut));
    const std::vector<double> gapsOff = neighbourGaps(score);
    const std::vector<double> positionsOff = chordRestSegmentPositions(score);
    ASSERT_FALSE(gapsOff.empty());
    EXPECT_LT(gapsOff.front(), 0.0);

    score->style().set(Sid::ledgerLineAutoCut, true);
    score->setLayoutAll();
    score->doLayout();

    // shortened lines end up half as far apart as the padding that spacing keeps between ledger lines
    const double padding = score->paddingTable().at(ElementType::LEDGER_LINE).at(ElementType::LEDGER_LINE);
    const std::vector<double> gapsOn = neighbourGaps(score);
    ASSERT_EQ(gapsOn.size(), gapsOff.size());
    EXPECT_NEAR(gapsOn.front(), 0.5 * padding, 1e-6);

    const std::vector<double> positionsOn = chordRestSegmentPositions(score);
    ASSERT_EQ(positionsOn.size(), positionsOff.size());
    for (size_t i = 0; i < positionsOn.size(); ++i) {
        EXPECT_NEAR(positionsOn[i], positionsOff[i], 1e-6);
    }

    // a second layout pass must not cut the lines once more
    score->setLayoutAll();
    score->doLayout();
    const std::vector<double> gapsAgain = neighbourGaps(score);
    ASSERT_EQ(gapsAgain.size(), gapsOn.size());
    for (size_t i = 0; i < gapsOn.size(); ++i) {
        EXPECT_NEAR(gapsAgain[i], gapsOn[i], 1e-6);
    }

    delete score;
}

// The ledger lines of the first voice that follow each other at the same height of the same system,
// from left to right. Layout makes the lines anew: ask again after every layout.
static std::vector<std::vector<const LedgerLine*> > ledgerLineRows(MasterScore* score)
{
    std::map<std::tuple<const System*, staff_idx_t, int>, std::vector<const LedgerLine*> > rows;
    for (Measure* measure = score->firstMeasure(); measure; measure = measure->nextMeasure()) {
        for (Segment* segment = measure->first(SegmentType::ChordRest); segment;
             segment = segment->next(SegmentType::ChordRest)) {
            EngravingItem* item = segment->element(0);
            if (!item || !item->isChord()) {
                continue;
            }
            for (const LedgerLine* ledgerLine : toChord(item)->ledgerLines()) {
                const auto row = std::make_tuple(measure->system(), ledgerLine->staffIdx(), ledgerLine->line());
                rows[row].push_back(ledgerLine);
            }
        }
    }

    std::vector<std::vector<const LedgerLine*> > result;
    for (auto& row : rows) {
        std::vector<const LedgerLine*>& lines = row.second;
        std::sort(lines.begin(), lines.end(), [](const LedgerLine* a, const LedgerLine* b) {
            return a->pageX() < b->pageX();
        });
        result.push_back(lines);
    }
    return result;
}

// The ends of a ledger line at its automatic length: before the automatic cut, without the user's offsets
static double automaticLeft(const LedgerLine* ledgerLine)
{
    const LedgerLine::LayoutData* ldata = ledgerLine->ldata();
    return ledgerLine->pageX() - ldata->autoCutLeft + ldata->userExtensionLeft;
}

static double automaticRight(const LedgerLine* ledgerLine)
{
    const LedgerLine::LayoutData* ldata = ledgerLine->ldata();
    return ledgerLine->pageX() + ledgerLine->len() + ldata->autoCutRight - ldata->userExtensionRight;
}

// The distance between the noteheads of two ledger lines that follow each other
static double headsDistance(const LedgerLine* left, const LedgerLine* right)
{
    return (automaticLeft(right) + right->ldata()->defaultExtension)
           - (automaticRight(left) - left->ldata()->defaultExtension);
}

static double meanMag(const LedgerLine* a, const LedgerLine* b)
{
    return 0.5 * (a->chord()->mag() + b->chord()->mag());
}

// A side of a ledger line that the automatic shortening has cut
struct CutSide {
    double extension = 0.0; // how far the line reaches past the noteheads when it is not cut
    double kept = 0.0;      // what the cut has left of that
    double mag = 1.0;       // the size of the chord
};

static std::vector<CutSide> cutSides(MasterScore* score)
{
    std::vector<CutSide> sides;
    for (const std::vector<const LedgerLine*>& row : ledgerLineRows(score)) {
        for (const LedgerLine* ledgerLine : row) {
            const LedgerLine::LayoutData* ldata = ledgerLine->ldata();
            for (double cut : { ldata->autoCutLeft, ldata->autoCutRight }) {
                if (cut > 0.0) {
                    CutSide side;
                    side.extension = ldata->defaultExtension;
                    side.kept = ldata->defaultExtension - cut;
                    side.mag = ledgerLine->chord()->mag();
                    sides.push_back(side);
                }
            }
        }
    }
    return sides;
}

// Sid::ledgerLineAutoCutMinGap and Sid::ledgerLineAutoCutMinExtension are 0 by default: the share of the padding
// alone decides how far the lines are cut, as it did before these two values existed
TEST_F(Engraving_LedgerLineTests, autoCutMinimumsDoNothingByDefault)
{
    MasterScore* score = ScoreRW::readScore(LEDGERLINE_DATA_DIR + u"tightSixteenths.mscx");
    ASSERT_TRUE(score);
    score->doLayout();

    EXPECT_DOUBLE_EQ(score->style().styleS(Sid::ledgerLineAutoCutMinGap).val(), 0.0);
    EXPECT_DOUBLE_EQ(score->style().styleS(Sid::ledgerLineAutoCutMinExtension).val(), 0.0);
    EXPECT_DOUBLE_EQ(score->style().styleD(Sid::ledgerLineAutoCutGapRatio), 0.5);

    score->style().set(Sid::ledgerLineAutoCut, true);
    score->setLayoutAll();
    score->doLayout();

    // what autoCutKeepsNeighboursApartWithoutMovingNotes expects still holds...
    const double padding = score->paddingTable().at(ElementType::LEDGER_LINE).at(ElementType::LEDGER_LINE);
    const std::vector<double> gaps = neighbourGaps(score);
    ASSERT_FALSE(gaps.empty());
    EXPECT_NEAR(gaps.front(), 0.5 * padding, 1e-6);

    // ...and so does the cut of every line: the room between the noteheads, less the gap, is shared between
    // the two lines in proportion to their extensions, and the rest of the extensions is cut
    size_t shortenedPairs = 0;
    for (const std::vector<const LedgerLine*>& row : ledgerLineRows(score)) {
        ASSERT_FALSE(row.empty());
        EXPECT_DOUBLE_EQ(row.front()->ldata()->autoCutLeft, 0.0);
        EXPECT_DOUBLE_EQ(row.back()->ldata()->autoCutRight, 0.0);

        for (size_t i = 0; i + 1 < row.size(); ++i) {
            const LedgerLine* a = row[i];
            const LedgerLine* b = row[i + 1];
            const double aExtension = a->ldata()->defaultExtension;
            const double bExtension = b->ldata()->defaultExtension;
            ASSERT_GT(aExtension + bExtension, 0.0);

            const double gap = 0.5 * padding * meanMag(a, b);
            double kept = 1.0;
            if (automaticLeft(b) - automaticRight(a) < gap) {
                const double room = std::max(headsDistance(a, b) - gap, 0.0);
                kept = std::min(room / (aExtension + bExtension), 1.0);
                ++shortenedPairs;
            }
            const double aCut = a->ldata()->autoCutRight;
            const double bCut = b->ldata()->autoCutLeft;
            EXPECT_NEAR(aCut, aExtension * (1.0 - kept), 1e-6) << "line " << a->line() << " #" << i;
            EXPECT_NEAR(bCut, bExtension * (1.0 - kept), 1e-6) << "line " << a->line() << " #" << i;
        }
    }
    EXPECT_GT(shortenedPairs, 0u);

    delete score;
}

// Sid::ledgerLineAutoCutMinGap: where it is more than the share of the padding, it is the gap between shortened lines
TEST_F(Engraving_LedgerLineTests, autoCutMinGapIsTheGapBetweenShortenedNeighbours)
{
    MasterScore* score = ScoreRW::readScore(LEDGERLINE_DATA_DIR + u"tightSixteenths.mscx");
    ASSERT_TRUE(score);
    score->doLayout();

    const double sp = score->style().spatium();
    const double padding = score->paddingTable().at(ElementType::LEDGER_LINE).at(ElementType::LEDGER_LINE);
    const double paddingGap = score->style().styleD(Sid::ledgerLineAutoCutGapRatio) * padding;
    const std::vector<double> positionsOff = chordRestSegmentPositions(score);

    // The gap has to fit between the noteheads: lines cannot be cut any further than down to their noteheads.
    // So take a minimum gap half-way between the share of the padding and the closest noteheads of the score.
    double closestHeads = std::numeric_limits<double>::max();
    for (const std::vector<const LedgerLine*>& row : ledgerLineRows(score)) {
        for (size_t i = 0; i + 1 < row.size(); ++i) {
            ASSERT_DOUBLE_EQ(meanMag(row[i], row[i + 1]), 1.0);
            closestHeads = std::min(closestHeads, headsDistance(row[i], row[i + 1]));
        }
    }
    ASSERT_GT(closestHeads, paddingGap + 0.02 * sp);
    const double minGap = 0.5 * (paddingGap + closestHeads);

    score->style().set(Sid::ledgerLineAutoCut, true);
    score->style().set(Sid::ledgerLineAutoCutMinGap, Spatium(minGap / sp));
    score->setLayoutAll();
    score->doLayout();

    size_t shortenedPairs = 0;
    for (const std::vector<const LedgerLine*>& row : ledgerLineRows(score)) {
        for (size_t i = 0; i + 1 < row.size(); ++i) {
            const LedgerLine* a = row[i];
            const LedgerLine* b = row[i + 1];
            const double gap = b->pageX() - (a->pageX() + a->len());
            if (a->ldata()->autoCutRight > 0.0 || b->ldata()->autoCutLeft > 0.0) {
                ++shortenedPairs;
                EXPECT_NEAR(gap, minGap, 1e-6 * sp) << "line " << a->line() << " #" << i;
            } else {
                // far enough apart as they are
                EXPECT_GE(gap, minGap - 1e-6 * sp) << "line " << a->line() << " #" << i;
            }
        }
    }
    EXPECT_GT(shortenedPairs, 0u);

    const std::vector<double> gaps = neighbourGaps(score);
    ASSERT_FALSE(gaps.empty());
    EXPECT_NEAR(gaps.front(), minGap, 1e-6 * sp);
    EXPECT_GT(gaps.front(), paddingGap + 0.01 * sp);

    // still without moving a single note
    const std::vector<double> positionsOn = chordRestSegmentPositions(score);
    ASSERT_EQ(positionsOn.size(), positionsOff.size());
    for (size_t i = 0; i < positionsOn.size(); ++i) {
        EXPECT_NEAR(positionsOn[i], positionsOff[i], 1e-6);
    }

    // a minimum gap below the share of the padding changes nothing
    score->style().set(Sid::ledgerLineAutoCutMinGap, Spatium(0.5 * paddingGap / sp));
    score->setLayoutAll();
    score->doLayout();
    const std::vector<double> gapsSmallMinimum = neighbourGaps(score);
    ASSERT_FALSE(gapsSmallMinimum.empty());
    EXPECT_NEAR(gapsSmallMinimum.front(), paddingGap, 1e-6 * sp);

    delete score;
}

// Sid::ledgerLineAutoCutMinExtension: a shortened line keeps that much of its extension on a cut side - or all of
// its extension, if it has less - even where the lines then come closer than the gap
TEST_F(Engraving_LedgerLineTests, autoCutMinExtensionIsKeptOnCutSides)
{
    MasterScore* score = ScoreRW::readScore(LEDGERLINE_DATA_DIR + u"tightSixteenths.mscx");
    ASSERT_TRUE(score);
    score->doLayout();

    const double sp = score->style().spatium();
    const double padding = score->paddingTable().at(ElementType::LEDGER_LINE).at(ElementType::LEDGER_LINE);
    const double paddingGap = score->style().styleD(Sid::ledgerLineAutoCutGapRatio) * padding;
    const std::vector<double> gapsOff = neighbourGaps(score);

    score->style().set(Sid::ledgerLineAutoCut, true);
    score->setLayoutAll();
    score->doLayout();

    // without a minimum: the side of which the gap leaves least
    const std::vector<CutSide> sidesWithoutMinimum = cutSides(score);
    ASSERT_FALSE(sidesWithoutMinimum.empty());
    const CutSide shortest = *std::min_element(sidesWithoutMinimum.begin(), sidesWithoutMinimum.end(),
                                               [](const CutSide& a, const CutSide& b) {
        return a.kept < b.kept;
    });
    ASSERT_LT(shortest.kept + 0.02 * sp, shortest.extension);

    // a minimum which that side does not reach, and which is less than its whole extension
    const double minExtension = 0.5 * (shortest.kept + shortest.extension) / shortest.mag;
    score->style().set(Sid::ledgerLineAutoCutMinExtension, Spatium(minExtension / sp));
    score->setLayoutAll();
    score->doLayout();

    const std::vector<CutSide> sides = cutSides(score);
    ASSERT_FALSE(sides.empty());
    double leastKept = std::numeric_limits<double>::max();
    for (const CutSide& side : sides) {
        EXPECT_GE(side.kept, std::min(side.extension, minExtension * side.mag) - 1e-6 * sp);
        leastKept = std::min(leastKept, side.kept);
    }
    // the sides that kept less are cut down to the minimum, and not less
    EXPECT_NEAR(leastKept, minExtension * shortest.mag, 1e-6 * sp);

    // those lines are closer than the gap now
    const std::vector<double> gaps = neighbourGaps(score);
    ASSERT_FALSE(gaps.empty());
    EXPECT_LT(gaps.front(), paddingGap - 0.01 * sp);

    // a minimum that is more than the extension: a line keeps all it has, so no line is shortened at all
    score->style().set(Sid::ledgerLineAutoCutMinExtension, Spatium(10.0));
    score->setLayoutAll();
    score->doLayout();

    EXPECT_TRUE(cutSides(score).empty());
    const std::vector<double> gapsUncut = neighbourGaps(score);
    ASSERT_EQ(gapsUncut.size(), gapsOff.size());
    for (size_t i = 0; i < gapsUncut.size(); ++i) {
        EXPECT_NEAR(gapsUncut[i], gapsOff[i], 1e-6);
    }

    delete score;
}

// A length offset belongs to a staff line. It used to belong to the n-th ledger line of the chord,
// so a change to another note of the chord handed it to a different line.
TEST_F(Engraving_LedgerLineTests, offsetStaysOnItsStaffLine)
{
    MasterScore* score = ScoreRW::readScore(LEDGERLINE_DATA_DIR + u"chordBothSides.mscx");
    ASSERT_TRUE(score);
    score->doLayout();

    Chord* chord = firstChord(score);
    ASSERT_TRUE(chord);
    ASSERT_EQ(chord->ledgerLines().size(), 4u);
    ASSERT_TRUE(ledgerLineAt(chord, -4));
    const double defaultLen = ledgerLineAt(chord, -4)->len();
    const double sp = chord->spatium();

    setOffsetLeft(score, ledgerLineAt(chord, -4), 3.0);
    EXPECT_NEAR(ledgerLineAt(chord, -4)->len(), defaultLen + 3.0 * sp, 1e-6);

    // A3 -> F3: a third ledger line appears below the staff
    moveNote(score, chord->downNote(), false);
    moveNote(score, chord->downNote(), false);
    ASSERT_EQ(chord->ledgerLines().size(), 5u);
    ASSERT_TRUE(ledgerLineAt(chord, -4));
    ASSERT_TRUE(ledgerLineAt(chord, 14));

    EXPECT_NEAR(ledgerLineAt(chord, -4)->len(), defaultLen + 3.0 * sp, 1e-6);
    for (int line : { -2, 10, 12, 14 }) {
        ASSERT_TRUE(ledgerLineAt(chord, line));
        EXPECT_NEAR(ledgerLineAt(chord, line)->len(), defaultLen, 1e-6) << "line " << line;
    }

    delete score;
}

// Layout deletes a ledger line as soon as no note needs it. Undo must neither touch the deleted line
// nor lose the offset: it comes back together with the line.
TEST_F(Engraving_LedgerLineTests, undoAfterLedgerLineWasRemoved)
{
    MasterScore* score = ScoreRW::readScore(LEDGERLINE_DATA_DIR + u"chordBothSides.mscx");
    ASSERT_TRUE(score);
    score->doLayout();

    Chord* chord = firstChord(score);
    ASSERT_TRUE(chord);
    ASSERT_TRUE(ledgerLineAt(chord, -4));
    const double defaultLen = ledgerLineAt(chord, -4)->len();
    const double sp = chord->spatium();

    setOffsetLeft(score, ledgerLineAt(chord, -4), 2.0);

    // C6 -> B5: the upper ledger line is not needed any more
    moveNote(score, chord->upNote(), false);
    ASSERT_FALSE(ledgerLineAt(chord, -4));
    ASSERT_TRUE(ledgerLineAt(chord, -2));
    EXPECT_NEAR(ledgerLineAt(chord, -2)->len(), defaultLen, 1e-6);

    // undo the pitch change: the line is back, with its offset
    score->undoRedo(true, nullptr);
    ASSERT_TRUE(ledgerLineAt(chord, -4));
    EXPECT_NEAR(ledgerLineAt(chord, -4)->len(), defaultLen + 2.0 * sp, 1e-6);

    // undo the offset
    score->undoRedo(true, nullptr);
    ASSERT_TRUE(ledgerLineAt(chord, -4));
    EXPECT_NEAR(ledgerLineAt(chord, -4)->len(), defaultLen, 1e-6);
    EXPECT_TRUE(chord->ledgerLineOffsets().empty());

    // and redo both
    score->undoRedo(false, nullptr);
    EXPECT_NEAR(ledgerLineAt(chord, -4)->len(), defaultLen + 2.0 * sp, 1e-6);
    score->undoRedo(false, nullptr);
    EXPECT_FALSE(ledgerLineAt(chord, -4));
    EXPECT_EQ(chord->ledgerLineOffsets(-4).left, Spatium(2.0));

    delete score;
}

// Only the length offsets and the visibility of a ledger line are recorded for undo, and on the chord:
// nothing on the undo stack may point at an object that layout deletes
TEST_F(Engraving_LedgerLineTests, otherPropertiesAreNotRecorded)
{
    MasterScore* score = ScoreRW::readScore(LEDGERLINE_DATA_DIR + u"chordBothSides.mscx");
    ASSERT_TRUE(score);
    score->doLayout();

    Chord* chord = firstChord(score);
    ASSERT_TRUE(chord);
    LedgerLine* ledgerLine = ledgerLineAt(chord, -4);
    ASSERT_TRUE(ledgerLine);

    score->startCmd(TranslatableString::untranslatable("Engraving ledger line tests"));
    ledgerLine->undoChangeProperty(Pid::Z, 1);
    score->endCmd();

    EXPECT_TRUE(ledgerLine->generated());
    EXPECT_FALSE(score->undoStack()->canUndo());

    delete score;
}

// Dragging a handle goes the same way: one undo step on the chord, and the line stays a generated element
TEST_F(Engraving_LedgerLineTests, gripDragIsUndoable)
{
    MasterScore* score = ScoreRW::readScore(LEDGERLINE_DATA_DIR + u"chordBothSides.mscx");
    ASSERT_TRUE(score);
    score->doLayout();

    Chord* chord = firstChord(score);
    ASSERT_TRUE(chord);
    LedgerLine* ledgerLine = ledgerLineAt(chord, -4);
    ASSERT_TRUE(ledgerLine);
    const double defaultLen = ledgerLine->len();
    const double sp = chord->spatium();

    EditData ed;
    ed.curGrip = Grip::END;
    score->startCmd(TranslatableString::untranslatable("Engraving ledger line tests"));
    ledgerLine->startEditDrag(ed);
    ed.delta = PointF(1.0 * sp, 0.0);
    ledgerLine->editDrag(ed);
    ed.delta = PointF(0.5 * sp, 0.0);
    ledgerLine->editDrag(ed);
    ledgerLine->endEditDrag(ed);
    score->endCmd();

    ASSERT_TRUE(ledgerLineAt(chord, -4));
    EXPECT_EQ(chord->ledgerLineOffsets(-4).right, Spatium(1.5));
    EXPECT_NEAR(ledgerLineAt(chord, -4)->len(), defaultLen + 1.5 * sp, 1e-6);
    EXPECT_TRUE(ledgerLineAt(chord, -4)->generated());

    score->undoRedo(true, nullptr);
    EXPECT_TRUE(chord->ledgerLineOffsets().empty());
    EXPECT_NEAR(ledgerLineAt(chord, -4)->len(), defaultLen, 1e-6);
    EXPECT_FALSE(score->undoStack()->canUndo());

    score->undoRedo(false, nullptr);
    EXPECT_EQ(chord->ledgerLineOffsets(-4).right, Spatium(1.5));

    delete score;
}

TEST_F(Engraving_LedgerLineTests, clonedChordKeepsOffsets)
{
    MasterScore* score = ScoreRW::readScore(LEDGERLINE_DATA_DIR + u"chordBothSides.mscx");
    ASSERT_TRUE(score);
    score->doLayout();

    Chord* chord = firstChord(score);
    ASSERT_TRUE(chord);
    ASSERT_TRUE(ledgerLineAt(chord, -4));
    setOffsetLeft(score, ledgerLineAt(chord, -4), 1.5);

    toggleVisible(score, ledgerLineAt(chord, 12));

    Chord* copy = toChord(chord->clone());
    EXPECT_EQ(copy->ledgerLineOffsets(-4).left, Spatium(1.5));
    EXPECT_EQ(copy->ledgerLineOffsets().size(), 1u);
    EXPECT_EQ(copy->hiddenLedgerLines(), std::set<int> { 12 });
    delete copy;

    delete score;
}

// One ledger line can be made invisible on its own (V, or Visible in the inspector); the setting is kept on the chord
TEST_F(Engraving_LedgerLineTests, hiddenLineIsInvisibleAndUndoable)
{
    MasterScore* score = ScoreRW::readScore(LEDGERLINE_DATA_DIR + u"chordBothSides.mscx");
    ASSERT_TRUE(score);
    score->doLayout();

    Chord* chord = firstChord(score);
    ASSERT_TRUE(chord);
    ASSERT_TRUE(ledgerLineAt(chord, -4));
    const size_t lineCount = chord->ledgerLines().size();

    toggleVisible(score, ledgerLineAt(chord, -4));

    EXPECT_EQ(chord->hiddenLedgerLines(), std::set<int> { -4 });
    EXPECT_EQ(chord->ledgerLines().size(), lineCount);
    ASSERT_TRUE(ledgerLineAt(chord, -4));
    EXPECT_FALSE(ledgerLineAt(chord, -4)->visible());
    EXPECT_TRUE(ledgerLineAt(chord, -4)->generated());
    for (int line : { -2, 10, 12 }) {
        ASSERT_TRUE(ledgerLineAt(chord, line));
        EXPECT_TRUE(ledgerLineAt(chord, line)->visible());
    }

    score->undoRedo(true, nullptr);
    EXPECT_TRUE(chord->hiddenLedgerLines().empty());
    EXPECT_TRUE(ledgerLineAt(chord, -4)->visible());
    EXPECT_FALSE(score->undoStack()->canUndo());

    score->undoRedo(false, nullptr);
    EXPECT_FALSE(ledgerLineAt(chord, -4)->visible());

    // toggling the hidden line shows it again
    toggleVisible(score, ledgerLineAt(chord, -4));
    EXPECT_TRUE(chord->hiddenLedgerLines().empty());
    EXPECT_TRUE(ledgerLineAt(chord, -4)->visible());

    delete score;
}

// Like the offsets, the setting stays with its staff line while the line comes and goes with the notes
TEST_F(Engraving_LedgerLineTests, hiddenLineStaysOnItsStaffLine)
{
    MasterScore* score = ScoreRW::readScore(LEDGERLINE_DATA_DIR + u"chordBothSides.mscx");
    ASSERT_TRUE(score);
    score->doLayout();

    Chord* chord = firstChord(score);
    ASSERT_TRUE(chord);
    ASSERT_TRUE(ledgerLineAt(chord, -4));

    toggleVisible(score, ledgerLineAt(chord, -4));

    // C6 -> B5: the upper ledger line is not needed any more, the one under it stays visible
    moveNote(score, chord->upNote(), false);
    ASSERT_FALSE(ledgerLineAt(chord, -4));
    ASSERT_TRUE(ledgerLineAt(chord, -2));
    EXPECT_TRUE(ledgerLineAt(chord, -2)->visible());

    // undo the pitch change: the line is back, still hidden
    score->undoRedo(true, nullptr);
    ASSERT_TRUE(ledgerLineAt(chord, -4));
    EXPECT_FALSE(ledgerLineAt(chord, -4)->visible());
    EXPECT_TRUE(ledgerLineAt(chord, -2)->visible());

    delete score;
}

TEST_F(Engraving_LedgerLineTests, hiddenLinesSurviveSaveAndReload)
{
    MasterScore* score = ScoreRW::readScore(LEDGERLINE_DATA_DIR + u"chordBothSides.mscx");
    ASSERT_TRUE(score);
    score->doLayout();

    Chord* chord = firstChord(score);
    ASSERT_TRUE(chord);
    ASSERT_TRUE(ledgerLineAt(chord, -4));
    ASSERT_TRUE(ledgerLineAt(chord, 12));

    toggleVisible(score, ledgerLineAt(chord, -4));
    toggleVisible(score, ledgerLineAt(chord, 12));

    const std::filesystem::path saveDir = std::filesystem::temp_directory_path();
    const String saveName = String::fromStdString((saveDir / "musescore-hiddenLedgerLines-test.mscx").string());
    ASSERT_TRUE(ScoreRW::saveScore(score, saveName));
    delete score;

    MasterScore* restored = ScoreRW::readScore(saveName, true);
    ASSERT_TRUE(restored);
    restored->doLayout();

    Chord* restoredChord = firstChord(restored);
    ASSERT_TRUE(restoredChord);
    EXPECT_EQ(restoredChord->hiddenLedgerLines(), (std::set<int> { -4, 12 }));
    for (int line : { -4, -2, 10, 12 }) {
        ASSERT_TRUE(ledgerLineAt(restoredChord, line));
        EXPECT_EQ(ledgerLineAt(restoredChord, line)->visible(), line != -4 && line != 12);
    }

    delete restored;
}

TEST_F(Engraving_LedgerLineTests, offsetsSurviveSaveAndReload)
{
    MasterScore* score = ScoreRW::readScore(LEDGERLINE_DATA_DIR + u"chordBothSides.mscx");
    ASSERT_TRUE(score);
    score->doLayout();

    Chord* chord = firstChord(score);
    ASSERT_TRUE(chord);
    ASSERT_TRUE(ledgerLineAt(chord, -4));
    ASSERT_TRUE(ledgerLineAt(chord, 12));
    const double defaultLen = ledgerLineAt(chord, -4)->len();
    const double sp = chord->spatium();

    setOffsetLeft(score, ledgerLineAt(chord, -4), 3.0);
    score->startCmd(TranslatableString::untranslatable("Engraving ledger line tests"));
    ledgerLineAt(chord, 12)->undoChangeProperty(Pid::LEDGER_LINE_LENGTH_OFFSET_RIGHT, Spatium(-0.2));
    score->endCmd();

    const std::filesystem::path saveDir = std::filesystem::temp_directory_path();
    const String saveName = String::fromStdString((saveDir / "musescore-ledgerLineOffsets-test.mscx").string());
    ASSERT_TRUE(ScoreRW::saveScore(score, saveName));
    delete score;

    MasterScore* restored = ScoreRW::readScore(saveName, true);
    ASSERT_TRUE(restored);
    restored->doLayout();

    Chord* restoredChord = firstChord(restored);
    ASSERT_TRUE(restoredChord);
    EXPECT_EQ(restoredChord->ledgerLineOffsets().size(), 2u);
    EXPECT_EQ(restoredChord->ledgerLineOffsets(-4).left, Spatium(3.0));
    EXPECT_EQ(restoredChord->ledgerLineOffsets(12).right, Spatium(-0.2));
    ASSERT_TRUE(ledgerLineAt(restoredChord, -4));
    ASSERT_TRUE(ledgerLineAt(restoredChord, 12));
    EXPECT_NEAR(ledgerLineAt(restoredChord, -4)->len(), defaultLen + 3.0 * sp, 1e-6);
    EXPECT_NEAR(ledgerLineAt(restoredChord, 12)->len(), defaultLen - 0.2 * sp, 1e-6);

    delete restored;
}

// Earlier builds of the fork saved the offsets on the n-th <LedgerLine> of the chord
TEST_F(Engraving_LedgerLineTests, legacyOffsetsLandOnTheirStaffLine)
{
    MasterScore* score = ScoreRW::readScore(LEDGERLINE_DATA_DIR + u"legacyLedgerLines.mscx");
    ASSERT_TRUE(score);
    score->doLayout();

    Chord* chord = firstChord(score);
    ASSERT_TRUE(chord);
    ASSERT_EQ(chord->ledgerLines().size(), 4u);

    // third in layout order: the outer one of the two lines above the staff
    EXPECT_EQ(chord->ledgerLineOffsets().size(), 1u);
    EXPECT_EQ(chord->ledgerLineOffsets(-4).left, Spatium(3.0));

    ASSERT_TRUE(ledgerLineAt(chord, -4));
    ASSERT_TRUE(ledgerLineAt(chord, -2));
    EXPECT_NEAR(ledgerLineAt(chord, -4)->len() - ledgerLineAt(chord, -2)->len(), 3.0 * chord->spatium(), 1e-6);

    delete score;
}

static MasterScore* readInlineScore(const char* fileName, const std::string& measuresXml)
{
    const std::string xml
        = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
          "<museScore version=\"4.60\">\n"
          "  <Score>\n"
          "    <Division>480</Division>\n"
          "    <Style><Spatium>1.75</Spatium></Style>\n"
          "    <Part>\n"
          "      <Staff id=\"1\"><StaffType group=\"pitched\"><name>stdNormal</name></StaffType></Staff>\n"
          "      <trackName>Piano</trackName>\n"
          "      <Instrument><trackName>Piano</trackName><Channel><program value=\"0\"/></Channel></Instrument>\n"
          "    </Part>\n"
          "    <Staff id=\"1\">\n"
          + measuresXml
          + "    </Staff>\n"
            "  </Score>\n"
            "</museScore>\n";

    const std::filesystem::path path = std::filesystem::temp_directory_path() / fileName;
    {
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        out << xml;
    }
    MasterScore* score = ScoreRW::readScore(String::fromStdString(path.string()), true);
    std::error_code ec;
    std::filesystem::remove(path, ec);
    return score;
}

static std::string chordXml(const char* dur, const std::vector<std::pair<int, int> >& pitchTpc,
                            const char* stemDir = nullptr)
{
    std::string out = "<Chord><durationType>";
    out += dur;
    out += "</durationType>";
    if (stemDir) {
        out += "<StemDirection>";
        out += stemDir;
        out += "</StemDirection>";
    }
    for (const auto& [pitch, tpc] : pitchTpc) {
        out += "<Note><pitch>" + std::to_string(pitch) + "</pitch><tpc>" + std::to_string(tpc) + "</tpc></Note>";
    }
    out += "</Chord>";
    return out;
}

static std::vector<Chord*> measureVoiceChords(Measure* measure, track_idx_t track = 0)
{
    std::vector<Chord*> result;
    for (Segment* seg = measure->first(SegmentType::ChordRest); seg; seg = seg->next(SegmentType::ChordRest)) {
        if (EngravingItem* el = seg->element(track); el && el->isChord()) {
            result.push_back(toChord(el));
        }
    }
    return result;
}

TEST_F(Engraving_LedgerLineTests, autoCutSubOptionDefaultsAndAvoidLedgerLinesToggle)
{
    MasterScore* score = ScoreRW::readScore(LEDGERLINE_DATA_DIR + u"tightSixteenths.mscx");
    ASSERT_TRUE(score);
    score->doLayout();

    EXPECT_FALSE(score->style().styleB(Sid::ledgerLineAutoCut));
    EXPECT_TRUE(score->style().styleB(Sid::ledgerLineAutoCutAvoidLedgerLines));
    EXPECT_TRUE(score->style().styleB(Sid::ledgerLineAutoCutAvoidNoteheads));
    EXPECT_TRUE(score->style().styleB(Sid::ledgerLineAutoCutAvoidStems));

    const std::vector<double> gapsOff = neighbourGaps(score);
    ASSERT_FALSE(gapsOff.empty());
    EXPECT_LT(gapsOff.front(), 0.0);

    // Turning off all three sub-options leaves every ledger line uncut even with ledgerLineAutoCut on
    score->style().set(Sid::ledgerLineAutoCut, true);
    score->style().set(Sid::ledgerLineAutoCutAvoidLedgerLines, false);
    score->style().set(Sid::ledgerLineAutoCutAvoidNoteheads, false);
    score->style().set(Sid::ledgerLineAutoCutAvoidStems, false);
    score->setLayoutAll();
    score->doLayout();

    EXPECT_TRUE(cutSides(score).empty());
    const std::vector<double> gapsAllSubOff = neighbourGaps(score);
    ASSERT_EQ(gapsAllSubOff.size(), gapsOff.size());
    for (size_t i = 0; i < gapsAllSubOff.size(); ++i) {
        EXPECT_NEAR(gapsAllSubOff[i], gapsOff[i], 1e-6);
    }

    // Re-enabling avoidLedgerLines alone restores the ledger-to-ledger gap
    score->style().set(Sid::ledgerLineAutoCutAvoidLedgerLines, true);
    score->setLayoutAll();
    score->doLayout();

    const double padding = score->paddingTable().at(ElementType::LEDGER_LINE).at(ElementType::LEDGER_LINE);
    const std::vector<double> gapsLedgerOnly = neighbourGaps(score);
    ASSERT_FALSE(gapsLedgerOnly.empty());
    EXPECT_NEAR(gapsLedgerOnly.front(), 0.5 * padding, 1e-6);

    delete score;
}

TEST_F(Engraving_LedgerLineTests, autoCutAvoidsNeighbouringNoteheads)
{
    // Treble clef: F5(77)=line 0, G5(79)=line -1, A5(81)=line -2; D4(62)=line 9, C4(60)=line 10
    // M1: beat 1 has two-voice offset (V1 A5 left, V2 G5 right); beat 2 has shared-column unison (V1 A5, V2 A5)
    std::string m1 = "<Measure><voice><TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig>"
                     + chordXml("quarter", { { 81, 17 } })
                     + chordXml("quarter", { { 81, 17 } })
                     + "<Rest><durationType>half</durationType></Rest></voice>"
                       "<voice>"
                     + chordXml("quarter", { { 79, 15 } })
                     + chordXml("quarter", { { 81, 17 } })
                     + "<Rest><durationType>half</durationType></Rest></voice></Measure>";

    // M2: tight 32nd notes alternating space note and ledger-line note above (G5/A5) and below (D4/C4) the staff
    std::string m2 = "<Measure><voice>";
    for (int i = 0; i < 8; ++i) {
        m2 += chordXml("32nd", { { 79, 15 } }, "down");
        m2 += chordXml("32nd", { { 81, 17 } }, "down");
    }
    for (int i = 0; i < 8; ++i) {
        m2 += chordXml("32nd", { { 62, 16 } }, "up");
        m2 += chordXml("32nd", { { 60, 14 } }, "up");
    }
    m2 += "</voice></Measure>";

    // M3: tight 32nd notes with F5 (line 0, no vertical overlap with line -2) and A5 (line -2)
    std::string m3 = "<Measure><voice>";
    for (int i = 0; i < 16; ++i) {
        m3 += chordXml("32nd", { { 77, 13 } }, "down");
        m3 += chordXml("32nd", { { 81, 17 } }, "down");
    }
    m3 += "</voice></Measure>";

    // M4: same-chord seconds <G5 A5> with stem down and stem up (own notehead must not trigger cutting)
    std::string m4 = "<Measure><voice>"
                     + chordXml("quarter", { { 79, 15 }, { 81, 17 } }, "down")
                     + chordXml("quarter", { { 79, 15 }, { 81, 17 } }, "up")
                     + "<Rest><durationType>half</durationType></Rest></voice></Measure>";

    MasterScore* score = readInlineScore("musescore-ledgerAutoCut-noteheads.mscx", m1 + m2 + m3 + m4);
    ASSERT_TRUE(score);
    // Narrow printable width so 32nd-note measures are tightly spaced enough for ledger lines to reach adjacent noteheads
    score->style().set(Sid::pagePrintableWidth, 4.2);
    score->setLayoutAll();
    score->doLayout();

    const std::vector<double> positionsOff = chordRestSegmentPositions(score);
    const double sp = score->style().spatium();
    const double targetGap = score->style().styleD(Sid::ledgerLineAutoCutGapRatio)
                             * score->paddingTable().at(ElementType::LEDGER_LINE).at(ElementType::LEDGER_LINE);

    // Isolate notehead avoidance
    score->style().set(Sid::ledgerLineAutoCut, true);
    score->style().set(Sid::ledgerLineAutoCutAvoidLedgerLines, false);
    score->style().set(Sid::ledgerLineAutoCutAvoidNoteheads, true);
    score->style().set(Sid::ledgerLineAutoCutAvoidStems, false);
    score->setLayoutAll();
    score->doLayout();

    Measure* measure1 = score->firstMeasure();
    ASSERT_TRUE(measure1);
    Measure* measure2 = measure1->nextMeasure();
    ASSERT_TRUE(measure2);
    Measure* measure3 = measure2->nextMeasure();
    ASSERT_TRUE(measure3);
    Measure* measure4 = measure3->nextMeasure();
    ASSERT_TRUE(measure4);

    // M1 beat 1: V1 A5 (left) and V2 G5 (offset right) — A5's right extension is cut to clear G5's notehead
    {
        const std::vector<Chord*> v1 = measureVoiceChords(measure1, 0);
        const std::vector<Chord*> v2 = measureVoiceChords(measure1, 1);
        ASSERT_GE(v1.size(), 2u);
        ASSERT_GE(v2.size(), 2u);

        const LedgerLine* a5Line = ledgerLineAt(v1[0], -2);
        ASSERT_TRUE(a5Line);
        const Note* g5Note = v2[0]->upNote();
        ASSERT_TRUE(g5Note);
        const double g5Left = g5Note->pageX() + g5Note->ldata()->bbox().left();
        const double a5HeadsRight = automaticRight(a5Line) - a5Line->ldata()->defaultExtension;
        const double expectedKept = std::clamp(g5Left - a5HeadsRight - targetGap, 0.0, a5Line->ldata()->defaultExtension);
        EXPECT_GT(a5Line->ldata()->autoCutRight, 0.0);
        EXPECT_NEAR(a5Line->ldata()->autoCutRight, a5Line->ldata()->defaultExtension - expectedKept, 1e-6);
        EXPECT_DOUBLE_EQ(a5Line->ldata()->autoCutLeft, 0.0);

        // Beat 2: unison V1 A5 and V2 A5 share a column, neither side is cut
        const LedgerLine* u1 = ledgerLineAt(v1[1], -2);
        const LedgerLine* u2 = ledgerLineAt(v2[1], -2);
        ASSERT_TRUE(u1);
        ASSERT_TRUE(u2);
        EXPECT_DOUBLE_EQ(u1->ldata()->autoCutLeft, 0.0);
        EXPECT_DOUBLE_EQ(u1->ldata()->autoCutRight, 0.0);
        EXPECT_DOUBLE_EQ(u2->ldata()->autoCutLeft, 0.0);
        EXPECT_DOUBLE_EQ(u2->ldata()->autoCutRight, 0.0);
    }

    // M2: tight G5/A5 above staff and D4/C4 below staff cut facing extensions against neighbouring noteheads
    {
        const std::vector<Chord*> m2Chords = measureVoiceChords(measure2, 0);
        ASSERT_EQ(m2Chords.size(), 32u);
        size_t cutAboveCount = 0;
        size_t cutBelowCount = 0;
        for (size_t i = 1; i < 16; i += 2) {
            const LedgerLine* line = ledgerLineAt(m2Chords[i], -2);
            ASSERT_TRUE(line);
            const Note* prevNote = m2Chords[i - 1]->upNote();
            const double prevRight = prevNote->pageX() + prevNote->ldata()->bbox().right();
            if (line->ldata()->autoCutLeft > 0.0) {
                ++cutAboveCount;
                const double headsLeft = automaticLeft(line) + line->ldata()->defaultExtension;
                const double expectedLeft = std::min(headsLeft, prevRight + targetGap);
                EXPECT_NEAR(line->pageX(), expectedLeft, 1e-5);
            }
        }
        for (size_t i = 17; i < 32; i += 2) {
            const LedgerLine* line = ledgerLineAt(m2Chords[i], 10);
            ASSERT_TRUE(line);
            const Note* prevNote = m2Chords[i - 1]->downNote();
            const double prevRight = prevNote->pageX() + prevNote->ldata()->bbox().right();
            if (line->ldata()->autoCutLeft > 0.0) {
                ++cutBelowCount;
                const double headsLeft = automaticLeft(line) + line->ldata()->defaultExtension;
                const double expectedLeft = std::min(headsLeft, prevRight + targetGap);
                EXPECT_NEAR(line->pageX(), expectedLeft, 1e-5);
            }
        }
        EXPECT_GT(cutAboveCount, 0u);
        EXPECT_GT(cutBelowCount, 0u);
    }

    // M3: F5 (line 0) does not vertically overlap line -2, so A5 is never cut
    for (const Chord* chord : measureVoiceChords(measure3, 0)) {
        for (const LedgerLine* line : chord->ledgerLines()) {
            EXPECT_DOUBLE_EQ(line->ldata()->autoCutLeft, 0.0);
            EXPECT_DOUBLE_EQ(line->ldata()->autoCutRight, 0.0);
        }
    }

    // M4: same-chord seconds <G5 A5> are never cut by their own displaced notehead
    for (const Chord* chord : measureVoiceChords(measure4, 0)) {
        for (const LedgerLine* line : chord->ledgerLines()) {
            EXPECT_DOUBLE_EQ(line->ldata()->autoCutLeft, 0.0);
            EXPECT_DOUBLE_EQ(line->ldata()->autoCutRight, 0.0);
        }
    }

    // No note moved
    const std::vector<double> positionsOn = chordRestSegmentPositions(score);
    ASSERT_EQ(positionsOn.size(), positionsOff.size());
    for (size_t i = 0; i < positionsOn.size(); ++i) {
        EXPECT_NEAR(positionsOn[i], positionsOff[i], 1e-6);
    }

    // MinExtension caps the cut on notehead-avoided lines
    const double minExt = 0.2 * sp;
    score->style().set(Sid::ledgerLineAutoCutMinExtension, Spatium(minExt / sp));
    score->setLayoutAll();
    score->doLayout();
    {
        const Chord* a5 = measureVoiceChords(measure1, 0).front();
        const LedgerLine* a5Line = ledgerLineAt(a5, -2);
        ASSERT_TRUE(a5Line);
        const double kept = a5Line->ldata()->defaultExtension - a5Line->ldata()->autoCutRight;
        EXPECT_GE(kept, minExt - 1e-6);
    }

    // Turning off avoidNoteheads restores all ledger lines to uncut
    score->style().set(Sid::ledgerLineAutoCutMinExtension, Spatium(0.0));
    score->style().set(Sid::ledgerLineAutoCutAvoidNoteheads, false);
    score->setLayoutAll();
    score->doLayout();

    for (Measure* m = score->firstMeasure(); m; m = m->nextMeasure()) {
        for (Segment* seg = m->first(SegmentType::ChordRest); seg; seg = seg->next(SegmentType::ChordRest)) {
            for (EngravingItem* el : seg->elist()) {
                if (!el || !el->isChord()) {
                    continue;
                }
                for (const LedgerLine* line : toChord(el)->ledgerLines()) {
                    EXPECT_DOUBLE_EQ(line->ldata()->autoCutLeft, 0.0);
                    EXPECT_DOUBLE_EQ(line->ldata()->autoCutRight, 0.0);
                }
            }
        }
    }

    delete score;
}

TEST_F(Engraving_LedgerLineTests, autoCutAvoidsNeighbouringStems)
{
    // Treble clef: F5(77)=line 0, C6(84)=line -4 (ledger lines -2 and -4); B4(71)=line 4, C4(60)=line 10
    // M1: above staff — F5 (line 0, stem up crosses lines -2 and -4) beamed with C6 (line -4, stem up)
    std::string m1 = "<Measure><voice><TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig>";
    for (int i = 0; i < 16; ++i) {
        m1 += chordXml("32nd", { { 77, 13 } }, "up");
        m1 += chordXml("32nd", { { 84, 14 } }, "up");
    }
    m1 += "</voice></Measure>";

    // M2: below staff — B4 (line 4, stem down crosses line 10) beamed with C4 (line 10, stem down)
    std::string m2 = "<Measure><voice>";
    for (int i = 0; i < 16; ++i) {
        m2 += chordXml("32nd", { { 71, 19 } }, "down");
        m2 += chordXml("32nd", { { 60, 14 } }, "down");
    }
    m2 += "</voice></Measure>";

    // M3: negative cases — F5 with stem DOWN (stem starts at line 0 and goes down, never reaching -2/-4)
    // next to C6, plus single chord <F5 C6> with its own stem UP
    std::string m3 = "<Measure><voice>";
    for (int i = 0; i < 8; ++i) {
        m3 += chordXml("32nd", { { 77, 13 } }, "down");
        m3 += chordXml("32nd", { { 84, 14 } }, "down");
    }
    m3 += chordXml("quarter", { { 77, 13 }, { 84, 14 } }, "up");
    m3 += "<Rest><durationType>quarter</durationType></Rest></voice></Measure>";

    MasterScore* score = readInlineScore("musescore-ledgerAutoCut-stems.mscx", m1 + m2 + m3);
    ASSERT_TRUE(score);
    // Narrow printable width so 32nd-note measures are tightly spaced enough for ledger lines to reach adjacent stems
    score->style().set(Sid::pagePrintableWidth, 4.2);
    score->setLayoutAll();
    score->doLayout();

    // Auto-beams ignore individual chord stemDirection; set beam directions explicitly for M1 (up), M2 (down), M3 (down)
    auto setMeasureBeamDirection = [](Measure* m, DirectionV dir) {
        for (Chord* c : measureVoiceChords(m, 0)) {
            if (Beam* b = c->beam()) {
                b->setDirection(dir);
            }
        }
    };
    setMeasureBeamDirection(score->firstMeasure(), DirectionV::UP);
    setMeasureBeamDirection(score->firstMeasure()->nextMeasure(), DirectionV::DOWN);
    setMeasureBeamDirection(score->firstMeasure()->nextMeasure()->nextMeasure(), DirectionV::DOWN);
    score->setLayoutAll();
    score->doLayout();

    const std::vector<double> positionsOff = chordRestSegmentPositions(score);
    const double sp = score->style().spatium();
    const double targetGap = score->style().styleD(Sid::ledgerLineAutoCutGapRatio)
                             * score->paddingTable().at(ElementType::LEDGER_LINE).at(ElementType::LEDGER_LINE);

    // Isolate stem avoidance
    score->style().set(Sid::ledgerLineAutoCut, true);
    score->style().set(Sid::ledgerLineAutoCutAvoidLedgerLines, false);
    score->style().set(Sid::ledgerLineAutoCutAvoidNoteheads, false);
    score->style().set(Sid::ledgerLineAutoCutAvoidStems, true);
    score->setLayoutAll();
    score->doLayout();

    Measure* measure1 = score->firstMeasure();
    ASSERT_TRUE(measure1);
    Measure* measure2 = measure1->nextMeasure();
    ASSERT_TRUE(measure2);
    Measure* measure3 = measure2->nextMeasure();
    ASSERT_TRUE(measure3);

    auto stemLeftEdge = [](const Stem* stem) {
        const LineF line = stem->ldata()->line;
        return stem->pageX() + std::min(line.p1().x(), line.p2().x()) - stem->lineWidthMag() * 0.5;
    };
    auto stemRightEdge = [](const Stem* stem) {
        const LineF line = stem->ldata()->line;
        return stem->pageX() + std::max(line.p1().x(), line.p2().x()) + stem->lineWidthMag() * 0.5;
    };

    // M1: C6's lines -2 and -4 are shortened on the left to clear F5's upward stem
    {
        const std::vector<Chord*> chords = measureVoiceChords(measure1, 0);
        ASSERT_EQ(chords.size(), 32u);
        ASSERT_TRUE(chords[0]->up());
        size_t cutLine2 = 0;
        size_t cutLine4 = 0;
        for (size_t i = 1; i < chords.size(); i += 2) {
            const Stem* prevStem = chords[i - 1]->stem();
            ASSERT_TRUE(prevStem);
            const double prevStemRight = stemRightEdge(prevStem);
            for (int lineNo : { -2, -4 }) {
                const LedgerLine* ll = ledgerLineAt(chords[i], lineNo);
                ASSERT_TRUE(ll);
                if (ll->ldata()->autoCutLeft > 0.0) {
                    if (lineNo == -2) {
                        ++cutLine2;
                    } else {
                        ++cutLine4;
                    }
                    const double headsLeft = automaticLeft(ll) + ll->ldata()->defaultExtension;
                    const double expectedLeft = std::min(headsLeft, prevStemRight + targetGap);
                    EXPECT_NEAR(ll->pageX(), expectedLeft, 1e-5);
                }
            }
        }
        EXPECT_GT(cutLine2, 0u);
        EXPECT_GT(cutLine4, 0u);
    }

    // M2: C4's line 10 is shortened on the right to clear the following B4's downward stem
    {
        const std::vector<Chord*> chords = measureVoiceChords(measure2, 0);
        ASSERT_EQ(chords.size(), 32u);
        ASSERT_FALSE(chords[0]->up());
        size_t cutBelow = 0;
        for (size_t i = 1; i + 1 < chords.size(); i += 2) {
            const Stem* nextStem = chords[i + 1]->stem();
            ASSERT_TRUE(nextStem);
            const double nextStemLeft = stemLeftEdge(nextStem);
            const LedgerLine* ll = ledgerLineAt(chords[i], 10);
            ASSERT_TRUE(ll);
            if (ll->ldata()->autoCutRight > 0.0) {
                ++cutBelow;
                const double headsRight = automaticRight(ll) - ll->ldata()->defaultExtension;
                const double expectedRight = std::max(headsRight, nextStemLeft - targetGap);
                EXPECT_NEAR(ll->pageX() + ll->len(), expectedRight, 1e-5);
            }
        }
        EXPECT_GT(cutBelow, 0u);
    }

    // M3: F5 with stem DOWN does not reach lines -2/-4, and <F5 C6>'s own stem UP does not cut its own lines
    for (const Chord* chord : measureVoiceChords(measure3, 0)) {
        for (const LedgerLine* line : chord->ledgerLines()) {
            EXPECT_DOUBLE_EQ(line->ldata()->autoCutLeft, 0.0);
            EXPECT_DOUBLE_EQ(line->ldata()->autoCutRight, 0.0);
        }
    }

    // No note moved
    const std::vector<double> positionsOn = chordRestSegmentPositions(score);
    ASSERT_EQ(positionsOn.size(), positionsOff.size());
    for (size_t i = 0; i < positionsOn.size(); ++i) {
        EXPECT_NEAR(positionsOn[i], positionsOff[i], 1e-6);
    }

    // Larger minGap widens the clearance from neighbouring stems; minExtension caps the cut
    const double biggerGap = 0.25 * sp;
    score->style().set(Sid::ledgerLineAutoCutMinGap, Spatium(biggerGap / sp));
    score->setLayoutAll();
    score->doLayout();
    {
        const std::vector<Chord*> chords = measureVoiceChords(measure1, 0);
        const LedgerLine* ll = ledgerLineAt(chords[1], -2);
        ASSERT_TRUE(ll);
        const double prevStemRight = stemRightEdge(chords[0]->stem());
        const double headsLeft = automaticLeft(ll) + ll->ldata()->defaultExtension;
        EXPECT_NEAR(ll->pageX(), std::min(headsLeft, prevStemRight + biggerGap), 1e-5);
    }

    const double minExt = 0.25 * sp;
    score->style().set(Sid::ledgerLineAutoCutMinExtension, Spatium(minExt / sp));
    score->setLayoutAll();
    score->doLayout();
    {
        const std::vector<Chord*> chords = measureVoiceChords(measure1, 0);
        const LedgerLine* ll = ledgerLineAt(chords[1], -2);
        ASSERT_TRUE(ll);
        EXPECT_GE(ll->ldata()->defaultExtension - ll->ldata()->autoCutLeft, minExt - 1e-6);
    }

    // Turning off avoidStems restores all cuts to 0
    score->style().set(Sid::ledgerLineAutoCutMinGap, Spatium(0.0));
    score->style().set(Sid::ledgerLineAutoCutMinExtension, Spatium(0.0));
    score->style().set(Sid::ledgerLineAutoCutAvoidStems, false);
    score->setLayoutAll();
    score->doLayout();

    for (Measure* m = score->firstMeasure(); m; m = m->nextMeasure()) {
        for (const Chord* chord : measureVoiceChords(m, 0)) {
            for (const LedgerLine* line : chord->ledgerLines()) {
                EXPECT_DOUBLE_EQ(line->ldata()->autoCutLeft, 0.0);
                EXPECT_DOUBLE_EQ(line->ldata()->autoCutRight, 0.0);
            }
        }
    }

    delete score;
}
