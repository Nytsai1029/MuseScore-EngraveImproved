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
#include "frametimingrecorder.h"

#include <algorithm>
#include <mutex>
#include <vector>

#include <QElapsedTimer>
#include <QFile>
#include <QMetaObject>
#include <QQuickWindow>
#include <QTextStream>

#include "log.h"

using namespace muse::autobot;

namespace {
constexpr double NSEC_IN_MSEC = 1e6;
constexpr double FRAME_60HZ_MS = 1000.0 / 60.0;

double percentile(std::vector<double> values, double part)
{
    if (values.empty()) {
        return 0.0;
    }

    std::sort(values.begin(), values.end());
    const size_t index = static_cast<size_t>(part * static_cast<double>(values.size() - 1) + 0.5);
    return values.at(std::min(index, values.size() - 1));
}
}

//! NOTE The signals of the window come from the render thread, and one can still be on its way when the recorder
//! has been stopped, so the state is shared with the handlers and has its own lock
struct FrameTimingRecorder::State {
    std::mutex mutex;
    QElapsedTimer clock;
    bool isActive = true;

    qint64 syncStart = -1;
    qint64 renderStart = -1;
    qint64 prevSwap = -1;

    std::vector<double> intervals;
    std::vector<double> syncs;
    std::vector<double> renders;

    std::vector<QMetaObject::Connection> connections;
};

FrameTimingRecorder::FrameTimingRecorder() = default;

FrameTimingRecorder::~FrameTimingRecorder()
{
    disconnectWindow();
}

bool FrameTimingRecorder::isRunning() const
{
    return m_state != nullptr;
}

void FrameTimingRecorder::start(QQuickWindow* window)
{
    disconnectWindow();

    if (!window) {
        LOGE() << "no window to measure";
        return;
    }

    std::shared_ptr<State> state = std::make_shared<State>();
    state->clock.start();
    m_state = state;
    m_window = window;

    auto handle = [state](auto func) {
        return [state, func]() {
            std::lock_guard<std::mutex> lock(state->mutex);
            if (state->isActive) {
                func(*state, state->clock.nsecsElapsed());
            }
        };
    };

    auto connectTo = [&](auto signal, auto func) {
        state->connections.push_back(QObject::connect(window, signal, window, handle(func), Qt::DirectConnection));
    };

    connectTo(&QQuickWindow::beforeSynchronizing, [](State& s, qint64 now) {
        s.syncStart = now;
    });
    connectTo(&QQuickWindow::afterSynchronizing, [](State& s, qint64 now) {
        if (s.syncStart >= 0) {
            s.syncs.push_back((now - s.syncStart) / NSEC_IN_MSEC);
        }
    });
    connectTo(&QQuickWindow::beforeRendering, [](State& s, qint64 now) {
        s.renderStart = now;
    });
    connectTo(&QQuickWindow::afterRendering, [](State& s, qint64 now) {
        if (s.renderStart >= 0) {
            s.renders.push_back((now - s.renderStart) / NSEC_IN_MSEC);
        }
    });
    connectTo(&QQuickWindow::frameSwapped, [](State& s, qint64 now) {
        if (s.prevSwap >= 0) {
            s.intervals.push_back((now - s.prevSwap) / NSEC_IN_MSEC);
        }
        s.prevSwap = now;
    });

    state->connections.push_back(QObject::connect(window, &QQuickWindow::frameSwapped, window, &QQuickWindow::update,
                                                  Qt::QueuedConnection));
    window->update();
}

bool FrameTimingRecorder::stop(const QString& name, const QString& csvPath)
{
    if (!m_state) {
        LOGE() << "frame timing has not been started";
        return false;
    }

    std::shared_ptr<State> state = m_state;
    disconnectWindow();

    std::lock_guard<std::mutex> lock(state->mutex);
    const std::vector<double>& intervals = state->intervals;
    const auto over = [&intervals](double ms) {
        return std::count_if(intervals.begin(), intervals.end(), [ms](double v) { return v > ms; });
    };

    QFile file(csvPath);
    const bool needHeader = !file.exists();
    if (!file.open(QIODevice::Append | QIODevice::Text)) {
        LOGE() << "failed to open the file: " << csvPath;
        return false;
    }

    QTextStream out(&file);
    out.setRealNumberNotation(QTextStream::FixedNotation);
    out.setRealNumberPrecision(2);

    if (needHeader) {
        out << "action,frames,median_ms,p95_ms,max_ms,over_17ms,over_33ms,sync_p95_ms,sync_max_ms,render_p95_ms,render_max_ms\n";
    }

    out << name << ',' << intervals.size()
        << ',' << percentile(intervals, 0.5) << ',' << percentile(intervals, 0.95) << ',' << percentile(intervals, 1.0)
        << ',' << over(FRAME_60HZ_MS + 0.3) << ',' << over(2.0 * FRAME_60HZ_MS)
        << ',' << percentile(state->syncs, 0.95) << ',' << percentile(state->syncs, 1.0)
        << ',' << percentile(state->renders, 0.95) << ',' << percentile(state->renders, 1.0) << '\n';

    return true;
}

void FrameTimingRecorder::disconnectWindow()
{
    if (!m_state) {
        return;
    }

    {
        std::lock_guard<std::mutex> lock(m_state->mutex);
        m_state->isActive = false;
    }

    for (const QMetaObject::Connection& connection : m_state->connections) {
        QObject::disconnect(connection);
    }

    m_state.reset();
    m_window.clear();
}
