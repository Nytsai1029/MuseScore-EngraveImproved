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

#include <functional>
#include <memory>

#include "dom/chord.h"
#include "dom/excerpt.h"
#include "dom/factory.h"
#include "dom/hairpin.h"
#include "dom/masterscore.h"
#include "dom/measure.h"
#include "dom/mscore.h"
#include "dom/note.h"
#include "dom/noteval.h"
#include "dom/segment.h"
#include "dom/slur.h"
#include "dom/textline.h"
#include "dom/timesig.h"
#include "dom/volta.h"
#include "infrastructure/mscwriter.h"
#include "rw/mscsaver.h"

#include "utils/scorerw.h"
#include "utils/testutils.h"

using namespace mu::engraving;

static const String SCORE(u"symbols_data/twoParts.mscx"); // eight measures of four quarters

using Strings = std::vector<String>;

//! The lines over measures that are written anew: split, joined, or with another time signature
class Engraving_SplitJoinLinesTests : public ::testing::Test
{
protected:
    void SetUp() override
    {
        m_useRead302 = MScore::useRead302InTestMode;
        MScore::useRead302InTestMode = false;
        open(SCORE);
    }

    void TearDown() override
    {
        MScore::useRead302InTestMode = m_useRead302;
    }

    void open(const String& file)
    {
        m_score.reset(ScoreRW::readScore(file));
        ASSERT_TRUE(m_score);
    }

    //! Four measures of four quarters, with a tablature
    void openLinkedStaves()
    {
        open(u"layoutconsistency_data/arpeggioWithLinkedTab.mscx");
        change([&]() {
            for (int i = 0; i < 3; ++i) {
                static_cast<Score*>(m_score.get())->insertMeasure(ElementType::MEASURE, nullptr);
            }
        });
        for (int beat = 4; beat < 16; ++beat) {
            change([&]() {
                NoteVal note(64);
                note.string = 0;
                note.fret = 0;
                Measure* measure = m_score->tick2measure(Fraction(beat, 4));
                m_score->setNoteRest(measure->undoGetSegment(SegmentType::ChordRest, Fraction(beat, 4)), 0, note, Fraction(1, 4));
            });
        }
    }

    void change(const std::function<void()>& func)
    {
        m_score->startCmd(TranslatableString::untranslatable("Split and join tests"));
        func();
        m_score->endCmd();
    }

    void undo() { m_score->undoRedo(true, nullptr); }
    void redo() { m_score->undoRedo(false, nullptr); }

    //! In the middle of the second measure
    void split() { change([&]() { m_score->cmdSplitMeasure(chordAt(6)); }); }

    //! The second and the third measure
    void join()
    {
        change([&]() { m_score->cmdJoinMeasure(m_score->tick2measure(Fraction(1, 1)), m_score->tick2measure(Fraction(2, 1))); });
    }

    Chord* chordAt(int beat) const
    {
        return toChord(m_score->tick2segment(Fraction(beat, 4), false, SegmentType::ChordRest)->element(0));
    }

    void add(Spanner* line, int from, int to)
    {
        line->setTrack(0);
        line->setTrack2(0);
        line->setTick(Fraction(from, 4));
        line->setTick2(Fraction(to, 4));
        change([&]() { m_score->undoAddElement(line); });
    }

    Slur* addSlur(Chord* from, Chord* to)
    {
        Slur* slur = nullptr;
        change([&]() { slur = m_score->addSlur(from, to, nullptr); });
        return slur;
    }

    Chord* addGraceNote(int beat)
    {
        change([&]() { m_score->setGraceNote(chordAt(beat), 72, NoteType::ACCIACCATURA, Constants::DIVISION / 2); });
        return chordAt(beat)->graceNotes().front();
    }

    //! "0: 4-16": the staff, from beat to beat
    static Strings linesOf(const Score* score)
    {
        Strings lines;
        for (const auto& pair : score->spanner()) {
            const Spanner* line = pair.second;
            lines.push_back(String(u"%1: %2-%3").arg(line->staffIdx()).arg(line->tick().ticks() / Constants::DIVISION)
                            .arg(line->tick2().ticks() / Constants::DIVISION));
        }
        std::sort(lines.begin(), lines.end());
        return lines;
    }

    std::unique_ptr<MasterScore> saveAndReopen() const
    {
        const String fileName(u"splitjoinlines.mscz");
        MscWriter::Params params;
        params.filePath = fileName;
        params.mode = MscIoMode::Zip;
        MscWriter writer(params);
        EXPECT_TRUE(writer.open());
        EXPECT_TRUE(MscSaver(m_score->iocContext()).writeMscz(m_score.get(), writer, false));
        writer.close();
        return std::unique_ptr<MasterScore>(ScoreRW::readScore(fileName, true));
    }

    std::unique_ptr<MasterScore> m_score;

private:
    bool m_useRead302 = false;
};

TEST_F(Engraving_SplitJoinLinesTests, linesKeepTheirBeats)
{
    const Score* part = TestUtils::createPart(m_score.get());
    ASSERT_TRUE(part);

    const std::vector<std::function<Spanner*()> > types {
        [&]() { return Factory::createTextLine(m_score->dummy()); },
        [&]() { return Factory::createHairpin(m_score->dummy()->segment()); },
        [&]() { return Factory::createSlur(m_score->dummy()); },
    };
    // Before the measures from beat 4 to 11, at their start, within them, up to their end, and beyond
    const std::vector<std::pair<int, int> > beats {
        { 0, 4 }, { 0, 5 }, { 0, 8 }, { 0, 12 }, { 1, 14 }, { 4, 5 }, { 4, 8 }, { 4, 12 }, { 4, 13 }, { 5, 9 }, { 5, 14 }, { 9, 14 }, { 12, 14 }
    };
    for (size_t type = 0; type < types.size(); ++type) {
        for (const auto& [from, to] : beats) {
            add(types[type](), from, to);
            const Strings expected { String(u"0: %1-%2").arg(from).arg(to) };
            auto expectLines = [&](const char* when) {
                EXPECT_EQ(linesOf(m_score.get()), expected) << when << " type " << type << ": " << from << "-" << to;
                EXPECT_EQ(linesOf(part), expected) << when << " part, type " << type << ": " << from << "-" << to;
            };
            for (const bool isSplit : { true, false }) {
                isSplit ? split() : join();
                expectLines(isSplit ? "split" : "join");
                undo();
                expectLines("undo");
                redo();
                expectLines("redo");
                undo();
            }
            undo(); // the line itself
        }
    }
}

TEST_F(Engraving_SplitJoinLinesTests, linkedStavesHaveOneLineEach)
{
    openLinkedStaves();
    for (const auto& [from, to] : std::vector<std::pair<int, int> > { { 5, 7 }, { 4, 12 }, { 5, 14 }, { 1, 14 } }) {
        add(Factory::createHairpin(m_score->dummy()->segment()), from, to);
        const Strings expected = linesOf(m_score.get());
        ASSERT_EQ(expected.size(), 2u);
        for (const bool isSplit : { true, false }) {
            isSplit ? split() : join();
            EXPECT_EQ(linesOf(m_score.get()), expected) << (isSplit ? "split " : "join ") << from << "-" << to;
            undo();
        }
        undo();
    }
}

TEST_F(Engraving_SplitJoinLinesTests, newTimeSignatureKeepsTheLines)
{
    for (const bool hasLinkedStaves : { false, true }) {
        if (hasLinkedStaves) {
            openLinkedStaves();
        }
        const Score* part = TestUtils::createPart(m_score.get());
        ASSERT_TRUE(part);
        for (const auto& [from, to] : std::vector<std::pair<int, int> > { { 0, 13 }, { 1, 2 }, { 5, 7 }, { 4, 12 }, { 5, 14 } }) {
            for (const bool isSlur : { false, true }) {
                if (isSlur && (from == 0 || from == 1)) {
                    continue;
                }
                add(isSlur ? static_cast<Spanner*>(Factory::createSlur(m_score->dummy()))
                    : static_cast<Spanner*>(Factory::createHairpin(m_score->dummy()->segment())), from, to);
                const Strings expected = linesOf(m_score.get());
                const Strings expectedInPart = linesOf(part);
                ASSERT_EQ(expected.size(), hasLinkedStaves ? 2u : 1u);
                auto expectLines = [&](const char* when) {
                    EXPECT_EQ(linesOf(m_score.get()), expected) << when << " " << from << "-" << to;
                    EXPECT_EQ(linesOf(part), expectedInPart) << when << " part " << from << "-" << to;
                };
                change([&]() {
                    TimeSig* timeSig = Factory::createTimeSig(m_score->dummy()->segment());
                    timeSig->setSig(Fraction(3, 4), TimeSigType::NORMAL);
                    m_score->cmdAddTimeSig(m_score->firstMeasure(), 0, timeSig, false);
                });
                expectLines("changed");
                undo();
                expectLines("undo");
                redo();
                expectLines("redo");
                undo();
                undo(); // the line
            }
        }
    }
}

TEST_F(Engraving_SplitJoinLinesTests, slursStayAtTheirGraceNotes)
{
    // Within the measures, out of them and into them
    for (const auto& [from, to] : std::vector<std::pair<int, int> > { { 5, 7 }, { 5, 14 }, { 1, 5 } }) {
        Chord* start = addGraceNote(from);
        Chord* end = addGraceNote(to);
        addSlur(start, end);
        for (const bool isSplit : { true, false }) {
            isSplit ? split() : join();
            ASSERT_EQ(m_score->spanner().size(), 1u);
            const Spanner* slur = m_score->spanner().begin()->second;
            EXPECT_EQ(slur->startElement(), chordAt(from)->graceNotes().front()) << from << "-" << to;
            EXPECT_EQ(slur->endElement(), chordAt(to)->graceNotes().front()) << from << "-" << to;
            undo();
            slur = m_score->spanner().begin()->second;
            EXPECT_EQ(slur->startElement(), start);
            EXPECT_EQ(slur->endElement(), end);
        }
        for (int i = 0; i < 3; ++i) {
            undo();
        }
    }
}

TEST_F(Engraving_SplitJoinLinesTests, slursOfPartsAreSaved)
{
    ASSERT_TRUE(TestUtils::createPart(m_score.get()));
    for (const auto& [from, to] : std::vector<std::pair<int, int> > { { 0, 6 }, { 0, 4 }, { 5, 14 } }) {
        addSlur(chordAt(from), chordAt(to));
        const Strings expected { String(u"0: %1-%2").arg(from).arg(to) };
        auto expectSaved = [&](const char* when) {
            const std::unique_ptr<MasterScore> reopened = saveAndReopen();
            ASSERT_TRUE(reopened && reopened->excerpts().size() == 1);
            EXPECT_EQ(linesOf(reopened.get()), expected) << when << " " << from << "-" << to;
            EXPECT_EQ(linesOf(reopened->excerpts().front()->excerptScore()), expected) << when << " part " << from << "-" << to;
        };
        for (const bool isSplit : { true, false }) {
            isSplit ? split() : join();
            expectSaved(isSplit ? "split" : "join");
            undo();
            expectSaved("undo");
        }
        undo();
    }
}

TEST_F(Engraving_SplitJoinLinesTests, partsKeepTheirAdjustments)
{
    Score* part = TestUtils::createPart(m_score.get());
    ASSERT_TRUE(part);
    addSlur(chordAt(5), chordAt(14)); // it reaches out of the measures
    part->doLayout();
    SpannerSegment* segment = part->spanner().begin()->second->frontSegment();
    const PointF offset(0.0, -30.0);
    change([&]() { segment->undoChangeProperty(Pid::SLUR_UOFF1, PropertyValue::fromValue(offset), PropertyFlags::NOSTYLE); });

    for (const bool isSplit : { true, false }) {
        isSplit ? split() : join();
        for (Score* score : { static_cast<Score*>(m_score.get()), part }) {
            score->doLayout();
            const PointF found = score->spanner().begin()->second->frontSegment()->getProperty(Pid::SLUR_UOFF1).value<PointF>();
            EXPECT_EQ(found, score == part ? offset : PointF());
        }
        undo();
    }
}

TEST_F(Engraving_SplitJoinLinesTests, voltasCoverWholeMeasures)
{
    const int end = m_score->lastMeasure()->endTick().ticks() / Constants::DIVISION;
    struct Case {
        std::pair<int, int> volta;
        std::pair<int, int> joined;
    };
    for (const Case& test : { Case { { 0, 8 }, { 0, 12 } }, Case { { 4, 8 }, { 4, 12 } }, Case { { 8, 12 }, { 4, 12 } },
                              Case { { 8, 16 }, { 4, 16 } }, Case { { 4, end }, { 4, end } }, Case { { 12, 16 }, { 12, 16 } } }) {
        add(Factory::createVolta(m_score->dummy()), test.volta.first, test.volta.second);
        const Strings expected { String(u"0: %1-%2").arg(test.volta.first).arg(test.volta.second) };
        split();
        EXPECT_EQ(linesOf(m_score.get()), expected);
        undo();
        join();
        EXPECT_EQ(linesOf(m_score.get()), Strings({ String(u"0: %1-%2").arg(test.joined.first).arg(test.joined.second) }));
        undo();
        EXPECT_EQ(linesOf(m_score.get()), expected);
        undo();
    }

    // Over the last measure, which is the one to be split
    add(Factory::createVolta(m_score->dummy()), end - 4, end);
    change([&]() { m_score->cmdSplitMeasure(chordAt(end - 2)); });
    EXPECT_EQ(linesOf(m_score.get()), Strings({ String(u"0: %1-%2").arg(end - 4).arg(end) }));
}
