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

#include "topleveldialog.h"

#include <QEvent>
#include <QWindow>

using namespace muse::uicomponents;

TopLevelDialog::TopLevelDialog(QWidget* parent)
    : QDialog(parent), muse::Injectable(muse::iocCtxForQWidget(this))
{
    setWindowFlag(Qt::WindowContextHelpButtonHint, false);

#ifdef Q_OS_MAC
    if (!isAtelierSkin()) {
        setWindowFlags(Qt::Tool);
    }
#endif

    if (uiConfiguration()) {
        uiConfiguration()->currentThemeChanged().onNotify(&m_chromeAsyncable, [this]() {
            if (isVisible()) {
                applyAtelierChrome();
            }
        });
    }
}

bool TopLevelDialog::isAtelierSkin() const
{
    return uiConfiguration() && uiConfiguration()->currentSkin() == "atelier";
}

void TopLevelDialog::applyAtelierChrome()
{
    if (!isAtelierSkin() || !windowHandle()) {
        return;
    }

    ui::WindowChromeConfig chromeConfig;
    chromeConfig.mode = ui::WindowChromeMode::WidgetDialog;
    chromeConfig.resizable = true;
    chromeConfig.closable = true;
    chromeConfig.enableNativeGlass = false;
    chromeConfig.isDark = uiConfiguration()->isDarkMode();
    chromeConfig.isTinted = (uiConfiguration()->glassAppearance().val == "tinted");
    chromeConfig.reduceTransparency = uiConfiguration()->isReduceTransparency();
    chromeConfig.highContrast = uiConfiguration()->isHighContrast();

    uiConfiguration()->applyWindowChrome(windowHandle(), chromeConfig);
}

bool TopLevelDialog::event(QEvent* e)
{
    if (e->type() == QEvent::Show) {
        if (isAtelierSkin()) {
            if (windowHandle() && mainWindow() && mainWindow()->qWindow()) {
                windowHandle()->setTransientParent(mainWindow()->qWindow());
            }
            applyAtelierChrome();
        } else {
#ifndef Q_OS_MAC
            if (windowHandle() && mainWindow() && mainWindow()->qWindow()) {
                windowHandle()->setTransientParent(mainWindow()->qWindow());
            }
#endif
        }
    }

    return QDialog::event(e);
}
