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
#pragma once

#include <QObject>
#include <QQmlParserStatus>

#include "frameticker.h"
#include "springmotion.h"

namespace muse::uicomponents {
//! NOTE A value which follows its target like a spring, for QML. It can be sent to a new target at any time
//! and keeps its speed. Nothing runs while it is at rest
class SpringValue : public QObject, public QQmlParserStatus
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)

    Q_PROPERTY(qreal target READ target WRITE setTarget NOTIFY targetChanged)
    Q_PROPERTY(qreal response READ response WRITE setResponse NOTIFY responseChanged)
    Q_PROPERTY(qreal dampingFraction READ dampingFraction WRITE setDampingFraction NOTIFY dampingFractionChanged)
    Q_PROPERTY(qreal epsilon READ epsilon WRITE setEpsilon NOTIFY epsilonChanged)

    //! NOTE When off (Reduce Motion), the value is always at the target
    Q_PROPERTY(bool animated READ animated WRITE setAnimated NOTIFY animatedChanged)

    Q_PROPERTY(qreal value READ value NOTIFY valueChanged)
    Q_PROPERTY(qreal velocity READ velocity NOTIFY valueChanged)
    Q_PROPERTY(bool running READ running NOTIFY runningChanged)

public:
    explicit SpringValue(QObject* parent = nullptr);

    qreal target() const;
    void setTarget(qreal target);

    qreal response() const;
    void setResponse(qreal response);

    qreal dampingFraction() const;
    void setDampingFraction(qreal damping);

    qreal epsilon() const;
    void setEpsilon(qreal epsilon);

    bool animated() const;
    void setAnimated(bool animated);

    qreal value() const;
    qreal velocity() const;
    bool running() const;

    Q_INVOKABLE void snap(qreal value);
    Q_INVOKABLE void restart(qreal fromValue, qreal initialVelocity = 0.0);
    Q_INVOKABLE void impulse(qreal velocity);

signals:
    void targetChanged();
    void responseChanged();
    void dampingFractionChanged();
    void epsilonChanged();
    void animatedChanged();
    void valueChanged();
    void runningChanged();

private:
    void classBegin() override;
    void componentComplete() override;

    void run();
    void onFrame(double sec);

    SpringMotion m_motion;
    FrameTicker m_ticker;
    qreal m_epsilon = 0.0005;
    bool m_animated = true;
    bool m_completed = true;
};
}
