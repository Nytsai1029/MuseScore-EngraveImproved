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

#include <cmath>

#include "uicomponents/view/springmotion.h"

using namespace muse::uicomponents;

namespace {
SpringMotion makeMotion(double response, double damping)
{
    SpringMotion motion;
    motion.value = 0.0;
    motion.target = 100.0;
    motion.velocity = 250.0;
    motion.response = response;
    motion.damping = damping;
    return motion;
}
}

class UiComponents_SpringMotionTests : public ::testing::TestWithParam<double>
{
};

TEST_P(UiComponents_SpringMotionTests, SameMotionOnEachDisplay)
{
    //! [GIVEN] The same spring on a display of 60 Hz, of 120 Hz, and with frames of different lengths
    SpringMotion slow = makeMotion(0.30, GetParam());
    SpringMotion fast = slow;
    SpringMotion uneven = slow;

    for (int frame = 0; frame < 30; ++frame) {
        //! [WHEN] The same time goes by
        slow.advance(1.0 / 60.0);

        fast.advance(1.0 / 120.0);
        fast.advance(1.0 / 120.0);

        uneven.advance(0.3 / 60.0);
        uneven.advance(0.7 / 60.0);

        //! [THEN] It is at the same place, with the same speed
        EXPECT_NEAR(slow.value, fast.value, 1e-7);
        EXPECT_NEAR(slow.velocity, fast.velocity, 1e-6);
        EXPECT_NEAR(slow.value, uneven.value, 1e-7);
        EXPECT_NEAR(slow.velocity, uneven.velocity, 1e-6);
    }
}

TEST_P(UiComponents_SpringMotionTests, SpeedIsTheSlopeOfTheMotion)
{
    SpringMotion motion = makeMotion(0.30, GetParam());
    constexpr double STEP = 1e-6;

    for (int frame = 0; frame < 20; ++frame) {
        motion.advance(1.0 / 60.0);

        SpringMotion next = motion;
        next.advance(STEP);
        EXPECT_NEAR((next.value - motion.value) / STEP, motion.velocity, 0.05);
    }
}

TEST_P(UiComponents_SpringMotionTests, ComesToRestAtTheTarget)
{
    SpringMotion motion = makeMotion(0.30, GetParam());

    int frames = 0;
    while (!motion.isSettled(0.1) && frames < 600) {
        motion.advance(1.0 / 120.0);
        ++frames;
    }

    EXPECT_LT(frames, 240);

    //! [THEN] When it is said to be at rest, nothing more of the motion could be seen
    for (int frame = 0; frame < 60; ++frame) {
        motion.advance(1.0 / 120.0);
        EXPECT_NEAR(motion.value, motion.target, 0.15);
    }
}

INSTANTIATE_TEST_SUITE_P(Damping, UiComponents_SpringMotionTests, ::testing::Values(0.62, 0.80, 1.0, 1.4));

TEST(UiComponents_SpringMotionOvershootTests, CriticallyDampedDoesNotOvershoot)
{
    SpringMotion motion;
    motion.target = 1.0;
    motion.response = 0.28;
    motion.damping = 1.0;

    double previous = motion.value;
    for (int frame = 0; frame < 240; ++frame) {
        motion.advance(1.0 / 120.0);
        EXPECT_LE(motion.value, 1.0 + 1e-12);
        EXPECT_GE(motion.value, previous - 1e-12);
        previous = motion.value;
    }
}
