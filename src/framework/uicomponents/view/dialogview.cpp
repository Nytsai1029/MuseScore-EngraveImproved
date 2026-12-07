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

#include "dialogview.h"

#include <QStyle>
#include <QWindow>
#include <QScreen>
#include <QApplication>
#include <QGuiApplication>

#include "log.h"

using namespace muse::uicomponents;

static const int DIALOG_WINDOW_FRAME_HEIGHT(20);

DialogView::DialogView(QQuickItem* parent)
    : PopupView(parent)
{
    setObjectName("DialogView");
    setClosePolicies(ClosePolicy::NoAutoClose);

    connect(this, &PopupView::titleChanged, this, [this]() {
        if (application() && !m_title.isEmpty() && m_title != application()->title() && m_usingFallbackTitle) {
            m_usingFallbackTitle = false;
            emit usingFallbackTitleChanged();
        }
    });
}

DialogView::ChromeMode DialogView::chromeMode() const
{
    return m_chromeMode;
}

void DialogView::setChromeMode(ChromeMode mode)
{
    if (m_chromeMode == mode) {
        return;
    }

    m_chromeMode = mode;
    syncWindowChromeConfig();
    emit chromeModeChanged();
}

int DialogView::chromeTitleBarHeight() const
{
    return m_chromeTitleBarHeight;
}

void DialogView::setChromeTitleBarHeight(int height)
{
    if (m_chromeTitleBarHeight == height) {
        return;
    }

    m_chromeTitleBarHeight = height;
    syncWindowChromeConfig();
    emit chromeTitleBarHeightChanged();
}

bool DialogView::chromeClosable() const
{
    return m_chromeClosable;
}

void DialogView::setChromeClosable(bool closable)
{
    if (m_chromeClosable == closable) {
        return;
    }

    m_chromeClosable = closable;
    syncWindowChromeConfig();
    emit chromeClosableChanged();
}

bool DialogView::titleBarMerged() const
{
    return m_window ? m_window->windowChromeMetrics().titleBarMerged : false;
}

int DialogView::titleBarLeftInset() const
{
    return m_window ? m_window->windowChromeMetrics().titleBarLeftInset : 0;
}

int DialogView::titleBarRightInset() const
{
    return m_window ? m_window->windowChromeMetrics().titleBarRightInset : 0;
}

bool DialogView::usingFallbackTitle() const
{
    return m_usingFallbackTitle;
}

bool DialogView::isDialog() const
{
    return true;
}

void DialogView::beforeOpen()
{
    const bool isAtelierAlert = isAtelierSkin() && (m_chromeMode == ChromeMode::Alert);

    //! NOTE Set default title (skip for Atelier Alert sheets so no redundant app titlebar appears)
    if (m_title.isEmpty() && !isAtelierAlert) {
        if (!m_usingFallbackTitle) {
            m_usingFallbackTitle = true;
            emit usingFallbackTitleChanged();
        }
        setTitle(application()->title());
    } else if (!m_title.isEmpty() && m_usingFallbackTitle) {
        m_usingFallbackTitle = false;
        emit usingFallbackTitleChanged();
    }

    windowsController()->regWindow(qWindow()->winId());
}

void DialogView::onHidden()
{
    PopupView::onHidden();

    if (m_loop.isRunning()) {
        m_loop.exit();
    }

    activateNavigationParentControl();
}

QScreen* DialogView::resolveScreen() const
{
    QWindow* qMainWindow = mainWindow()->qWindow();
    QScreen* mainWindowScreen = qMainWindow->screen();
    if (!mainWindowScreen) {
        mainWindowScreen = QGuiApplication::primaryScreen();
    }

    return mainWindowScreen;
}

void DialogView::updateGeometry()
{
    const QScreen* screen = resolveScreen();
    QRect anchorRect = screen->availableGeometry();

    const QWindow* qMainWindow = mainWindow()->qWindow();
    bool mainWindowVisible = qMainWindow->isVisible();
    QRect referenceRect = qMainWindow->geometry();

    if (referenceRect.isEmpty() || !mainWindowVisible) {
        referenceRect = anchorRect;
    }

    QRect dlgRect = viewGeometry();

    // position the dialog in the center of the main window
    dlgRect.moveLeft(referenceRect.x() + (referenceRect.width() - dlgRect.width()) / 2);
    dlgRect.moveTop(referenceRect.y() + (referenceRect.height() - dlgRect.height()) / 2 + DIALOG_WINDOW_FRAME_HEIGHT);

    dlgRect.moveLeft(dlgRect.x() + m_localPos.x());
    dlgRect.moveTop(dlgRect.y() + m_localPos.y());

    // try to move the dialog if it doesn't fit on the screen

    bool willMergeTitleBar = titleBarMerged();
#ifdef Q_OS_MAC
    if (!willMergeTitleBar && !frameless() && isAtelierSkin()
        && qGuiApp && qGuiApp->platformName() == QLatin1String("cocoa")) {
        willMergeTitleBar = true;
    }
#endif

    int titleBarHeight = willMergeTitleBar ? 0 : QApplication::style()->pixelMetric(QStyle::PM_TitleBarHeight);

    if (dlgRect.left() <= anchorRect.left()) {
        dlgRect.moveLeft(anchorRect.left() + DIALOG_WINDOW_FRAME_HEIGHT);
    }

    if (dlgRect.top() - titleBarHeight <= anchorRect.top()) {
        dlgRect.moveTop(anchorRect.top() + titleBarHeight + DIALOG_WINDOW_FRAME_HEIGHT);
    }

    if (dlgRect.right() >= anchorRect.right()) {
        dlgRect.moveRight(anchorRect.right() - DIALOG_WINDOW_FRAME_HEIGHT);
    }

    if (dlgRect.bottom() >= anchorRect.bottom()) {
        dlgRect.moveBottom(anchorRect.bottom() - DIALOG_WINDOW_FRAME_HEIGHT);
    }

    // if after moving the dialog does not fit on the screen, then adjust the size of the dialog
    if (!anchorRect.contains(dlgRect)) {
        anchorRect -= QMargins(DIALOG_WINDOW_FRAME_HEIGHT, DIALOG_WINDOW_FRAME_HEIGHT + titleBarHeight,
                               DIALOG_WINDOW_FRAME_HEIGHT, DIALOG_WINDOW_FRAME_HEIGHT);
        dlgRect = anchorRect.intersected(dlgRect);
    }

    m_globalPos = dlgRect.topLeft();

    setContentWidth(dlgRect.width());
    setContentHeight(dlgRect.height());

    //! NOTE ok will be if they call accept
    setErrCode(Ret::Code::Cancel);
}

QRect DialogView::viewGeometry() const
{
    return QRect(m_globalPos.toPoint(), QSize(contentWidth(), contentHeight()));
}

muse::ui::WindowChromeConfig DialogView::resolveWindowChromeConfig() const
{
    ui::WindowChromeConfig cfg;
    if (!isAtelierSkin()) {
        cfg.mode = ui::WindowChromeMode::NativeDefault;
        cfg.enableNativeGlass = false;
        return cfg;
    }

    if (frameless()) {
        cfg.mode = ui::WindowChromeMode::FloatingPopover;
        cfg.enableNativeGlass = enableNativeGlass();
        cfg.cornerRadius = 14.0;
        return cfg;
    }

    switch (m_chromeMode) {
    case ChromeMode::Custom:
        cfg.mode = ui::WindowChromeMode::UnifiedCustom;
        break;
    case ChromeMode::Alert:
        cfg.mode = ui::WindowChromeMode::ModalAlertSheet;
        break;
    case ChromeMode::Standard:
    default:
        cfg.mode = ui::WindowChromeMode::UnifiedHeader;
        break;
    }

    cfg.titleBarHeight = m_chromeTitleBarHeight;
    cfg.resizable = resizable();
    cfg.closable = m_chromeClosable;
    cfg.enableNativeGlass = enableNativeGlass();
    cfg.cornerRadius = (m_chromeMode == ChromeMode::Alert) ? 20.0 : 14.0;
    return cfg;
}

void DialogView::onWindowChromeMetricsChanged()
{
    PopupView::onWindowChromeMetricsChanged();

    const bool merged = titleBarMerged();
    const int leftInset = titleBarLeftInset();
    const int rightInset = titleBarRightInset();
    if (merged != m_lastTitleBarMerged
        || leftInset != m_lastTitleBarLeftInset
        || rightInset != m_lastTitleBarRightInset) {
        m_lastTitleBarMerged = merged;
        m_lastTitleBarLeftInset = leftInset;
        m_lastTitleBarRightInset = rightInset;
        emit chromeMetricsChanged();
    }
}

void DialogView::exec()
{
    open();
    m_loop.exec();

    activateNavigationParentControl();
}

void DialogView::show()
{
    open();
}

void DialogView::hide()
{
    close();
}

void DialogView::raise()
{
    if (isOpened()) {
        m_window->raise();
    }
}

void DialogView::accept()
{
    setErrCode(Ret::Code::Ok);
    close();
}

void DialogView::reject(int code)
{
    if (code > 0) {
        setErrCode(static_cast<Ret::Code>(code));
    } else {
        setErrCode(Ret::Code::Cancel);
    }

    close();
}
