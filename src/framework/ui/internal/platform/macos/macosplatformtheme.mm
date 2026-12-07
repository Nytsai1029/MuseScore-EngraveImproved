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

#include "macosplatformtheme.h"
#include "macoswindowchrome.h"
#include "log.h"

#include <Cocoa/Cocoa.h>
#include <QApplication>
#include <QFile>
#include <QPalette>
#include <QWindow>

using namespace muse::ui;
using namespace muse::async;

id<NSObject> darkModeObserverToken = nil;
static id<NSObject> accessibilityObserverToken = nil;

MacOSPlatformTheme::~MacOSPlatformTheme()
{
    stopListening();
    stopAccessibilityListening();
}

void MacOSPlatformTheme::startListening()
{
    if (!darkModeObserverToken) {
        darkModeObserverToken = [[NSDistributedNotificationCenter defaultCenter]
                                 addObserverForName:@"AppleInterfaceThemeChangedNotification"
                                 object:nil
                                 queue:nil
                                 usingBlock:^(NSNotification*) {
                                     m_platformThemeChanged.notify();
                                 }];
    }
}

void MacOSPlatformTheme::stopListening()
{
    if (darkModeObserverToken) {
        [[NSDistributedNotificationCenter defaultCenter] removeObserver:darkModeObserverToken];
        darkModeObserverToken = nil;
    }
}

bool MacOSPlatformTheme::isFollowSystemThemeAvailable() const
{
    // Supported from macOS 10.14, while our minimum supported version is 10.15
    return true;
}

bool MacOSPlatformTheme::isSystemThemeDark() const
{
    NSString* systemMode = [[NSUserDefaults standardUserDefaults] stringForKey:@"AppleInterfaceStyle"];
    return [systemMode isEqualToString:@"Dark"];
}

bool MacOSPlatformTheme::isGlobalMenuAvailable() const
{
    return true;
}

Notification MacOSPlatformTheme::platformThemeChanged() const
{
    return m_platformThemeChanged;
}

void MacOSPlatformTheme::startAccessibilityListening()
{
    if (!accessibilityObserverToken) {
        accessibilityObserverToken = [[[NSWorkspace sharedWorkspace] notificationCenter]
                                      addObserverForName:NSWorkspaceAccessibilityDisplayOptionsDidChangeNotification
                                      object:nil
                                      queue:[NSOperationQueue mainQueue]
                                      usingBlock:^(NSNotification*) {
                                          m_platformAccessibilityChanged.notify();
                                      }];
    }
}

void MacOSPlatformTheme::stopAccessibilityListening()
{
    if (accessibilityObserverToken) {
        [[[NSWorkspace sharedWorkspace] notificationCenter] removeObserver:accessibilityObserverToken];
        accessibilityObserverToken = nil;
    }
}

bool MacOSPlatformTheme::isReduceTransparencyEnabled() const
{
    return [[NSWorkspace sharedWorkspace] accessibilityDisplayShouldReduceTransparency];
}

bool MacOSPlatformTheme::isIncreaseContrastEnabled() const
{
    return [[NSWorkspace sharedWorkspace] accessibilityDisplayShouldIncreaseContrast];
}

bool MacOSPlatformTheme::isReduceMotionEnabled() const
{
    return [[NSWorkspace sharedWorkspace] accessibilityDisplayShouldReduceMotion];
}

Notification MacOSPlatformTheme::platformAccessibilityChanged() const
{
    return m_platformAccessibilityChanged;
}

void MacOSPlatformTheme::applyPlatformStyleOnAppForTheme(const ThemeCode& themeCode)
{
    // The system will turn these appearance names into their high contrast
    // counterparts automatically if system high contrast is enabled
    if (isDarkTheme(themeCode)) {
        [NSApp setAppearance:[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua]];
    } else {
        [NSApp setAppearance:[NSAppearance appearanceNamed:NSAppearanceNameAqua]];
    }

    // Explicitly apply the bundle's AppIcon.icns to NSApp once on cocoa so the live Dock and
    // App Switcher icons update immediately even when macOS LaunchServices caches an older icon.
    static bool s_appIconApplied = false;
    if (!s_appIconApplied && NSApp != nil && QGuiApplication::platformName() == "cocoa") {
        s_appIconApplied = true;
        NSImage* appIcon = nil;
        NSString* iconPath = [[NSBundle mainBundle] pathForResource:@"AppIcon" ofType:@"icns"];
        if (iconPath.length > 0) {
            appIcon = [[NSImage alloc] initWithContentsOfFile:iconPath];
        }
        if (!appIcon) {
            QFile resIcon(QStringLiteral(":/resources/appIcon.png"));
            if (resIcon.open(QIODevice::ReadOnly)) {
                const QByteArray bytes = resIcon.readAll();
                if (!bytes.isEmpty()) {
                    NSData* data = [NSData dataWithBytes:bytes.constData() length:static_cast<NSUInteger>(bytes.size())];
                    appIcon = [[NSImage alloc] initWithData:data];
                }
            }
        }
        if (appIcon) {
            [NSApp setApplicationIconImage:appIcon];
#if !__has_feature(objc_arc)
            [appIcon release];
#endif
        }
    }
}

void MacOSPlatformTheme::applyPlatformStyleOnWindowForTheme(QWindow* window, const ThemeCode&)
{
    if (!window) {
        return;
    }

    // winId() is an NSView only on the cocoa platform (not e.g. offscreen)
    if (QGuiApplication::platformName() != "cocoa") {
        return;
    }

    QColor backgroundColor = QApplication::palette().window().color();
    NSView* nsView = (__bridge NSView*)reinterpret_cast<void*>(window->winId());
    NSWindow* nsWindow = [nsView window];
    if (nsWindow) {
        [nsWindow setTitlebarAppearsTransparent:YES];
        [nsWindow setBackgroundColor:[NSColor colorWithRed:backgroundColor.red() / 255.0
                                      green:backgroundColor.green() / 255.0
                                      blue:backgroundColor.blue() / 255.0
                                      alpha:backgroundColor.alpha() / 255.0]];
    }
}

WindowChromeMetrics MacOSPlatformTheme::applyWindowChrome(QWindow* window, const WindowChromeConfig& config)
{
    return MacOSWindowChrome::apply(window, config);
}

void MacOSPlatformTheme::updateNativeGlassRegion(QWindow* window, const QRectF& rectInWindow, qreal cornerRadius, qreal opacity)
{
    MacOSWindowChrome::updateGlassRegion(window, rectInWindow, cornerRadius, opacity);
}

void MacOSPlatformTheme::clearWindowChrome(QWindow* window)
{
    MacOSWindowChrome::clear(window);
}
