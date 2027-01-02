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

#include "dom/chord.h"
#include "dom/chordline.h"
#include "dom/factory.h"
#include "dom/guitarbend.h"
#include "dom/masterscore.h"
#include "dom/mscore.h"
#include "dom/note.h"

#include "style/styledef.h"

#include "utils/scorerw.h"

using namespace mu;
using namespace mu::engraving;

static const String LAYOUTLIMITS_DATA_DIR(u"layoutlimits_data/");

//! NOTE Style values at the ends of what Engraving Options offers
class Engraving_LayoutLimitsTests : public ::testing::Test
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

static Note* noteAt(MasterScore* score, const Fraction& tick)
{
    return toChord(score->findCR(tick, 0))->upNote();
}

static ChordLine* addChordLine(MasterScore* score, Note* note, ChordLineType type)
{
    Chord* chord = note->chord();
    ChordLine* line = Factory::createChordLine(chord);
    line->setChordLineType(type);
    line->setTrack(chord->track());
    line->setParent(chord);
    line->setNote(note);
    score->startCmd(TranslatableString::untranslatable("Add chord line test"));
    score->undoAddElement(line);
    score->endCmd();
    return line;
}

/**
 * @TEST_CASE chordLineStaysBesideItsNote
 * @details A fall, doit, plop, or scoop keeps its distance to the note when it begins above or below everything in
 *          the chord
 */
TEST_F(Engraving_LayoutLimitsTests, chordLineStaysBesideItsNote)
{
    const Fraction stemDown(0, 1);
    const Fraction stemUp(2, 4);

    for (ChordLineType type : { ChordLineType::FALL, ChordLineType::DOIT, ChordLineType::PLOP, ChordLineType::SCOOP }) {
        for (const Fraction& tick : { stemDown, stemUp }) {
            MasterScore* score = ScoreRW::readScore(LAYOUTLIMITS_DATA_DIR + u"quarters.mscx");
            ASSERT_TRUE(score);
            Note* note = noteAt(score, tick);
            const ChordLine* line = addChordLine(score, note, type);
            const double spatium = score->style().spatium();
            const double distance = score->style().styleS(Sid::chordlineNoteDistance).val() * spatium;

            for (double offset : { 0.0, 0.25, 0.5, 0.75, 1.0 }) {
                score->style().set(Sid::chordlineVerticalOffset, Spatium(offset));
                score->doLayout();

                const RectF head = note->ldata()->bbox().translated(note->pos());
                const double expected = line->isToTheLeft() ? head.left() - distance : head.right() + distance;
                EXPECT_NEAR(line->pos().x() / spatium, expected / spatium, 0.02)
                    << "type " << int(type) << ", tick " << tick.ticks() << ", offset " << offset;
            }

            delete score;
        }
    }
}

/**
 * @TEST_CASE guitarBendBetweenNotesOnOneLineHasAShape
 * @details In the first pass of the layout all notes stand at x = 0, so that a bend which doesn't move in from its
 *          notes has no length there
 */
TEST_F(Engraving_LayoutLimitsTests, guitarBendBetweenNotesOnOneLineHasAShape)
{
    MasterScore* score = ScoreRW::readScore(LAYOUTLIMITS_DATA_DIR + u"quarters.mscx");
    ASSERT_TRUE(score);
    Note* startNote = noteAt(score, Fraction(0, 1));
    Note* endNote = noteAt(score, Fraction(1, 4));
    ASSERT_EQ(startNote->line(), endNote->line());

    score->startCmd(TranslatableString::untranslatable("Add bend test"));
    GuitarBend* bend = score->addGuitarBend(GuitarBendType::BEND, startNote, endNote);
    score->endCmd();
    ASSERT_TRUE(bend);

    score->style().set(Sid::guitarBendNoteHorizontalIndent, Spatium(0.0));
    score->doLayout();

    const GuitarBendSegment* segment = toGuitarBendSegment(bend->frontSegment());
    const PointF vertex = segment->ldata()->vertexPoint();
    EXPECT_GT(segment->pos2().x(), 0.0);
    EXPECT_NEAR(vertex.x(), 0.5 * segment->pos2().x(), 1e-6);
    EXPECT_GT(std::abs(vertex.y()), 0.0);

    delete score;
}
