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
#include "springvalue.h"

#include <algorithm>

#include "global/realfn.h"

using namespace muse::uicomponents;

SpringValue::SpringValue(QObject* parent)
    : QObject(parent), m_ticker([this](double sec) { onFrame(sec); })
{
    connect(&m_ticker, &QAbstractAnimation::stateChanged, this, &SpringValue::runningChanged);
}

//! NOTE The first values are set while the component is made: they are where the spring starts, not a motion
void SpringValue::classBegin()
{
    m_completed = false;
}

void SpringValue::componentComplete()
{
    m_completed = true;
    snap(m_motion.target);
}

qreal SpringValue::target() const
{
    return m_motion.target;
}

void SpringValue::setTarget(qreal target)
{
    if (m_motion.target == target) {
        return;
    }

    m_motion.target = target;
    emit targetChanged();

    if (!m_completed || !m_animated || m_motion.isSettled(m_epsilon)) {
        snap(target);
        return;
    }

    run();
}

qreal SpringValue::response() const
{
    return m_motion.response;
}

void SpringValue::setResponse(qreal response)
{
    if (muse::RealIsEqual(m_motion.response, response)) {
        return;
    }

    m_motion.response = response;
    emit responseChanged();
}

qreal SpringValue::dampingFraction() const
{
    return m_motion.damping;
}

void SpringValue::setDampingFraction(qreal damping)
{
    if (muse::RealIsEqual(m_motion.damping, damping)) {
        return;
    }

    m_motion.damping = damping;
    emit dampingFractionChanged();
}

qreal SpringValue::epsilon() const
{
    return m_epsilon;
}

void SpringValue::setEpsilon(qreal epsilon)
{
    if (m_epsilon == epsilon) {
        return;
    }

    m_epsilon = epsilon;
    emit epsilonChanged();
}

bool SpringValue::animated() const
{
    return m_animated;
}

void SpringValue::setAnimated(bool animated)
{
    if (m_animated == animated) {
        return;
    }

    m_animated = animated;
    emit animatedChanged();

    if (!m_animated) {
        snap(m_motion.target);
    }
}

qreal SpringValue::value() const
{
    return m_motion.value;
}

qreal SpringValue::velocity() const
{
    return m_motion.velocity;
}

bool SpringValue::running() const
{
    return m_ticker.state() == QAbstractAnimation::Running;
}

void SpringValue::snap(qreal value)
{
    m_ticker.stop();

    if (m_motion.value == value && m_motion.velocity == 0.0) {
        return;
    }

    m_motion.value = value;
    m_motion.velocity = 0.0;
    emit valueChanged();
}

void SpringValue::restart(qreal fromValue, qreal initialVelocity)
{
    if (!m_animated) {
        snap(m_motion.target);
        return;
    }

    m_motion.value = fromValue;
    m_motion.velocity = initialVelocity;
    emit valueChanged();

    run();
}

void SpringValue::impulse(qreal velocity)
{
    if (!m_animated) {
        return;
    }

    m_motion.velocity += velocity;
    run();
}

void SpringValue::run()
{
    m_ticker.run();
}

void SpringValue::onFrame(double sec)
{
    m_motion.advance(std::min(sec, SpringMotion::MAX_FRAME_SEC));

    const bool isLast = m_motion.isSettled(m_epsilon);
    if (isLast) {
        m_motion.settle();
    }

    //! NOTE The last value comes while the spring still runs: what is done when it stops can rely on it.
    //! The handler may also send the spring to a new target
    emit valueChanged();

    if (isLast && m_motion.isSettled(m_epsilon)) {
        m_ticker.stop();
    }
}
