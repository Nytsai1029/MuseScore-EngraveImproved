/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2022 MuseScore BVBA and others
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

#ifndef MUSE_UI_IPLATFORMTHEME_H
#define MUSE_UI_IPLATFORMTHEME_H

#include <QRectF>

#include "modularity/imoduleinterface.h"
#include "async/notification.h"
#include "uitypes.h"

class QWindow;

namespace muse::ui {
class IPlatformTheme : MODULE_EXPORT_INTERFACE
{
    INTERFACE_ID(IPlatformTheme)

public:
    virtual ~IPlatformTheme() = default;

    virtual void startListening() = 0;
    virtual void stopListening() = 0;

    virtual bool isFollowSystemThemeAvailable() const = 0;

    virtual bool isSystemThemeDark() const = 0;
    virtual async::Notification platformThemeChanged() const = 0;

    virtual void startAccessibilityListening() {}
    virtual void stopAccessibilityListening() {}

    virtual bool isReduceTransparencyEnabled() const { return false; }
    virtual bool isIncreaseContrastEnabled() const { return false; }
    virtual bool isReduceMotionEnabled() const { return false; }
    virtual async::Notification platformAccessibilityChanged() const { return {}; }

    virtual bool isGlobalMenuAvailable() const = 0;

    virtual void applyPlatformStyleOnAppForTheme(const ThemeCode& themeCode) = 0;
    virtual void applyPlatformStyleOnWindowForTheme(QWindow* window, const ThemeCode& themeCode) = 0;

    virtual WindowChromeMetrics applyWindowChrome(QWindow* window, const WindowChromeConfig& config)
    {
        (void)window;
        (void)config;
        return {};
    }

    virtual void updateNativeGlassRegion(QWindow* window, const QRectF& rectInWindow, qreal cornerRadius, qreal opacity = 1.0)
    {
        (void)window;
        (void)rectInWindow;
        (void)cornerRadius;
        (void)opacity;
    }

    virtual void clearWindowChrome(QWindow* window)
    {
        (void)window;
    }
};
}

#endif // MUSE_UI_IPLATFORMTHEME_H
