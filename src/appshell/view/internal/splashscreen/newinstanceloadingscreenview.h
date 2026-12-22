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

#ifndef MU_APPSHELL_NEWINSTANCELOADINSCREENVIEW_H
#define MU_APPSHELL_NEWINSTANCELOADINSCREENVIEW_H

#include <memory>

#include <QRectF>
#include <QWidget>

#include "modularity/ioc.h"
#include "ui/iuiconfiguration.h"
#include "languages/ilanguagesservice.h"

#include "rastrumclef.h"
#include "splashmotion.h"

namespace mu::appshell {
class NewInstanceLoadingScreenView : public QWidget, public muse::Injectable
{
    Q_OBJECT

    muse::Inject<muse::ui::IUiConfiguration> uiConfiguration = { this };
    muse::Inject<muse::languages::ILanguagesService> languagesService = { this };

public:
    explicit NewInstanceLoadingScreenView(bool forNewScore, const QString& openingFileName, QWidget* parent = nullptr);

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

    bool m_isAtelier = false;
    bool m_nativeGlassActive = false;
    int m_shadowMargin = 0;

    QString m_message;
    QSize m_dialogSize;
    std::unique_ptr<SplashMotion> m_motion;
    bool m_hasMotion = false;
};
}

#endif // MU_APPSHELL_NEWINSTANCELOADINSCREENVIEW_H
