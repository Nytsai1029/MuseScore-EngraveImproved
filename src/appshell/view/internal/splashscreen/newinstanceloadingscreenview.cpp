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

#include "newinstanceloadingscreenview.h"

#include <algorithm>
#include <cmath>

#include <QApplication>
#include <QFontMetricsF>
#include <QGuiApplication>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QScreen>
#include <QSvgRenderer>

#include "translation.h"

using namespace mu::appshell;

static const QString newInstanceLogoPath(":/qml/resources/mu_logo.svg");

static constexpr int atelierCapsuleHeight = 68;
static constexpr int atelierCapsuleMinWidth = 340;
static constexpr int atelierCapsuleMaxWidth = 400;
static constexpr qreal atelierCapsuleRadius = 20.0;
static constexpr int newInstanceShadowMargin = 16;

namespace new_instance_loading_detail {
bool usesNativeWindowShadow()
{
#ifdef Q_OS_MAC
    return QGuiApplication::platformName() == QLatin1String("cocoa");
#else
    return false;
#endif
}

void drawCapsuleFallbackShadow(QPainter* painter, const QRectF& card, qreal radius, bool isDark)
{
    painter->save();
    painter->setPen(Qt::NoPen);

    constexpr int steps = 6;
    const qreal baseAlpha = isDark ? 0.055 : 0.032;
    for (int i = steps; i >= 1; --i) {
        const qreal spread = i * 2.0;
        const qreal yOffset = 2.5 + i * 0.8;
        const QRectF r = card.adjusted(-spread, -spread + yOffset, spread, spread + yOffset);
        QPainterPath p;
        p.addRoundedRect(r, radius + spread * 0.5, radius + spread * 0.5);
        const qreal t = static_cast<qreal>(steps - i + 1) / static_cast<qreal>(steps);
        painter->fillPath(p, QColor::fromRgbF(4.0 / 255.0, 9.0 / 255.0, 22.0 / 255.0, baseAlpha * t));
    }

    QPainterPath contact;
    contact.addRoundedRect(card.adjusted(-1.0, 1.5, 1.0, 2.5), radius + 0.5, radius + 0.5);
    painter->fillPath(contact, QColor::fromRgbF(4.0 / 255.0, 9.0 / 255.0, 22.0 / 255.0, isDark ? 0.24 : 0.12));

    painter->restore();
}
} // namespace new_instance_loading_detail

NewInstanceLoadingScreenView::NewInstanceLoadingScreenView(bool forNewScore, const QString& openingFileName, QWidget* parent)
    : QWidget(parent), muse::Injectable(muse::iocCtxForQWidget(this))
{
    setAttribute(Qt::WA_TranslucentBackground);

    m_isAtelier = (uiConfiguration() && uiConfiguration()->currentSkin() == "atelier");

    if (forNewScore) {
        // When a new instance is being opened because a new score has to be created
        m_message = muse::qtrc("appshell", "Loading new score…\u200e");
        m_dialogSize = QSize(288, 80);
    } else if (!openingFileName.isEmpty()) {
        // When a new instance is being opened because a score has to be opened, of which the name is known
        m_message = muse::qtrc("appshell", "Loading “%1”…\u200e").arg(openingFileName);
        m_dialogSize = QSize(360, 80);
    } else {
        // When a new instance is being opened because a score has to be opened, of which the name is not known
        // This is the case when opening a score from the file manager or from MuseScore.com on non-macOS systems,
        // because then a new instance is launched by the OS, which doesn't tell MuseScore about the name of the score.
        m_message = muse::qtrc("appshell", "Loading score…\u200e");
        m_dialogSize = QSize(288, 80);
    }

    if (m_isAtelier) {
        m_logoRenderer = new QSvgRenderer(newInstanceLogoPath, this);
        m_shadowMargin = new_instance_loading_detail::usesNativeWindowShadow() ? 0 : newInstanceShadowMargin;

        QFont font(QString::fromStdString(uiConfiguration()->fontFamily()));
        font.setPixelSize(14);
        font.setWeight(QFont::DemiBold);
        const qreal textW = std::ceil(QFontMetricsF(font).horizontalAdvance(m_message));
        const int targetWidth = std::clamp(static_cast<int>(20 + 28 + 12 + textW + 24),
                                           atelierCapsuleMinWidth,
                                           atelierCapsuleMaxWidth);
        m_dialogSize = QSize(targetWidth, atelierCapsuleHeight);
        resize(m_dialogSize.width() + 2 * m_shadowMargin, m_dialogSize.height() + 2 * m_shadowMargin);
    } else {
        resize(m_dialogSize);
    }
}

void NewInstanceLoadingScreenView::setNativeGlassActive(bool active)
{
    if (m_nativeGlassActive == active) {
        return;
    }

    m_nativeGlassActive = active;
    update();
}

QRectF NewInstanceLoadingScreenView::cardRect() const
{
    if (!m_isAtelier) {
        return QRectF(rect());
    }

    return QRectF(m_shadowMargin, m_shadowMargin, m_dialogSize.width(), m_dialogSize.height());
}

qreal NewInstanceLoadingScreenView::cornerRadius() const
{
    return m_isAtelier ? atelierCapsuleRadius : 0.0;
}

bool NewInstanceLoadingScreenView::event(QEvent* event)
{
    if (event->type() == QEvent::Paint) {
        QPainter painter(this);
        painter.setLayoutDirection(layoutDirection());
        draw(&painter);
    }

    return QWidget::event(event);
}

void NewInstanceLoadingScreenView::draw(QPainter* painter)
{
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);

    if (m_isAtelier) {
        drawAtelier(painter);
    } else {
        drawLegacy(painter);
    }
}

void NewInstanceLoadingScreenView::drawLegacy(QPainter* painter)
{
    // Draw background
    QString bgColorStr = uiConfiguration()->currentTheme().values.value(muse::ui::BACKGROUND_PRIMARY_COLOR).toString();
    painter->fillRect(0, 0, width(), height(), QColor(bgColorStr));

    // Draw message
    QFont font(QString::fromStdString(uiConfiguration()->fontFamily()));
    font.setPixelSize(uiConfiguration()->fontSize(muse::ui::FontSizeType::BODY_LARGE));
    font.setBold(true);

    painter->setFont(font);

    QString messageColorStr = uiConfiguration()->currentTheme().values.value(muse::ui::FONT_PRIMARY_COLOR).toString();
    QPen pen(messageColorStr);
    painter->setPen(pen);

    QFontMetrics fontMetrics(font);
    QRectF messageRectangle(0, 0, m_dialogSize.width(), m_dialogSize.height());
    messageRectangle -= QMargins(8, 8, 8, 8);

    QString elidedText = fontMetrics.elidedText(m_message, Qt::ElideMiddle, messageRectangle.width());
    painter->drawText(messageRectangle, Qt::AlignCenter | Qt::TextDontClip, elidedText);
}

void NewInstanceLoadingScreenView::drawAtelier(QPainter* painter)
{
    const bool isDark = uiConfiguration()->isDarkMode();
    const bool highContrastEffective = uiConfiguration()->isHighContrast() || uiConfiguration()->isIncreaseContrast();
    const bool reduceTransparency = uiConfiguration()->isReduceTransparency();
    const bool isTinted = (uiConfiguration()->glassAppearance().val == "tinted");
    const bool isRtl = (languagesService()->currentLanguage().direction == Qt::RightToLeft);

    const QRectF card = cardRect();
    QPainterPath cardPath;
    cardPath.addRoundedRect(card, atelierCapsuleRadius, atelierCapsuleRadius);

    if (m_shadowMargin > 0 && !highContrastEffective) {
        new_instance_loading_detail::drawCapsuleFallbackShadow(painter, card, atelierCapsuleRadius, isDark);
    }

    // 1. Clipped floating glass pill surface
    painter->save();
    painter->setClipPath(cardPath);

    if (highContrastEffective) {
        painter->fillPath(cardPath, isDark ? QColor("#000000") : QColor("#FFFFFF"));
    } else {
        QLinearGradient surfaceGrad(card.topLeft(), card.bottomLeft());
        if (m_nativeGlassActive && !reduceTransparency) {
            if (isDark) {
                surfaceGrad.setColorAt(0.0, QColor::fromRgbF(30.0 / 255.0, 33.0 / 255.0, 42.0 / 255.0, isTinted ? 0.72 : 0.54));
                surfaceGrad.setColorAt(1.0, QColor::fromRgbF(20.0 / 255.0, 22.0 / 255.0, 29.0 / 255.0, isTinted ? 0.80 : 0.62));
            } else {
                surfaceGrad.setColorAt(0.0, QColor::fromRgbF(1.0, 1.0, 1.0, isTinted ? 0.74 : 0.56));
                surfaceGrad.setColorAt(1.0, QColor::fromRgbF(244.0 / 255.0, 246.0 / 255.0, 252.0 / 255.0, isTinted ? 0.64 : 0.46));
            }
        } else {
            const qreal topAlpha = reduceTransparency ? 1.0 : 0.95;
            const qreal botAlpha = reduceTransparency ? 1.0 : 0.98;
            if (isDark) {
                surfaceGrad.setColorAt(0.0, QColor::fromRgbF(30.0 / 255.0, 33.0 / 255.0, 42.0 / 255.0, topAlpha));
                surfaceGrad.setColorAt(1.0, QColor::fromRgbF(21.0 / 255.0, 23.0 / 255.0, 30.0 / 255.0, botAlpha));
            } else {
                surfaceGrad.setColorAt(0.0, QColor::fromRgbF(1.0, 1.0, 1.0, topAlpha));
                surfaceGrad.setColorAt(1.0, QColor::fromRgbF(244.0 / 255.0, 246.0 / 255.0, 252.0 / 255.0, botAlpha));
            }
        }
        painter->fillRect(card, surfaceGrad);

        QLinearGradient sheen(card.topLeft(), QPointF(card.left() + card.width() * 0.55, card.bottom()));
        sheen.setColorAt(0.0, QColor::fromRgbF(1.0, 1.0, 1.0, isDark ? 0.06 : 0.30));
        sheen.setColorAt(0.55, QColor::fromRgbF(1.0, 1.0, 1.0, 0.0));
        painter->fillRect(card, sheen);
    }

    // 2. 28x28 G-clef medallion + elided loading title
    constexpr qreal padX = 20.0;
    constexpr qreal logoSize = 28.0;
    const QRectF logoRect(isRtl ? (card.right() - padX - logoSize) : (card.left() + padX),
                          card.center().y() - logoSize * 0.5,
                          logoSize,
                          logoSize);
    if (m_logoRenderer && m_logoRenderer->isValid()) {
        m_logoRenderer->render(painter, logoRect);
    }

    QFont font(QString::fromStdString(uiConfiguration()->fontFamily()));
    font.setPixelSize(14);
    font.setWeight(QFont::DemiBold);
    painter->setFont(font);

    const QColor textPrimary = highContrastEffective
                               ? (isDark ? QColor("#FFFFFF") : QColor("#000000"))
                               : (isDark ? QColor::fromRgbF(248.0 / 255.0, 249.0 / 255.0, 252.0 / 255.0, 0.94)
                                         : QColor::fromRgbF(18.0 / 255.0, 20.0 / 255.0, 26.0 / 255.0, 0.90));
    painter->setPen(textPrimary);

    const qreal textLeft = isRtl ? (card.left() + padX) : (logoRect.right() + 12.0);
    const qreal textRight = isRtl ? (logoRect.left() - 12.0) : (card.right() - padX);
    const QRectF textRect(textLeft, card.top() + 8.0, std::max<qreal>(40.0, textRight - textLeft), card.height() - 16.0);

    const QFontMetricsF fm(font);
    const QString elided = fm.elidedText(m_message, Qt::ElideMiddle, textRect.width());
    painter->drawText(textRect, (isRtl ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter, elided);

    painter->restore(); // end clip

    // 3. Double optical specular border + outer lock hairline
    if (!highContrastEffective) {
        const QRectF innerRect = card.adjusted(1.0, 1.0, -1.0, -1.0);
        QPainterPath innerPath;
        innerPath.addRoundedRect(innerRect, atelierCapsuleRadius - 1.0, atelierCapsuleRadius - 1.0);

        QLinearGradient specGrad(innerRect.topLeft(), innerRect.bottomRight());
        if (isDark) {
            specGrad.setColorAt(0.0, QColor::fromRgbF(1.0, 1.0, 1.0, 0.28));
            specGrad.setColorAt(0.50, QColor::fromRgbF(1.0, 1.0, 1.0, 0.11));
            specGrad.setColorAt(1.0, QColor::fromRgbF(1.0, 1.0, 1.0, 0.14));
        } else {
            specGrad.setColorAt(0.0, QColor::fromRgbF(1.0, 1.0, 1.0, 0.92));
            specGrad.setColorAt(0.50, QColor::fromRgbF(1.0, 1.0, 1.0, 0.56));
            specGrad.setColorAt(1.0, QColor::fromRgbF(1.0, 1.0, 1.0, 0.66));
        }
        painter->setPen(QPen(QBrush(specGrad), 1.0));
        painter->setBrush(Qt::NoBrush);
        painter->drawPath(innerPath);
    }

    const qreal outerWidth = highContrastEffective ? 1.5 : 1.0;
    const QRectF outerRect = card.adjusted(outerWidth * 0.5, outerWidth * 0.5, -outerWidth * 0.5, -outerWidth * 0.5);
    QPainterPath outerPath;
    outerPath.addRoundedRect(outerRect, atelierCapsuleRadius - outerWidth * 0.5, atelierCapsuleRadius - outerWidth * 0.5);

    const QColor outerColor = highContrastEffective
                              ? (isDark ? QColor("#FFFFFF") : QColor("#000000"))
                              : (isDark ? QColor::fromRgbF(0.0, 0.0, 0.0, isTinted ? 0.54 : 0.48)
                                        : QColor::fromRgbF(15.0 / 255.0, 23.0 / 255.0, 42.0 / 255.0, isTinted ? 0.15 : 0.12));
    painter->setPen(QPen(outerColor, outerWidth));
    painter->setBrush(Qt::NoBrush);
    painter->drawPath(outerPath);
}
