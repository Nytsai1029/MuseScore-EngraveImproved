/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited and others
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
#include "previewoverlay.h"

#include <algorithm>
#include <cmath>

#include <QFontMetricsF>
#include <QPainter>
#include <QPainterPath>
#include <QPen>

using namespace mu::notation;

static constexpr double WASH_OPACITY = 0.26;
static constexpr double WASH_GROWTH = 0.20;
static constexpr double WASH_MIN_SIZE = 0.85;
static constexpr double WASH_MIN_PIXELS = 12.0;
static constexpr double WASH_RADIUS = 3.0;
static constexpr double GHOST_OPACITY = 0.52;
static constexpr double REMOVED_GHOST_OPACITY = 0.50;
static constexpr double GHOST_CLIP_PAD = 0.25;
static constexpr int GHOST_ALPHA_THRESHOLD = 16;
static constexpr double HANDLE_RADIUS = 4.5;
static constexpr double HANDLE_RING = 1.5;
static constexpr double HANDLE_LINE = 16.0;
static constexpr double ARROW_HEAD = 4.5;
static constexpr double CONTROL_POINT_SIZE = 4.0;

//! NOTE Of a dimension, in pixels: the arrow heads, the arrows outside of a distance too small for them, how far the
//! thin lines go beyond the measuring line, and how far from the items the measuring line may be
static constexpr double DIMENSION_HEAD = 5.0;
static constexpr double DIMENSION_OUTER_ARROW = 13.0;
static constexpr double DIMENSION_ROOM_FOR_HEADS = 18.0;
static constexpr double DIMENSION_OVERSHOOT = 3.0;
static constexpr double DIMENSION_REACH = 26.0;
static constexpr double DIMENSION_TEXT_GAP = 3.0;

QRectF PreviewOverlay::washRectFor(const QRectF& itemRect, double pixelsPerStaffSpace)
{
    const double growth = WASH_GROWTH * pixelsPerStaffSpace;
    const double minSize = std::max(WASH_MIN_PIXELS, WASH_MIN_SIZE * pixelsPerStaffSpace);
    QRectF rect = itemRect.adjusted(-growth, -growth, growth, growth);
    if (rect.width() < minSize) {
        const double pad = (minSize - rect.width()) * 0.5;
        rect.adjust(-pad, 0.0, pad, 0.0);
    }
    if (rect.height() < minSize) {
        const double pad = (minSize - rect.height()) * 0.5;
        rect.adjust(0.0, -pad, 0.0, pad);
    }
    return rect;
}

PreviewOverlay::Ghost PreviewOverlay::probedGhost(const QImage& before, const QImage& after,
                                                  const QPointF& probeFrameShiftLogical,
                                                  const std::vector<QRectF>& afterRegionsLogical,
                                                  double pixelsPerStaffSpace, const QColor& accent)
{
    Ghost result;
    if (before.isNull() || after.isNull() || afterRegionsLogical.empty() || pixelsPerStaffSpace <= 0.0) {
        return result;
    }

    const QImage beforeImg = before.format() == QImage::Format_ARGB32_Premultiplied
                             ? before : before.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    const QImage afterImg = after.format() == QImage::Format_ARGB32_Premultiplied
                            ? after : after.convertToFormat(QImage::Format_ARGB32_Premultiplied);

    const double dpr = beforeImg.devicePixelRatio() > 0.0 ? beforeImg.devicePixelRatio() : 1.0;
    const int shiftX = static_cast<int>(std::lround(probeFrameShiftLogical.x() * dpr));
    const int shiftY = static_cast<int>(std::lround(probeFrameShiftLogical.y() * dpr));
    const QRect afterBounds(shiftX, shiftY, afterImg.width(), afterImg.height());

    const double pad = GHOST_CLIP_PAD * pixelsPerStaffSpace;
    std::vector<QRect> clips;
    clips.reserve(afterRegionsLogical.size());
    QRect unionRect;

    for (const QRectF& region : afterRegionsLogical) {
        const QRectF padded = region.adjusted(-pad, -pad, pad, pad);
        const int x0 = static_cast<int>(std::floor(padded.left() * dpr));
        const int y0 = static_cast<int>(std::floor(padded.top() * dpr));
        const int x1 = static_cast<int>(std::ceil(padded.right() * dpr));
        const int y1 = static_cast<int>(std::ceil(padded.bottom() * dpr));
        const QRect clip = QRect(QPoint(x0, y0), QPoint(x1 - 1, y1 - 1)).intersected(afterBounds);
        if (!clip.isEmpty()) {
            clips.push_back(clip);
            unionRect = unionRect.isEmpty() ? clip : unionRect.united(clip);
        }
    }

    if (unionRect.isEmpty()) {
        return result;
    }

    QImage ghost(unionRect.size(), QImage::Format_ARGB32_Premultiplied);
    ghost.setDevicePixelRatio(dpr);
    ghost.fill(Qt::transparent);

    const int accentR = accent.red();
    const int accentG = accent.green();
    const int accentB = accent.blue();
    bool anyPixel = false;

    for (const QRect& clip : clips) {
        for (int py = clip.top(); py <= clip.bottom(); ++py) {
            const int gy = py - unionRect.top();
            const int ay = py - shiftY;
            const bool inBeforeY = py >= 0 && py < beforeImg.height();
            QRgb* rowG = reinterpret_cast<QRgb*>(ghost.scanLine(gy));
            const QRgb* rowA = reinterpret_cast<const QRgb*>(afterImg.constScanLine(ay));
            const QRgb* rowB = inBeforeY ? reinterpret_cast<const QRgb*>(beforeImg.constScanLine(py)) : nullptr;

            for (int px = clip.left(); px <= clip.right(); ++px) {
                const int aA = qAlpha(rowA[px - shiftX]);
                const int aB = (rowB && px >= 0 && px < beforeImg.width()) ? qAlpha(rowB[px]) : 0;
                const int added = aA - aB;
                if (added <= GHOST_ALPHA_THRESHOLD) {
                    continue;
                }

                const int alpha = std::clamp(static_cast<int>(std::lround(added * GHOST_OPACITY)), 0, 255);
                const int r = (accentR * alpha + 127) / 255;
                const int g = (accentG * alpha + 127) / 255;
                const int b = (accentB * alpha + 127) / 255;
                rowG[px - unionRect.left()] = qRgba(r, g, b, alpha);
                anyPixel = true;
            }
        }
    }

    if (!anyPixel) {
        return result;
    }

    result.image = std::move(ghost);
    result.offset = QPointF(unionRect.left() / dpr, unionRect.top() / dpr);
    return result;
}

PreviewOverlay::Ghost PreviewOverlay::removedGhost(const QImage& before, const QImage& after,
                                                   const QPointF& probeFrameShiftLogical,
                                                   const std::vector<QRectF>& beforeRegionsLogical,
                                                   double pixelsPerStaffSpace, const QColor& tint)
{
    Ghost result;
    if (before.isNull() || after.isNull() || beforeRegionsLogical.empty() || pixelsPerStaffSpace <= 0.0) {
        return result;
    }

    const QImage beforeImg = before.format() == QImage::Format_ARGB32_Premultiplied
                             ? before : before.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    const QImage afterImg = after.format() == QImage::Format_ARGB32_Premultiplied
                            ? after : after.convertToFormat(QImage::Format_ARGB32_Premultiplied);

    const double dpr = beforeImg.devicePixelRatio() > 0.0 ? beforeImg.devicePixelRatio() : 1.0;
    const int shiftX = static_cast<int>(std::lround(probeFrameShiftLogical.x() * dpr));
    const int shiftY = static_cast<int>(std::lround(probeFrameShiftLogical.y() * dpr));
    const QRect beforeBounds(0, 0, beforeImg.width(), beforeImg.height());

    const double pad = GHOST_CLIP_PAD * pixelsPerStaffSpace;
    std::vector<QRect> clips;
    clips.reserve(beforeRegionsLogical.size());
    QRect unionRect;

    for (const QRectF& region : beforeRegionsLogical) {
        const QRectF padded = region.adjusted(-pad, -pad, pad, pad);
        const int x0 = static_cast<int>(std::floor(padded.left() * dpr));
        const int y0 = static_cast<int>(std::floor(padded.top() * dpr));
        const int x1 = static_cast<int>(std::ceil(padded.right() * dpr));
        const int y1 = static_cast<int>(std::ceil(padded.bottom() * dpr));
        const QRect clip = QRect(QPoint(x0, y0), QPoint(x1 - 1, y1 - 1)).intersected(beforeBounds);
        if (!clip.isEmpty()) {
            clips.push_back(clip);
            unionRect = unionRect.isEmpty() ? clip : unionRect.united(clip);
        }
    }

    if (unionRect.isEmpty()) {
        return result;
    }

    QImage ghost(unionRect.size(), QImage::Format_ARGB32_Premultiplied);
    ghost.setDevicePixelRatio(dpr);
    ghost.fill(Qt::transparent);

    const int tintR = tint.red();
    const int tintG = tint.green();
    const int tintB = tint.blue();
    bool anyPixel = false;

    for (const QRect& clip : clips) {
        for (int py = clip.top(); py <= clip.bottom(); ++py) {
            const int gy = py - unionRect.top();
            const int ay = py - shiftY;
            const bool inAfterY = ay >= 0 && ay < afterImg.height();
            QRgb* rowG = reinterpret_cast<QRgb*>(ghost.scanLine(gy));
            const QRgb* rowB = reinterpret_cast<const QRgb*>(beforeImg.constScanLine(py));
            const QRgb* rowA = inAfterY ? reinterpret_cast<const QRgb*>(afterImg.constScanLine(ay)) : nullptr;

            for (int px = clip.left(); px <= clip.right(); ++px) {
                const int aB = qAlpha(rowB[px]);
                const int ax = px - shiftX;
                const int aA = (rowA && ax >= 0 && ax < afterImg.width()) ? qAlpha(rowA[ax]) : 0;
                const int removed = aB - aA;
                if (removed <= GHOST_ALPHA_THRESHOLD) {
                    continue;
                }

                const int alpha = std::clamp(static_cast<int>(std::lround(removed * REMOVED_GHOST_OPACITY)), 0, 255);
                const int r = (tintR * alpha + 127) / 255;
                const int g = (tintG * alpha + 127) / 255;
                const int b = (tintB * alpha + 127) / 255;
                rowG[px - unionRect.left()] = qRgba(r, g, b, alpha);
                anyPixel = true;
            }
        }
    }

    if (!anyPixel) {
        return result;
    }

    result.image = std::move(ghost);
    result.offset = QPointF(unionRect.left() / dpr, unionRect.top() / dpr);
    return result;
}

namespace {
//! A point from its coordinates along and across the measured direction
QPointF pointAt(double along, double across, bool isHorizontal)
{
    return isHorizontal ? QPointF(along, across) : QPointF(across, along);
}

double acrossStart(const QRectF& box, bool isHorizontal)
{
    return isHorizontal ? box.top() : box.left();
}

double acrossEnd(const QRectF& box, bool isHorizontal)
{
    return isHorizontal ? box.bottom() : box.right();
}

//! How far a line has to go from an item to reach a place beside it; 0 if the item is there
double distanceTo(const QRectF& box, double across, bool isHorizontal)
{
    return std::max({ 0.0, acrossStart(box, isHorizontal) - across, across - acrossEnd(box, isHorizontal) });
}

//! How much ink of the picture is in a rectangle (in the frame of the picture), in logical pixels
double inkIn(const QImage& picture, const QRectF& rect)
{
    const double dpr = picture.devicePixelRatio();
    const QRect pixels = QRectF(rect.topLeft() * dpr, rect.size() * dpr).toAlignedRect().intersected(picture.rect());
    int ink = 0;
    for (int y = pixels.top(); y <= pixels.bottom(); ++y) {
        const QRgb* row = reinterpret_cast<const QRgb*>(picture.constScanLine(y));
        for (int x = pixels.left(); x <= pixels.right(); ++x) {
            ink += qAlpha(row[x]) > 64 ? 1 : 0;
        }
    }

    return ink / (dpr * dpr);
}
}

QSizeF PreviewOverlay::dimensionTextSize(const QString& text, const QFont& font)
{
    const QFontMetricsF metrics(font);
    return QSizeF(metrics.horizontalAdvance(text) + 8.0, metrics.height() + 2.0);
}

void PreviewOverlay::placeDimension(Dimension& dimension, const QImage& picture, const QPointF& pictureOffset,
                                    const QSizeF& textSize, const QRectF& bounds)
{
    const bool isHorizontal = dimension.isHorizontal;
    const double low = std::min(dimension.from, dimension.to);
    const double high = std::max(dimension.from, dimension.to);
    const bool hasRoomForHeads = high - low >= DIMENSION_ROOM_FOR_HEADS;
    const double lineLow = hasRoomForHeads ? low + 1.0 : low - DIMENSION_OUTER_ARROW;
    const double lineHigh = hasRoomForHeads ? high - 1.0 : high + DIMENSION_OUTER_ARROW;

    const auto inkOf = [&](const QRectF& rect) {
        return inkIn(picture, rect.translated(-pictureOffset));
    };
    const auto outside = [&bounds](const QRectF& rect) {
        return std::max(0.0, bounds.left() - rect.left()) + std::max(0.0, rect.right() - bounds.right())
               + std::max(0.0, bounds.top() - rect.top()) + std::max(0.0, rect.bottom() - bounds.bottom());
    };

    //! NOTE The text stands beside the measuring line, or beyond one of its ends
    const auto textCentres = [&](double across) {
        const double middle = (low + high) / 2.0;
        const double textAlong = isHorizontal ? textSize.width() : textSize.height();
        const double textAcross = isHorizontal ? textSize.height() : textSize.width();
        const double beside = textAcross / 2.0 + DIMENSION_TEXT_GAP;
        const double beyond = textAlong / 2.0 + DIMENSION_TEXT_GAP;
        return std::vector<QPointF> {
            pointAt(middle, across - beside, isHorizontal),
            pointAt(middle, across + beside, isHorizontal),
            pointAt(std::max(high, lineHigh) + beyond, across, isHorizontal),
            pointAt(std::min(low, lineLow) - beyond, across, isHorizontal)
        };
    };

    const double firstAcross = std::min(acrossStart(dimension.fromBox, isHorizontal),
                                        acrossStart(dimension.toBox, isHorizontal)) - DIMENSION_REACH;
    const double lastAcross = std::max(acrossEnd(dimension.fromBox, isHorizontal),
                                       acrossEnd(dimension.toBox, isHorizontal)) + DIMENSION_REACH;

    double bestCost = 1e9;
    for (double across = firstAcross; across <= lastAcross; across += 2.0) {
        const QRectF path = QRectF(pointAt(lineLow, across - 2.5, isHorizontal),
                                   pointAt(lineHigh, across + 2.5, isHorizontal)).normalized();
        const double lineCost = inkOf(path) + outside(path) * 20.0
                                + distanceTo(dimension.fromBox, across, isHorizontal) * 0.7
                                + distanceTo(dimension.toBox, across, isHorizontal) * 0.7;
        if (lineCost >= bestCost) {
            continue;
        }

        double preference = 0.0;
        for (const QPointF& centre : textCentres(across)) {
            const QRectF text(centre - QPointF(textSize.width(), textSize.height()) / 2.0, textSize);
            const double cost = lineCost + inkOf(text) * 0.6 + outside(text) * 20.0 + preference;
            preference += 2.0;
            if (cost < bestCost) {
                bestCost = cost;
                dimension.across = across;
                dimension.textCentre = centre;
            }
        }
    }
}

void PreviewOverlay::paintBelow(QPainter* painter) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    paintWashes(painter);

    painter->restore();
}

void PreviewOverlay::paintAbove(QPainter* painter) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    paintControlPolygons(painter);
    paintDimension(painter);
    paintHandle(painter);

    painter->restore();
}

void PreviewOverlay::paintWashes(QPainter* painter) const
{
    //! NOTE One fill of the union of the rounded rectangles: overlapping washes do not add up. The winding
    //! rule: where they overlap is still filled (odd-even would leave a hole there)
    QPainterPath shape;
    shape.setFillRule(Qt::WindingFill);
    for (const QRectF& rect : washes) {
        shape.addRoundedRect(rect, WASH_RADIUS, WASH_RADIUS);
    }

    QColor wash = accent;
    wash.setAlphaF(WASH_OPACITY);

    painter->fillPath(shape, wash);
}

void PreviewOverlay::paintControlPolygons(QPainter* painter) const
{
    QPen dashed(QColor(0x8A, 0x8A, 0x8F), 1.0, Qt::DashLine);
    dashed.setCosmetic(true);

    for (const QPolygonF& polygon : controlPolygons) {
        painter->setPen(dashed);
        painter->setBrush(Qt::NoBrush);
        painter->drawPolyline(polygon);

        painter->setPen(Qt::NoPen);
        painter->setBrush(accent);
        for (const QPointF& point : polygon) {
            painter->drawRect(QRectF(point.x() - CONTROL_POINT_SIZE / 2.0, point.y() - CONTROL_POINT_SIZE / 2.0,
                                     CONTROL_POINT_SIZE, CONTROL_POINT_SIZE));
        }
    }
}

void PreviewOverlay::paintDimension(QPainter* painter) const
{
    if (!dimension) {
        return;
    }

    const bool isHorizontal = dimension->isHorizontal;
    const double across = dimension->across;
    const auto at = [isHorizontal](double along, double acrossAt) {
        return pointAt(along, acrossAt, isHorizontal);
    };

    //! NOTE The thin lines, from the items to a little beyond the measuring line
    QColor thin = accent;
    thin.setAlphaF(0.75);
    painter->setPen(QPen(thin, 1.0));
    const auto drawWitness = [&](double along, const QRectF& box) {
        const double start = acrossStart(box, isHorizontal);
        const double end = acrossEnd(box, isHorizontal);
        const double from = across < start ? start : across > end ? end : across - DIMENSION_OVERSHOOT;
        const double to = across < start ? across - DIMENSION_OVERSHOOT : across + DIMENSION_OVERSHOOT;
        painter->drawLine(at(along, from), at(along, to));
    };
    drawWitness(dimension->from, dimension->fromBox);
    drawWitness(dimension->to, dimension->toBox);

    const double low = std::min(dimension->from, dimension->to);
    const double high = std::max(dimension->from, dimension->to);
    const bool hasRoomForHeads = high - low >= DIMENSION_ROOM_FOR_HEADS;

    painter->setPen(QPen(accent, 1.5));
    painter->setBrush(accent);
    //! NOTE An arrow head whose tip is at a measured place, and which comes from the side `from` (-1: from the left)
    const auto drawHead = [&](double along, double from) {
        const double base = along + from * DIMENSION_HEAD;
        QPainterPath head(at(along, across));
        head.lineTo(at(base, across - DIMENSION_HEAD * 0.5));
        head.lineTo(at(base, across + DIMENSION_HEAD * 0.5));
        head.closeSubpath();
        painter->fillPath(head, accent);
    };
    if (hasRoomForHeads) {
        painter->drawLine(at(low + DIMENSION_HEAD, across), at(high - DIMENSION_HEAD, across));
        drawHead(low, 1.0);
        drawHead(high, -1.0);
    } else {
        //! NOTE A handle sits at the place which moves, instead of the arrow
        const bool isLowMoving = dimension->to < dimension->from;
        if (!handle || !isLowMoving) {
            painter->drawLine(at(low - DIMENSION_OUTER_ARROW, across), at(low - DIMENSION_HEAD, across));
            drawHead(low, -1.0);
        }
        if (!handle || isLowMoving) {
            painter->drawLine(at(high + DIMENSION_HEAD, across), at(high + DIMENSION_OUTER_ARROW, across));
            drawHead(high, 1.0);
        }
    }

    if (dimension->text.isEmpty()) {
        return;
    }

    const QSizeF textSize = dimensionTextSize(dimension->text, font);
    const QRectF text(dimension->textCentre - QPointF(textSize.width(), textSize.height()) / 2.0, textSize);
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(255, 255, 255, 225));
    painter->drawRoundedRect(text, WASH_RADIUS, WASH_RADIUS);
    painter->setPen(accent);
    painter->setFont(font);
    painter->drawText(text, Qt::AlignCenter, dimension->text);
}

//! The dot, with a line which goes on in the direction the value moves the picture, ending in an arrow head
void PreviewOverlay::paintHandle(QPainter* painter) const
{
    if (!handle) {
        return;
    }

    const QPointF at = handle->position;
    const QPointF along = handle->direction;
    const QPointF across(-along.y(), along.x());

    const QPointF tip = at + along * HANDLE_LINE;
    QPen line(accent, handle->isDragging ? 2.0 : 1.5);
    line.setCapStyle(Qt::RoundCap);
    painter->setPen(line);
    painter->drawLine(at, tip);
    painter->drawLine(tip, tip - along * ARROW_HEAD + across * ARROW_HEAD * 0.6);
    painter->drawLine(tip, tip - along * ARROW_HEAD - across * ARROW_HEAD * 0.6);

    if (handle->isHovered || handle->isDragging) {
        QColor halo = accent;
        halo.setAlphaF(handle->isDragging ? 0.30 : 0.20);
        painter->setPen(Qt::NoPen);
        painter->setBrush(halo);
        const double haloRadius = HANDLE_RADIUS + (handle->isDragging ? 4.5 : 3.5);
        painter->drawEllipse(at, haloRadius, haloRadius);
    }

    const double radius = handle->isDragging ? HANDLE_RADIUS + 0.5 : HANDLE_RADIUS;
    painter->setPen(QPen(Qt::white, HANDLE_RING));
    painter->setBrush(accent);
    painter->drawEllipse(at, radius, radius);
}
