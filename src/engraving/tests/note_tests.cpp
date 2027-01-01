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

#include <cmath>

#include "dom/accidental.h"
#include "dom/articulation.h"
#include "dom/barline.h"
#include "dom/beam.h"
#include "dom/chord.h"
#include "dom/chordrest.h"
#include "dom/editdata.h"
#include "dom/factory.h"
#include "dom/key.h"
#include "dom/layoutbreak.h"
#include "dom/ledgerline.h"
#include "dom/masterscore.h"
#include "dom/measure.h"
#include "dom/mscore.h"
#include "dom/note.h"
#include "dom/notedot.h"
#include "dom/noteval.h"
#include "dom/parenthesis.h"
#include "dom/pitchspelling.h"
#include "dom/property.h"
#include "dom/rest.h"
#include "dom/segment.h"
#include "dom/staff.h"
#include "dom/stafflines.h"
#include "dom/stafftypechange.h"
#include "dom/system.h"
#include "dom/tremolosinglechord.h"
#include "dom/utils.h"

#include "engraving/compat/scoreaccess.h"
#include "utils/scorerw.h"
#include "utils/scorecomp.h"

using namespace mu;
using namespace mu::engraving;

static const String NOTE_DATA_DIR("note_data/");

class Engraving_NoteTests : public ::testing::Test
{
};

//---------------------------------------------------------
///   note
///   read/write test of note
//---------------------------------------------------------

TEST_F(Engraving_NoteTests, note)
{
    MasterScore* score = compat::ScoreAccess::createMasterScore(nullptr);
    Chord* chord = Factory::createChord(score->dummy()->segment());
    Note* note = Factory::createNote(chord);
    chord->add(note);

    // pitch
    note->setPitch(33);
    note->setTpcFromPitch();
    Note* n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_EQ(n->pitch(), 33);
    delete n;

    // tpc
    note->setTpc1(22);
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_EQ(n->tpc1(), 22);
    delete n;

    note->setTpc1(23);
    note->setTpc2(23);
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_EQ(n->tpc2(), 23);
    delete n;

    // small
    note->setSmall(true);
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_TRUE(n->isSmall());
    delete n;

    // mirror
    note->setUserMirror(DirectionH::LEFT);
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_EQ(n->userMirror(), DirectionH::LEFT);
    delete n;

    note->setUserMirror(DirectionH::RIGHT);
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_EQ(n->userMirror(), DirectionH::RIGHT);
    delete n;

    note->setUserMirror(DirectionH::AUTO);
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_EQ(n->userMirror(), DirectionH::AUTO);
    delete n;

    // dot position
    note->setUserDotPosition(DirectionV::UP);
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_EQ(int(n->userDotPosition()), int(DirectionV::UP));
    delete n;

    note->setUserDotPosition(DirectionV::DOWN);
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_EQ(int(n->userDotPosition()), int(DirectionV::DOWN));
    delete n;

    note->setUserDotPosition(DirectionV::AUTO);
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_EQ(int(n->userDotPosition()), int(DirectionV::AUTO));
    delete n;
    // headGroup
    for (int i = 0; i < int(NoteHeadGroup::HEAD_GROUPS); ++i) {
        note->setHeadGroup(NoteHeadGroup(i));
        n = toNote(ScoreRW::writeReadElement(note));
        EXPECT_EQ(int(n->headGroup()), i);
        delete n;
    }

    // headType
    for (int i = 0; i < int(NoteHeadType::HEAD_TYPES); ++i) {
        note->setHeadType(NoteHeadType(i));
        n = toNote(ScoreRW::writeReadElement(note));
        EXPECT_EQ(int(n->headType()), i);
        delete n;
    }

    // user velocity
    note->setUserVelocity(71);
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_EQ(n->userVelocity(), 71);
    delete n;

    // tuning
    note->setTuning(1.3);
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_EQ(n->tuning(), 1.3);
    delete n;

    // fret
    note->setFret(9);
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_EQ(n->fret(), 9);
    delete n;

    // string
    note->setString(3);
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_EQ(n->string(), 3);
    delete n;

    // ghost
    note->setGhost(true);
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_TRUE(n->ghost());
    delete n;

    //================================================
    //   test setProperty(int, QVariant)
    //================================================

    // pitch
    note->setProperty(Pid::PITCH, 32);
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_EQ(n->pitch(), 32);
    delete n;

    // tpc
    note->setProperty(Pid::TPC1, 21);
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_EQ(n->tpc1(), 21);
    delete n;

    note->setProperty(Pid::TPC1, 22);
    note->setProperty(Pid::TPC2, 22);
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_EQ(n->tpc2(), 22);
    delete n;

    // small
    note->setProperty(Pid::SMALL, false);
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_TRUE(!n->isSmall());
    delete n;

    note->setProperty(Pid::SMALL, true);
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_TRUE(n->isSmall());
    delete n;

    // mirror
    note->setProperty(Pid::MIRROR_HEAD, int(DirectionH::LEFT));
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_EQ(n->userMirror(), DirectionH::LEFT);
    delete n;

    note->setProperty(Pid::MIRROR_HEAD, int(DirectionH::RIGHT));
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_EQ(n->userMirror(), DirectionH::RIGHT);
    delete n;

    note->setProperty(Pid::MIRROR_HEAD, int(DirectionH::AUTO));
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_EQ(n->userMirror(), DirectionH::AUTO);
    delete n;

    // dot position
    note->setProperty(Pid::DOT_POSITION, PropertyValue::fromValue(DirectionV(DirectionV::UP)));
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_EQ(int(n->userDotPosition()), int(DirectionV::UP));
    delete n;

    note->setProperty(Pid::DOT_POSITION, PropertyValue::fromValue(DirectionV(DirectionV::DOWN)));
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_EQ(int(n->userDotPosition()), int(DirectionV::DOWN));
    delete n;

    note->setProperty(Pid::DOT_POSITION, PropertyValue::fromValue(DirectionV(DirectionV::AUTO)));
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_EQ(int(n->userDotPosition()), int(DirectionV::AUTO));
    delete n;

    // headGroup
    for (int i = 0; i < int(NoteHeadGroup::HEAD_GROUPS); ++i) {
        note->setProperty(Pid::HEAD_GROUP, i);
        n = toNote(ScoreRW::writeReadElement(note));
        EXPECT_EQ(int(n->headGroup()), i);
        delete n;
    }

    // headType
    for (int i = 0; i < int(NoteHeadType::HEAD_TYPES); ++i) {
        note->setProperty(Pid::HEAD_TYPE, i);
        n = toNote(ScoreRW::writeReadElement(note));
        EXPECT_EQ(int(n->headType()), i);
        delete n;
    }

    // user velocity
    note->setProperty(Pid::USER_VELOCITY, 38);
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_EQ(n->userVelocity(), 38);
    delete n;

    // tuning
    note->setProperty(Pid::TUNING, 2.4);
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_EQ(n->tuning(), 2.4);
    delete n;

    // fret
    note->setProperty(Pid::FRET, 7);
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_EQ(n->fret(), 7);
    delete n;

    // string
    note->setProperty(Pid::STRING, 4);
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_EQ(n->string(), 4);
    delete n;

    // ghost
    note->setProperty(Pid::GHOST, false);
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_TRUE(!n->ghost());
    delete n;

    note->setProperty(Pid::GHOST, true);
    n = toNote(ScoreRW::writeReadElement(note));
    EXPECT_TRUE(n->ghost());
    delete n;

    delete chord;

    delete score;
}

//---------------------------------------------------------
///   grace
///   read/write test of grace notes
//---------------------------------------------------------

TEST_F(Engraving_NoteTests, grace)
{
    MasterScore* score = ScoreRW::readScore(NOTE_DATA_DIR + u"grace.mscx");
    score->doLayout();
    Chord* chord = score->firstMeasure()->findChord(Fraction(0, 1), 0);
    Note* note = chord->upNote();

    // create
    score->setGraceNote(chord, note->pitch(), NoteType::APPOGGIATURA, Constants::DIVISION / 2);
    Chord* gc = chord->graceNotes().front();
    Note* gn = gc->notes().front();
//      Note* n = toNote(ScoreRW::writeReadElement(gn));
//      QCOMPARE(n->noteType(), NoteType::APPOGGIATURA);
//      delete n;

    // tie
    score->select(gn);
    score->cmdAddTie();
//      n = toNote(ScoreRW::writeReadElement(gn));
//      QVERIFY(n->tieFor() != 0);
//      delete n;

    // tremolo
    score->startCmd(TranslatableString::untranslatable("Engraving note tests"));
    TremoloSingleChord* tr = Factory::createTremoloSingleChord(gc);
    tr->setTremoloType(TremoloType::R16);
    tr->setParent(gc);
    tr->setTrack(gc->track());
    score->undoAddElement(tr);
    score->endCmd();
//      Chord* c = static_cast<Chord*>(ScoreRW::writeReadElement(gc));
//      QVERIFY(c->tremolo() != 0);
//      delete c;

    // articulation
    score->startCmd(TranslatableString::untranslatable("Engraving note tests"));
    Articulation* ar = Factory::createArticulation(gc);
    ar->setSymId(SymId::articAccentAbove);
    ar->setParent(gc);
    ar->setTrack(gc->track());
    score->undoAddElement(ar);
    score->endCmd();
//      c = static_cast<Chord*>(ScoreRW::writeReadElement(gc));
//      QVERIFY(c->articulations().size() == 1);
//      delete c;

    EXPECT_TRUE(ScoreComp::saveCompareScore(score, u"grace-test.mscx", NOTE_DATA_DIR + u"grace-ref.mscx"));
}

//---------------------------------------------------------
///   graceSlashSave
///   read/write test of grace notes
//---------------------------------------------------------

TEST_F(Engraving_NoteTests, graceAfterSlashSave)
{
    MasterScore* score = ScoreRW::readScore(NOTE_DATA_DIR + u"grace.mscx");
    score->doLayout();
    Chord* chord = score->firstMeasure()->findChord(Fraction(0, 1), 0);
    Note* note = chord->upNote();

    // create
    score->setGraceNote(chord, note->pitch(), NoteType::GRACE8_AFTER, Constants::DIVISION / 2);
    Chord* gc = chord->graceNotes().front();
    gc->undoChangeProperty(Pid::SHOW_STEM_SLASH, true);

    EXPECT_TRUE(gc->showStemSlash());

    EXPECT_TRUE(ScoreComp::saveCompareScore(score, u"graceAfterSlashSave-test.mscx", NOTE_DATA_DIR + u"graceAfterSlashSave-ref.mscx"));
}

//---------------------------------------------------------
///   tpc
///   test of note tpc values
//---------------------------------------------------------

TEST_F(Engraving_NoteTests, tpc)
{
    MasterScore* score = ScoreRW::readScore(NOTE_DATA_DIR + u"tpc.mscx");

    score->inputState().setTrack(0);
    score->inputState().setSegment(score->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest));
    score->inputState().setDuration(DurationType::V_QUARTER);
    score->inputState().setNoteEntryMode(true);
    int octave = 5 * 7;
    score->cmdAddPitch(octave + 1, false, false);
    score->cmdAddPitch(octave + 2, false, false);
    score->cmdAddPitch(octave + 3, false, false);
    score->cmdAddPitch(octave + 4, false, false);
    score->cmdAddPitch(octave + 5, false, false);
    score->cmdAddPitch(octave + 6, false, false);
    score->cmdAddPitch(octave + 7, false, false);
    score->cmdAddPitch(octave + 8, false, false);

    score->cmdConcertPitchChanged(true);

    EXPECT_TRUE(ScoreComp::saveCompareScore(score, u"tpc-test.mscx", NOTE_DATA_DIR + u"tpc-ref.mscx"));
}

//---------------------------------------------------------
///   tpcTranspose
///   test of note tpc values & transposition
//---------------------------------------------------------

TEST_F(Engraving_NoteTests, tpcTranspose)
{
    MasterScore* score = ScoreRW::readScore(NOTE_DATA_DIR + u"tpc-transpose.mscx");

    score->startCmd(TranslatableString::untranslatable("Engraving note tests"));
    Measure* m = score->firstMeasure();
    score->select(m, SelectType::SINGLE, 0);
    score->changeAccidental(AccidentalType::FLAT);
    score->endCmd();

    score->startCmd(TranslatableString::untranslatable("Engraving note tests"));
    m = m->nextMeasure();
    score->select(m, SelectType::SINGLE, 0);
    score->upDown(false, UpDownMode::CHROMATIC);
    score->endCmd();

    score->startCmd(TranslatableString::untranslatable("Engraving note tests"));
    score->cmdConcertPitchChanged(true);
    score->endCmd();

    EXPECT_TRUE(ScoreComp::saveCompareScore(score, u"tpc-transpose-test.mscx", NOTE_DATA_DIR + u"tpc-transpose-ref.mscx"));
}

//---------------------------------------------------------
///   tpcTranspose2
///   more tests of note tpc values & transposition
//---------------------------------------------------------

TEST_F(Engraving_NoteTests, tpcTranspose2)
{
    MasterScore* score = ScoreRW::readScore(NOTE_DATA_DIR + u"tpc-transpose2.mscx");

    score->inputState().setTrack(0);
    score->inputState().setSegment(score->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest));
    score->inputState().setDuration(DurationType::V_QUARTER);
    score->inputState().setNoteEntryMode(true);
    int octave = 5 * 7;
    score->cmdAddPitch(octave + 3, false, false);

    score->startCmd(TranslatableString::untranslatable("Engraving note tests"));
    score->cmdConcertPitchChanged(true);
    score->endCmd();

    printf("================\n");

    EXPECT_TRUE(ScoreComp::saveCompareScore(score, u"tpc-transpose2-test.mscx", NOTE_DATA_DIR + u"tpc-transpose2-ref.mscx"));
}

//---------------------------------------------------------
///   noteLimits
//---------------------------------------------------------

TEST_F(Engraving_NoteTests, noteLimits)
{
    MasterScore* score = ScoreRW::readScore(NOTE_DATA_DIR + u"empty.mscx");

    score->inputState().setTrack(0);
    score->inputState().setSegment(score->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest));
    score->inputState().setDuration(DurationType::V_QUARTER);
    score->inputState().setNoteEntryMode(true);

    // over 127 shouldn't crash
    score->cmdAddPitch(140, false, false);
    // below 0 shouldn't crash
    score->cmdAddPitch(-40, false, false);

    // stack chords
    score->cmdAddPitch(42, false, false);
    for (int i = 1; i < 20; i++) {
        score->cmdAddPitch(42 + i * 7, true, false);
    }

    // interval below
    score->cmdAddPitch(42, false, false);
    for (int i = 0; i < 20; i++) {
        std::vector<Note*> nl = score->selection().noteList();
        score->startCmd(TranslatableString::untranslatable("Engraving note tests"));
        score->addInterval(-8, nl);
        score->endCmd();
    }

    // interval above
    score->cmdAddPitch(42, false, false);
    for (int i = 0; i < 20; i++) {
        std::vector<Note*> nl = score->selection().noteList();
        score->startCmd(TranslatableString::untranslatable("Engraving note tests"));
        score->addInterval(8, nl);
        score->endCmd();
    }
    EXPECT_TRUE(ScoreComp::saveCompareScore(score, u"notelimits-test.mscx", NOTE_DATA_DIR + u"notelimits-ref.mscx"));
}

TEST_F(Engraving_NoteTests, tpcDegrees)
{
    EXPECT_EQ(tpc2degree(Tpc::TPC_C,   Key::C),   0);
    //QCOMPARE(tpc2degree(Tpc::TPC_E_S, Key::C),   3);
    EXPECT_EQ(tpc2degree(Tpc::TPC_B,   Key::C),   6);
    EXPECT_EQ(tpc2degree(Tpc::TPC_F_S, Key::C_S), 3);
    EXPECT_EQ(tpc2degree(Tpc::TPC_B,   Key::C_S), 6);
    EXPECT_EQ(tpc2degree(Tpc::TPC_B_B, Key::C_S), 6);
    //QCOMPARE(tpc2degree(Tpc::TPC_B_S, Key::C_S), 7);
}

TEST_F(Engraving_NoteTests, alteredUnison)
{
    MasterScore* score = ScoreRW::readScore(NOTE_DATA_DIR + u"altered-unison.mscx");
    Measure* m = score->firstMeasure();
    Chord* c = m->findChord(Fraction(0, 1), 0);
    EXPECT_TRUE(c->downNote()->accidental() && c->downNote()->accidental()->accidentalType() == AccidentalType::FLAT);
    EXPECT_TRUE(c->upNote()->accidental() && c->upNote()->accidental()->accidentalType() == AccidentalType::NATURAL);
    c = m->findChord(Fraction(1, 4), 0);
    EXPECT_TRUE(c->downNote()->accidental() && c->downNote()->accidental()->accidentalType() == AccidentalType::NATURAL);
    EXPECT_TRUE(c->upNote()->accidental() && c->upNote()->accidental()->accidentalType() == AccidentalType::SHARP);
}

//---------------------------------------------------------
///   LongNoteAfterShort_183746
///    Put a small 128th rest
///    Then put a long Breve note
///    This breve will get spread out across multiple measures
///    Verifies that the resulting notes are tied over at least 3 times (to span 3 measures) and have total duration the same as a breve,
///    regardless of how the breve was divided up.
//---------------------------------------------------------

TEST_F(Engraving_NoteTests, LongNoteAfterShort_183746)
{
    Score* score = ScoreRW::readScore(NOTE_DATA_DIR + "empty.mscx");
    score->doLayout();

    score->inputState().setTrack(0);
    score->inputState().setSegment(score->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest));
    score->inputState().setDuration(DurationType::V_128TH);
    score->inputState().setNoteEntryMode(true);

    score->cmdEnterRest(DurationType::V_128TH);

    score->inputState().setDuration(DurationType::V_BREVE);
    score->cmdAddPitch(47, 0, 0);

    Segment* s = score->tick2segment(TDuration(DurationType::V_128TH).ticks());
    EXPECT_TRUE(s && s->segmentType() == SegmentType::ChordRest);
    EXPECT_TRUE(s->tick() == Fraction(1, 128));

    EngravingItem* e = s->firstElementForNavigation(0);
    EXPECT_TRUE(e && e->isNote());

    std::vector<Note*> nl = toNote(e)->tiedNotes();
    EXPECT_TRUE(nl.size() >= 3);   // the breve must be divided across at least 3 measures
    Fraction totalTicks = Fraction(0, 1);
    for (Note* n : nl) {
        totalTicks += n->chord()->durationTypeTicks();
    }
    Fraction breveTicks = TDuration(DurationType::V_BREVE).ticks();
    EXPECT_TRUE(totalTicks == breveTicks);   // total duration same as a breve
}

static Chord* chordAtMeasureStart(Measure* measure)
{
    Chord* chord = measure->findChord(measure->tick(), 0);
    EXPECT_TRUE(chord);
    return chord;
}

TEST_F(Engraving_NoteTests, graceBeforeBarlineRoundtrip)
{
    MasterScore* score = ScoreRW::readScore(NOTE_DATA_DIR + u"grace-before-barline.mscx");
    ASSERT_TRUE(score);
    score->doLayout();

    Measure* m2 = score->firstMeasure()->nextMeasure();
    ASSERT_TRUE(m2);
    Chord* chord = chordAtMeasureStart(m2);
    ASSERT_TRUE(chord);
    Note* graceNote = score->setGraceNote(chord, 74, NoteType::ACCIACCATURA, Constants::DIVISION / 2);
    ASSERT_TRUE(graceNote);
    Chord* gc = graceNote->chord();
    gc->undoChangeProperty(Pid::GRACE_BEFORE_BARLINE, true);

    EXPECT_TRUE(gc->graceBeforeBarline());
    EXPECT_TRUE(gc->placeGraceNotesBeforeBarline());

    const String saveName(u"/tmp/musescore-graceBeforeBarline-test.mscx");
    ASSERT_TRUE(ScoreRW::saveScore(score, saveName));

    const bool useRead302 = MScore::useRead302InTestMode;
    MScore::useRead302InTestMode = false;
    MasterScore* restored = ScoreRW::readScore(saveName, true);
    MScore::useRead302InTestMode = useRead302;
    ASSERT_TRUE(restored);

    Measure* restoredM2 = restored->firstMeasure()->nextMeasure();
    ASSERT_TRUE(restoredM2);
    Chord* restoredChord = chordAtMeasureStart(restoredM2);
    ASSERT_TRUE(restoredChord);
    ASSERT_FALSE(restoredChord->graceNotesBefore().empty());
    EXPECT_TRUE(restoredChord->graceNotesBefore().front()->graceBeforeBarline());

    delete restored;
    delete score;
}

TEST_F(Engraving_NoteTests, graceBeforeBarlineGroupAndLayout)
{
    MasterScore* score = ScoreRW::readScore(NOTE_DATA_DIR + u"grace-before-barline.mscx");
    ASSERT_TRUE(score);
    score->doLayout();

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1->nextMeasure();
    ASSERT_TRUE(m2);
    Chord* chord = chordAtMeasureStart(m2);
    ASSERT_TRUE(chord);

    Note* grace1 = score->setGraceNote(chord, 74, NoteType::ACCIACCATURA, Constants::DIVISION / 2);
    Note* grace2 = score->setGraceNote(chord, 76, NoteType::ACCIACCATURA, Constants::DIVISION / 2);
    ASSERT_TRUE(grace1);
    ASSERT_TRUE(grace2);

    Chord* gc1 = grace1->chord();
    Chord* gc2 = grace2->chord();
    gc1->undoChangeProperty(Pid::GRACE_BEFORE_BARLINE, true);

    EXPECT_TRUE(gc1->graceBeforeBarline());
    EXPECT_TRUE(gc2->graceBeforeBarline());

    score->doLayout();

    Segment* barlineSeg = m1->findSegmentR(SegmentType::EndBarLine, m1->ticks());
    ASSERT_TRUE(barlineSeg);
    EngravingItem* barline = barlineSeg->element(0);
    ASSERT_TRUE(barline);

    const double barlineX = barline->pagePos().x();
    const double measure1X = m1->pagePos().x();
    EXPECT_LT(gc1->pagePos().x(), barlineX);
    EXPECT_LT(gc2->pagePos().x(), barlineX);
    EXPECT_GT(gc1->pagePos().x(), measure1X);
    EXPECT_GT(gc2->pagePos().x(), measure1X);
    EXPECT_TRUE(gc1->placeGraceNotesBeforeBarline());
    EXPECT_EQ(chord->graceNotesBefore().appendedSegment(), barlineSeg);

    delete score;
}

static Chord* lastChordInMeasure(Measure* measure)
{
    for (Segment* s = measure->last(); s; s = s->prev()) {
        if (!s->isChordRestType()) {
            continue;
        }
        EngravingItem* e = s->element(0);
        if (e && e->isChord()) {
            return toChord(e);
        }
    }
    return nullptr;
}

TEST_F(Engraving_NoteTests, graceGroupInternalSpacingDoesNotChangeNextMeasureLeading)
{
    MasterScore* score = ScoreRW::readScore(NOTE_DATA_DIR + u"grace-before-barline.mscx");
    ASSERT_TRUE(score);
    score->doLayout();

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1->nextMeasure();
    ASSERT_TRUE(m2);
    Chord* principal = chordAtMeasureStart(m2);
    ASSERT_TRUE(principal);

    Note* added1 = score->setGraceNote(principal, 74, NoteType::ACCIACCATURA, Constants::DIVISION / 2);
    Note* added2 = score->setGraceNote(principal, 76, NoteType::ACCIACCATURA, Constants::DIVISION / 2);
    ASSERT_TRUE(added1);
    ASSERT_TRUE(added2);
    score->doLayout();

    GraceNotesGroup& gnb = principal->graceNotesBefore();
    ASSERT_EQ(gnb.size(), 2u);
    Chord* leftmost = gnb.front();
    Chord* second = gnb.at(1);
    Note* leftmostNote = leftmost->notes().front();
    Note* secondNote = second->notes().front();
    ASSERT_TRUE(leftmostNote);
    ASSERT_TRUE(secondNote);

    EXPECT_EQ(secondNote->prevChordOnStaff(), leftmost);
    EXPECT_EQ(secondNote->prevNoteDistanceLeadingItem(), second);
    EXPECT_EQ(leftmostNote->prevNoteDistanceLeadingItem(), principal->segment());

    const double gapBefore = second->pagePos().x() - leftmost->pagePos().x();

    second->undoChangeProperty(Pid::LEADING_SPACE, Spatium(1.0));
    score->doLayout();

    EXPECT_GT(second->pagePos().x() - leftmost->pagePos().x(), gapBefore);
    EXPECT_DOUBLE_EQ(principal->segment()->extraLeadingSpace().val(), 0.0);
    EXPECT_DOUBLE_EQ(second->extraLeadingSpace().val(), 1.0);

    leftmost->undoChangeProperty(Pid::GRACE_BEFORE_BARLINE, true);
    score->doLayout();

    EXPECT_EQ(leftmostNote->prevNoteDistanceLeadingItem(), leftmost);

    Chord* prevMeasureChord = lastChordInMeasure(m1);
    ASSERT_TRUE(prevMeasureChord);
    const double distToPrev = leftmost->pagePos().x() - prevMeasureChord->pagePos().x();
    const double distToPrevStem = leftmostNote->prevNoteDistance().val();

    leftmost->undoChangeProperty(Pid::LEADING_SPACE, Spatium(1.0));
    score->doLayout();

    EXPECT_GT(leftmost->pagePos().x() - prevMeasureChord->pagePos().x(), distToPrev);
    EXPECT_GT(leftmostNote->prevNoteDistance().val(), distToPrevStem);
    EXPECT_DOUBLE_EQ(principal->segment()->extraLeadingSpace().val(), 0.0);
    EXPECT_DOUBLE_EQ(leftmost->extraLeadingSpace().val(), 1.0);

    Segment* barlineSeg = m1->findSegmentR(SegmentType::EndBarLine, m1->ticks());
    ASSERT_TRUE(barlineSeg);
    EXPECT_DOUBLE_EQ(barlineSeg->extraLeadingSpace().val(), 0.0);

    const double innerGap = second->pagePos().x() - leftmost->pagePos().x();
    second->undoChangeProperty(Pid::LEADING_SPACE, Spatium(2.0));
    score->doLayout();
    EXPECT_GT(second->pagePos().x() - leftmost->pagePos().x(), innerGap);
    EXPECT_DOUBLE_EQ(principal->segment()->extraLeadingSpace().val(), 0.0);
    EXPECT_DOUBLE_EQ(barlineSeg->extraLeadingSpace().val(), 0.0);

    EngravingItem* barline = barlineSeg->element(0);
    ASSERT_TRUE(barline);
    second->undoChangeProperty(Pid::LEADING_SPACE, Spatium(20.0));
    leftmost->undoChangeProperty(Pid::LEADING_SPACE, Spatium(20.0));
    score->doLayout();
    EXPECT_LT(leftmost->pagePos().x(), barline->pagePos().x());
    EXPECT_LT(second->pagePos().x(), barline->pagePos().x());
    EXPECT_DOUBLE_EQ(principal->segment()->extraLeadingSpace().val(), 0.0);

    delete score;
}

TEST_F(Engraving_NoteTests, graceSecondSpacingClearsWhenAutoplaceOff)
{
    MasterScore* score = ScoreRW::readScore(NOTE_DATA_DIR + u"grace-before-barline.mscx");
    ASSERT_TRUE(score);
    score->doLayout();

    Measure* m2 = score->firstMeasure()->nextMeasure();
    ASSERT_TRUE(m2);
    Chord* principal = chordAtMeasureStart(m2);
    ASSERT_TRUE(principal);

    Note* added1 = score->setGraceNote(principal, 71, NoteType::ACCIACCATURA, Constants::DIVISION / 2);
    Note* added2 = score->setGraceNote(principal, 72, NoteType::ACCIACCATURA, Constants::DIVISION / 2);
    ASSERT_TRUE(added1);
    ASSERT_TRUE(added2);

    Chord* leftmost = added2->chord();
    Note* dyad = Factory::createNote(leftmost);
    dyad->setPitch(73);
    dyad->setTpcFromPitch();
    leftmost->add(dyad);
    score->doLayout();

    GraceNotesGroup& gnb = principal->graceNotesBefore();
    ASSERT_EQ(gnb.size(), 2u);
    Chord* second = gnb.at(1);
    ASSERT_EQ(gnb.front(), leftmost);
    ASSERT_EQ(leftmost->notes().size(), 2u);
    const double gapWithAutoplace = second->pagePos().x() - leftmost->pagePos().x();

    for (Chord* grace : gnb) {
        for (Note* note : grace->notes()) {
            note->undoChangeProperty(Pid::AUTOPLACE, false);
        }
    }
    score->doLayout();

    EXPECT_LE(second->pagePos().x() - leftmost->pagePos().x(), gapWithAutoplace);
    EXPECT_DOUBLE_EQ(principal->segment()->extraLeadingSpace().val(), 0.0);

    delete score;
}

static void addLineBreak(Score* score, Measure* measure)
{
    LayoutBreak* lb = Factory::createLayoutBreak(measure);
    lb->setLayoutBreakType(LayoutBreakType::LINE);
    lb->setTrack(0);
    lb->setParent(measure);
    score->undoAddElement(lb);
}

//! The notes of a hanging group are spaced with the measure before, wherever that measure ends
TEST_F(Engraving_NoteTests, graceBeforeBarlineGroupIsSpacedTheSameEverywhere)
{
    MasterScore* score = ScoreRW::readScore(NOTE_DATA_DIR + u"grace-before-barline.mscx");
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1->nextMeasure();
    ASSERT_TRUE(m2);
    Chord* principal = chordAtMeasureStart(m2);
    ASSERT_TRUE(principal);
    ASSERT_TRUE(score->setGraceNote(principal, 74, NoteType::ACCIACCATURA, Constants::DIVISION / 2));
    ASSERT_TRUE(score->setGraceNote(principal, 76, NoteType::ACCIACCATURA, Constants::DIVISION / 2));
    GraceNotesGroup& group = principal->graceNotesBefore();
    ASSERT_EQ(group.size(), 2u);
    group.front()->undoChangeProperty(Pid::GRACE_BEFORE_BARLINE, true);

    auto distancesToBarline = [&]() {
        const Segment* barline = m1->findSegmentR(SegmentType::EndBarLine, m1->ticks());
        std::vector<double> distances;
        for (const Chord* grace : group) {
            distances.push_back(barline->pagePos().x() - grace->pagePos().x());
        }
        return distances;
    };
    auto expectDistances = [&](const std::vector<double>& expected) {
        const std::vector<double> actual = distancesToBarline();
        for (size_t i = 0; i < expected.size(); ++i) {
            EXPECT_NEAR(actual[i], expected[i], 1e-3);
        }
    };
    //! Lays out only a part of the score
    auto expectDistancesAfterEdits = [&](const std::vector<double>& expected) {
        for (Measure* measure : { m1, m2 }) {
            SCOPED_TRACE(measure == m1 ? "edited before the barline" : "edited after the barline");
            score->startCmd(TranslatableString::untranslatable("Engraving note tests"));
            lastChordInMeasure(measure)->notes().front()->undoChangeProperty(Pid::HEAD_GROUP, int(NoteHeadGroup::HEAD_CROSS));
            score->endCmd();
            expectDistances(expected);
            score->undoRedo(true, nullptr);
            expectDistances(expected);
        }
    };

    score->doLayout();
    ASSERT_EQ(m1->system(), m2->system());
    const std::vector<double> expected = distancesToBarline();
    EXPECT_GT(expected[0], expected[1] + group.front()->notes().front()->width());

    {
        SCOPED_TRACE("continuous view");
        score->setLayoutMode(LayoutMode::LINE);
        score->doLayout();
        expectDistances(expected);
        expectDistancesAfterEdits(expected);
        score->setLayoutMode(LayoutMode::PAGE);
    }
    {
        SCOPED_TRACE("locked system");
        score->makeIntoSystem(m1, m1);
        score->doLayout();
        ASSERT_NE(m1->system(), m2->system());
        expectDistances(expected);
        expectDistancesAfterEdits(expected);
        score->undoRemoveAllLocks();
    }
    {
        SCOPED_TRACE("line break");
        addLineBreak(score, m1);
        score->doLayout();
        ASSERT_NE(m1->system(), m2->system());
        expectDistances(expected);
        expectDistancesAfterEdits(expected);
    }

    delete score;
}

//! The ledger lines belong to the grace note, which is not in the system of its main note
TEST_F(Engraving_NoteTests, graceBeforeBarlineAcrossSystemHasItsLedgerLines)
{
    for (double staffOffset : { 0.0, 1.0 }) {
        SCOPED_TRACE(staffOffset);
        MasterScore* score = ScoreRW::readScore(NOTE_DATA_DIR + u"grace-before-barline.mscx");
        ASSERT_TRUE(score);
        score->staff(0)->staffType(Fraction(0, 1))->setYoffset(Spatium(staffOffset));

        Measure* m1 = score->firstMeasure();
        Measure* m2 = m1->nextMeasure();
        ASSERT_TRUE(m2);
        Chord* principal = chordAtMeasureStart(m2);
        ASSERT_TRUE(principal);

        Note* note = score->setGraceNote(principal, 88, NoteType::ACCIACCATURA, Constants::DIVISION / 2);
        ASSERT_TRUE(note);
        Chord* grace = note->chord();
        grace->undoChangeProperty(Pid::GRACE_BEFORE_BARLINE, true);

        auto distancesToNote = [&]() {
            std::vector<PointF> distances;
            for (const LedgerLine* line : grace->ledgerLines()) {
                distances.push_back(line->pagePos() - note->pagePos());
            }
            return distances;
        };

        score->doLayout();
        ASSERT_EQ(m1->system(), m2->system());
        const std::vector<PointF> expected = distancesToNote();
        ASSERT_EQ(expected.size(), 3u);

        addLineBreak(score, m1);
        score->doLayout();
        ASSERT_NE(m1->system(), m2->system());
        const std::vector<PointF> actual = distancesToNote();
        ASSERT_EQ(actual.size(), expected.size());
        for (size_t i = 0; i < actual.size(); ++i) {
            SCOPED_TRACE(i);
            EXPECT_NEAR(actual[i].x(), expected[i].x(), 1e-6);
            EXPECT_NEAR(actual[i].y(), expected[i].y(), 1e-6);
        }

        delete score;
    }
}

//! The grace note follows the staff where it stands, whatever the staff does where its main note stands
TEST_F(Engraving_NoteTests, graceBeforeBarlineAcrossSystemFollowsShiftedStaff)
{
    for (bool shiftedFromStart : { true, false }) {
        SCOPED_TRACE(shiftedFromStart);
        MasterScore* score = ScoreRW::readScore(NOTE_DATA_DIR + u"grace-before-barline.mscx");
        ASSERT_TRUE(score);

        Measure* m1 = score->firstMeasure();
        Measure* m2 = m1->nextMeasure();
        ASSERT_TRUE(m2);
        Chord* principal = chordAtMeasureStart(m2);
        ASSERT_TRUE(principal);

        Note* note = score->setGraceNote(principal, 76, NoteType::ACCIACCATURA, Constants::DIVISION / 2);
        ASSERT_TRUE(note);
        note->chord()->undoChangeProperty(Pid::GRACE_BEFORE_BARLINE, true);
        addLineBreak(score, m1);
        score->doLayout();
        ASSERT_NE(m1->system(), m2->system());

        auto heightAboveStaff = [&]() {
            const double topLine = m1->system()->staffYpage(0) + m1->staffLines(0)->y();
            return topLine - note->pagePos().y();
        };
        const double expected = heightAboveStaff();

        Measure* shiftStart = shiftedFromStart ? m1 : m2;
        StaffTypeChange* change = Factory::createStaffTypeChange(shiftStart);
        score->cmdAddStaffTypeChange(shiftStart, 0, change);
        change->setProperty(Pid::STAFF_YOFFSET, Spatium(2.0));
        score->doLayout();
        ASSERT_NEAR(m1->staffLines(0)->y(), shiftedFromStart ? 2.0 * note->spatium() : 0.0, 1e-6);
        ASSERT_NEAR(m2->staffLines(0)->y(), 2.0 * note->spatium(), 1e-6);
        ASSERT_NE(m1->system(), m2->system());

        EXPECT_NEAR(heightAboveStaff(), expected, 1e-6);

        delete score;
    }
}

TEST_F(Engraving_NoteTests, graceBeforeBarlineAcrossSystem)
{
    MasterScore* score = ScoreRW::readScore(NOTE_DATA_DIR + u"grace-before-barline.mscx");
    ASSERT_TRUE(score);
    score->doLayout();

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1->nextMeasure();
    ASSERT_TRUE(m2);
    Chord* principal = chordAtMeasureStart(m2);
    ASSERT_TRUE(principal);

    Note* added1 = score->setGraceNote(principal, 74, NoteType::ACCIACCATURA, Constants::DIVISION / 2);
    Note* added2 = score->setGraceNote(principal, 76, NoteType::ACCIACCATURA, Constants::DIVISION / 2);
    ASSERT_TRUE(added1);
    ASSERT_TRUE(added2);
    principal->graceNotesBefore().front()->undoChangeProperty(Pid::GRACE_BEFORE_BARLINE, true);
    addLineBreak(score, m1);
    score->doLayout();

    ASSERT_TRUE(m1->system());
    ASSERT_TRUE(m2->system());
    EXPECT_NE(m1->system(), m2->system());

    GraceNotesGroup& gnb = principal->graceNotesBefore();
    ASSERT_EQ(gnb.size(), 2u);
    Chord* leftmost = gnb.front();
    Chord* second = gnb.at(1);

    Segment* barlineSeg = m1->findSegmentR(SegmentType::EndBarLine, m1->ticks());
    ASSERT_TRUE(barlineSeg);
    EngravingItem* barline = barlineSeg->element(0);
    ASSERT_TRUE(barline);

    EXPECT_LT(leftmost->pagePos().x(), barline->pagePos().x());
    EXPECT_LT(second->pagePos().x(), barline->pagePos().x());
    EXPECT_GT(leftmost->pagePos().x(), m1->pagePos().x());
    EXPECT_GT(second->pagePos().x(), m1->pagePos().x());

    const double yGrace = leftmost->pagePos().y();
    EXPECT_LT(std::abs(yGrace - m1->system()->staffYpage(0)), std::abs(yGrace - m2->system()->staffYpage(0)));

    if (Beam* beam = leftmost->beam()) {
        EXPECT_EQ(beam->system(), m1->system());
    }

    for (Chord* grace : gnb) {
        for (Note* note : grace->notes()) {
            note->undoChangeProperty(Pid::AUTOPLACE, false);
        }
    }
    score->doLayout();

    const double leftmostToBarline = barline->pagePos().x() - leftmost->pagePos().x();
    const double secondToBarline = barline->pagePos().x() - second->pagePos().x();

    second->undoChangeProperty(Pid::LEADING_SPACE, Spatium(1.0));
    leftmost->undoChangeProperty(Pid::LEADING_SPACE, Spatium(1.0));
    score->doLayout();

    EXPECT_DOUBLE_EQ(principal->segment()->extraLeadingSpace().val(), 0.0);
    EXPECT_DOUBLE_EQ(barlineSeg->extraLeadingSpace().val(), 0.0);
    EXPECT_DOUBLE_EQ(second->extraLeadingSpace().val(), 1.0);
    EXPECT_DOUBLE_EQ(leftmost->extraLeadingSpace().val(), 1.0);
    // The space before the second one moves the leftmost one away from the barline
    EXPECT_NEAR(barline->pagePos().x() - leftmost->pagePos().x(), leftmostToBarline + second->spatium(), 1e-3);
    EXPECT_NEAR(barline->pagePos().x() - second->pagePos().x(), secondToBarline, 1e-3);

    const String saveName(u"/tmp/musescore-graceBeforeBarline-system-test.mscx");
    ASSERT_TRUE(ScoreRW::saveScore(score, saveName));

    const bool useRead302 = MScore::useRead302InTestMode;
    MScore::useRead302InTestMode = false;
    MasterScore* restored = ScoreRW::readScore(saveName, true);
    MScore::useRead302InTestMode = useRead302;
    ASSERT_TRUE(restored);
    restored->doLayout();

    Measure* restoredM1 = restored->firstMeasure();
    Measure* restoredM2 = restoredM1->nextMeasure();
    ASSERT_TRUE(restoredM2);
    Chord* restoredPrincipal = chordAtMeasureStart(restoredM2);
    ASSERT_TRUE(restoredPrincipal);
    GraceNotesGroup& restoredGnb = restoredPrincipal->graceNotesBefore();
    ASSERT_EQ(restoredGnb.size(), 2u);
    EXPECT_DOUBLE_EQ(restoredGnb.front()->extraLeadingSpace().val(), 1.0);
    EXPECT_DOUBLE_EQ(restoredGnb.at(1)->extraLeadingSpace().val(), 1.0);

    const Segment* restoredBarline = restoredM1->findSegmentR(SegmentType::EndBarLine, restoredM1->ticks());
    ASSERT_TRUE(restoredBarline);
    // Not exact: the fixture is read with the staff space of an older version
    const double tolerance = 0.05 * second->spatium();
    EXPECT_NEAR(restoredBarline->pagePos().x() - restoredGnb.front()->pagePos().x(), leftmostToBarline + second->spatium(), tolerance);
    EXPECT_NEAR(restoredBarline->pagePos().x() - restoredGnb.at(1)->pagePos().x(), secondToBarline, tolerance);

    delete restored;
    delete score;
}

TEST_F(Engraving_NoteTests, parenthesisOutlineIncludesEndWidth)
{
    MasterScore* score = ScoreRW::readScore(NOTE_DATA_DIR + u"grace-before-barline.mscx");
    ASSERT_TRUE(score);
    score->doLayout();

    Chord* chord = chordAtMeasureStart(score->firstMeasure());
    ASSERT_TRUE(chord);
    Note* note = chord->upNote();
    note->setParenthesesMode(ParenthesesMode::BOTH);
    score->doLayout();

    for (const Parenthesis* paren : { note->leftParen(), note->rightParen() }) {
        ASSERT_TRUE(paren);

        // Filled without a pen, so the end width must be part of the closed outline:
        // moveTo, outer cubic, bottom end cut, inner cubic, top end cut
        const PainterPath& path = paren->ldata()->path();
        EXPECT_EQ(path.fillRule(), PainterPath::FillRule::WindingFill);
        ASSERT_EQ(path.elementCount(), 9u);
        EXPECT_TRUE(path.elementAt(0).isMoveTo());
        EXPECT_TRUE(path.elementAt(4).isLineTo());
        EXPECT_TRUE(path.elementAt(8).isLineTo());

        const PointF topOuter(path.elementAt(0));
        const PointF topInner(path.elementAt(7));
        const PointF bottomOuter(path.elementAt(3));
        const PointF bottomInner(path.elementAt(4));
        const PointF closing(path.elementAt(8));
        EXPECT_NEAR(closing.x(), topOuter.x(), 1e-6);
        EXPECT_NEAR(closing.y(), topOuter.y(), 1e-6);

        const double endWidth = paren->ldata()->endPointThickness.value() * paren->spatium()
                                * note->staff()->staffMag(note->tick());
        ASSERT_GT(endWidth, 1e-9);
        EXPECT_NEAR(std::hypot(topOuter.x() - topInner.x(), topOuter.y() - topInner.y()), endWidth, 1e-6);
        EXPECT_NEAR(std::hypot(bottomOuter.x() - bottomInner.x(), bottomOuter.y() - bottomInner.y()), endWidth, 1e-6);

        // Both ends stay centred on the tips of the parenthesis
        const PointF topMid = 0.5 * (topOuter + topInner);
        const PointF bottomMid = 0.5 * (bottomOuter + bottomInner);
        EXPECT_NEAR(topMid.x(), 0.0, 1e-6);
        EXPECT_NEAR(topMid.y(), 0.0, 1e-6);
        EXPECT_NEAR(bottomMid.x(), 0.0, 1e-6);
        EXPECT_GT(bottomMid.y(), 0.0);

        // The top end is cut square to the centre curve, whose first control point lies midway between the edges'
        const PointF centreControl = 0.5 * (PointF(path.elementAt(1)) + PointF(path.elementAt(6)));
        const PointF topCut = topOuter - topInner;
        EXPECT_NEAR(topCut.x() * centreControl.x() + topCut.y() * centreControl.y(), 0.0, 1e-6);

        // The outer edge bulges further than the inner one, away from the note
        const double direction = paren->direction() == DirectionH::LEFT ? -1.0 : 1.0;
        EXPECT_GT(direction * PointF(path.elementAt(1)).x(), direction * PointF(path.elementAt(6)).x());
        EXPECT_GT(direction * topOuter.x(), 0.0);
    }

    delete score;
}

TEST_F(Engraving_NoteTests, parenthesisPadsAgainstLedgerLines)
{
    MasterScore* score = ScoreRW::readScore(NOTE_DATA_DIR + u"grace-before-barline.mscx");
    ASSERT_TRUE(score);

    Chord* chord = chordAtMeasureStart(score->firstMeasure());
    ASSERT_TRUE(chord);
    Note* note = chord->upNote();
    ASSERT_TRUE(note);

    // Move the note two ledger lines above the treble staff (C6) and add parentheses
    note->setPitch(84);
    note->setTpcFromPitch();
    note->setParenthesesMode(ParenthesesMode::BOTH);
    score->style().set(Sid::parenthesisLedgerLinePadding, Spatium(0.1));
    score->doLayout();

    ASSERT_FALSE(chord->ledgerLines().empty());
    ASSERT_TRUE(note->leftParen());
    ASSERT_TRUE(note->rightParen());

    const double leftXBefore = note->leftParen()->pos().x();
    const double rightXBefore = note->rightParen()->pos().x();

    const double deltaSp = 0.4;
    score->style().set(Sid::parenthesisLedgerLinePadding, Spatium(0.1 + deltaSp));
    score->doLayout();

    const double expectedShift = deltaSp * note->spatium();
    EXPECT_NEAR(leftXBefore - note->leftParen()->pos().x(), expectedShift, 1e-2);
    EXPECT_NEAR(note->rightParen()->pos().x() - rightXBefore, expectedShift, 1e-2);

    delete score;
}

//---------------------------------------------------------
///   crossStaffDottedChordMovedUp
///   Moving a dotted chord up into a staff whose own chord at that tick has a note on a line
///   must still find that note when placing dots, and put the moved chord's dot in a space
//---------------------------------------------------------

TEST_F(Engraving_NoteTests, crossStaffDottedChordMovedUp)
{
    MasterScore* score = ScoreRW::readScore(NOTE_DATA_DIR + u"crossStaffDots.mscx");
    ASSERT_TRUE(score);
    score->doLayout();

    Segment* segment = score->firstMeasure()->first(SegmentType::ChordRest);
    ASSERT_TRUE(segment);
    ASSERT_TRUE(segment->element(0) && segment->element(0)->isChord());
    ASSERT_TRUE(segment->element(VOICES) && segment->element(VOICES)->isChord());
    Chord* lower = toChord(segment->element(VOICES));

    score->startCmd(TranslatableString::untranslatable("Engraving note tests"));
    score->moveUp(lower);
    score->endCmd();

    EXPECT_EQ(lower->vStaffIdx(), 0u);

    // E4 sits on the bottom treble line, so its dot moves into an adjacent space
    Note* note = lower->upNote();
    ASSERT_EQ(note->dots().size(), 1u);
    EXPECT_NEAR(std::abs(note->dots().front()->ldata()->pos().y()), 0.5 * note->spatium(), 1e-6);

    delete score;
}

//---------------------------------------------------------
///   dragAboveHighestPitch
///   Dragging a note above the highest pitch keeps pitch and spelling consistent,
///   so the next drag step can still look up the note's accidental
//---------------------------------------------------------

TEST_F(Engraving_NoteTests, dragAboveHighestPitch)
{
    MasterScore* score = ScoreRW::readScore(NOTE_DATA_DIR + u"crossStaffDots.mscx");
    ASSERT_TRUE(score);
    score->doLayout();

    Segment* segment = score->firstMeasure()->first(SegmentType::ChordRest);
    ASSERT_TRUE(segment);
    ASSERT_TRUE(segment->element(0) && segment->element(0)->isChord());
    Note* note = toChord(segment->element(0))->upNote();
    EngravingItem* item = note;

    // Two steps above G9 (MIDI 127), where the pitch can no longer follow the staff line
    const int targetStep = MAX_ACC_STATE + 1;
    const int lineOffset = absStep(note->tpc(), note->epitch()) - targetStep;

    score->startCmd(TranslatableString::untranslatable("Engraving note tests"));
    EditData ed;
    item->startDrag(ed);
    ed.evtDelta = PointF(0.0, lineOffset * 0.5 * note->spatium());
    ed.moveDelta = ed.evtDelta;

    // The second step reads back what the first one wrote
    item->drag(ed);
    score->update();
    item->drag(ed);
    item->endDrag(ed);
    score->endCmd();

    EXPECT_EQ(note->pitch(), 127);
    EXPECT_LT(absStep(note->tpc(), note->epitch()), MAX_ACC_STATE);

    delete score;
}

//---------------------------------------------------------
///   accidentalStateOutOfRangeLine
///   Lines outside the accidental state (e.g. A double flat 9, MIDI 127) read as natural and are not stored
//---------------------------------------------------------

TEST_F(Engraving_NoteTests, accidentalStateOutOfRangeLine)
{
    AccidentalState state;
    state.init(Key::C);

    for (int line : { MIN_ACC_STATE - 1, MAX_ACC_STATE }) {
        state.setAccidentalVal(line, AccidentalVal::SHARP);
        state.setForceRestateAccidental(line, true);

        EXPECT_EQ(state.accidentalVal(line), AccidentalVal::NATURAL);
        EXPECT_FALSE(state.forceRestateAccidental(line));
        EXPECT_FALSE(state.tieContext(line));
    }

    // The neighbouring valid line is untouched
    EXPECT_EQ(state.accidentalVal(MAX_ACC_STATE - 1), AccidentalVal::NATURAL);
}

//---------------------------------------------------------
///   dotAutoplaceRoundTrip
///   An augmentation dot with autoplace turned off keeps that setting after write/read
//---------------------------------------------------------

TEST_F(Engraving_NoteTests, dotAutoplaceRoundTrip)
{
    MasterScore* score = compat::ScoreAccess::createMasterScore(nullptr);

    Chord* chord = Factory::createChord(score->dummy()->segment());
    Note* note = Factory::createNote(chord);
    chord->add(note);
    NoteDot* noteDot = Factory::createNoteDot(note);
    noteDot->setAutoplace(false);
    note->add(noteDot);

    Note* n = toNote(ScoreRW::writeReadElement(note));
    ASSERT_EQ(n->dots().size(), 1);
    EXPECT_TRUE(n->dots().front()->flag(ElementFlag::NO_AUTOPLACE));
    delete n;

    Rest* rest = Factory::createRest(score->dummy()->segment());
    NoteDot* restDot = Factory::createNoteDot(rest);
    restDot->setAutoplace(false);
    rest->add(restDot);

    Rest* r = toRest(ScoreRW::writeReadElement(rest));
    ASSERT_EQ(r->dotList().size(), 1);
    EXPECT_TRUE(r->dotList().front()->flag(ElementFlag::NO_AUTOPLACE));
    delete r;

    delete rest;
    delete chord;
    delete score;
}

//---------------------------------------------------------
///   nudgeLeadingSpaceAutoplaceAndDragConsistency
///   Nudging adds space with autoplace ON (floor 0), and with autoplace OFF moves the notes as far as to the ones
///   before them. Grace notes and rests too, and horizontalDrag does the same
//---------------------------------------------------------

TEST_F(Engraving_NoteTests, nudgeLeadingSpaceAutoplaceAndDragConsistency)
{
    MasterScore* score = ScoreRW::readScore(NOTE_DATA_DIR + u"grace-before-barline.mscx");
    ASSERT_TRUE(score);
    score->doLayout();

    Measure* m1 = score->firstMeasure();
    ASSERT_TRUE(m1);

    // m1 has TimeSig -> quarter Chord -> quarter Rest -> half Rest
    Chord* firstChord = chordAtMeasureStart(m1);
    ASSERT_TRUE(firstChord);

    Rest* firstRest = nullptr;
    for (Segment* s = m1->first(SegmentType::ChordRest); s; s = s->next(SegmentType::ChordRest)) {
        if (EngravingItem* e = s->element(0); e && e->isRest()) {
            firstRest = toRest(e);
            break;
        }
    }
    ASSERT_TRUE(firstRest);

    Note* note = firstChord->notes().front();
    Segment* seg = firstChord->segment();
    ASSERT_TRUE(note && seg);
    ASSERT_TRUE(note->autoplace());

    // 1. Nudge up increases LEADING_SPACE and moves segment right
    const double xBefore = seg->pageX();
    note->nudgeLeadingSpace(Spatium(0.5));
    score->doLayout();
    EXPECT_NEAR(seg->extraLeadingSpace().val(), 0.5, 1e-6);
    EXPECT_GT(seg->pageX(), xBefore);

    // 2. Nudge down past 0 with autoplace ON clamps at 0.0
    note->nudgeLeadingSpace(Spatium(-1.0));
    score->doLayout();
    EXPECT_NEAR(seg->extraLeadingSpace().val(), 0.0, 1e-6);

    // 3. Another left nudge at the floor leaves value at 0.0
    note->nudgeLeadingSpace(Spatium(-0.5));
    score->doLayout();
    EXPECT_NEAR(seg->extraLeadingSpace().val(), 0.0, 1e-6);

    // 4. Autoplace OFF moves the notes of this segment, and those after them along, as far as to what is before them
    Segment* rs = firstRest->segment();
    ASSERT_TRUE(rs);
    const double xAuto = seg->x();
    const double xRest = rs->x();
    const double sp = seg->spatium();
    note->setAutoplace(false);
    score->setLayoutAll();
    score->doLayout();
    EXPECT_NEAR(seg->x(), xAuto, 1e-6);
    EXPECT_NEAR(rs->x(), xRest, 1e-6);

    note->nudgeLeadingSpace(Spatium(0.5));
    score->doLayout();
    EXPECT_NEAR(seg->extraLeadingSpace().val(), 0.5, 1e-6);
    EXPECT_TRUE(seg->columnOffset().isZero());
    EXPECT_NEAR(seg->x(), xAuto + 0.5 * sp, 1e-6);
    EXPECT_NEAR(rs->x(), xRest + 0.5 * sp, 0.1 * sp); // less, as the system is justified

    note->nudgeLeadingSpace(Spatium(-50.0));
    score->doLayout();
    EXPECT_NEAR(seg->x(), seg->minColumnX(), 1e-6);
    EXPECT_LT(seg->x(), xAuto);
    EXPECT_FALSE(note->nudgeLeadingSpace(Spatium(-1.0)));

    seg->undoResetSpacing();
    score->doLayout();
    EXPECT_NEAR(seg->x(), xAuto, 1e-6);

    // 5. horizontalDrag (via EngravingItem::drag) follows the pointer, and picks the note up again where it left it
    {
        EngravingItem* item = note;
        score->select(note);
        EditData ed;
        ed.modifiers = NoModifier;
        item->startDrag(ed);
        const double x = seg->x();
        for (double distance : { 0.3, 0.8, -90.0, 1.2, 0.4 }) {
            ed.evtDelta = PointF(distance * sp, 0.0) - ed.moveDelta;
            ed.moveDelta = PointF(distance * sp, 0.0);
            ed.delta = ed.moveDelta;
            item->drag(ed);
            score->doLayout();
            EXPECT_NEAR(seg->x(), distance < -10.0 ? seg->minColumnX() : x + distance * sp, 1e-6) << distance;
        }
        item->endDrag(ed);
    }
    seg->undoResetSpacing();
    score->doLayout();

    // 6. Grace notes: nudging second grace note changes its own chord's LEADING_SPACE (not principal segment)
    Measure* m2 = m1->nextMeasure();
    ASSERT_TRUE(m2);
    Chord* principal = chordAtMeasureStart(m2);
    ASSERT_TRUE(principal);
    ASSERT_TRUE(score->setGraceNote(principal, 74, NoteType::ACCIACCATURA, Constants::DIVISION / 2));
    ASSERT_TRUE(score->setGraceNote(principal, 76, NoteType::ACCIACCATURA, Constants::DIVISION / 2));
    score->doLayout();

    GraceNotesGroup& gnb = principal->graceNotesBefore();
    ASSERT_EQ(gnb.size(), 2u);
    Chord* secondGrace = gnb.at(1);
    Note* secondGraceNote = secondGrace->notes().front();
    ASSERT_TRUE(secondGraceNote);

    secondGraceNote->nudgeLeadingSpace(Spatium(0.4));
    score->doLayout();
    EXPECT_NEAR(secondGrace->extraLeadingSpace().val(), 0.4, 1e-6);
    EXPECT_DOUBLE_EQ(principal->segment()->extraLeadingSpace().val(), 0.0);

    secondGraceNote->nudgeLeadingSpace(Spatium(-1.0));
    score->doLayout();
    EXPECT_NEAR(secondGrace->extraLeadingSpace().val(), 0.0, 1e-6);

    // 7. Rest: nudge up and clamp to floor (autoplace ON & OFF)
    firstRest->nudgeLeadingSpace(Spatium(0.6));
    score->doLayout();
    EXPECT_NEAR(rs->extraLeadingSpace().val(), 0.6, 1e-6);

    firstRest->nudgeLeadingSpace(Spatium(-2.0));
    score->doLayout();
    EXPECT_NEAR(rs->extraLeadingSpace().val(), 0.0, 1e-6);

    firstRest->setAutoplace(false);
    while (firstRest->nudgeLeadingSpace(Spatium(-50.0))) {
        score->doLayout();
    }
    EXPECT_LT(rs->extraLeadingSpace().val(), -0.5);
    EXPECT_NEAR(rs->x(), seg->x(), 1e-6);

    delete score;
}
