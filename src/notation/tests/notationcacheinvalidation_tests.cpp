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

#include "async/asyncable.h"
#include "modularity/ioc.h"

#include "engraving/dom/chord.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/measure.h"
#include "engraving/dom/mscore.h"
#include "engraving/dom/note.h"
#include "engraving/dom/segment.h"
#include "engraving/dom/tie.h"
#include "engraving/dom/tuplet.h"

#include "notation/internal/notation.h"
#include "notation/internal/notationinteraction.h"
#include "notation/view/engravingoptions/engravingpreviewrenderer.h"

#include "mocks/notationconfigurationmock.h"

using namespace mu;
using namespace mu::notation;
using namespace mu::engraving;
using namespace muse;

using ::testing::NiceMock;
using ::testing::Return;

class Notation_CacheInvalidationTests : public ::testing::Test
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

TEST_F(Notation_CacheInvalidationTests, NoteInputAddTieNotifiesNotationAndUndoStackAndBumpsVisualRevision)
{
    EngravingPreviewRenderer renderer(nullptr);
    ASSERT_TRUE(renderer.setMusic(QStringLiteral("c''4 r4 r2")));

    MasterScore* score = const_cast<MasterScore*>(renderer.score());
    ASSERT_TRUE(score);
    score->doLayout();

    Measure* m = score->firstMeasure();
    ASSERT_TRUE(m);
    Chord* firstChord = toChord(m->first(SegmentType::ChordRest)->element(0));
    ASSERT_TRUE(firstChord && !firstChord->notes().empty());
    Note* firstNote = firstChord->notes().front();

    Notation notation(nullptr, score);
    INotationInteractionPtr interaction = notation.interaction();
    INotationNoteInputPtr noteInput = interaction->noteInput();
    INotationUndoStackPtr undoStack = notation.undoStack();

    muse::async::Asyncable receiver;
    int notationChangedCount = 0;
    int stackChangedCount = 0;
    int noteAddedCount = 0;
    notation.notationChanged().onNotify(&receiver, [&]() { ++notationChangedCount; });
    undoStack->stackChanged().onNotify(&receiver, [&]() { ++stackChangedCount; });
    noteInput->noteAdded().onNotify(&receiver, [&]() { ++noteAddedCount; });

    interaction->select({ firstNote }, SelectType::SINGLE, 0);
    score->inputState().setNoteEntryMode(true);
    score->inputState().setDuration(DurationType::V_QUARTER);
    score->inputState().setTrack(0);
    score->inputState().setSegment(firstChord->segment());

    const uint64_t revBefore = score->visualRevision();
    ASSERT_FALSE(undoStack->canUndo());

    noteInput->addTie();

    EXPECT_NE(firstNote->tieFor(), nullptr);
    EXPECT_NE(firstNote->tieFor()->endNote(), nullptr);
    EXPECT_GT(notationChangedCount, 0);
    EXPECT_GT(stackChangedCount, 0);
    EXPECT_GT(noteAddedCount, 0);
    EXPECT_TRUE(undoStack->canUndo());
    EXPECT_GT(score->visualRevision(), revBefore);
}

TEST_F(Notation_CacheInvalidationTests, PadNoteAndAddTupletAndDirectCommitNotifyNotationChanged)
{
    EngravingPreviewRenderer renderer(nullptr);
    ASSERT_TRUE(renderer.setMusic(QStringLiteral("c''4 r4 r2")));

    MasterScore* score = const_cast<MasterScore*>(renderer.score());
    ASSERT_TRUE(score);
    score->doLayout();

    Measure* m = score->firstMeasure();
    ASSERT_TRUE(m);
    Chord* firstChord = toChord(m->first(SegmentType::ChordRest)->element(0));
    ASSERT_TRUE(firstChord && !firstChord->notes().empty());
    Note* firstNote = firstChord->notes().front();

    Notation notation(nullptr, score);
    INotationInteractionPtr interaction = notation.interaction();
    INotationNoteInputPtr noteInput = interaction->noteInput();
    INotationUndoStackPtr undoStack = notation.undoStack();

    muse::async::Asyncable receiver;
    int notationChangedCount = 0;
    notation.notationChanged().onNotify(&receiver, [&]() { ++notationChangedCount; });

    // 1. Normal-mode duration change via NoteInput::padNote()
    interaction->select({ firstNote }, SelectType::SINGLE, 0);
    const uint64_t revBeforePad = score->visualRevision();
    noteInput->padNote(Pad::NOTE8);
    EXPECT_GT(notationChangedCount, 0);
    EXPECT_GT(score->visualRevision(), revBeforePad);

    // 2. Note-input mode addTuplet()
    notationChangedCount = 0;
    Segment* nextSeg = m->first(SegmentType::ChordRest)->next(SegmentType::ChordRest);
    ASSERT_TRUE(nextSeg);
    score->inputState().setNoteEntryMode(true);
    score->inputState().setDuration(DurationType::V_QUARTER);
    score->inputState().setTrack(0);
    score->inputState().setSegment(nextSeg);

    TupletOptions tupletOpts;
    tupletOpts.ratio = Fraction(3, 2);
    const uint64_t revBeforeTuplet = score->visualRevision();
    noteInput->addTuplet(tupletOpts);
    EXPECT_GT(notationChangedCount, 0);
    EXPECT_GT(score->visualRevision(), revBeforeTuplet);

    // 3. Direct undoStack()->commitChanges() without manual notationChanged().notify()
    notationChangedCount = 0;
    const uint64_t revBeforeCommit = score->visualRevision();
    undoStack->prepareChanges(TranslatableString::untranslatable("Test visibility toggle"));
    firstNote->undoChangeProperty(Pid::VISIBLE, false);
    undoStack->commitChanges();
    EXPECT_GT(notationChangedCount, 0);
    EXPECT_GT(score->visualRevision(), revBeforeCommit);
}

TEST_F(Notation_CacheInvalidationTests, DirectScoreCmdUpdatesUndoStackAndViewToggleBumpsRevision)
{
    EngravingPreviewRenderer renderer(nullptr);
    ASSERT_TRUE(renderer.setMusic(QStringLiteral("c''4 c''4 r2")));

    MasterScore* score = const_cast<MasterScore*>(renderer.score());
    ASSERT_TRUE(score);
    score->doLayout();

    Measure* m = score->firstMeasure();
    ASSERT_TRUE(m);
    Chord* firstChord = toChord(m->first(SegmentType::ChordRest)->element(0));
    ASSERT_TRUE(firstChord && !firstChord->notes().empty());
    Note* firstNote = firstChord->notes().front();

    Notation notation(nullptr, score);
    INotationInteractionPtr interaction = notation.interaction();
    INotationUndoStackPtr undoStack = notation.undoStack();

    muse::async::Asyncable receiver;
    int stackChangedCount = 0;
    undoStack->stackChanged().onNotify(&receiver, [&]() { ++stackChangedCount; });

    // Normal-mode addTieToSelection calls score()->cmdToggleTie() directly (bypasses NotationUndoStack::commitChanges)
    interaction->select({ firstNote }, SelectType::SINGLE, 0);
    interaction->addTieToSelection();
    EXPECT_GT(stackChangedCount, 0);
    EXPECT_TRUE(undoStack->canUndo());

    // View-mode toggles bump visualRevision only when value changes
    const uint64_t rev1 = score->visualRevision();
    const bool prevShowInvisible = score->isShowInvisible();
    score->setShowInvisible(!prevShowInvisible);
    const uint64_t rev2 = score->visualRevision();
    EXPECT_GT(rev2, rev1);
    score->setShowInvisible(!prevShowInvisible);
    EXPECT_EQ(score->visualRevision(), rev2);
}

TEST_F(Notation_CacheInvalidationTests, AlignmentGuideLinesActivateInteractionVisualOverlay)
{
    EngravingPreviewRenderer renderer(nullptr);
    ASSERT_TRUE(renderer.setMusic(QStringLiteral("c''4 r4 r2")));

    MasterScore* score = const_cast<MasterScore*>(renderer.score());
    ASSERT_TRUE(score);
    score->doLayout();

    Notation notation(nullptr, score);
    auto* interaction = static_cast<NotationInteraction*>(notation.interaction().get());
    ASSERT_TRUE(interaction);

    score->setShowAlignmentGuides(true);
    interaction->setAnchorLines({});
    interaction->setAlignmentGuideLines({});
    EXPECT_FALSE(interaction->hasActiveVisualOverlay());

    interaction->setAlignmentGuideLines({ LineF(0.0, 0.0, 100.0, 0.0) });
    EXPECT_TRUE(interaction->hasActiveVisualOverlay());
    EXPECT_FALSE(interaction->activeOverlayLogicalRect().isValid());

    score->setShowAlignmentGuides(false);
    EXPECT_FALSE(interaction->hasActiveVisualOverlay());
}
