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

#include "dom/factory.h"
#include "dom/masterscore.h"
#include "dom/mscore.h"
#include "dom/ottava.h"
#include "dom/staff.h"

#include "utils/scorerw.h"

using namespace mu::engraving;

static const String SCORE(u"symbols_data/twoParts.mscx"); // four measures of four quarters in each of two systems

//! The bends of a broken ottava line
class Engraving_OttavaTests : public ::testing::Test
{
protected:
    void SetUp() override
    {
        m_useRead302 = MScore::useRead302InTestMode;
        MScore::useRead302InTestMode = false;
        m_score.reset(ScoreRW::readScore(SCORE));
        ASSERT_TRUE(m_score);

        Ottava* ottava = Factory::createOttava(m_score->dummy());
        ottava->setTrack(0);
        ottava->setTrack2(0);
        ottava->setTick(Fraction(0, 1));
        ottava->setTick2(Fraction(2, 1));
        ottava->setAllowBrokenLine(true);
        ottava->setBreakPointsCount(2);
        change([&]() { m_score->undoAddElement(ottava); });
        ASSERT_EQ(ottava->spannerSegments().size(), 1u);

        m_segment = toOttavaSegment(ottava->spannerSegments().front());
        EngravingItem* item = m_segment;
        change([&]() {
            item->undoChangeProperty(Pid::OTTAVA_BREAK_POINT_1_OFFSET, FIRST);
            item->undoChangeProperty(Pid::OTTAVA_BREAK_POINT_2_OFFSET, SECOND);
            item->undoChangeProperty(Pid::OFFSET2, END);
        });
        expectOffsets(1.0);
    }

    void TearDown() override
    {
        MScore::useRead302InTestMode = m_useRead302;
    }

    void change(const std::function<void()>& func)
    {
        m_score->startCmd(TranslatableString::untranslatable("Ottava tests"));
        func();
        m_score->endCmd();
    }

    //! The bends keep their proportion to the end of the line, which was always scaled
    void expectOffsets(double scale)
    {
        for (const auto& [actual, original] : { std::pair(m_segment->turningPointOffset(0), FIRST),
                                                std::pair(m_segment->turningPointOffset(1), SECOND),
                                                std::pair(m_segment->userOff2(), END) }) {
            EXPECT_NEAR(actual.x(), original.x() * scale, 1e-6);
            EXPECT_NEAR(actual.y(), original.y() * scale, 1e-6);
        }
    }

    const PointF FIRST = PointF(10.0, -20.0);
    const PointF SECOND = PointF(-5.0, 30.0);
    const PointF END = PointF(8.0, 4.0);

    std::unique_ptr<MasterScore> m_score;
    OttavaSegment* m_segment = nullptr;

private:
    bool m_useRead302 = false;
};

TEST_F(Engraving_OttavaTests, bendsScaleWithStaffSpace)
{
    const double spatium = m_score->style().spatium();

    change([&]() { m_score->undoChangeStyleVal(Sid::spatium, spatium * 0.5); });
    expectOffsets(0.5);

    m_score->undoRedo(true, nullptr);
    expectOffsets(1.0);
}

TEST_F(Engraving_OttavaTests, bendsScaleWithStaffSize)
{
    change([&]() { m_score->staff(0)->undoChangeProperty(Pid::MAG, 0.5); });
    expectOffsets(0.5);

    m_score->undoRedo(true, nullptr);
    expectOffsets(1.0);
}

TEST_F(Engraving_OttavaTests, resetStraightensTheLine)
{
    change([&]() { m_segment->reset(); });
    expectOffsets(0.0);
    EXPECT_FALSE(m_segment->isUserModified());
    EXPECT_EQ(m_segment->turningPointsCount(), 2); // they can be dragged again

    m_score->undoRedo(true, nullptr);
    expectOffsets(1.0);
}
