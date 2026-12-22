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
#include "notation/internal/notationnotespacing.h"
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

// The columns of a measure, as the note spacing tool sees them
static std::vector<Segment*> columnsOf(MasterScore* score)
{
    std::vector<Segment*> columns;
    for (Segment* s = score->firstMeasure()->first(SegmentType::ChordRest); s; s = s->next(SegmentType::ChordRest)) {
        if (s->isColumn()) {
            columns.push_back(s);
        }
    }
    return columns;
}

static std::vector<double> placesOf(const std::vector<Segment*>& columns)
{
    std::vector<double> places;
    for (const Segment* column : columns) {
        places.push_back(column->pageX());
    }
    return places;
}

static PointF handlePos(const MasterScore* score, const Segment* column)
{
    return column->canvasPos() + PointF(0.5 * score->noteHeadWidth(), 2.0 * column->spatium());
}

TEST_F(Notation_NoteSpacingTests, ColumnOnItsOwnSnapsToAnEvenSpacingAndMovesNothingElse)
{
    EngravingPreviewRenderer renderer(nullptr);
    ASSERT_TRUE(renderer.setMusic(QStringLiteral("c''8 d''8 e''8 f''8 g''2")));
    MasterScore* score = const_cast<MasterScore*>(renderer.score());
    score->doLayout();

    Notation notation(nullptr, score);
    INotationInteractionPtr interaction = notation.interaction();
    INotationNoteSpacingPtr spacing = interaction->noteSpacing();
    ASSERT_TRUE(spacing);

    const std::vector<Segment*> columns = columnsOf(score);
    ASSERT_EQ(columns.size(), 5u);
    const std::vector<double> before = placesOf(columns);
    const double sp = columns.front()->spatium();

    // The notes of the column get selected
    ASSERT_TRUE(spacing->selectColumnAt(handlePos(score, columns[1]), 0.1 * sp, INotationNoteSpacing::ColumnSelectType::Replace));
    EXPECT_EQ(interaction->selection()->element(), toChord(columns[1]->element(0))->upNote());

    // Away from the even place, it stays where the pointer is
    INotationNoteSpacing::DragOptions options;
    options.columnOnly = true;
    options.snapDistance = 0.2 * sp;
    spacing->drag(0.7 * sp, options);
    EXPECT_TRUE(spacing->isDragStarted());
    EXPECT_NEAR(columns[1]->pageX(), before[1] + 0.7 * sp, 1e-6);

    // Near it, it goes there: as far from the note before as from the one after
    const double even = 0.5 * (before[0] + before[2]) - before[1];
    spacing->drag(even + 0.15 * sp, options);
    EXPECT_NEAR(columns[1]->pageX() - columns[0]->pageX(), columns[2]->pageX() - columns[1]->pageX(), 1e-6);

    // Without snapping it does not
    options.snapDistance = 0.0;
    spacing->drag(even + 0.15 * sp, options);
    EXPECT_NEAR(columns[1]->pageX(), before[1] + even + 0.15 * sp, 1e-6);
    spacing->endDrag();
    EXPECT_FALSE(spacing->isDragStarted());

    std::vector<double> after = placesOf(columns);
    for (size_t i : { 0, 2, 3, 4 }) {
        EXPECT_NEAR(after[i], before[i], 1e-6) << i;
    }

    // One step to undo
    interaction->undo();
    EXPECT_FALSE(score->undoStack()->canUndo());
    after = placesOf(columns);
    for (size_t i = 0; i < before.size(); ++i) {
        EXPECT_NEAR(after[i], before[i], 1e-6) << i;
    }
}

// Unless it is moved on its own, a column takes what follows along, so only the distance before it changes
TEST_F(Notation_NoteSpacingTests, DraggedColumnTakesTheNextOnesAlong)
{
    EngravingPreviewRenderer renderer(nullptr);
    ASSERT_TRUE(renderer.setMusic(QStringLiteral("c''8 d''8 e''8 f''8 g''2")));
    MasterScore* score = const_cast<MasterScore*>(renderer.score());
    score->doLayout();

    Notation notation(nullptr, score);
    INotationNoteSpacingPtr spacing = notation.interaction()->noteSpacing();
    const std::vector<Segment*> columns = columnsOf(score);
    ASSERT_EQ(columns.size(), 5u);
    const double sp = columns.front()->spatium();
    const Measure* measure = score->firstMeasure();

    auto distances = [&columns, measure]() {
        std::vector<double> between;
        for (size_t i = 1; i < columns.size(); ++i) {
            between.push_back(columns[i]->x() - columns[i - 1]->x());
        }
        between.push_back(measure->width() - columns.back()->x());
        return between;
    };
    const std::vector<double> before = distances();

    // The last one too: the measure gets wider
    INotationNoteSpacing::DragOptions options;
    for (size_t moved : { 1, 4 }) {
        const double width = measure->width();
        ASSERT_TRUE(spacing->selectColumnAt(handlePos(score, columns[moved]), 0.1 * sp,
                                            INotationNoteSpacing::ColumnSelectType::Replace));
        for (int step = 1; step <= 3; ++step) {
            spacing->drag(0.3 * step * sp, options);
        }
        spacing->endDrag();
        const std::vector<double> after = distances();
        for (size_t i = 0; i < before.size(); ++i) {
            EXPECT_NEAR(after[i], before[i] + (i == moved - 1 ? 0.9 * sp : 0.0), 1e-6)
                << "column " << moved << ", " << i;
        }
        EXPECT_NEAR(measure->width(), width + 0.9 * sp, 1e-6);

        // So does a step with the arrow keys
        spacing->nudge(MoveDirection::Left, 0.9, false);
        const std::vector<double> back = distances();
        for (size_t i = 0; i < before.size(); ++i) {
            EXPECT_NEAR(back[i], before[i], 1e-6) << "column " << moved << ", " << i;
        }
    }

    // It snaps to the distance after it, which does not change
    ASSERT_TRUE(spacing->selectColumnAt(handlePos(score, columns[1]), 0.1 * sp,
                                        INotationNoteSpacing::ColumnSelectType::Replace));
    spacing->nudge(MoveDirection::Right, 1.0, false);
    options.snapDistance = 0.2 * sp;
    const double even = before[1] - distances()[0];
    spacing->drag(even + 0.15 * sp, options);
    EXPECT_NEAR(distances()[0], before[1], 1e-6);
    EXPECT_NEAR(distances()[1], before[1], 1e-6);
    spacing->endDrag();
}

TEST_F(Notation_NoteSpacingTests, SpaceEvenlyFollowsTheStemsOfACrossStaffBeam)
{
    EngravingPreviewRenderer renderer(nullptr);
    ASSERT_TRUE(renderer.setMusic(QStringLiteral("\\staves 2 << { \\staff 2 c'16[ \\crossStaff up g'16 \\crossStaff off c'16 "
                                                 "\\crossStaff up g'16] } \\\\ { \\staff 2 g16 r8. } >>")));
    MasterScore* score = const_cast<MasterScore*>(renderer.score());
    score->doLayout();

    Notation notation(nullptr, score);
    INotationInteractionPtr interaction = notation.interaction();
    INotationNoteSpacingPtr spacing = interaction->noteSpacing();

    const std::vector<Segment*> columns = columnsOf(score);
    ASSERT_EQ(columns.size(), 4u);
    const std::vector<double> before = placesOf(columns);
    const double sp = columns.front()->spatium();
    const double gap = NotationNoteSpacing::gap(columns[0], columns[1]);
    EXPECT_GT(std::abs(NotationNoteSpacing::gap(columns[1], columns[2]) - gap), 0.1 * sp);

    // From the first column to the last one
    EXPECT_FALSE(spacing->canSpaceEvenly());
    ASSERT_TRUE(spacing->selectColumnAt(handlePos(score, columns[0]), 0.1 * sp, INotationNoteSpacing::ColumnSelectType::Replace));
    ASSERT_TRUE(spacing->selectColumnAt(handlePos(score, columns[3]), 0.1 * sp, INotationNoteSpacing::ColumnSelectType::Range));
    ASSERT_TRUE(spacing->canSpaceEvenly());
    spacing->spaceEvenly();

    const double even = NotationNoteSpacing::gap(columns[0], columns[1]);
    EXPECT_NEAR(NotationNoteSpacing::gap(columns[1], columns[2]), even, 1e-6);
    EXPECT_NEAR(NotationNoteSpacing::gap(columns[2], columns[3]), even, 1e-6);
    EXPECT_NEAR(columns[0]->pageX(), before[0], 1e-6);
    EXPECT_NEAR(columns[3]->pageX(), before[3], 1e-6);

    ASSERT_TRUE(spacing->canResetSpacing());
    spacing->resetSpacing();
    EXPECT_FALSE(spacing->canResetSpacing());
    const std::vector<double> after = placesOf(columns);
    for (size_t i = 0; i < before.size(); ++i) {
        EXPECT_NEAR(after[i], before[i], 1e-6) << i;
    }
}

TEST_F(Notation_NoteSpacingTests, NudgedColumnsKeepTheirDistance)
{
    EngravingPreviewRenderer renderer(nullptr);
    ASSERT_TRUE(renderer.setMusic(QStringLiteral("c''8 d''8 e''8 f''8 g''2")));
    MasterScore* score = const_cast<MasterScore*>(renderer.score());
    score->doLayout();

    Notation notation(nullptr, score);
    INotationNoteSpacingPtr spacing = notation.interaction()->noteSpacing();
    const std::vector<Segment*> columns = columnsOf(score);
    const std::vector<double> before = placesOf(columns);
    const double sp = columns.front()->spatium();

    ASSERT_TRUE(spacing->selectColumnAt(handlePos(score, columns[1]), 0.1 * sp, INotationNoteSpacing::ColumnSelectType::Replace));
    ASSERT_TRUE(spacing->selectColumnAt(handlePos(score, columns[2]), 0.1 * sp, INotationNoteSpacing::ColumnSelectType::Add));
    spacing->nudge(MoveDirection::Right, 0.4, true);
    std::vector<double> after = placesOf(columns);
    EXPECT_NEAR(after[1], before[1] + 0.4 * sp, 1e-6);
    EXPECT_NEAR(after[2], before[2] + 0.4 * sp, 1e-6);
    EXPECT_NEAR(after[3], before[3], 1e-6);
    EXPECT_NEAR(after[4], before[4], 1e-6);

    // On to the next column
    spacing->selectNextColumn(MoveDirection::Right);
    EXPECT_EQ(notation.interaction()->selection()->element(), toChord(columns[3]->element(0))->upNote());
}
