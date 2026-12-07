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

#ifndef MUSE_UICOMPONENTS_DIALOGVIEW_H
#define MUSE_UICOMPONENTS_DIALOGVIEW_H

#include <QEventLoop>

#include "modularity/ioc.h"
#include "global/iapplication.h"
#include "ui/iwindowscontroller.h"

#include "popupview.h"

namespace muse::uicomponents {
class DialogView : public PopupView
{
    Q_OBJECT

    Q_PROPERTY(ChromeMode chromeMode READ chromeMode WRITE setChromeMode NOTIFY chromeModeChanged)
    Q_PROPERTY(int chromeTitleBarHeight READ chromeTitleBarHeight WRITE setChromeTitleBarHeight NOTIFY chromeTitleBarHeightChanged)
    Q_PROPERTY(bool chromeClosable READ chromeClosable WRITE setChromeClosable NOTIFY chromeClosableChanged)

    Q_PROPERTY(bool titleBarMerged READ titleBarMerged NOTIFY chromeMetricsChanged)
    Q_PROPERTY(int titleBarLeftInset READ titleBarLeftInset NOTIFY chromeMetricsChanged)
    Q_PROPERTY(int titleBarRightInset READ titleBarRightInset NOTIFY chromeMetricsChanged)
    Q_PROPERTY(bool usingFallbackTitle READ usingFallbackTitle NOTIFY usingFallbackTitleChanged)

    Inject<IApplication> application = { this };
    Inject<ui::IWindowsController> windowsController = { this };

public:
    enum ChromeMode {
        Standard = 0,
        Custom = 1,
        Alert = 2
    };
    Q_ENUM(ChromeMode)

    explicit DialogView(QQuickItem* parent = nullptr);
    ~DialogView() override = default;

    ChromeMode chromeMode() const;
    void setChromeMode(ChromeMode mode);

    int chromeTitleBarHeight() const;
    void setChromeTitleBarHeight(int height);

    bool chromeClosable() const;
    void setChromeClosable(bool closable);

    bool titleBarMerged() const;
    int titleBarLeftInset() const;
    int titleBarRightInset() const;
    bool usingFallbackTitle() const;

    Q_INVOKABLE void exec();
    Q_INVOKABLE void show();
    Q_INVOKABLE void hide();
    Q_INVOKABLE void raise();
    Q_INVOKABLE void accept();
    Q_INVOKABLE void reject(int code = -1);

signals:
    void chromeModeChanged();
    void chromeTitleBarHeightChanged();
    void chromeClosableChanged();
    void chromeMetricsChanged();
    void usingFallbackTitleChanged();

private:
    bool isDialog() const override;
    void beforeOpen() override;
    void onHidden() override;

    QScreen* resolveScreen() const override;

    void updateGeometry() override;

    QRect viewGeometry() const override;

    ui::WindowChromeConfig resolveWindowChromeConfig() const override;
    void onWindowChromeMetricsChanged() override;

    QEventLoop m_loop;
    ChromeMode m_chromeMode = ChromeMode::Standard;
    int m_chromeTitleBarHeight = 40;
    bool m_chromeClosable = true;
    bool m_usingFallbackTitle = false;
    bool m_lastTitleBarMerged = false;
    int m_lastTitleBarLeftInset = 0;
    int m_lastTitleBarRightInset = 0;
};
}

#endif // MUSE_UICOMPONENTS_DIALOGVIEW_H
