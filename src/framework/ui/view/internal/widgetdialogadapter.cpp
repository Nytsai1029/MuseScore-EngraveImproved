/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2025 MuseScore BVBA and others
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
#include "widgetdialogadapter.h"

#include <QGuiApplication>
#include <QKeyEvent>

#include "log.h"

using namespace muse::ui;

WidgetDialogAdapter::WidgetDialogAdapter(QDialog* parent, std::shared_ptr<IUiConfiguration> uiConfig)
    : QObject(parent), m_dialog(parent), m_uiConfig(std::move(uiConfig))
{
    IF_ASSERT_FAILED(m_dialog) {
        return;
    }

    m_dialog->installEventFilter(this);

    if (m_uiConfig) {
        m_uiConfig->currentThemeChanged().onNotify(this, [this]() {
            if (m_dialog && m_dialog->isVisible()) {
                applyAtelierChrome();
            }
        });
    }
}

void WidgetDialogAdapter::applyAtelierChrome()
{
    if (!m_dialog || !m_dialog->windowHandle() || !m_uiConfig || m_uiConfig->currentSkin() != "atelier") {
        return;
    }

    WindowChromeConfig chromeConfig;
    chromeConfig.mode = WindowChromeMode::WidgetDialog;
    chromeConfig.resizable = true;
    chromeConfig.closable = true;
    chromeConfig.enableNativeGlass = false;
    chromeConfig.isDark = m_uiConfig->isDarkMode();
    chromeConfig.isTinted = (m_uiConfig->glassAppearance().val == "tinted");
    chromeConfig.reduceTransparency = m_uiConfig->isReduceTransparency();
    chromeConfig.highContrast = m_uiConfig->isHighContrast();

    m_uiConfig->applyWindowChrome(m_dialog->windowHandle(), chromeConfig);
}

void WidgetDialogAdapter::clearAtelierChrome()
{
    if (!m_dialog || !m_dialog->windowHandle() || !m_uiConfig) {
        return;
    }

    m_uiConfig->clearWindowChrome(m_dialog->windowHandle());
}

bool WidgetDialogAdapter::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() == QEvent::Show) {
        applyAtelierChrome();
        if (m_onShownCallBack) {
            m_onShownCallBack();
        }
    }

    if (event->type() == QEvent::Hide) {
        clearAtelierChrome();
        if (m_onHideCallBack) {
            m_onHideCallBack();
        }
    }

    if (event->type() == QEvent::ShortcutOverride) {
        if (QKeyEvent* keyEvent = dynamic_cast<QKeyEvent*>(event)) {
            if (keyEvent->key() == Qt::Key_Escape && keyEvent->modifiers() == Qt::NoModifier) {
                m_dialog->close();
                return true;
            }
        }
    }

    return QObject::eventFilter(watched, event);
}

WidgetDialogAdapter& WidgetDialogAdapter::onShow(const std::function<void()>& func)
{
    m_onShownCallBack = func;
    return *this;
}

WidgetDialogAdapter& WidgetDialogAdapter::onHide(const std::function<void()>& func)
{
    m_onHideCallBack = func;
    return *this;
}
