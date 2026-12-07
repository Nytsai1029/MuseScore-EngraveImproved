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
#ifndef MUSE_UICOMPONENTS_POPUPWINDOW_QQUICKVIEW_H
#define MUSE_UICOMPONENTS_POPUPWINDOW_QQUICKVIEW_H

#include <QObject>
#include <QQuickView>

#include "async/asyncable.h"

#include "modularity/ioc.h"
#include "ui/iinteractiveprovider.h"
#include "ui/imainwindow.h"
#include "ui/iuiconfiguration.h"

#include "ipopupwindow.h"

namespace muse::uicomponents {
class PopupWindow_QQuickView : public IPopupWindow, public muse::Injectable, public async::Asyncable
{
    Q_OBJECT

    muse::Inject<ui::IInteractiveProvider> interactiveProvider = { this };
    muse::Inject<ui::IMainWindow> mainWindow = { this };
    muse::Inject<ui::IUiConfiguration> uiConfiguration  = { this };

public:
    explicit PopupWindow_QQuickView(const muse::modularity::ContextPtr& iocCtx, QObject* parent = nullptr);
    ~PopupWindow_QQuickView();

    void init(QQmlEngine* engine, bool isDialogMode, bool isFrameless,
              const ui::WindowChromeConfig& chromeConfig = {}) override;

    void setContent(QQmlComponent* component, QQuickItem* item) override;

    void show(QScreen* screen, QRect geometry, bool activateFocus) override;
    void close() override;
    void raise() override;
    void setPosition(QPoint position) override;

    QWindow* qWindow() const override;
    bool isVisible() const override;
    QRect geometry() const override;

    QWindow* parentWindow() const override;
    void setParentWindow(QWindow* window) override;

    bool resizable() const override;
    void setResizable(bool resizable) override;

    void setPosition(const QPoint& position) const override;

    bool hasActiveFocus() const override;
    void forceActiveFocus() override;

    void setOnHidden(const std::function<void()>& callback) override;
    void setTakeFocusOnClick(bool takeFocusOnClick) override;

    void setWindowChromeConfig(const ui::WindowChromeConfig& config) override;
    ui::WindowChromeMetrics windowChromeMetrics() const override;
    void updateNativeGlassRegion(const QRectF& rectInWindow, qreal cornerRadius, qreal opacity = 1.0) override;
    void clearWindowChrome() override;

private:
    bool eventFilter(QObject* watched, QEvent* event) override;

    void updateSize(const QSize& newSize);
    void updateWindowColor();
    void applyWindowChrome();
    ui::WindowChromeConfig resolvedChromeConfig() const;
    bool wantsAlphaBuffer() const;

    QQuickView* m_view = nullptr;
    bool m_isDialogMode = false;
    bool m_isFrameless = false;
    bool m_resizable = false;
    std::function<void()> m_onHidden;
    bool m_activeFocusOnParentOnClose = false;
    bool m_takeFocusOnClick = true;

    QWindow* m_parentWindow = nullptr;

    ui::WindowChromeConfig m_chromeConfig;
    ui::WindowChromeMetrics m_chromeMetrics;
    bool m_hasNativeGlassRegion = false;
    QRectF m_nativeGlassRect;
    qreal m_nativeGlassRadius = 14.0;
    qreal m_nativeGlassOpacity = 1.0;
};
}
#endif // MUSE_UICOMPONENTS_POPUPWINDOW_QQUICKVIEW_H
