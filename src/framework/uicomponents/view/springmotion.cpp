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
#include "springmotion.h"

#include <algorithm>
#include <cmath>

using namespace muse::uicomponents;

namespace {
constexpr double PI = 3.14159265358979323846;
constexpr double MIN_RESPONSE = 0.02;
constexpr double MIN_DAMPING = 0.05;
constexpr double CRITICAL_DAMPING_TOLERANCE = 1e-4;

//! NOTE A motion is over when it would not cross the smallest visible difference in this time any more
constexpr double SETTLE_TIME_SEC = 1.0 / 12.0;
}

void SpringMotion::advance(double sec)
{
    if (sec <= 0.0) {
        return;
    }

    const double w = 2.0 * PI / std::max(response, MIN_RESPONSE);
    const double z = std::max(damping, MIN_DAMPING);
    const double x0 = value - target;
    const double v0 = velocity;

    double x = 0.0;
    double v = 0.0;

    if (std::abs(z - 1.0) < CRITICAL_DAMPING_TOLERANCE) {
        const double b = v0 + w * x0;
        const double decay = std::exp(-w * sec);
        x = (x0 + b * sec) * decay;
        v = (b - w * (x0 + b * sec)) * decay;
    } else if (z < 1.0) {
        const double wd = w * std::sqrt(1.0 - z * z);
        const double b = (v0 + z * w * x0) / wd;
        const double decay = std::exp(-z * w * sec);
        const double c = std::cos(wd * sec);
        const double s = std::sin(wd * sec);
        x = decay * (x0 * c + b * s);
        v = decay * ((b * wd - z * w * x0) * c - (x0 * wd + z * w * b) * s);
    } else {
        const double root = w * std::sqrt(z * z - 1.0);
        const double r1 = -z * w + root;
        const double r2 = -z * w - root;
        const double b = (v0 - r1 * x0) / (r2 - r1);
        const double a = x0 - b;
        x = a * std::exp(r1 * sec) + b * std::exp(r2 * sec);
        v = a * r1 * std::exp(r1 * sec) + b * r2 * std::exp(r2 * sec);
    }

    value = target + x;
    velocity = v;
}

bool SpringMotion::isSettled(double epsilon) const
{
    return std::abs(value - target) < epsilon && std::abs(velocity) * SETTLE_TIME_SEC < epsilon;
}

void SpringMotion::settle()
{
    value = target;
    velocity = 0.0;
}
