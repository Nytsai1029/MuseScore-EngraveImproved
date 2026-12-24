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

#include "global/io/buffer.h"

#include "dom/accidental.h"
#include "dom/chord.h"
#include "dom/drumset.h"
#include "dom/factory.h"
#include "dom/instrument.h"
#include "dom/ledgerline.h"
#include "dom/masterscore.h"
#include "dom/measure.h"
#include "dom/mscore.h"
#include "dom/note.h"
#include "dom/part.h"
#include "dom/segment.h"
#include "dom/staff.h"
#include "dom/stem.h"
#include "dom/undo.h"
#include "infrastructure/mscwriter.h"
#include "officialexport/layoutsnapshot.h"
#include "officialexport/officiallayoutbaker.h"
#include "rw/mscsaver.h"
#include "rw/rwregister.h"
#include "symbols/symbollibrary.h"
#include "symbols/symbolpath.h"

#include "utils/scorerw.h"
#include "utils/testutils.h"

using namespace muse;
using namespace mu::engraving;

static const String SCORE(u"symbols_data/twoParts.mscx");

static constexpr size_t QUARTER = size_t(NoteHeadType::HEAD_QUARTER);
static constexpr size_t HALF = size_t(NoteHeadType::HEAD_HALF);

class Engraving_CustomNoteheadTests : public ::testing::Test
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
        m_score->startCmd(TranslatableString::untranslatable("Custom notehead tests"));
        func();
        m_score->endCmd();
    }

    Note* noteAt(int beat, track_idx_t track = 0) const
    {
        return toChord(m_score->tick2segment(Fraction(beat, 4), false, SegmentType::ChordRest)->element(track))->upNote();
    }

    void setHead(Note* note, const SymbolDefinition& definition)
    {
        m_score->symbolLibrary()->setDefinition(std::make_shared<const SymbolDefinition>(definition));
        change([&]() { note->undoChangeProperty(Pid::SYMBOL_DEFINITION, definition.id); });
    }

    void addNote(Note* to, int pitch)
    {
        change([&]() {
            NoteVal value(pitch);
            m_score->addNote(to->chord(), value);
        });
    }

    std::unique_ptr<MasterScore> m_score;
    double m_spatium = 0.0;

private:
    bool m_useRead302 = false;
};

static SymbolLayer glyphLayer(const String& glyph, const PointF& pos = PointF())
{
    SymbolLayer layer;
    layer.glyph = glyph;
    layer.pos = pos;
    return layer;
}

static SymbolDefinition glyphHead(const String& id, const String& glyph)
{
    SymbolDefinition definition;
    definition.id = id;
    definition.name = id;
    definition.kind = SymbolKind::Notehead;
    definition.heads[QUARTER].layers = { glyphLayer(glyph) };
    return definition;
}

//! A box, three spaces wide
static SymbolDefinition wideHead(bool isCluster = false)
{
    SymbolDefinition definition;
    definition.id = isCluster ? u"cluster" : u"wide";
    definition.kind = SymbolKind::Notehead;
    definition.isCluster = isCluster;
    SymbolLayer layer;
    layer.type = SymbolLayer::Type::Path;
    layer.path = SymbolPath::fromString(u"M0 -0.5L3 -0.5L3 0.5L0 0.5L0 -0.5").value();
    layer.strokeWidth = 0.0;
    layer.filled = true;
    definition.heads[QUARTER].layers = { layer };
    definition.heads[QUARTER].stemUp = PointF(3.0, 0.0);
    definition.heads[QUARTER].stemDown = PointF(0.0, 0.0);
    return definition;
}

static RectF boxOf(const EngravingItem* item)
{
    return item->ldata()->bbox().translated(item->pagePos());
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

//---------------------------------------------------------
//   Layout
//---------------------------------------------------------

//! With the outline and the stem points of the ordinary notehead, everything is where it was
TEST_F(Engraving_CustomNoteheadTests, sameOutlineSameLayout)
{
    Note* note = noteAt(1);
    const RectF head = boxOf(note);
    const RectF stem = boxOf(note->chord()->stem());
    const double nextX = noteAt(2)->pagePos().x();

    SymbolDefinition definition = glyphHead(u"black", u"noteheadBlack");
    definition.heads[QUARTER].stemUp = note->symSmuflAnchor(SymId::noteheadBlack, SmuflAnchorId::stemUpSE) / m_spatium;
    definition.heads[QUARTER].stemDown = note->symSmuflAnchor(SymId::noteheadBlack, SmuflAnchorId::stemDownNW) / m_spatium;
    setHead(note, definition);

    ASSERT_TRUE(note->headDefinition());
    for (const auto& [a, b] : { std::make_pair(boxOf(note), head), std::make_pair(boxOf(note->chord()->stem()), stem) }) {
        EXPECT_NEAR(a.x(), b.x(), 1e-6);
        EXPECT_NEAR(a.y(), b.y(), 1e-6);
        EXPECT_NEAR(a.right(), b.right(), 1e-6);
        EXPECT_NEAR(a.bottom(), b.bottom(), 1e-6);
    }
    EXPECT_NEAR(noteAt(2)->pagePos().x(), nextX, 1e-6);
}

TEST_F(Engraving_CustomNoteheadTests, stemStandsAtThePointOfTheHead)
{
    Note* down = noteAt(0); // stem down
    Note* up = noteAt(6);   // stem up
    ASSERT_FALSE(down->chord()->up());
    ASSERT_TRUE(up->chord()->up());
    setHead(down, wideHead());
    setHead(up, wideHead());
    EXPECT_NEAR(boxOf(down->chord()->stem()).left(), down->pagePos().x(), 0.02 * m_spatium);
    EXPECT_NEAR(boxOf(up->chord()->stem()).right(), up->pagePos().x() + 3.0 * m_spatium, 0.02 * m_spatium);
    EXPECT_NEAR(boxOf(up).width(), 3.0 * m_spatium, 0.01 * m_spatium);
}

TEST_F(Engraving_CustomNoteheadTests, othersKeepClearOfAWideHead)
{
    Note* note = noteAt(1);
    change([&]() { m_score->changeAccidental(noteAt(2), AccidentalType::SHARP); });
    const double before = boxOf(noteAt(2)).left() - boxOf(note).left();
    SymbolDefinition definition = wideHead();
    for (SymbolLayer& layer : definition.heads[QUARTER].layers) {
        layer.scale = 4.0; // twelve spaces
    }
    setHead(note, definition);
    EXPECT_GT(boxOf(noteAt(2)).left() - boxOf(note).left(), before);
    EXPECT_FALSE(boxOf(note).intersects(boxOf(noteAt(2)->accidental())));

    // Its own accidental stands before it
    change([&]() { m_score->changeAccidental(note, AccidentalType::FLAT); });
    EXPECT_LT(boxOf(note->accidental()).right(), boxOf(note).left());
}

TEST_F(Engraving_CustomNoteheadTests, headFollowsTheNoteValue)
{
    Note* note = noteAt(2);
    SymbolDefinition definition = glyphHead(u"x", u"noteheadXBlack");
    definition.heads[HALF].layers = { glyphLayer(u"noteheadXHalf") };
    setHead(note, definition);
    EXPECT_EQ(note->definedHead(*note->headDefinition()).layers[0].glyph, String(u"noteheadXBlack"));
    change([&]() { m_score->undoChangeChordRestLen(note->chord(), TDuration(DurationType::V_HALF)); });
    EXPECT_EQ(noteAt(2)->definedHead(*noteAt(2)->headDefinition()).layers[0].glyph, String(u"noteheadXHalf"));
}

TEST_F(Engraving_CustomNoteheadTests, ordinaryHeadTakesItsPlace)
{
    Note* note = noteAt(2);
    setHead(note, wideHead());
    change([&]() { note->updateHeadGroup(NoteHeadGroup::HEAD_NORMAL); });
    EXPECT_FALSE(note->headDefinition());
    m_score->undoRedo(true, nullptr);
    EXPECT_TRUE(note->headDefinition());
}

//---------------------------------------------------------
//   Clusters
//---------------------------------------------------------

TEST_F(Engraving_CustomNoteheadTests, clusterIsOneHead)
{
    Note* lowest = noteAt(6); // g
    addNote(lowest, lowest->pitch() + 2);
    addNote(lowest, lowest->pitch() + 5);
    const std::vector<Note*> notes = lowest->chord()->notes();
    ASSERT_EQ(notes.size(), size_t(3));
    EXPECT_TRUE(notes[0]->ldata()->mirror.value() != notes[1]->ldata()->mirror.value()); // a second

    change([&]() {
        m_score->symbolLibrary()->setDefinition(std::make_shared<const SymbolDefinition>(wideHead(true)));
        for (Note* note : notes) {
            note->undoChangeProperty(Pid::SYMBOL_DEFINITION, String(u"cluster"));
        }
    });
    // One above the other, the highest one shows it
    EXPECT_NEAR(notes[0]->pagePos().x(), notes[1]->pagePos().x(), 1e-6);
    EXPECT_NEAR(notes[0]->pagePos().x(), notes[2]->pagePos().x(), 1e-6);
    EXPECT_TRUE(notes[0]->isHiddenInCluster() && notes[1]->isHiddenInCluster());
    EXPECT_FALSE(notes[2]->isHiddenInCluster());
    EXPECT_NEAR(notes[2]->clusterHeight(), notes[0]->pagePos().y() - notes[2]->pagePos().y(), 1e-6);
    EXPECT_NEAR(boxOf(notes[2]).bottom(), boxOf(notes[0]).bottom(), 1e-6);
    EXPECT_NEAR(boxOf(notes[2]).top(), notes[2]->pagePos().y() - 0.5 * m_spatium, 1e-6);

    // One of them is given another notehead: it is by itself again
    change([&]() { notes[0]->undoChangeProperty(Pid::SYMBOL_DEFINITION, String()); });
    EXPECT_FALSE(notes[0]->isInCluster());
    EXPECT_NEAR(notes[2]->clusterHeight(), notes[1]->pagePos().y() - notes[2]->pagePos().y(), 1e-6);
}

TEST_F(Engraving_CustomNoteheadTests, stemOfAGraceNote)
{
    change([&]() { m_score->setGraceNote(noteAt(2)->chord(), 60, NoteType::APPOGGIATURA, Constants::DIVISION); });
    Note* grace = noteAt(2)->chord()->graceNotes().at(0)->upNote();
    setHead(grace, wideHead());
    const RectF head = boxOf(grace);
    const RectF stem = boxOf(grace->chord()->stem());
    EXPECT_LT(head.width(), 2.5 * m_spatium); // it is small
    if (grace->chord()->up()) {
        EXPECT_NEAR(stem.right(), head.right(), 0.05 * m_spatium);
    } else {
        EXPECT_NEAR(stem.left(), head.left(), 0.05 * m_spatium);
    }
}

TEST_F(Engraving_CustomNoteheadTests, noteBesideAClusterStandsClear)
{
    // An ordinary note a second below the two of the cluster, and one a second above them
    m_score->symbolLibrary()->setDefinition(std::make_shared<const SymbolDefinition>(wideHead(true)));
    for (const std::vector<int>& pitches : { std::vector<int> { 74, 77, 72 }, std::vector<int> { 74, 77, 79 } }) {
        Chord* chord = noteAt(0)->chord();
        change([&]() {
            NoteVal value(pitches[0]);
            m_score->undoChangePitch(chord->upNote(), value.pitch, 16, 16);
        });
        addNote(chord->upNote(), pitches[1]);
        addNote(chord->upNote(), pitches[2]);
        ASSERT_EQ(chord->notes().size(), 3u);
        const Note* ordinary = nullptr;
        const Note* cluster = nullptr;
        change([&]() {
            for (Note* note : chord->notes()) {
                if (note->pitch() == pitches[2]) {
                    ordinary = note;
                } else {
                    note->undoChangeProperty(Pid::SYMBOL_DEFINITION, String(u"cluster"));
                    cluster = note->pitch() == pitches[1] ? note : cluster;
                }
            }
        });
        ASSERT_TRUE(ordinary && cluster);
        const RectF one = boxOf(ordinary);
        const RectF other = boxOf(cluster);
        EXPECT_TRUE(one.right() <= other.left() + 0.2 * m_spatium || one.left() >= other.right() - 0.2 * m_spatium) << pitches[2];
        for (int i = 0; i < 4; ++i) {
            m_score->undoRedo(true, nullptr);
        }
    }
}

TEST_F(Engraving_CustomNoteheadTests, singleNoteWithAClusterHeadIsShown)
{
    Note* note = noteAt(6);
    setHead(note, wideHead(true));
    EXPECT_FALSE(note->isInCluster());
    EXPECT_FALSE(note->isHiddenInCluster());
    EXPECT_NEAR(note->clusterHeight(), 0.0, 1e-9);
}

//---------------------------------------------------------
//   Drums
//---------------------------------------------------------

TEST_F(Engraving_CustomNoteheadTests, drumHasItsHead)
{
    Instrument* instrument = m_score->parts().front()->instrument();
    Drumset drumset;
    drumset.drum(72) = DrumInstrument(u"Thunder sheet", NoteHeadGroup::HEAD_NORMAL, 3, DirectionV::UP);
    drumset.drum(72).headDefinitionId = u"wide";
    drumset.drum(76) = DrumInstrument(u"Other", NoteHeadGroup::HEAD_NORMAL, 1, DirectionV::UP);
    instrument->setDrumset(&drumset);
    m_score->staff(0)->setStaffType(Fraction(0, 1), *StaffType::preset(StaffTypes::PERC_5LINE));
    m_score->symbolLibrary()->setDefinition(std::make_shared<const SymbolDefinition>(wideHead()));
    m_score->setLayoutAll();
    m_score->doLayout();

    ASSERT_EQ(noteAt(0)->pitch(), 72);
    EXPECT_TRUE(noteAt(0)->headDefinition());
    EXPECT_FALSE(noteAt(1)->headDefinition());
    setHead(noteAt(0), glyphHead(u"own", u"noteheadXBlack"));
    EXPECT_EQ(noteAt(0)->headDefinition()->id, String(u"own")); // the note has its own idea
    m_score->undoRedo(true, nullptr);
    EXPECT_EQ(noteAt(0)->headDefinition()->id, String(u"wide"));

    const std::unique_ptr<MasterScore> reopened = saveAndReopen(m_score.get(), u"noteheads-drums.mscz");
    ASSERT_TRUE(reopened);
    EXPECT_EQ(reopened->parts().front()->instrument()->drumset()->headDefinitionId(72), String(u"wide"));
    EXPECT_TRUE(reopened->symbolLibrary()->definition(u"wide"));
}

//---------------------------------------------------------
//   Files, parts, official
//---------------------------------------------------------

TEST_F(Engraving_CustomNoteheadTests, headsSurviveSavingAndReachParts)
{
    Score* part = TestUtils::createPart(m_score.get());
    ASSERT_TRUE(part);
    setHead(noteAt(3), wideHead());
    const Note* inPart = toChord(part->tick2segment(Fraction(3, 4), false, SegmentType::ChordRest)->element(0))->upNote();
    EXPECT_EQ(inPart->headDefinitionId(), String(u"wide"));

    const std::unique_ptr<MasterScore> reopened = saveAndReopen(m_score.get(), u"noteheads.mscz");
    ASSERT_TRUE(reopened);
    const Note* found = toChord(reopened->tick2segment(Fraction(3, 4), false, SegmentType::ChordRest)->element(0))->upNote();
    ASSERT_TRUE(found->headDefinition());
    EXPECT_NEAR(boxOf(found).width(), boxOf(noteAt(3)).width(), 0.01);
    const std::string once = xmlOf(reopened.get());
    const std::unique_ptr<MasterScore> again = saveAndReopen(reopened.get(), u"noteheads-again.mscz");
    EXPECT_EQ(xmlOf(again.get()), once);
}

TEST_F(Engraving_CustomNoteheadTests, officialGetsImages)
{
    Note* lowest = noteAt(6);
    addNote(lowest, lowest->pitch() + 2);
    change([&]() {
        m_score->symbolLibrary()->setDefinition(std::make_shared<const SymbolDefinition>(wideHead(true)));
        for (Note* note : lowest->chord()->notes()) {
            note->undoChangeProperty(Pid::SYMBOL_DEFINITION, String(u"cluster"));
        }
    });
    setHead(noteAt(1), glyphHead(u"x", u"noteheadXBlack"));
    const RectF cluster = boxOf(lowest->chord()->upNote());
    const RectF stem = boxOf(lowest->chord()->stem());
    const RectF single = boxOf(noteAt(1));

    const OfficialExportReport report = OfficialLayoutBaker::bake(m_score.get());
    EXPECT_EQ(report.dropped.at(DroppedFeature::SymbolsAsImages), 3);
    EXPECT_EQ(report.unpinnedItems, 0);
    EXPECT_EQ(xmlOf(m_score.get()).find("<definition>"), std::string::npos);

    const std::unique_ptr<MasterScore> reopened = saveAndReopen(m_score.get(), u"noteheads-official.mscz");
    ASSERT_TRUE(reopened);
    reopened->setOfficialCompat(true);
    reopened->setLayoutAll();
    reopened->doLayout();
    std::vector<RectF> images;
    for (const EngravingItem* item : LayoutSnapshot::laidOutItems(reopened.get())) {
        if (item->isImage()) {
            images.push_back(boxOf(item));
        }
    }
    ASSERT_EQ(images.size(), size_t(2)); // the hidden note of the cluster has none
    std::sort(images.begin(), images.end(), [](const RectF& a, const RectF& b) { return a.x() < b.x(); });
    const double tolerance = 0.1 * m_spatium;
    EXPECT_NEAR(images[0].x(), single.x(), tolerance);
    EXPECT_NEAR(images[0].y(), single.y(), tolerance);
    EXPECT_NEAR(images[1].x(), cluster.x(), tolerance);
    EXPECT_NEAR(images[1].top(), cluster.top(), tolerance);
    EXPECT_NEAR(images[1].bottom(), cluster.bottom(), tolerance);

    const Chord* chord = toChord(reopened->tick2segment(Fraction(6, 4), false, SegmentType::ChordRest)->element(0));
    EXPECT_FALSE(chord->upNote()->visible());
    EXPECT_TRUE(chord->stem()->visible());
    EXPECT_NEAR(boxOf(chord->stem()).x(), stem.x(), tolerance);
}

TEST_F(Engraving_CustomNoteheadTests, officialKeepsTheLedgerLines)
{
    // An ordinary note within three of the user's, all of them above the staff
    Note* within = noteAt(4); // E6
    addNote(within, 84);
    addNote(within, 96);
    setHead(within, glyphHead(u"x", u"noteheadXBlack"));
    Chord* chord = within->chord();
    change([&]() { chord->upNote()->undoChangeProperty(Pid::SYMBOL_DEFINITION, String(u"x")); });
    ASSERT_EQ(chord->notes().size(), 3u);
    ASSERT_FALSE(chord->downNote()->headDefinition());
    std::vector<RectF> lines;
    for (const LedgerLine* line : chord->ledgerLines()) {
        lines.push_back(boxOf(line));
    }
    ASSERT_GE(lines.size(), 4u);
    const double ordinary = chord->downNote()->pagePos().y();

    OfficialLayoutBaker::bake(m_score.get());
    int images = 0;
    std::vector<int> shown(lines.size(), 0);
    for (const Note* note : toChord(m_score->tick2segment(Fraction(1, 1), false, SegmentType::ChordRest)->element(0))->notes()) {
        for (const EngravingItem* item : note->el()) {
            if (!item->isImage()) {
                continue;
            }
            ++images;
            for (size_t i = 0; i < lines.size(); ++i) {
                if (boxOf(item).adjusted(-0.5, -0.5, 0.5, 0.5).contains(lines[i])) {
                    ++shown[i];
                }
            }
        }
    }
    EXPECT_EQ(images, 2);
    for (size_t i = 0; i < lines.size(); ++i) {
        // The ones up to the ordinary note are drawn by official
        const bool isDrawnThere = lines[i].center().y() > ordinary - 0.25 * m_spatium;
        EXPECT_EQ(shown[i], isDrawnThere ? 0 : 1) << i << ": " << lines[i].center().y() / m_spatium;
    }
}
