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

#ifndef MU_APPSHELL_LOADINGSCREENVIEW_H
#define MU_APPSHELL_LOADINGSCREENVIEW_H

#include <memory>

#include <QRectF>
#include <QWidget>

#include "modularity/ioc.h"
#include "ui/iuiconfiguration.h"
#include "languages/ilanguagesservice.h"
#include "global/iapplication.h"

#include "rastrumclef.h"
#include "splashmotion.h"

class QSvgRenderer;
class QTimer;

namespace mu::appshell {
class LoadingScreenView : public QWidget, public muse::Injectable
{
    Q_OBJECT

    Inject<muse::ui::IUiConfiguration> uiConfiguration = { this };
    Inject<muse::languages::ILanguagesService> languagesService = { this };
    Inject<muse::IApplication> application = { this };

public:
    explicit LoadingScreenView(QWidget* parent = nullptr);

    void setNativeGlassActive(bool active);
    QRectF cardRect() const;
    qreal cornerRadius() const;

    //! To be called when the view is on the screen
    void startMotion();

private:
    bool event(QEvent* event) override;
    void draw(QPainter* painter);
    void drawLegacy(QPainter* painter);
    void drawAtelier(QPainter* painter);

    bool isRightToLeft() const;
    RastrumClef clef() const;
    QRectF progressTrackRect() const;
    QColor progressColor() const;

    bool m_isAtelier = false;
    bool m_nativeGlassActive = false;
    int m_shadowMargin = 0;
    qreal m_pulsePhase = 0.0;

    QString m_message;
    QSvgRenderer* m_backgroundRenderer = nullptr;
    std::unique_ptr<SplashMotion> m_motion;
    bool m_hasMotion = false;
    QTimer* m_pulseTimer = nullptr;
};
}

#endif // MU_APPSHELL_LOADINGSCREENVIEW_H
