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

#include <functional>

#include <QAbstractAnimation>

namespace muse::uicomponents {
//! NOTE Calls the function once for each frame of the display while it runs, with the time since the last call.
//! It is an animation without an end, so it goes with the frames of Qt Quick, like the animations of QML
class FrameTicker : public QAbstractAnimation
{
    Q_OBJECT

public:
    explicit FrameTicker(std::function<void(double sec)> onFrame, QObject* parent = nullptr);

    int duration() const override;

    void run();

protected:
    void updateCurrentTime(int currentTime) override;

private:
    std::function<void(double sec)> m_onFrame;
    int m_lastTime = 0;
};
}
