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
#include "frameticker.h"

using namespace muse::uicomponents;

FrameTicker::FrameTicker(std::function<void(double sec)> onFrame, QObject* parent)
    : QAbstractAnimation(parent), m_onFrame(std::move(onFrame))
{
}

int FrameTicker::duration() const
{
    return -1;
}

void FrameTicker::run()
{
    if (state() == Running) {
        return;
    }

    m_lastTime = 0;
    start();
}

void FrameTicker::updateCurrentTime(int currentTime)
{
    const int elapsed = currentTime - m_lastTime;
    if (elapsed <= 0) {
        return;
    }

    m_lastTime = currentTime;
    m_onFrame(elapsed / 1000.0);
}
