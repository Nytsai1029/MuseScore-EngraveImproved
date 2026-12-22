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

#include <memory>

#include <QPointer>
#include <QString>

class QQuickWindow;

namespace muse::autobot {
//! NOTE Measures how smoothly a window is drawn. While it runs, the window draws one frame after another
//! (even when nothing changes in it), so each long time between two frames is a stall which the user would see
class FrameTimingRecorder
{
public:
    FrameTimingRecorder();
    ~FrameTimingRecorder();

    void start(QQuickWindow* window);

    //! NOTE Adds a line with the results to the file (CSV), which is created with a header if it does not exist
    bool stop(const QString& name, const QString& csvPath);

    bool isRunning() const;

private:
    struct State;

    void disconnectWindow();

    std::shared_ptr<State> m_state;
    QPointer<QQuickWindow> m_window;
};
}
