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
#include <memory>

#include "global/containers.h"

#include "dom/anchors.h"
#include "dom/clef.h"
#include "dom/excerpt.h"
#include "dom/factory.h"
#include "dom/masterscore.h"
#include "dom/measure.h"
#include "dom/segment.h"
#include "dom/staff.h"
#include "dom/stafftext.h"
#include "dom/textline.h"
#include "dom/undo.h"

#include "utils/scorerw.h"
#include "utils/testutils.h"

using namespace mu::engraving;

//! Places between the beats, and other segments: what a command refers to is kept, the empty ones come and go
class Engraving_TimeTickTests : public ::testing::Test
{
protected:
    void SetUp() override
    {
        m_score.reset(ScoreRW::readScore(u"measure_data/measure-1.mscx")); // two quarters in a measure
        ASSERT_TRUE(m_score);
        m_measure = m_score->firstMeasure();
    }

    template<typename Func>
    void change(Func func)
    {
        m_score->startCmd(TranslatableString::untranslatable("Time tick tests"));
        func();
        m_score->endCmd();
    }

    void undo() { m_score->undoRedo(true, nullptr); }
    void redo() { m_score->undoRedo(false, nullptr); }

    //! When something else is selected, the places that are not needed are removed
    void selectSomethingElse() { m_score->hideAnchors(); }

    Segment* placeAt(const Fraction& tick) const { return m_measure->findSegment(SegmentType::TimeTick, tick); }

    void expectIntact(const Measure* measure = nullptr) const
    {
        measure = measure ? measure : m_measure;
        int count = 0;
        for (const Segment* segment = measure->first(); segment; segment = segment->next()) {
            ++count;
        }
        EXPECT_EQ(count, measure->segments().size());
    }

    std::unique_ptr<MasterScore> m_score;
    Measure* m_measure = nullptr;
};

TEST_F(Engraving_TimeTickTests, emptyPlacesAreRemoved)
{
    m_measure->getSegment(SegmentType::TimeTick, Fraction(1, 8));
    selectSomethingElse();
    EXPECT_FALSE(placeAt(Fraction(1, 8)));
}

TEST_F(Engraving_TimeTickTests, textComesBackToItsPlace)
{
    // The place comes with the command, as when a measure is rewritten
    const Fraction tick(3, 8);
    StaffText* text = nullptr;
    change([&]() {
        Segment* place = m_measure->undoGetSegment(SegmentType::TimeTick, tick);
        text = Factory::createStaffText(place);
        text->setParent(place);
        text->setTrack(0);
        text->setXmlText(u"text");
        m_score->undoAddElement(text);
    });
    Segment* place = text->segment();
    auto isShown = [&]() {
        return placeAt(tick) == place && muse::contains(place->annotations(), static_cast<EngravingItem*>(text));
    };
    ASSERT_TRUE(isShown());

    for (const bool isMoved : { true, false }) {
        change([&]() {
            if (isMoved) {
                m_score->undoChangeParent(text, m_measure->first(SegmentType::ChordRest), 0);
            } else {
                m_score->undoRemoveElement(text);
            }
        });
        selectSomethingElse();
        expectIntact();
        undo();
        EXPECT_TRUE(isShown());
    }

    undo();
    EXPECT_FALSE(placeAt(tick));
    expectIntact();
    redo();
    EXPECT_TRUE(isShown());
    expectIntact();
}

TEST_F(Engraving_TimeTickTests, lineComesBackToItsPlaces)
{
    TextLine* line = Factory::createTextLine(m_score->dummy());
    line->setTrack(0);
    line->setTrack2(0);
    line->setTick(Fraction(1, 8));
    line->setTick2(Fraction(3, 8));
    change([&]() {
        m_measure->getSegment(SegmentType::TimeTick, Fraction(1, 8));
        m_measure->getSegment(SegmentType::TimeTick, Fraction(3, 8));
        m_score->undoAddElement(line);
    });
    const EngravingItem* start = line->startElement();
    ASSERT_TRUE(start);

    undo();
    selectSomethingElse();
    redo();
    EXPECT_EQ(line->startElement(), start);
    EXPECT_EQ(line->tick(), Fraction(1, 8));
    EXPECT_EQ(line->tick2(), Fraction(3, 8));
    expectIntact();
}

TEST_F(Engraving_TimeTickTests, selectionKeepsItsEnd)
{
    Segment* end = m_measure->getSegment(SegmentType::TimeTick, Fraction(3, 8));
    m_score->selection().setRange(m_measure->first(SegmentType::ChordRest), end, 0, 1);
    selectSomethingElse();
    EXPECT_EQ(placeAt(Fraction(3, 8)), end);

    m_score->deselectAll();
    selectSomethingElse();
    EXPECT_FALSE(placeAt(Fraction(3, 8)));
}

TEST_F(Engraving_TimeTickTests, placeThatLayoutHasFoundIsKeptToo)
{
    // A line up to the second note, which goes away when the first one is made longer
    TextLine* line = Factory::createTextLine(m_score->dummy());
    line->setTrack(0);
    line->setTrack2(0);
    line->setTick(Fraction(0, 1));
    line->setTick2(Fraction(1, 4));
    change([&]() { m_score->undoAddElement(line); });
    change([&]() { m_score->changeCRlen(toChordRest(m_measure->first(SegmentType::ChordRest)->element(0)), DurationType::V_HALF); });
    ASSERT_FALSE(m_measure->findSegment(SegmentType::ChordRest, Fraction(1, 4)));
    const EngravingItem* end = line->endElement();
    ASSERT_TRUE(end);

    for (int i = 0; i < 2; ++i) {
        undo();
        selectSomethingElse();
        redo();
        EXPECT_EQ(line->endElement(), end);
        EXPECT_EQ(line->tick2(), Fraction(1, 4));
        expectIntact();
    }
}

TEST_F(Engraving_TimeTickTests, inputPositionIsKept)
{
    Segment* place = m_measure->getSegment(SegmentType::TimeTick, Fraction(1, 8));
    m_score->inputState().setSegment(place);
    selectSomethingElse();
    EXPECT_EQ(placeAt(Fraction(1, 8)), place);
}

TEST_F(Engraving_TimeTickTests, emptySegmentOfAPartCanBeUndone)
{
    // As when measures are joined: the staff of the part is copied into a new measure
    Score* part = TestUtils::createPart(m_score.get());
    ASSERT_TRUE(part);
    Measure* measure = nullptr;
    const EngravingObject* added = nullptr;
    change([&]() {
        Score::InsertMeasureOptions options;
        options.createEmptyMeasures = true;
        m_score->insertMeasure(m_measure, options);
        measure = part->firstMeasure();
        added = measure->undoGetSegment(SegmentType::Ambitus, measure->tick());
        Excerpt::cloneStaff2(m_score->staff(0), part->staff(0), measure->tick(), measure->endTick());
        EXPECT_FALSE(measure->findSegment(SegmentType::Ambitus, measure->tick()));
    });
    expectIntact(measure);

    // The command that has added it goes on referring to it, so it is not deleted but removed by a command
    const auto& commands = m_score->undoStack()->last()->commands();
    EXPECT_TRUE(std::any_of(commands.cbegin(), commands.cend(), [&](const UndoCommand* command) {
        return command->type() == CommandType::RemoveElement && command->objectItems().front() == added;
    }));
    undo();
    redo();
    expectIntact(measure);
}

TEST_F(Engraving_TimeTickTests, clefOfAPartComesBackOnce)
{
    m_score.reset(ScoreRW::readScore(u"join_data/join01.mscx")); // one staff
    ASSERT_TRUE(m_score);
    m_measure = m_score->firstMeasure();
    change([&]() { m_score->undoChangeClef(m_score->staff(0), m_measure, ClefType::F); });
    Score* part = TestUtils::createPart(m_score.get());
    ASSERT_TRUE(part);
    auto expectOneClef = [&]() {
        part->doLayout();
        std::vector<const Clef*> clefs;
        for (const Segment& segment : part->firstMeasure()->segments()) {
            if (segment.isHeaderClefType()) {
                clefs.push_back(toClef(segment.element(0)));
            }
        }
        ASSERT_EQ(clefs.size(), 1u);
        ASSERT_TRUE(clefs.front());
        EXPECT_EQ(clefs.front()->clefType(), ClefType::F);
    };
    m_measure->findSegment(SegmentType::HeaderClef, Fraction(0, 1))->setHeader(true); // as if layout had made it
    expectOneClef();

    // This removes the staff and copies the one of the score again
    change([&]() { part->excerpt()->setVoiceVisible(part->staff(0), 1, false); });
    part->doLayout();
    undo();
    expectOneClef();
}
