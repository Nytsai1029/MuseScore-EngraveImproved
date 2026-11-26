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
#include <gmock/gmock.h>

#include <memory>

#include "modularity/ioc.h"

#include "engraving/dom/chord.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/measure.h"
#include "engraving/dom/mscore.h"
#include "engraving/dom/note.h"
#include "engraving/dom/rest.h"
#include "engraving/dom/segment.h"
#include "engraving/dom/undo.h"

#include "notation/internal/engravemode.h"
#include "notation/internal/notation.h"
#include "notation/view/engravingoptions/engravingpreviewrenderer.h"

#include "mocks/notationconfigurationmock.h"

using namespace mu;
using namespace mu::notation;
using namespace mu::engraving;
using namespace muse;

using ::testing::NiceMock;
using ::testing::Return;

class Notation_NoteSpacingTests : public ::testing::Test
{
protected:
    void SetUp() override
    {
        m_useRead302 = MScore::useRead302InTestMode;
        MScore::useRead302InTestMode = false;

        m_config = std::make_shared<NiceMock<NotationConfigurationMock> >();
        ON_CALL(*m_config, canvasOrientation()).WillByDefault(Return(ValCh<muse::Orientation>()));
        modularity::globalIoc()->registerExport<INotationConfiguration>("utests", m_config);
    }

    void TearDown() override
    {
        modularity::globalIoc()->unregister<INotationConfiguration>("utests");
        MScore::useRead302InTestMode = m_useRead302;
    }

    bool m_useRead302 = true;
    std::shared_ptr<NiceMock<NotationConfigurationMock> > m_config;
};

TEST_F(Notation_NoteSpacingTests, NudgeLeadingSpaceChangesLeadingSpaceNotOffsetInOneUndoStep)
{
    EngravingPreviewRenderer renderer(nullptr);
    ASSERT_TRUE(renderer.setMusic(QStringLiteral("c''4 <e'' g''>4 r2")));

    MasterScore* score = const_cast<MasterScore*>(renderer.score());
    ASSERT_TRUE(score);
    score->doLayout();

    Measure* m = score->firstMeasure();
    ASSERT_TRUE(m);

    Chord* secondChord = nullptr;
    Rest* rest = nullptr;
    int chordCount = 0;
    for (Segment* s = m->first(SegmentType::ChordRest); s; s = s->next(SegmentType::ChordRest)) {
        EngravingItem* e = s->element(0);
        if (e && e->isChord()) {
            if (++chordCount == 2) {
                secondChord = toChord(e);
            }
        } else if (e && e->isRest()) {
            rest = toRest(e);
        }
    }
    ASSERT_TRUE(secondChord && secondChord->notes().size() == 2u);
    ASSERT_TRUE(rest);

    Notation notation(nullptr, score);
    INotationInteractionPtr interaction = notation.interaction();
    ASSERT_TRUE(interaction);

    Note* n1 = secondChord->notes().at(0);
    Note* n2 = secondChord->notes().at(1);
    Segment* chordSeg = secondChord->segment();
    ASSERT_TRUE(n1 && n2 && chordSeg);

    // Select BOTH notes of the chord: leading space must change ONCE, not twice
    interaction->select({ n1, n2 }, SelectType::REPLACE, 0);
    ASSERT_FALSE(score->undoStack()->canUndo());

    interaction->nudgeLeadingSpace(MoveDirection::Right, 0.5);

    EXPECT_NEAR(chordSeg->extraLeadingSpace().val(), 0.5, 1e-6);
    EXPECT_DOUBLE_EQ(secondChord->offset().x(), 0.0);
    EXPECT_DOUBLE_EQ(secondChord->offset().y(), 0.0);
    EXPECT_DOUBLE_EQ(n1->offset().x(), 0.0);
    EXPECT_DOUBLE_EQ(n2->offset().x(), 0.0);
    EXPECT_TRUE(score->undoStack()->canUndo());

    // Single undo restores LEADING_SPACE completely
    interaction->undo();
    EXPECT_NEAR(chordSeg->extraLeadingSpace().val(), 0.0, 1e-6);
    EXPECT_FALSE(score->undoStack()->canUndo());

    // Left nudge at floor (autoplace ON, already 0.0) does not push an empty undo step
    interaction->nudgeLeadingSpace(MoveDirection::Left, 0.5);
    EXPECT_NEAR(chordSeg->extraLeadingSpace().val(), 0.0, 1e-6);
    EXPECT_FALSE(score->undoStack()->canUndo());

    // Rest: nudging right changes rest's segment LEADING_SPACE, not Rest::OFFSET
    interaction->select({ rest }, SelectType::REPLACE, 0);
    interaction->nudgeLeadingSpace(MoveDirection::Right, 0.25);
    EXPECT_NEAR(rest->segment()->extraLeadingSpace().val(), 0.25, 1e-6);
    EXPECT_DOUBLE_EQ(rest->offset().x(), 0.0);
    EXPECT_TRUE(score->undoStack()->canUndo());

    interaction->undo();
    EXPECT_NEAR(rest->segment()->extraLeadingSpace().val(), 0.0, 1e-6);
    EXPECT_FALSE(score->undoStack()->canUndo());
}

TEST_F(Notation_NoteSpacingTests, StepEngraveNudgeCyclesThroughChipValues)
{
    // Coarser: 0.01 -> 0.1 -> 1.0 -> stays at 1.0
    EXPECT_DOUBLE_EQ(stepEngraveNudge(0.01, true), 0.1);
    EXPECT_DOUBLE_EQ(stepEngraveNudge(0.1, true), 1.0);
    EXPECT_DOUBLE_EQ(stepEngraveNudge(1.0, true), 1.0);

    // Finer: 1.0 -> 0.1 -> 0.01 -> stays at 0.01
    EXPECT_DOUBLE_EQ(stepEngraveNudge(1.0, false), 0.1);
    EXPECT_DOUBLE_EQ(stepEngraveNudge(0.1, false), 0.01);
    EXPECT_DOUBLE_EQ(stepEngraveNudge(0.01, false), 0.01);

    // Intermediate values snap to the neighbouring chip
    EXPECT_DOUBLE_EQ(stepEngraveNudge(0.25, false), 0.1);
    EXPECT_DOUBLE_EQ(stepEngraveNudge(0.25, true), 1.0);
}
