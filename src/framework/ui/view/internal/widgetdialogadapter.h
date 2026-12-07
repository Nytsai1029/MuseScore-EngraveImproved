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
#pragma once

#include <functional>
#include <memory>

#include <QObject>
#include <QDialog>
#include <QWindow>

#include "async/asyncable.h"
#include "ui/iuiconfiguration.h"

namespace muse::ui {
class WidgetDialogAdapter : public QObject, public async::Asyncable
{
public:
    WidgetDialogAdapter(QDialog* parent, std::shared_ptr<IUiConfiguration> uiConfig = nullptr);

    WidgetDialogAdapter& onShow(const std::function<void()>& func);
    WidgetDialogAdapter& onHide(const std::function<void()>& func);

    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void applyAtelierChrome();
    void clearAtelierChrome();

    QDialog* m_dialog = nullptr;
    std::shared_ptr<IUiConfiguration> m_uiConfig;
    std::function<void()> m_onShownCallBack;
    std::function<void()> m_onHideCallBack;
};
}
