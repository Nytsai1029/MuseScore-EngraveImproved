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
#include "macoswindowchrome.h"

#include <Cocoa/Cocoa.h>
#include <QuartzCore/QuartzCore.h>
#include <objc/message.h>
#include <objc/runtime.h>

#include <QApplication>
#include <QGuiApplication>
#include <QHash>
#include <QPalette>
#include <QPointer>
#include <QWindow>
#include <QtMath>

using namespace muse::ui;

namespace {
// Core Animation commits layer updates at order 2000000; run just before commit.
constexpr CFIndex CORE_ANIMATION_COMMIT_ORDER = 2000000;
constexpr NSInteger GLASS_STYLE_REGULAR = 0;
constexpr NSInteger GLASS_STYLE_CLEAR = 1;

struct WindowChromeState {
    QPointer<QWindow> window;
    QMetaObject::Connection destroyConnection;

    WindowChromeConfig config;
    bool applied = false;
    bool titleBarMerged = false;
    bool isLayingOutButtons = false;

    bool hasCustomRegion = false;
    QRectF customRect;
    qreal customRadius = 14.0;
    qreal customOpacity = 1.0;

    NSView* glassView = nil;
    bool glassViewIsLiquid = false;
    CFRunLoopObserverRef runLoopObserver = nullptr;
};

QHash<QWindow*, WindowChromeState*>& chromeStates()
{
    static QHash<QWindow*, WindowChromeState*> states;
    return states;
}

bool isCocoaPlatform()
{
    return QGuiApplication::platformName() == QLatin1String("cocoa");
}

NSView* qtViewForWindow(QWindow* window)
{
    if (!window || !isCocoaPlatform()) {
        return nil;
    }

    return (__bridge NSView*)reinterpret_cast<void*>(window->winId());
}

NSWindow* nsWindowForQtView(NSView* qtView)
{
    return qtView ? [qtView window] : nil;
}

// AppKit caches the window drag region and recomputes it when movableByWindowBackground toggles.
void resetWindowDragRegion(NSWindow* nsWindow)
{
    if (!nsWindow) {
        return;
    }

    const BOOL isMovable = nsWindow.movableByWindowBackground;
    [nsWindow setMovableByWindowBackground:!isMovable];
    [nsWindow setMovableByWindowBackground:isMovable];
}

NSColor* paletteWindowBackgroundColor()
{
    const QColor c = QApplication::palette().window().color();
    return [NSColor colorWithSRGBRed:c.redF() green:c.greenF() blue:c.blueF() alpha:c.alphaF()];
}

NSColor* atelierSolidBackgroundColor(const WindowChromeConfig& config)
{
    if (config.highContrast) {
        return config.isDark
               ? [NSColor colorWithSRGBRed:0.0 green:0.0 blue:0.0 alpha:1.0]
               : [NSColor colorWithSRGBRed:1.0 green:1.0 blue:1.0 alpha:1.0];
    }

    if (config.isDark) {
        return [NSColor colorWithSRGBRed:24.0 / 255.0 green:25.0 / 255.0 blue:29.0 / 255.0 alpha:1.0];
    }

    return [NSColor colorWithSRGBRed:245.0 / 255.0 green:246.0 / 255.0 blue:249.0 / 255.0 alpha:1.0];
}

NSColor* calibratedGlassTintColor(const WindowChromeConfig& config)
{
    const bool isPopover = (config.mode == WindowChromeMode::FloatingPopover);
    const bool isSidebarShell = (config.mode == WindowChromeMode::UnifiedCustom);
    if (config.isDark) {
        if (isPopover) {
            const CGFloat alpha = config.isTinted ? 0.26 : 0.08;
            return [NSColor colorWithSRGBRed:28.0 / 255.0 green:30.0 / 255.0 blue:38.0 / 255.0 alpha:alpha];
        }
        if (isSidebarShell) {
            const CGFloat alpha = config.isTinted ? 0.26 : 0.09;
            return [NSColor colorWithSRGBRed:26.0 / 255.0 green:28.0 / 255.0 blue:35.0 / 255.0 alpha:alpha];
        }
        const CGFloat alpha = config.isTinted ? 0.28 : 0.11;
        return [NSColor colorWithSRGBRed:24.0 / 255.0 green:25.0 / 255.0 blue:31.0 / 255.0 alpha:alpha];
    }

    if (isPopover) {
        const CGFloat alpha = config.isTinted ? 0.24 : 0.06;
        return [NSColor colorWithSRGBRed:250.0 / 255.0 green:251.0 / 255.0 blue:255.0 / 255.0 alpha:alpha];
    }
    if (isSidebarShell) {
        const CGFloat alpha = config.isTinted ? 0.25 : 0.07;
        return [NSColor colorWithSRGBRed:248.0 / 255.0 green:250.0 / 255.0 blue:254.0 / 255.0 alpha:alpha];
    }
    const CGFloat alpha = config.isTinted ? 0.28 : 0.09;
    return [NSColor colorWithSRGBRed:246.0 / 255.0 green:248.0 / 255.0 blue:252.0 / 255.0 alpha:alpha];
}

NSVisualEffectMaterial fallbackVisualEffectMaterial(WindowChromeMode mode)
{
    switch (mode) {
    case WindowChromeMode::FloatingPopover:
        return NSVisualEffectMaterialPopover;
    case WindowChromeMode::UnifiedCustom:
        return NSVisualEffectMaterialSidebar;
    case WindowChromeMode::ModalAlertSheet:
        return NSVisualEffectMaterialHUDWindow;
    case WindowChromeMode::UnifiedHeader:
    case WindowChromeMode::WidgetDialog:
    case WindowChromeMode::NativeDefault:
        return NSVisualEffectMaterialUnderWindowBackground;
    }

    return NSVisualEffectMaterialUnderWindowBackground;
}

void configureLiquidGlassView(NSView* glassView, const WindowChromeConfig& config, CGFloat cornerRadius)
{
    if (!glassView) {
        return;
    }

    SEL setStyleSel = NSSelectorFromString(@"setStyle:");
    if ([glassView respondsToSelector:setStyleSel]) {
        // Use Apple's public Regular Liquid Glass style (adaptive scrim + live specular rim).
        // GLASS_STYLE_CLEAR (1) is reserved for media-backed controls that supply their own scrim.
        const NSInteger style = GLASS_STYLE_REGULAR;
        (void)GLASS_STYLE_CLEAR;
        reinterpret_cast<void (*)(id, SEL, NSInteger)>(objc_msgSend)(glassView, setStyleSel, style);
    }

    SEL setCornerRadiusSel = NSSelectorFromString(@"setCornerRadius:");
    if ([glassView respondsToSelector:setCornerRadiusSel]) {
        reinterpret_cast<void (*)(id, SEL, CGFloat)>(objc_msgSend)(glassView, setCornerRadiusSel, cornerRadius);
    }

    SEL setTintColorSel = NSSelectorFromString(@"setTintColor:");
    if ([glassView respondsToSelector:setTintColorSel]) {
        NSColor* tint = calibratedGlassTintColor(config);
        reinterpret_cast<void (*)(id, SEL, NSColor*)>(objc_msgSend)(glassView, setTintColorSel, tint);
    }
}

void configureVisualEffectView(NSVisualEffectView* vev, const WindowChromeConfig& config, CGFloat cornerRadius)
{
    if (!vev) {
        return;
    }

    [vev setBlendingMode:NSVisualEffectBlendingModeBehindWindow];
    [vev setMaterial:fallbackVisualEffectMaterial(config.mode)];

    const bool alwaysActive = (config.mode == WindowChromeMode::FloatingPopover
                               || config.mode == WindowChromeMode::ModalAlertSheet);
    [vev setState:alwaysActive ? NSVisualEffectStateActive : NSVisualEffectStateFollowsWindowActiveState];

    [vev setWantsLayer:YES];
    if (vev.layer) {
        vev.layer.cornerRadius = cornerRadius;
        vev.layer.cornerCurve = kCACornerCurveContinuous;
        vev.layer.masksToBounds = (cornerRadius > 0.0) ? YES : NO;
    }
}

void removeGlassView(WindowChromeState* state)
{
    if (!state || !state->glassView) {
        return;
    }

    [state->glassView removeFromSuperview];
    [state->glassView release];
    state->glassView = nil;
    state->glassViewIsLiquid = false;
}

void stopRunLoopObserver(WindowChromeState* state)
{
    if (!state || !state->runLoopObserver) {
        return;
    }

    CFRunLoopObserverInvalidate(state->runLoopObserver);
    CFRelease(state->runLoopObserver);
    state->runLoopObserver = nullptr;
}

bool updateGlassViewGeometry(WindowChromeState* state, NSView* qtView)
{
    if (!state || !state->glassView || !qtView) {
        return false;
    }

    NSView* parentView = qtView.superview;
    if (!parentView) {
        return false;
    }

    const BOOL wasHidden = [state->glassView isHidden];
    const NSRect oldFrame = state->glassView.frame;

    if (state->glassView.superview != parentView) {
        [state->glassView removeFromSuperview];
        [parentView addSubview:state->glassView positioned:NSWindowBelow relativeTo:qtView];
    }

    CGFloat effectiveRadius = state->config.cornerRadius > 0.0 ? state->config.cornerRadius : 14.0;
    if (state->hasCustomRegion) {
        effectiveRadius = qMax<CGFloat>(0.0, state->customRadius);
        const bool emptyOrHidden = (state->customRect.width() <= 0.5
                                    || state->customRect.height() <= 0.5
                                    || state->customOpacity <= 0.001);
        if (emptyOrHidden) {
            [state->glassView setHidden:YES];
            return !wasHidden;
        }

        [state->glassView setHidden:NO];
        [state->glassView setAlphaValue:qBound<CGFloat>(0.0, state->customOpacity, 1.0)];
        [state->glassView setAutoresizingMask:NSViewNotSizable];

        const NSRect rectInQt = NSMakeRect(state->customRect.x(),
                                           state->customRect.y(),
                                           state->customRect.width(),
                                           state->customRect.height());
        const NSRect nativeRect = [parentView convertRect:rectInQt fromView:qtView];
        if (!NSEqualRects(state->glassView.frame, nativeRect)) {
            [state->glassView setFrame:nativeRect];
        }
    } else {
        [state->glassView setHidden:NO];
        [state->glassView setAlphaValue:1.0];
        [state->glassView setAutoresizingMask:NSViewWidthSizable | NSViewHeightSizable];

        const NSRect nativeRect = [parentView convertRect:qtView.bounds fromView:qtView];
        if (!NSEqualRects(state->glassView.frame, nativeRect)) {
            [state->glassView setFrame:nativeRect];
        }
    }

    if (state->glassViewIsLiquid) {
        configureLiquidGlassView(state->glassView, state->config, effectiveRadius);
    } else if ([state->glassView isKindOfClass:[NSVisualEffectView class]]) {
        configureVisualEffectView(static_cast<NSVisualEffectView*>(state->glassView), state->config, effectiveRadius);
    }

    return (wasHidden != [state->glassView isHidden]) || !NSEqualRects(oldFrame, state->glassView.frame);
}

bool ensureGlassViewMounted(WindowChromeState* state, NSView* qtView)
{
    if (!state || !qtView) {
        return false;
    }

    NSView* parentView = qtView.superview;
    if (!parentView) {
        removeGlassView(state);
        return false;
    }

    if (!state->glassView) {
        const NSRect initialFrame = [parentView convertRect:qtView.bounds fromView:qtView];
        Class glassClass = NSClassFromString(@"NSGlassEffectView");
        if (glassClass != Nil) {
            state->glassView = [[glassClass alloc] initWithFrame:initialFrame];
            state->glassViewIsLiquid = true;
        } else {
            state->glassView = [[NSVisualEffectView alloc] initWithFrame:initialFrame];
            state->glassViewIsLiquid = false;
        }

        if (!state->glassView) {
            return false;
        }

        // Insert below qtView inside NSThemeFrame/NSNextStepFrame; never replace nsWindow.contentView.
        [parentView addSubview:state->glassView positioned:NSWindowBelow relativeTo:qtView];
    }

    updateGlassViewGeometry(state, qtView);
    return state->glassView != nil;
}

void applyButtonVisibility(NSWindow* nsWindow, const WindowChromeConfig& config)
{
    if (!nsWindow) {
        return;
    }

    NSButton* closeButton = [nsWindow standardWindowButton:NSWindowCloseButton];
    NSButton* miniaturizeButton = [nsWindow standardWindowButton:NSWindowMiniaturizeButton];
    NSButton* zoomButton = [nsWindow standardWindowButton:NSWindowZoomButton];

    switch (config.mode) {
    case WindowChromeMode::UnifiedCustom:
    case WindowChromeMode::UnifiedHeader:
        if (closeButton) {
            [closeButton setHidden:!config.closable];
        }
        if (miniaturizeButton) {
            [miniaturizeButton setHidden:!config.resizable];
        }
        if (zoomButton) {
            [zoomButton setHidden:!config.resizable];
        }
        break;
    case WindowChromeMode::ModalAlertSheet:
        if (closeButton) {
            [closeButton setHidden:!config.closable];
        }
        if (miniaturizeButton) {
            [miniaturizeButton setHidden:YES];
        }
        if (zoomButton) {
            [zoomButton setHidden:YES];
        }
        break;
    case WindowChromeMode::NativeDefault:
    case WindowChromeMode::WidgetDialog:
        if (closeButton) {
            [closeButton setHidden:NO];
        }
        if (miniaturizeButton) {
            [miniaturizeButton setHidden:NO];
        }
        if (zoomButton) {
            [zoomButton setHidden:NO];
        }
        break;
    case WindowChromeMode::FloatingPopover:
        break;
    }
}

void layoutDialogWindowButtons(WindowChromeState* state)
{
    if (!state || state->isLayingOutButtons || !state->titleBarMerged || !state->window) {
        return;
    }

    if (!state->window->handle()) {
        return;
    }

    NSView* qtView = qtViewForWindow(state->window.data());
    NSWindow* nsWindow = nsWindowForQtView(qtView);
    if (!nsWindow) {
        return;
    }

    applyButtonVisibility(nsWindow, state->config);

    if (state->config.titleBarHeight < 24) {
        return;
    }

    NSButton* closeButton = [nsWindow standardWindowButton:NSWindowCloseButton];
    NSButton* miniaturizeButton = [nsWindow standardWindowButton:NSWindowMiniaturizeButton];
    NSButton* zoomButton = [nsWindow standardWindowButton:NSWindowZoomButton];

    NSButton* anchorButton = closeButton ? closeButton : (miniaturizeButton ? miniaturizeButton : zoomButton);
    if (!anchorButton) {
        return;
    }

    static const Class CONTAINER_CLASS = NSClassFromString(@"NSTitlebarContainerView");

    NSView* titleBarView = anchorButton.superview;
    NSView* containerView = titleBarView.superview;
    NSView* frameView = containerView.superview;
    if (!frameView || frameView != nsWindow.contentView.superview
        || !CONTAINER_CLASS || ![containerView isKindOfClass:CONTAINER_CLASS]) {
        return;
    }

    state->isLayingOutButtons = true;

    [nsWindow layoutIfNeeded];

    const CGFloat height = static_cast<CGFloat>(state->config.titleBarHeight);
    NSRect containerFrame = containerView.frame;
    containerFrame.origin.y = frameView.isFlipped ? 0.0 : NSHeight(frameView.bounds) - height;
    containerFrame.size.height = height;
    if (!NSEqualRects(containerView.frame, containerFrame)) {
        [containerView setFrame:containerFrame];
        [containerView layoutSubtreeIfNeeded];
    }

    CGFloat step = 0.0;
    if (closeButton && miniaturizeButton && closeButton.superview == titleBarView && miniaturizeButton.superview == titleBarView) {
        step = NSMinX(miniaturizeButton.frame) - NSMinX(closeButton.frame);
    }
    if (qAbs(step) < NSWidth(anchorButton.frame)) {
        const bool isRtl = (titleBarView.userInterfaceLayoutDirection == NSUserInterfaceLayoutDirectionRightToLeft);
        step = isRtl ? -20.0 : 20.0;
    }

    const CGFloat y = qRound((NSHeight(titleBarView.bounds) - NSHeight(anchorButton.frame)) / 2.0);
    const CGFloat margin = y + 1.0;
    CGFloat x = step < 0.0 ? NSWidth(titleBarView.bounds) - margin - NSWidth(anchorButton.frame) : margin;

    for (NSButton* button : { closeButton, miniaturizeButton, zoomButton }) {
        if (button && button.superview == titleBarView) {
            const NSPoint origin = NSMakePoint(x, y);
            if (!NSEqualPoints(button.frame.origin, origin)) {
                [button setFrameOrigin:origin];
            }
            x += step;
        }
    }

    state->isLayingOutButtons = false;
}

void computeTitleBarInsets(NSWindow* nsWindow, WindowChromeMetrics& metrics)
{
    metrics.titleBarLeftInset = 0;
    metrics.titleBarRightInset = 0;

    if (!nsWindow || (nsWindow.styleMask & NSWindowStyleMaskFullScreen) != 0) {
        return;
    }

    NSRect buttonsRect = NSZeroRect;
    for (NSWindowButton buttonType : { NSWindowCloseButton, NSWindowMiniaturizeButton, NSWindowZoomButton }) {
        NSButton* button = [nsWindow standardWindowButton:buttonType];
        if (button && button.window == nsWindow && !button.hiddenOrHasHiddenAncestor) {
            buttonsRect = NSUnionRect(buttonsRect, [button convertRect:button.bounds toView:nil]);
        }
    }

    if (NSIsEmptyRect(buttonsRect)) {
        return;
    }

    const CGFloat windowWidth = NSWidth(nsWindow.frame);
    if (NSMidX(buttonsRect) < windowWidth / 2.0) {
        metrics.titleBarLeftInset = qCeil(NSMaxX(buttonsRect));
    } else {
        metrics.titleBarRightInset = qCeil(windowWidth - NSMinX(buttonsRect));
    }
}

void ensureRunLoopObserver(QWindow* key, WindowChromeState* state)
{
    if (!state || state->runLoopObserver) {
        return;
    }

    // AppKit resets standard window button frames on resize/title/focus changes; re-center before CA commit.
    state->runLoopObserver = CFRunLoopObserverCreateWithHandler(
        kCFAllocatorDefault, kCFRunLoopBeforeWaiting | kCFRunLoopExit, true, CORE_ANIMATION_COMMIT_ORDER - 1000,
        ^(CFRunLoopObserverRef, CFRunLoopActivity) {
            WindowChromeState* current = chromeStates().value(key, nullptr);
            if (current && current->window && current->titleBarMerged) {
                layoutDialogWindowButtons(current);
            }
        });
    CFRunLoopAddObserver(CFRunLoopGetMain(), state->runLoopObserver, kCFRunLoopCommonModes);
}

WindowChromeState* getOrCreateState(QWindow* window)
{
    auto& states = chromeStates();
    if (WindowChromeState* existing = states.value(window, nullptr)) {
        return existing;
    }

    WindowChromeState* state = new WindowChromeState();
    state->window = window;
    state->destroyConnection = QObject::connect(window, &QObject::destroyed, [window]() {
        MacOSWindowChrome::clear(window);
    });
    states.insert(window, state);
    return state;
}

void syncWindowShadow(QWindow* window, NSWindow* nsWindow, bool forceNativeShadow = false)
{
    if (!window || !nsWindow) {
        return;
    }

    const bool wantsShadow = forceNativeShadow || !(window->flags() & Qt::NoDropShadowWindowHint);
    [nsWindow setHasShadow:wantsShadow ? YES : NO];
    if (wantsShadow) {
        [nsWindow invalidateShadow];
    }
}
} // namespace

WindowChromeMetrics MacOSWindowChrome::apply(QWindow* window, const WindowChromeConfig& config)
{
    WindowChromeMetrics metrics;
    if (!window || !isCocoaPlatform()) {
        return metrics;
    }

    NSView* qtView = qtViewForWindow(window);
    NSWindow* nsWindow = nsWindowForQtView(qtView);
    if (!nsWindow) {
        return metrics;
    }

    WindowChromeState* state = getOrCreateState(window);
    state->config = config;
    state->applied = true;

    const bool isUnified = (config.mode == WindowChromeMode::UnifiedHeader
                            || config.mode == WindowChromeMode::UnifiedCustom
                            || config.mode == WindowChromeMode::ModalAlertSheet);
    const bool wantGlass = config.enableNativeGlass
                           && !config.reduceTransparency
                           && !config.highContrast
                           && (isUnified
                               || config.mode == WindowChromeMode::FloatingPopover
                               || config.mode == WindowChromeMode::WidgetDialog);

    if (config.mode == WindowChromeMode::NativeDefault) {
        removeGlassView(state);
        stopRunLoopObserver(state);

        if (state->titleBarMerged) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
            window->setFlag(Qt::ExpandedClientAreaHint, false);
            window->setFlag(Qt::NoTitleBarBackgroundHint, false);
#endif
            state->titleBarMerged = false;
            [nsWindow setTitleVisibility:NSWindowTitleVisible];
            applyButtonVisibility(nsWindow, config);
            if (@available(macOS 11.0, *)) {
                [nsWindow setTitlebarSeparatorStyle:NSTitlebarSeparatorStyleAutomatic];
            }
            resetWindowDragRegion(nsWindow);
        }

        [nsWindow setAppearance:nil];
        [nsWindow setTitlebarAppearsTransparent:YES];
        if (!(window->flags() & Qt::FramelessWindowHint)) {
            [nsWindow setOpaque:YES];
            [nsWindow setBackgroundColor:paletteWindowBackgroundColor()];
        }
        return metrics;
    }

    NSAppearance* appearance = [NSAppearance appearanceNamed:config.isDark ? NSAppearanceNameDarkAqua : NSAppearanceNameAqua];
    [nsWindow setAppearance:appearance];

    if (isUnified) {
        // Apply Qt window flags before AppKit chrome attributes because QCocoaWindow re-syncs styleMask.
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
        if (!window->flags().testFlag(Qt::ExpandedClientAreaHint)) {
            window->setFlag(Qt::ExpandedClientAreaHint, true);
        }
        if (!window->flags().testFlag(Qt::NoTitleBarBackgroundHint)) {
            window->setFlag(Qt::NoTitleBarBackgroundHint, true);
        }
#endif
        state->titleBarMerged = true;

        [nsWindow setTitlebarAppearsTransparent:YES];
        [nsWindow setTitleVisibility:NSWindowTitleHidden];
        if (@available(macOS 11.0, *)) {
            [nsWindow setTitlebarSeparatorStyle:NSTitlebarSeparatorStyleNone];
        }

        if (wantGlass) {
            [nsWindow setOpaque:NO];
            [nsWindow setBackgroundColor:[NSColor clearColor]];
            metrics.nativeGlassActive = ensureGlassViewMounted(state, qtView);
        } else {
            removeGlassView(state);
            [nsWindow setOpaque:YES];
            [nsWindow setBackgroundColor:atelierSolidBackgroundColor(config)];
        }

        syncWindowShadow(window, nsWindow);

        ensureRunLoopObserver(window, state);
        layoutDialogWindowButtons(state);
        computeTitleBarInsets(nsWindow, metrics);
        resetWindowDragRegion(nsWindow);

        metrics.titleBarMerged = true;
        return metrics;
    }

    if (config.mode == WindowChromeMode::FloatingPopover) {
        stopRunLoopObserver(state);
        state->titleBarMerged = false;

        [nsWindow setOpaque:NO];
        [nsWindow setBackgroundColor:[NSColor clearColor]];

        if (wantGlass) {
            metrics.nativeGlassActive = ensureGlassViewMounted(state, qtView);
        } else {
            removeGlassView(state);
        }

        // Native-glass popovers suppress QML's StyledRectangularShadow and rely on AppKit's window shadow.
        syncWindowShadow(window, nsWindow, metrics.nativeGlassActive);
        return metrics;
    }

    // WindowChromeMode::WidgetDialog
    stopRunLoopObserver(state);
    state->titleBarMerged = false;

    [nsWindow setTitlebarAppearsTransparent:YES];
    [nsWindow setTitleVisibility:NSWindowTitleVisible];
    if (@available(macOS 11.0, *)) {
        [nsWindow setTitlebarSeparatorStyle:NSTitlebarSeparatorStyleNone];
    }
    applyButtonVisibility(nsWindow, config);

    if (wantGlass) {
        [nsWindow setOpaque:NO];
        [nsWindow setBackgroundColor:[NSColor clearColor]];
        metrics.nativeGlassActive = ensureGlassViewMounted(state, qtView);
    } else {
        removeGlassView(state);
        [nsWindow setOpaque:YES];
        [nsWindow setBackgroundColor:atelierSolidBackgroundColor(config)];
    }

    syncWindowShadow(window, nsWindow);
    return metrics;
}

void MacOSWindowChrome::updateGlassRegion(QWindow* window, const QRectF& rectInWindow, qreal cornerRadius, qreal opacity)
{
    if (!window || !isCocoaPlatform()) {
        return;
    }

    WindowChromeState* state = getOrCreateState(window);
    state->hasCustomRegion = true;
    state->customRect = rectInWindow;
    state->customRadius = cornerRadius;
    state->customOpacity = opacity;

    if (!state->applied || !state->glassView || !window->handle()) {
        return;
    }

    NSView* qtView = qtViewForWindow(window);
    if (!qtView) {
        return;
    }

    const bool geometryChanged = updateGlassViewGeometry(state, qtView);

    if (geometryChanged) {
        if (NSWindow* nsWindow = nsWindowForQtView(qtView)) {
            if ([nsWindow hasShadow]) {
                [nsWindow invalidateShadow];
            }
        }
    }
}

void MacOSWindowChrome::clear(QWindow* window)
{
    if (!window) {
        return;
    }

    auto& states = chromeStates();
    WindowChromeState* state = states.take(window);
    if (!state) {
        return;
    }

    QObject::disconnect(state->destroyConnection);
    stopRunLoopObserver(state);
    removeGlassView(state);
    delete state;
}
