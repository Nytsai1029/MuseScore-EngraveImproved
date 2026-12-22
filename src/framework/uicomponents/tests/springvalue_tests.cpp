/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore BVBA and others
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
#include <vector>

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QThread>

#include "uicomponents/view/springmotion.h"
#include "uicomponents/view/springvalue.h"

using namespace muse::uicomponents;

class UiComponents_SpringValueTests : public ::testing::Test
{
public:
    void SetUp() override
    {
        QObject::connect(&m_spring, &SpringValue::valueChanged, [this]() {
            m_shown.push_back(m_spring.value());
            m_wasRunning.push_back(m_spring.running());
        });
    }

    void waitUntil(const std::function<bool()>& isDone)
    {
        QElapsedTimer timer;
        timer.start();
        while (!isDone() && timer.elapsed() < 3000) {
            QCoreApplication::processEvents(QEventLoop::AllEvents, 5);
        }
        ASSERT_TRUE(isDone());
    }

    SpringValue m_spring;
    std::vector<double> m_shown;
    std::vector<bool> m_wasRunning;
};

TEST_F(UiComponents_SpringValueTests, GoesOnFromWhereItWasSeenAfterAStall)
{
    //! [GIVEN] The spring has just been sent to a new place
    m_spring.setTarget(100.0);
    ASSERT_TRUE(m_spring.running());

    //! [WHEN] The interface is blocked before the first frame
    QThread::msleep(200);
    waitUntil([this]() { return !m_shown.empty(); });

    //! [THEN] The first frame shows the start of the motion, not where it would have been without the stall
    SpringMotion oneFrame;
    oneFrame.target = 100.0;
    oneFrame.advance(SpringMotion::MAX_FRAME_SEC);
    EXPECT_LE(m_shown.front(), oneFrame.value + 1e-9);
    EXPECT_GT(m_shown.front(), 0.0);
}

TEST_F(UiComponents_SpringValueTests, LastValueIsTheTargetAndComesWhileItRuns)
{
    m_spring.setResponse(0.05);
    m_spring.setTarget(1.0);
    waitUntil([this]() { return !m_spring.running(); });

    EXPECT_EQ(m_shown.back(), 1.0);
    EXPECT_TRUE(m_wasRunning.back());
    EXPECT_EQ(m_spring.velocity(), 0.0);
}

TEST_F(UiComponents_SpringValueTests, IsAtTheTargetAtOnceWithoutAnimations)
{
    //! [WHEN] The animations are turned off on the way (Reduce Motion)
    m_spring.setTarget(100.0);
    waitUntil([this]() { return !m_shown.empty(); });
    m_spring.setAnimated(false);

    //! [THEN] The spring is at rest at the target, and follows it from now on
    EXPECT_FALSE(m_spring.running());
    EXPECT_EQ(m_spring.value(), 100.0);

    m_spring.setTarget(40.0);
    EXPECT_FALSE(m_spring.running());
    EXPECT_EQ(m_spring.value(), 40.0);

    m_spring.impulse(500.0);
    m_spring.restart(0.0, 10.0);
    EXPECT_FALSE(m_spring.running());
    EXPECT_EQ(m_spring.value(), 40.0);
}

TEST_F(UiComponents_SpringValueTests, KeepsItsSpeedWhenItIsSentElsewhere)
{
    m_spring.setTarget(100.0);
    waitUntil([this]() { return m_spring.value() > 20.0; });

    const double value = m_spring.value();
    const double velocity = m_spring.velocity();
    EXPECT_GT(velocity, 0.0);

    m_spring.setTarget(0.0);
    EXPECT_EQ(m_spring.value(), value);
    EXPECT_EQ(m_spring.velocity(), velocity);
}
