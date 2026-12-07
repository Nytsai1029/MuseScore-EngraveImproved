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

#include "loadingscreenview.h"

#include <cmath>

#include <QApplication>
#include <QFontMetricsF>
#include <QGuiApplication>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QScreen>
#include <QSvgRenderer>
#include <QTimer>

#include "translation.h"

using namespace mu::appshell;

static const QString legacyLoadingImagePath(":/resources/LoadingScreen.svg");
static const QString loadingLogoPath(":/qml/resources/mu_logo.svg");

static constexpr QSize legacyLoadingScreenSize(810, 406);
static constexpr QSize atelierCardSize(580, 324);
static constexpr qreal atelierCornerRadius = 24.0;
static constexpr int loadingSoftwareShadowMargin = 16;
static constexpr qreal loadingTwoPi = 6.28318530717958647692;

static const QColor messageColor("#F1F1EE");
static constexpr QRectF messageRect(48, 230, 0, 0);

static const QString website("www.musescore.org");
static constexpr QRectF websiteRect(legacyLoadingScreenSize.width() - 48, legacyLoadingScreenSize.height() - 48, 0, 0);
static const QString customVersionText("Designed for Engraving (Base on 4.6.5)");
static const QString atelierBadgeText("Atelier · Designed for Engraving");
static const QString atelierVersionText("Base on 4.6.5");

static const QColor versionNumberColor("#19F3FF");
static constexpr qreal versionNumberSpacing = 5.0;

namespace loading_screen_detail {
bool usesNativeWindowShadow()
{
#ifdef Q_OS_MAC
    return QGuiApplication::platformName() == QLatin1String("cocoa");
#else
    return false;
#endif
}

QColor resolveThemeColor(const muse::ui::ThemeInfo& theme, muse::ui::ThemeStyleKey key, const QColor& fallback)
{
    const QColor c(theme.values.value(key).toString());
    return c.isValid() ? c : fallback;
}

void drawFallbackShadow(QPainter* painter, const QRectF& card, qreal radius, bool isDark)
{
    painter->save();
    painter->setPen(Qt::NoPen);

    // Layer 1: Soft ambient elevation shadow
    constexpr int steps = 6;
    const qreal baseAlpha = isDark ? 0.055 : 0.032;
    for (int i = steps; i >= 1; --i) {
        const qreal spread = i * 2.2;
        const qreal yOffset = 3.0 + i * 0.9;
        const QRectF r = card.adjusted(-spread, -spread + yOffset, spread, spread + yOffset);
        QPainterPath p;
        p.addRoundedRect(r, radius + spread * 0.5, radius + spread * 0.5);
        const qreal t = static_cast<qreal>(steps - i + 1) / static_cast<qreal>(steps);
        painter->fillPath(p, QColor::fromRgbF(4.0 / 255.0, 9.0 / 255.0, 22.0 / 255.0, baseAlpha * t));
    }

    // Layer 2: Crisp contact shadow
    QPainterPath contact;
    contact.addRoundedRect(card.adjusted(-1.0, 1.5, 1.0, 3.0), radius + 0.5, radius + 0.5);
    painter->fillPath(contact, QColor::fromRgbF(4.0 / 255.0, 9.0 / 255.0, 22.0 / 255.0, isDark ? 0.24 : 0.12));

    painter->restore();
}
} // namespace loading_screen_detail

LoadingScreenView::LoadingScreenView(QWidget* parent)
    : QWidget(parent), muse::Injectable(muse::iocCtxForQWidget(this))
{
    setAttribute(Qt::WA_TranslucentBackground);

    m_isAtelier = (uiConfiguration() && uiConfiguration()->currentSkin() == "atelier");
    m_message = muse::qtrc("appshell", "Loading…\u200e");

    if (m_isAtelier) {
        m_logoRenderer = new QSvgRenderer(loadingLogoPath, this);
        m_shadowMargin = loading_screen_detail::usesNativeWindowShadow() ? 0 : loadingSoftwareShadowMargin;
        resize(atelierCardSize.width() + 2 * m_shadowMargin, atelierCardSize.height() + 2 * m_shadowMargin);

        if (!uiConfiguration()->isReduceMotion()) {
            m_pulseTimer = new QTimer(this);
            m_pulseTimer->setInterval(32);
            connect(m_pulseTimer, &QTimer::timeout, this, [this]() {
                m_pulsePhase = std::fmod(m_pulsePhase + 0.045, 1.0);
                update();
            });
            m_pulseTimer->start();
        }
    } else {
        m_backgroundRenderer = new QSvgRenderer(legacyLoadingImagePath, this);
        resize(legacyLoadingScreenSize);
    }
}

void LoadingScreenView::setNativeGlassActive(bool active)
{
    if (m_nativeGlassActive == active) {
        return;
    }

    m_nativeGlassActive = active;
    update();
}

QRectF LoadingScreenView::cardRect() const
{
    if (!m_isAtelier) {
        return QRectF(rect());
    }

    return QRectF(m_shadowMargin, m_shadowMargin, atelierCardSize.width(), atelierCardSize.height());
}

qreal LoadingScreenView::cornerRadius() const
{
    return m_isAtelier ? atelierCornerRadius : 0.0;
}

bool LoadingScreenView::event(QEvent* event)
{
    if (event->type() == QEvent::Paint) {
        QPainter painter(this);
        painter.setLayoutDirection(layoutDirection());
        draw(&painter);
    }

    return QWidget::event(event);
}

void LoadingScreenView::draw(QPainter* painter)
{
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);

    if (m_isAtelier) {
        drawAtelier(painter);
    } else {
        drawLegacy(painter);
    }
}

void LoadingScreenView::drawLegacy(QPainter* painter)
{
    // Draw background
    if (m_backgroundRenderer) {
        m_backgroundRenderer->render(painter);
    }

    // Draw message
    QFont font(QString::fromStdString(uiConfiguration()->fontFamily()));
    font.setPixelSize(uiConfiguration()->fontSize());

    painter->setFont(font);

    QPen pen(messageColor);
    painter->setPen(pen);

    painter->drawText(messageRect, Qt::AlignTop | Qt::AlignLeft | Qt::TextDontClip, m_message);

    Qt::AlignmentFlag alignment = languagesService()->currentLanguage().direction == Qt::RightToLeft
                                  ? Qt::AlignLeft : Qt::AlignRight;

    // Draw website URL
    QRectF websiteBoundingRect;
    painter->drawText(websiteRect, Qt::AlignBottom | alignment | Qt::TextDontClip, website, &websiteBoundingRect);

    // Draw version number
    pen.setColor(versionNumberColor);
    painter->setPen(pen);

    painter->drawText(websiteRect.translated(0.0, -websiteBoundingRect.height() - versionNumberSpacing),
                      Qt::AlignBottom | alignment | Qt::TextDontClip,
                      muse::qtrc("appshell", "Version %1").arg(customVersionText));
}

void LoadingScreenView::drawAtelier(QPainter* painter)
{
    const bool isDark = uiConfiguration()->isDarkMode();
    const bool isHighContrast = uiConfiguration()->isHighContrast();
    const bool increaseContrast = uiConfiguration()->isIncreaseContrast();
    const bool highContrastEffective = isHighContrast || increaseContrast;
    const bool reduceTransparency = uiConfiguration()->isReduceTransparency();
    const bool isTinted = (uiConfiguration()->glassAppearance().val == "tinted");
    const bool isRtl = (languagesService()->currentLanguage().direction == Qt::RightToLeft);

    const muse::ui::ThemeInfo& theme = uiConfiguration()->currentTheme();
    const QColor accent = loading_screen_detail::resolveThemeColor(theme, muse::ui::ACCENT_COLOR,
                                                                   isDark ? QColor("#4C88FF") : QColor("#2557C7"));
    const QColor accentInk = isDark
                             ? loading_screen_detail::resolveThemeColor(theme, muse::ui::LINK_COLOR, accent.lighter(128))
                             : accent;

    const QRectF card = cardRect();
    QPainterPath cardPath;
    cardPath.addRoundedRect(card, atelierCornerRadius, atelierCornerRadius);

    // Fallback 2-layer drop shadow on Windows / Linux / offscreen
    if (m_shadowMargin > 0 && !highContrastEffective) {
        loading_screen_detail::drawFallbackShadow(painter, card, atelierCornerRadius, isDark);
    }

    // 1. Clipped Liquid Glass surface & atmospheric engraving motif
    painter->save();
    painter->setClipPath(cardPath);

    if (highContrastEffective) {
        painter->fillPath(cardPath, isDark ? QColor("#000000") : QColor("#FFFFFF"));
    } else {
        QLinearGradient surfaceGrad(card.topLeft(), card.bottomLeft());
        if (m_nativeGlassActive && !reduceTransparency) {
            if (isDark) {
                surfaceGrad.setColorAt(0.0, QColor::fromRgbF(28.0 / 255.0, 30.0 / 255.0, 38.0 / 255.0, isTinted ? 0.72 : 0.56));
                surfaceGrad.setColorAt(1.0, QColor::fromRgbF(18.0 / 255.0, 20.0 / 255.0, 26.0 / 255.0, isTinted ? 0.82 : 0.66));
            } else {
                surfaceGrad.setColorAt(0.0, QColor::fromRgbF(1.0, 1.0, 1.0, isTinted ? 0.74 : 0.58));
                surfaceGrad.setColorAt(1.0, QColor::fromRgbF(242.0 / 255.0, 245.0 / 255.0, 252.0 / 255.0, isTinted ? 0.64 : 0.48));
            }
        } else {
            const qreal topAlpha = reduceTransparency ? 1.0 : 0.95;
            const qreal botAlpha = reduceTransparency ? 1.0 : 0.98;
            if (isDark) {
                surfaceGrad.setColorAt(0.0, QColor::fromRgbF(28.0 / 255.0, 31.0 / 255.0, 39.0 / 255.0, topAlpha));
                surfaceGrad.setColorAt(1.0, QColor::fromRgbF(19.0 / 255.0, 21.0 / 255.0, 28.0 / 255.0, botAlpha));
            } else {
                surfaceGrad.setColorAt(0.0, QColor::fromRgbF(1.0, 1.0, 1.0, topAlpha));
                surfaceGrad.setColorAt(1.0, QColor::fromRgbF(243.0 / 255.0, 246.0 / 255.0, 252.0 / 255.0, botAlpha));
            }
        }
        painter->fillRect(card, surfaceGrad);

        // Top-left frosted specular wash
        QLinearGradient sheen(card.topLeft(), QPointF(card.left() + card.width() * 0.58, card.top() + card.height() * 0.52));
        sheen.setColorAt(0.0, QColor::fromRgbF(1.0, 1.0, 1.0, isDark ? 0.065 : 0.34));
        sheen.setColorAt(0.55, QColor::fromRgbF(1.0, 1.0, 1.0, 0.0));
        painter->fillRect(card, sheen);

        // Gentle radial studio accent glow in top-right
        QRadialGradient glow(QPointF(card.right() - 88.0, card.top() + 58.0), 250.0);
        QColor glowCenter = accent;
        glowCenter.setAlphaF(isDark ? 0.12 : 0.085);
        QColor glowEdge = accent;
        glowEdge.setAlphaF(0.0);
        glow.setColorAt(0.0, glowCenter);
        glow.setColorAt(1.0, glowEdge);
        painter->fillRect(card, glow);

        // Delicate 5-line engraving staff watermark sweeping across the lower-right
        const qreal staffLeft = card.left() + 170.0;
        const qreal staffRight = card.right();
        const qreal staffCenterY = card.top() + 188.0;
        const qreal staffSpace = 13.0;
        const QColor staffBase = isDark ? QColor(232, 240, 255) : QColor(24, 42, 86);
        const qreal staffPeakAlpha = isDark ? 0.105 : 0.095;

        QLinearGradient staffGrad(QPointF(staffLeft, 0.0), QPointF(staffRight, 0.0));
        staffGrad.setColorAt(0.0, QColor(staffBase.red(), staffBase.green(), staffBase.blue(), 0));
        staffGrad.setColorAt(0.35, QColor::fromRgbF(staffBase.redF(), staffBase.greenF(), staffBase.blueF(), staffPeakAlpha));
        staffGrad.setColorAt(0.85, QColor::fromRgbF(staffBase.redF(), staffBase.greenF(), staffBase.blueF(), staffPeakAlpha * 0.85));
        staffGrad.setColorAt(1.0, QColor::fromRgbF(staffBase.redF(), staffBase.greenF(), staffBase.blueF(), staffPeakAlpha * 0.30));

        painter->setPen(QPen(QBrush(staffGrad), 1.0));
        for (int i = -2; i <= 2; ++i) {
            const qreal ly = staffCenterY + i * staffSpace;
            painter->drawLine(QPointF(staffLeft, ly), QPointF(staffRight, ly));
        }
    }

    // Subtle divider above footer band
    const qreal footerSepY = card.bottom() - 62.0;
    const QColor dividerColor = highContrastEffective
                                ? (isDark ? QColor(255, 255, 255, 110) : QColor(0, 0, 0, 90))
                                : (isDark ? QColor(255, 255, 255, 22) : QColor(15, 23, 42, 20));
    painter->setPen(QPen(dividerColor, 1.0));
    painter->drawLine(QPointF(card.left() + 36.0, footerSepY), QPointF(card.right() - 36.0, footerSepY));

    // 2. Hero top-left: 56x56 squircle medallion + title block + accent capsule
    constexpr qreal padX = 36.0;
    constexpr qreal padTop = 38.0;
    constexpr qreal logoSize = 56.0;
    const QRectF logoRect(isRtl ? (card.right() - padX - logoSize) : (card.left() + padX),
                          card.top() + padTop,
                          logoSize,
                          logoSize);

    // Subtle lift shadow under the squircle medallion
    if (!highContrastEffective) {
        QPainterPath logoShadow;
        logoShadow.addRoundedRect(logoRect.adjusted(1.0, 3.0, -1.0, 3.5), 13.0, 13.0);
        painter->fillPath(logoShadow, QColor::fromRgbF(6.0 / 255.0, 14.0 / 255.0, 38.0 / 255.0, isDark ? 0.34 : 0.15));
    }

    if (m_logoRenderer && m_logoRenderer->isValid()) {
        m_logoRenderer->render(painter, logoRect);
    }

    const QString family = QString::fromStdString(uiConfiguration()->fontFamily());
    const QColor textPrimary = highContrastEffective
                               ? (isDark ? QColor("#FFFFFF") : QColor("#000000"))
                               : (isDark ? QColor::fromRgbF(248.0 / 255.0, 249.0 / 255.0, 252.0 / 255.0, 0.95)
                                         : QColor::fromRgbF(18.0 / 255.0, 20.0 / 255.0, 26.0 / 255.0, 0.92));
    const QColor textSecondary = highContrastEffective
                                 ? (isDark ? QColor("#E8EAF2") : QColor("#1D1F26"))
                                 : (isDark ? QColor::fromRgbF(235.0 / 255.0, 237.0 / 255.0, 245.0 / 255.0, 0.74)
                                           : QColor::fromRgbF(18.0 / 255.0, 20.0 / 255.0, 26.0 / 255.0, 0.64));
    const QColor textTertiary = highContrastEffective
                                ? (isDark ? QColor("#C8CCD8") : QColor("#383C47"))
                                : (isDark ? QColor::fromRgbF(235.0 / 255.0, 237.0 / 255.0, 245.0 / 255.0, 0.50)
                                          : QColor::fromRgbF(18.0 / 255.0, 20.0 / 255.0, 26.0 / 255.0, 0.44));

    const qreal titleAreaLeft = isRtl ? (card.left() + padX) : (logoRect.right() + 18.0);
    const qreal titleAreaWidth = card.width() - 2.0 * padX - logoSize - 18.0;

    // Title: "MuseScore Studio" (24px DemiBold)
    QFont titleFont(family);
    titleFont.setPixelSize(24);
    titleFont.setWeight(QFont::DemiBold);
    titleFont.setLetterSpacing(QFont::AbsoluteSpacing, -0.3);
    painter->setFont(titleFont);
    painter->setPen(textPrimary);

    const QRectF titleRect(titleAreaLeft, logoRect.top() + 1.0, titleAreaWidth, 30.0);
    painter->drawText(titleRect, (isRtl ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter, QStringLiteral("MuseScore Studio"));

    // Accent capsule badge: "Atelier · Designed for Engraving" (height 22px, radius 11px)
    QFont badgeFont(family);
    badgeFont.setPixelSize(11);
    badgeFont.setWeight(QFont::Medium);
    const QFontMetricsF badgeFm(badgeFont);
    const qreal badgeW = std::ceil(badgeFm.horizontalAdvance(atelierBadgeText)) + 20.0;
    constexpr qreal badgeH = 22.0;
    const qreal badgeX = isRtl ? (titleRect.right() - badgeW) : titleAreaLeft;
    const QRectF badgeRect(badgeX, logoRect.top() + 35.0, badgeW, badgeH);

    QPainterPath badgePath;
    badgePath.addRoundedRect(badgeRect, badgeH * 0.5, badgeH * 0.5);
    QColor badgeFill = accent;
    badgeFill.setAlphaF(highContrastEffective ? 0.0 : (isDark ? 0.18 : 0.11));
    painter->fillPath(badgePath, badgeFill);

    QColor badgeBorder = highContrastEffective ? textPrimary : accent;
    if (!highContrastEffective) {
        badgeBorder.setAlphaF(isDark ? 0.34 : 0.24);
    }
    painter->setPen(QPen(badgeBorder, 1.0));
    painter->drawPath(badgePath);

    painter->setFont(badgeFont);
    painter->setPen(highContrastEffective ? textPrimary : accentInk);
    painter->drawText(badgeRect, Qt::AlignCenter, atelierBadgeText);

    // 3. Bottom footer bar: subtle loading indicator + "Loading…" on left, version on right
    const qreal footerCenterY = card.bottom() - 31.0;

    // Pulsing glass dot + slim 3px progress track + Loading…
    const qreal pulse = 0.5 + 0.5 * std::sin(m_pulsePhase * loadingTwoPi);
    constexpr qreal dotDiameter = 7.0;
    const qreal dotX = isRtl ? (card.right() - padX - dotDiameter) : (card.left() + padX);
    const QPointF dotCenter(dotX + dotDiameter * 0.5, footerCenterY);

    if (!highContrastEffective) {
        QColor halo = accentInk;
        halo.setAlphaF(0.16 + 0.18 * pulse);
        painter->setPen(Qt::NoPen);
        painter->setBrush(halo);
        const qreal haloR = 5.5 + 1.5 * pulse;
        painter->drawEllipse(dotCenter, haloR, haloR);
    }

    painter->setPen(Qt::NoPen);
    painter->setBrush(highContrastEffective ? textPrimary : accentInk);
    painter->drawEllipse(dotCenter, dotDiameter * 0.5, dotDiameter * 0.5);

    // Slim 3px progress track beside dot
    constexpr qreal trackW = 86.0;
    constexpr qreal trackH = 3.0;
    const qreal trackX = isRtl ? (dotX - 12.0 - trackW) : (dotX + dotDiameter + 12.0);
    const QRectF trackRect(trackX, footerCenterY - trackH * 0.5, trackW, trackH);

    QPainterPath trackPath;
    trackPath.addRoundedRect(trackRect, trackH * 0.5, trackH * 0.5);
    const QColor trackBg = highContrastEffective
                           ? (isDark ? QColor(255, 255, 255, 70) : QColor(0, 0, 0, 60))
                           : (isDark ? QColor(255, 255, 255, 28) : QColor(15, 23, 42, 24));
    painter->fillPath(trackPath, trackBg);

    const qreal indicatorW = trackW * 0.38;
    const qreal travel = trackW - indicatorW;
    const qreal segPos = 0.5 - 0.5 * std::cos(m_pulsePhase * loadingTwoPi);
    const qreal segX = trackRect.left() + travel * segPos;
    QPainterPath segPath;
    segPath.addRoundedRect(QRectF(segX, trackRect.top(), indicatorW, trackH), trackH * 0.5, trackH * 0.5);
    painter->fillPath(segPath, highContrastEffective ? textPrimary : accentInk);

    // Localized "Loading…" label
    QFont statusFont(family);
    statusFont.setPixelSize(12);
    statusFont.setWeight(QFont::Medium);
    painter->setFont(statusFont);
    painter->setPen(textSecondary);

    const qreal statusLeft = isRtl ? (card.left() + padX) : (trackRect.right() + 12.0);
    const qreal statusWidth = isRtl ? (trackRect.left() - 12.0 - statusLeft) : (card.right() - padX - statusLeft - 120.0);
    const QRectF statusRect(statusLeft, footerCenterY - 11.0, std::max<qreal>(80.0, statusWidth), 22.0);
    painter->drawText(statusRect, (isRtl ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter, m_message);

    // Right: Version footer
    QFont versionFont(family);
    versionFont.setPixelSize(11);
    versionFont.setWeight(QFont::Normal);
    painter->setFont(versionFont);
    painter->setPen(textTertiary);

    const QRectF verRect(card.left() + padX, footerCenterY - 11.0, card.width() - 2.0 * padX, 22.0);
    painter->drawText(verRect, (isRtl ? Qt::AlignLeft : Qt::AlignRight) | Qt::AlignVCenter, atelierVersionText);

    painter->restore(); // end card clip

    // 4. Double optical border (inner specular rim + outer lock hairline)
    if (!highContrastEffective) {
        const QRectF innerRect = card.adjusted(1.0, 1.0, -1.0, -1.0);
        QPainterPath innerPath;
        innerPath.addRoundedRect(innerRect, atelierCornerRadius - 1.0, atelierCornerRadius - 1.0);

        QLinearGradient specGrad(innerRect.topLeft(), innerRect.bottomRight());
        if (isDark) {
            specGrad.setColorAt(0.0, QColor::fromRgbF(1.0, 1.0, 1.0, 0.28));
            specGrad.setColorAt(0.45, QColor::fromRgbF(1.0, 1.0, 1.0, 0.11));
            specGrad.setColorAt(1.0, QColor::fromRgbF(1.0, 1.0, 1.0, 0.14));
        } else {
            specGrad.setColorAt(0.0, QColor::fromRgbF(1.0, 1.0, 1.0, 0.94));
            specGrad.setColorAt(0.50, QColor::fromRgbF(1.0, 1.0, 1.0, 0.56));
            specGrad.setColorAt(1.0, QColor::fromRgbF(1.0, 1.0, 1.0, 0.68));
        }
        painter->setPen(QPen(QBrush(specGrad), 1.0));
        painter->setBrush(Qt::NoBrush);
        painter->drawPath(innerPath);
    }

    const qreal outerWidth = highContrastEffective ? 1.5 : 1.0;
    const QRectF outerRect = card.adjusted(outerWidth * 0.5, outerWidth * 0.5, -outerWidth * 0.5, -outerWidth * 0.5);
    QPainterPath outerPath;
    outerPath.addRoundedRect(outerRect, atelierCornerRadius - outerWidth * 0.5, atelierCornerRadius - outerWidth * 0.5);

    const QColor outerColor = highContrastEffective
                              ? (isDark ? QColor("#FFFFFF") : QColor("#000000"))
                              : (isDark ? QColor::fromRgbF(0.0, 0.0, 0.0, isTinted ? 0.54 : 0.48)
                                        : QColor::fromRgbF(15.0 / 255.0, 23.0 / 255.0, 42.0 / 255.0, isTinted ? 0.15 : 0.12));
    painter->setPen(QPen(outerColor, outerWidth));
    painter->setBrush(Qt::NoBrush);
    painter->drawPath(outerPath);
}
