/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2022 MuseScore Limited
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

#include "splashscreen.h"

#include <QApplication>
#include <QHideEvent>
#include <QPainter>
#include <QScreen>
#include <QShowEvent>
#include <QWindow>

#include "loadingscreenview.h"
#include "newinstanceloadingscreenview.h"
#include "splashmotion.h"

using namespace mu::appshell;

#ifdef Q_OS_MAC
// Necessary to remove undesired background, so that we really get our rounded corners
static constexpr Qt::WindowFlags splashScreenWindowFlags = (Qt::SplashScreen | Qt::FramelessWindowHint) & ~Qt::Sheet | Qt::Window;
#else
static constexpr Qt::WindowFlags splashScreenWindowFlags = Qt::SplashScreen | Qt::FramelessWindowHint;
#endif

SplashScreen::SplashScreen(SplashScreen::SplashScreenType type, bool forNewScore, const QString& openingFileName)
    : QWidget(nullptr, splashScreenWindowFlags), muse::Injectable(muse::iocCtxForQWidget(this)),
    m_type(type)
{
    setAttribute(Qt::WA_TranslucentBackground);

    m_isAtelier = (uiConfiguration() && uiConfiguration()->currentSkin() == "atelier");

    switch (type) {
    case SplashScreen::Default:
        m_loadingView = new LoadingScreenView(this);
        m_view = m_loadingView;
        break;
    case SplashScreen::ForNewInstance:
        m_newInstanceView = new NewInstanceLoadingScreenView(forNewScore, openingFileName, this);
        m_view = m_newInstanceView;
        break;
    }

    setSize(m_view->size());

    repaint();
}

SplashScreen::~SplashScreen()
{
    clearAtelierChrome();
}

void SplashScreen::setVisible(bool visible)
{
    QWidget::setVisible(visible);

    if (!visible) {
        return;
    }

    // From here on the main thread is busy until the main window is there.
    // The window has to come on the screen now, not when the event loop gets its first turn.
    QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);

    qreal radius = 0.0;
    if (m_loadingView) {
        m_loadingView->startMotion();
        radius = m_loadingView->cornerRadius();
    } else if (m_newInstanceView) {
        m_newInstanceView->startMotion();
        radius = m_newInstanceView->cornerRadius();
    }

    SplashMotion::present(windowHandle(), radius);
}

void SplashScreen::repaint()
{
    if (m_isAtelier && m_view) {
        m_view->repaint();
    }
    QWidget::repaint();
    QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
}

bool SplashScreen::event(QEvent* event)
{
    if (!m_isAtelier && event->type() == QEvent::Paint) {
        QPainter painter(this);
        painter.setLayoutDirection(layoutDirection());
        draw(&painter);
    }

    return QWidget::event(event);
}

void SplashScreen::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);

    if (m_isAtelier) {
        applyAtelierChrome();
    }
}

void SplashScreen::hideEvent(QHideEvent* event)
{
    clearAtelierChrome();
    QWidget::hideEvent(event);
}

void SplashScreen::draw(QPainter* painter)
{
    if (m_view) {
        m_view->render(painter);
    }
}

void SplashScreen::setSize(const QSize& size)
{
    if (m_view) {
        resize(size);

        if (screen()) {
            move(screen()->geometry().center() - QPoint(size.width() / 2, size.height() / 2));
        }
    }
}

void SplashScreen::applyAtelierChrome()
{
    if (!uiConfiguration() || !windowHandle()) {
        return;
    }

    const bool reduceTransparency = uiConfiguration()->isReduceTransparency();
    const bool highContrast = uiConfiguration()->isHighContrast() || uiConfiguration()->isIncreaseContrast();
    const qreal radius = m_loadingView ? m_loadingView->cornerRadius()
                         : (m_newInstanceView ? m_newInstanceView->cornerRadius() : (m_type == Default ? 24.0 : 20.0));

    muse::ui::WindowChromeConfig cfg;
    cfg.mode = muse::ui::WindowChromeMode::FloatingPopover;
    cfg.enableNativeGlass = !reduceTransparency && !highContrast;
    cfg.isDark = uiConfiguration()->isDarkMode();
    cfg.isTinted = (uiConfiguration()->glassAppearance().val == "tinted");
    cfg.reduceTransparency = reduceTransparency;
    cfg.highContrast = highContrast;
    cfg.cornerRadius = radius;

    const muse::ui::WindowChromeMetrics metrics = uiConfiguration()->applyWindowChrome(windowHandle(), cfg);
    m_chromeApplied = true;

    const QRectF cardRect = m_loadingView ? m_loadingView->cardRect()
                            : (m_newInstanceView ? m_newInstanceView->cardRect() : QRectF(rect()));
    if (metrics.nativeGlassActive) {
        uiConfiguration()->updateNativeGlassRegion(windowHandle(), cardRect, radius, 1.0);
    }

    if (m_loadingView) {
        m_loadingView->setNativeGlassActive(metrics.nativeGlassActive);
    } else if (m_newInstanceView) {
        m_newInstanceView->setNativeGlassActive(metrics.nativeGlassActive);
    }

    repaint();
}

void SplashScreen::clearAtelierChrome()
{
    if (!m_chromeApplied || !uiConfiguration() || !windowHandle()) {
        return;
    }

    uiConfiguration()->clearWindowChrome(windowHandle());
    m_chromeApplied = false;
}
