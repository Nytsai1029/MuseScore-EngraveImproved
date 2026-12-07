/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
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

#include <QRectF>

#include "ui/uitypes.h"

class QWindow;

namespace muse::ui {
class MacOSWindowChrome
{
public:
    static WindowChromeMetrics apply(QWindow* window, const WindowChromeConfig& config);
    static void updateGlassRegion(QWindow* window, const QRectF& rectInWindow, qreal cornerRadius, qreal opacity = 1.0);
    static void clear(QWindow* window);
};
}
