/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited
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

#include <QColor>
#include <QRectF>
#include <QtGlobal>

#include "rastrumclef.h"

class QWindow;

namespace mu::appshell {
//! What moves on the loading screen: the pen which draws the clef, and the bar beside "Loading…".
//! Core Animation plays it by itself. The main thread is busy during nearly the whole start of the app, a timer gets no turn there.
class SplashMotion
{
    Q_DISABLE_COPY_MOVE(SplashMotion)

public:
    struct Bar {
        QRectF track;
        qreal length = 0.0;
        QColor color;
    };

    static bool isAvailable();

    //! Hands over everything which has been shown to the system. On macOS a new window comes on the screen only then,
    //! otherwise it has to wait for the event loop.
    static void present(QWindow* window, qreal cornerRadius);

    //! The window has to be on the screen, with RastrumClef::paintBegin() on it. A bar without a length is not shown.
    SplashMotion(QWindow* window, const RastrumClef& clef, const Bar& bar);
    ~SplashMotion();

private:
    [[maybe_unused]] void* m_view = nullptr;
};
}
