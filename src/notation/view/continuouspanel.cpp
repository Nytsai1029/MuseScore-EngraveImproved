/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited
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
 *
 */

#include "continuouspanel.h"

#include <algorithm>
#include <cmath>
#include <memory>

#include <QPainter>
#include <QTransform>

#include "engraving/rendering/score/tlayout.h"

#include "engraving/dom/barline.h"
#include "engraving/dom/factory.h"
#include "engraving/dom/instrument.h"
#include "engraving/dom/keysig.h"
#include "engraving/dom/measure.h"
#include "engraving/dom/page.h"
#include "engraving/dom/part.h"
#include "engraving/dom/rest.h"
#include "engraving/dom/score.h"
#include "engraving/dom/segment.h"
#include "engraving/dom/staff.h"
#include "engraving/dom/stafflines.h"
#include "engraving/dom/system.h"
#include "engraving/dom/text.h"
#include "engraving/dom/timesig.h"

#include "draw/painter.h"

#include "log.h"

using namespace muse;
using namespace muse::draw;
using namespace mu::notation;
using namespace mu::engraving::rendering::score;

static constexpr bool ACCESSIBILITY_DISABLED = false;
static constexpr qreal PANEL_RIGHT_PADDING = 5.0;
static constexpr int MAX_FULL_SYSTEM_PHYS_HEIGHT = 4096;
static constexpr qreal VERTICAL_BAND_PAD_LOGICAL = 512.0;

namespace {
QString resolveStaffName(const mu::engraving::Staff* staff, const mu::engraving::Fraction& tick)
{
    const auto* instrument = staff->part()->instrument(tick);
    if (!instrument) {
        return QStringLiteral(" ");
    }

    const std::list<mu::engraving::StaffName>& staffNamesLong = instrument->longNames();
    QString staffName = staffNamesLong.empty() ? QStringLiteral(" ") : staffNamesLong.front().name().toQString();
    if (staffName.isEmpty()) {
        const std::list<mu::engraving::StaffName>& staffNamesShort = instrument->shortNames();
        staffName = staffNamesShort.empty() ? QString() : staffNamesShort.front().name().toQString();
    }
    return staffName;
}

mu::engraving::Measure* findMeasureAtX(const mu::engraving::System* system, qreal xProbePage)
{
    const auto& measures = system->measures();
    if (measures.empty()) {
        return nullptr;
    }

    const qreal systemPageX = system->pagePos().x();
    const qreal xRel = xProbePage - systemPageX;

    // Measures in Continuous View (single system) are ordered monotonically by x().
    auto it = std::lower_bound(measures.begin(), measures.end(), xRel,
                               [](const mu::engraving::MeasureBase* mb, qreal x) {
                                   return mb->x() + mb->width() < x;
                               });

    while (it != measures.end()) {
        mu::engraving::MeasureBase* mb = *it;
        if (mb->x() > xRel + 1.0) {
            break;
        }
        if (mb->isMeasure()) {
            return mu::engraving::toMeasure(mb);
        }
        ++it;
    }

    return nullptr;
}
}

void ContinuousPanel::setNotation(INotationPtr notation)
{
    m_notation = notation;
    m_width = 0;
    invalidate();
}

void ContinuousPanel::invalidate()
{
    ++m_epoch;
    resetCache();
}

void ContinuousPanel::resetCache()
{
    m_stavesCacheValid = false;
    m_composedCacheValid = false;
    m_lastMeasure = nullptr;
    m_cachedMeasureNo = -1;
    m_stavesImage = QImage();
    m_composedImage = QImage();
    m_lastMeasureTextPhysRect = QRect();
}

void ContinuousPanel::rebuildStavesImage(const mu::engraving::Score* score,
                                         const mu::engraving::Measure* currentMeasure,
                                         const std::vector<const mu::engraving::StaffLines*>& visibleStaffLines,
                                         const PanelLayoutKey& layoutKey,
                                         qreal pixelScale,
                                         qreal bandTop,
                                         qreal bandHeight,
                                         const Color& inkColor)
{
    TRACEFUNC;

    const mu::engraving::Fraction tickFrac = currentMeasure->tick();
    const mu::engraving::Fraction currentTimeSigFraction = currentMeasure->timesig();
    mu::engraving::Segment* parentSeg = score->tick2segmentMM(tickFrac);
    if (!parentSeg) {
        parentSeg = score->tick2segment(tickFrac);
    }
    if (!parentSeg) {
        m_stavesImage = QImage();
        m_stavesCacheValid = false;
        return;
    }

    struct LaidOutStaff {
        const mu::engraving::StaffLines* sourceStaffLines = nullptr;
        mu::engraving::Staff* staff = nullptr;
        std::unique_ptr<mu::engraving::Text> name;
        std::unique_ptr<mu::engraving::Clef> clef;
        std::unique_ptr<mu::engraving::KeySig> keySig;
        std::unique_ptr<mu::engraving::TimeSig> timeSig;
        bool hasLocalTimeSig = false;
    };

    std::vector<LaidOutStaff> laidOut;
    laidOut.reserve(visibleStaffLines.size());

    qreal lineWidthName = 0.0;
    qreal widthClef = 0.0;
    qreal widthKeySig = 0.0;
    qreal widthTimeSig = 0.0;

    // Single pass computes element layouts once and keeps them alive through drawing.
    for (size_t idx = 0; idx < visibleStaffLines.size(); ++idx) {
        const mu::engraving::StaffLines* sl = visibleStaffLines[idx];
        const StaffStateKey& sKey = layoutKey.staves[idx];
        mu::engraving::Staff* currentStaff = score->staff(sl->staffIdx());

        LaidOutStaff item;
        item.sourceStaffLines = sl;
        item.staff = currentStaff;

        item.name.reset(engraving::Factory::createText(parentSeg, mu::engraving::TextStyleType::DEFAULT,
                                                       ACCESSIBILITY_DISABLED));
        item.name->setParent(parentSeg);
        item.name->setXmlText(sKey.staffName);
        item.name->setTrack(sl->track());
        item.name->setColor(inkColor);
        item.name->setFamily(u"FreeSans");
        item.name->setSizeIsSpatiumDependent(true);
        scoreRender()->layoutItem(item.name.get());
        item.name->setPlainText(item.name->plainText());
        scoreRender()->layoutItem(item.name.get());
        if ((item.name->width() > lineWidthName) && (item.name->xmlText() != u"")) {
            lineWidthName = item.name->width();
        }

        item.clef.reset(engraving::Factory::createClef(parentSeg, ACCESSIBILITY_DISABLED));
        item.clef->setParent(parentSeg);
        item.clef->setClefType(sKey.clef);
        item.clef->setTrack(sl->track());
        item.clef->setColor(inkColor);
        scoreRender()->layoutItem(item.clef.get());
        if (item.clef->width() > widthClef) {
            widthClef = item.clef->width();
        }

        item.keySig.reset(engraving::Factory::createKeySig(parentSeg, ACCESSIBILITY_DISABLED));
        item.keySig->setParent(parentSeg);
        item.keySig->setKeySigEvent(sKey.keySig);
        item.keySig->setTrack(sl->track());
        item.keySig->setColor(inkColor);
        item.keySig->setHideNaturals(true);
        scoreRender()->layoutItem(item.keySig.get());
        if (item.keySig->width() > widthKeySig) {
            widthKeySig = item.keySig->width();
        }

        item.timeSig.reset(engraving::Factory::createTimeSig(parentSeg, ACCESSIBILITY_DISABLED));
        item.timeSig->setParent(parentSeg);
        mu::engraving::TimeSig* currentTimeSig = currentStaff->timeSig(tickFrac);
        item.hasLocalTimeSig = (currentTimeSig != nullptr);
        if (currentTimeSig) {
            item.timeSig->setFrom(currentTimeSig);
        } else {
            item.timeSig->setSig(mu::engraving::Fraction(currentTimeSigFraction.numerator(),
                                                         currentTimeSigFraction.denominator()),
                                 mu::engraving::TimeSigType::NORMAL);
        }
        item.timeSig->setTrack(sl->track());
        item.timeSig->setColor(inkColor);
        scoreRender()->layoutItem(item.timeSig.get());
        if (item.timeSig->width() > widthTimeSig) {
            widthTimeSig = item.timeSig->width();
        }

        laidOut.push_back(std::move(item));
    }

    const qreal leftMarginTotal = layoutKey.clefLeftMargin + layoutKey.keysigLeftMargin + layoutKey.timesigLeftMargin;
    const qreal bgWidth = widthClef + widthKeySig + widthTimeSig + leftMarginTotal + PANEL_RIGHT_PADDING;
    const qreal totalNameWidth = lineWidthName + layoutKey.spatium + layoutKey.clefLeftMargin + widthClef;
    m_width = std::max(bgWidth, totalNameWidth);
    m_cachedBgWidth = bgWidth;
    m_cachedWidthClef = widthClef;
    m_rect = RectF(0.0, layoutKey.panelY, m_width, layoutKey.panelHeight);

    const int imgW = std::max(1, static_cast<int>(std::ceil(std::max(bgWidth, m_width) * pixelScale)) + 4);
    const int imgH = std::max(1, static_cast<int>(std::ceil(bandHeight * pixelScale)) + 2);

    m_stavesImage = QImage(imgW, imgH, QImage::Format_ARGB32_Premultiplied);
    m_stavesImage.setDevicePixelRatio(1.0);
    m_stavesImage.fill(Qt::transparent);

    QPainter qp(&m_stavesImage);
    qp.setRenderHint(QPainter::Antialiasing, true);
    qp.setRenderHint(QPainter::TextAntialiasing, true);
    // Keep worldTransform().m11() == scaling * dpr to match AbstractNotationPaintView::paint() bit-for-bit.
    qp.setWorldTransform(QTransform(pixelScale, 0.0, 0.0, pixelScale, 0.0, -bandTop * pixelScale));

    muse::draw::Painter painter(&qp, "ContinuousPanelCache");

    const qreal bandBottom = bandTop + bandHeight;
    const qreal staffPad = layoutKey.spatium * 6.0;

    for (const LaidOutStaff& item : laidOut) {
        const mu::engraving::StaffLines* sl = item.sourceStaffLines;
        const qreal staffY = sl->pagePos().y();
        if (staffY + staffPad < bandTop || staffY - staffPad > bandBottom) {
            continue;
        }

        painter.save();
        painter.translate(PointF(0.0, staffY));

        // Draw staff lines
        mu::engraving::StaffLines newStaffLines(*sl);
        newStaffLines.setParent(parentSeg->measure());
        newStaffLines.setTrack(sl->track());
        {
            LayoutContext cntx(newStaffLines.score());
            TLayout::layoutForWidth(&newStaffLines, bgWidth, cntx);
        }
        newStaffLines.setColor(inkColor);
        scoreRender()->drawItem(&newStaffLines, &painter);

        // Draw barline
        std::unique_ptr<mu::engraving::BarLine> barLine(
            engraving::Factory::createBarLine(parentSeg, ACCESSIBILITY_DISABLED));
        barLine->setParent(parentSeg);
        barLine->setBarLineType(mu::engraving::BarLineType::NORMAL);
        barLine->setTrack(sl->track());
        barLine->setSpanStaff(item.staff->barLineSpan());
        barLine->setSpanFrom(item.staff->barLineFrom());
        barLine->setSpanTo(item.staff->barLineTo());
        scoreRender()->layoutItem(barLine.get());
        barLine->setColor(inkColor);
        barLine->renderer()->drawItem(barLine.get(), &painter);

        // Draw staff name
        if (item.staff->part()->staff(0) == item.staff) {
            const PointF namePos(layoutKey.clefLeftMargin + widthClef, -layoutKey.spatium * 2.0);
            painter.translate(namePos);
            item.name->renderer()->drawItem(item.name.get(), &painter);
            painter.translate(-namePos);
        }

        qreal posX = layoutKey.clefLeftMargin;
        const PointF clefPos(posX, item.clef->pos().y());
        painter.translate(clefPos);
        scoreRender()->drawItem(item.clef.get(), &painter);
        painter.translate(-clefPos);
        posX += widthClef;

        posX += layoutKey.keysigLeftMargin;
        const PointF ksPos(posX, 0.0);
        painter.translate(ksPos);
        scoreRender()->drawItem(item.keySig.get(), &painter);
        painter.translate(-ksPos);
        posX += widthKeySig;

        if (item.hasLocalTimeSig) {
            posX += layoutKey.timesigLeftMargin;
            const PointF tsPos(posX, 0.0);
            painter.translate(tsPos);
            scoreRender()->drawItem(item.timeSig.get(), &painter);
            painter.translate(-tsPos);
        }

        painter.restore();
    }

    m_cachedLayoutKey = layoutKey;
    m_cachedBandTop = bandTop;
    m_cachedBandHeight = bandHeight;
    m_cachedPixelScaleKey = static_cast<uint32_t>(std::lround(pixelScale * 10000.0));
    m_cachedInkColor = inkColor;
    m_stavesCacheValid = true;
    m_composedCacheValid = false;
}

void ContinuousPanel::rebuildComposedImage(const mu::engraving::Score* score,
                                           int measureNo,
                                           qreal pixelScale,
                                           qreal bandTop,
                                           const NotationViewContext& ctx,
                                           const Color& inkColor,
                                           bool useSolidBg,
                                           const Color& bgColor,
                                           const QPixmap& wallpaper)
{
    const qreal bgPhysW = m_cachedBgWidth * pixelScale;
    const bool measureNoOnly = m_composedCacheValid
                               && useSolidBg
                               && m_cachedUseSolidBg
                               && m_cachedBgColor == bgColor
                               && m_composedImage.size() == m_stavesImage.size();

    const qreal measureTextTopLogical = m_cachedLayoutKey.panelY;
    const qreal measureTextBottomLogical = measureTextTopLogical + m_cachedLayoutKey.spatium * 4.0;
    const bool measureHeaderInBand = (measureTextBottomLogical >= bandTop)
                                     && (measureTextTopLogical <= bandTop + m_cachedBandHeight);

    if (measureNoOnly && !measureHeaderInBand) {
        m_cachedMeasureNo = measureNo;
        return;
    }

    auto paintMeasureNumber = [&](QPainter& qp) {
        if (!measureHeaderInBand) {
            m_lastMeasureTextPhysRect = QRect();
            return;
        }

        QString text = QString("#%1").arg(measureNo + 1);
        std::unique_ptr<mu::engraving::Text> newElement(engraving::Factory::createText(
            score->dummy(), mu::engraving::TextStyleType::DEFAULT, ACCESSIBILITY_DISABLED));
        newElement->setFlag(mu::engraving::ElementFlag::MOVABLE, false);
        newElement->setXmlText(text);
        newElement->setFamily(u"FreeSans");
        newElement->setSizeIsSpatiumDependent(true);
        newElement->setColor(inkColor);
        newElement->renderer()->layoutText1(newElement.get());

        const PointF pos(m_cachedLayoutKey.clefLeftMargin + m_cachedWidthClef,
                         m_cachedLayoutKey.panelY + newElement->height());

        const RectF bbox = newElement->ldata()->bbox().translated(pos);
        const int rx = std::max(0, static_cast<int>(std::floor(bbox.left() * pixelScale)) - 2);
        const int ry = std::max(0, static_cast<int>(std::floor((bbox.top() - bandTop) * pixelScale)) - 2);
        const int rr = std::min(m_composedImage.width(), static_cast<int>(std::ceil(bbox.right() * pixelScale)) + 2);
        const int rb = std::min(m_composedImage.height(), static_cast<int>(std::ceil((bbox.bottom() - bandTop) * pixelScale)) + 2);
        m_lastMeasureTextPhysRect = QRect(rx, ry, std::max(0, rr - rx), std::max(0, rb - ry));

        qp.save();
        qp.setWorldTransform(QTransform(pixelScale, 0.0, 0.0, pixelScale, 0.0, -bandTop * pixelScale));
        muse::draw::Painter mup(&qp, "ContinuousPanelMeasureNo");
        mup.translate(pos);
        newElement->renderer()->drawItem(newElement.get(), &mup);
        qp.restore();
    };

    if (measureNoOnly && m_lastMeasureTextPhysRect.isValid() && !m_lastMeasureTextPhysRect.isEmpty()) {
        // Fast path: repaint ONLY the tiny #N measure header region without touching any staves!
        QPainter qp(&m_composedImage);
        qp.setRenderHint(QPainter::Antialiasing, true);
        qp.setRenderHint(QPainter::TextAntialiasing, true);

        const QRect clearRect = m_lastMeasureTextPhysRect;
        qp.setCompositionMode(QPainter::CompositionMode_Source);
        qp.fillRect(clearRect, Qt::transparent);
        const QRect bgClear = clearRect.intersected(QRect(0, 0, static_cast<int>(std::ceil(bgPhysW)), m_composedImage.height()));
        if (!bgClear.isEmpty()) {
            qp.fillRect(bgClear, bgColor.toQColor());
        }
        qp.setCompositionMode(QPainter::CompositionMode_SourceOver);
        qp.drawImage(clearRect.topLeft(), m_stavesImage, clearRect);

        paintMeasureNumber(qp);

        m_cachedMeasureNo = measureNo;
        ++m_imageRevision;
        return;
    }

    if (m_composedImage.size() != m_stavesImage.size()) {
        m_composedImage = QImage(m_stavesImage.size(), QImage::Format_ARGB32_Premultiplied);
        m_composedImage.setDevicePixelRatio(1.0);
    }
    m_composedImage.fill(Qt::transparent);

    QPainter qp(&m_composedImage);
    qp.setRenderHint(QPainter::Antialiasing, true);
    qp.setRenderHint(QPainter::TextAntialiasing, true);

    // Paint background rectangle matching original bg width exactly
    {
        qp.save();
        qp.setWorldTransform(QTransform(pixelScale, 0.0, 0.0, pixelScale, 0.0, -bandTop * pixelScale));
        muse::draw::Painter mup(&qp, "ContinuousPanelBg");
        const RectF bg(0.0, m_cachedLayoutKey.panelY, m_cachedBgWidth, m_cachedLayoutKey.panelHeight);
        if (useSolidBg) {
            mup.fillRect(bg, bgColor);
        } else {
            mup.drawTiledPixmap(bg, wallpaper,
                                bg.topLeft() - PointF(std::lrint(ctx.xOffset - ctx.leftInset), std::lrint(ctx.yOffset)));
        }
        qp.restore();
    }

    // Blit cached staves layer 1:1 in physical pixels
    qp.drawImage(0, 0, m_stavesImage);

    // Paint measure number header
    paintMeasureNumber(qp);

    m_composedCacheValid = true;
    m_cachedMeasureNo = measureNo;
    m_cachedUseSolidBg = useSolidBg;
    m_cachedBgColor = bgColor;
    m_cachedWallpaperKey = useSolidBg ? 0 : wallpaper.cacheKey();
    m_cachedWallpaperOffsetX = useSolidBg ? 0.0 : std::lrint(ctx.xOffset - ctx.leftInset);
    m_cachedWallpaperOffsetY = useSolidBg ? 0.0 : std::lrint(ctx.yOffset);
    ++m_imageRevision;
}

ContinuousPanel::RenderSurface ContinuousPanel::prepareSurface(const NotationViewContext& ctx)
{
    RenderSurface surface;

    const mu::engraving::Score* score = this->score();
    if (!score || muse::RealIsNull(ctx.scaling) || !ctx.fromLogical) {
        return surface;
    }

    const qreal dpr = ctx.dpr > 0.0 ? ctx.dpr : 1.0;
    const qreal pixelScale = ctx.scaling * dpr;
    if (pixelScale <= 0.0) {
        return surface;
    }

    mu::engraving::Measure* firstMeasure = score->firstMeasure();
    if (!firstMeasure) {
        return surface;
    }
    if (firstMeasure->mmRest()) {
        firstMeasure = firstMeasure->mmRest();
    }

    mu::engraving::System* system = firstMeasure->system();
    if (!system || !system->page()) {
        return surface;
    }

    mu::engraving::Segment* firstSeg = firstMeasure->first();
    if (m_width <= 0 && firstSeg) {
        m_width = firstSeg->x();
    }

    const double spatium = score->style().spatium();
    const qreal offsetPanel = (ctx.leftInset - ctx.xOffset) / ctx.scaling;

    // Panel vertical span for whole system
    qreal panelY = system->staffYpage(0) + system->page()->pos().y();
    double y2 = 0.0;
    const size_t staffCount = score->nstaves();
    for (mu::engraving::staff_idx_t i = 0; i < staffCount; ++i) {
        mu::engraving::SysStaff* ss = system->staff(i);
        if (!ss->show() || !score->staff(i)->show()) {
            continue;
        }
        y2 = ss->y() + ss->bbox().height();
    }
    const qreal panelHeight = y2 + 12.0 * spatium;
    panelY -= 6.0 * spatium;

    mu::engraving::Measure* currentMeasure = findMeasureAtX(system, offsetPanel + m_width);
    if (!currentMeasure) {
        return surface;
    }

    // Don't show panel if staff names of measure 1 are visible
    const qreal canvasPosX = ctx.fromLogical(currentMeasure->canvasPos()).x();
    if (currentMeasure == score->firstMeasure() && canvasPosX > ctx.leftInset) {
        return surface;
    }

    // Fast GPU-scaled reuse during continuous pinch/wheel zoom: avoids rebuilding 270 DOM staves
    // and re-uploading the panel bitmap on every zoom tick; snaps razor-sharp once zoom settles.
    if (ctx.interactiveZoom
        && m_composedCacheValid
        && !m_composedImage.isNull()
        && m_cachedPixelScaleKey > 0
        && m_cachedLayoutKey.scorePtr == score
        && m_cachedLayoutKey.epoch == m_epoch) {
        const qreal cachedPixelScale = static_cast<qreal>(m_cachedPixelScaleKey) / 10000.0;
        const qreal ratio = cachedPixelScale > 0.0 ? (pixelScale / cachedPixelScale) : 0.0;
        if (ratio >= 0.45 && ratio <= 2.25) {
            surface.visible = true;
            surface.interactiveScaled = true;
            surface.imageRevision = m_imageRevision;
            surface.image = &m_composedImage;
            surface.screenLogicalRect = QRectF(ctx.leftInset,
                                               m_cachedBandTop * ctx.scaling + ctx.yOffset,
                                               (static_cast<qreal>(m_composedImage.width()) / dpr) * ratio,
                                               (static_cast<qreal>(m_composedImage.height()) / dpr) * ratio);
            return surface;
        }
    }

    const bool showInvisible = score->isShowInvisible();

    // Compute vertical band to rasterize (whole system if <= 4096 phys px, else padded viewport band)
    qreal bandTop = panelY;
    qreal bandHeight = panelHeight;
    if (panelHeight * pixelScale > MAX_FULL_SYSTEM_PHYS_HEIGHT && ctx.viewportLogicalRect.isValid()) {
        const qreal visTop = std::max(panelY, ctx.viewportLogicalRect.top() - VERTICAL_BAND_PAD_LOGICAL);
        const qreal visBottom = std::min(panelY + panelHeight, ctx.viewportLogicalRect.bottom() + VERTICAL_BAND_PAD_LOGICAL);
        if (visBottom <= visTop) {
            return surface;
        }
        // Keep existing band if viewport is still strictly inside it to avoid churn during small vertical scrolls
        if (m_stavesCacheValid
            && ctx.viewportLogicalRect.top() >= m_cachedBandTop
            && ctx.viewportLogicalRect.bottom() <= m_cachedBandTop + m_cachedBandHeight) {
            bandTop = m_cachedBandTop;
            bandHeight = m_cachedBandHeight;
        } else {
            bandTop = visTop;
            bandHeight = std::min(visBottom - visTop, MAX_FULL_SYSTEM_PHYS_HEIGHT / pixelScale);
        }
    }

    const Color inkColor = engravingConfiguration()->invisibleColor();
    const uint32_t scaleKey = static_cast<uint32_t>(std::lround(pixelScale * 10000.0));
    const bool bandMatches = m_stavesCacheValid
                             && muse::RealIsEqual(bandTop, m_cachedBandTop)
                             && muse::RealIsEqual(bandHeight, m_cachedBandHeight)
                             && scaleKey == m_cachedPixelScaleKey
                             && inkColor == m_cachedInkColor;

    // Fast path: identical measure, epoch, scale, band, and ink color — zero staff/DOM queries!
    const bool exactSameMeasure = bandMatches
                                  && m_cachedLayoutKey.scorePtr == score
                                  && m_cachedLayoutKey.epoch == m_epoch
                                  && m_lastMeasure == currentMeasure
                                  && m_lastShowInvisible == showInvisible;

    if (!exactSameMeasure) {
        std::vector<const mu::engraving::StaffLines*> visibleStaffLines;
        visibleStaffLines.reserve(staffCount);

        const mu::engraving::Fraction tickFrac = currentMeasure->tick();
        PanelLayoutKey key;
        key.scorePtr = score;
        key.epoch = m_epoch;
        key.spatium = spatium;
        key.clefLeftMargin = styleMM(mu::engraving::Sid::clefLeftMargin);
        key.keysigLeftMargin = styleMM(mu::engraving::Sid::keysigLeftMargin);
        key.timesigLeftMargin = styleMM(mu::engraving::Sid::timesigLeftMargin);
        key.panelY = panelY;
        key.panelHeight = panelHeight;
        key.measureTimeSig = currentMeasure->timesig();
        key.staves.reserve(staffCount);

        for (mu::engraving::staff_idx_t i = 0; i < staffCount; ++i) {
            mu::engraving::SysStaff* ss = system->staff(i);
            mu::engraving::Staff* staff = score->staff(i);
            if (!ss->show() || !staff->show() || !currentMeasure->visible(i)) {
                continue;
            }
            const mu::engraving::StaffLines* sl = currentMeasure->staffLines(i);
            if (!sl || (!sl->visible() && !showInvisible)) {
                continue;
            }

            visibleStaffLines.push_back(sl);

            StaffStateKey sKey;
            sKey.staffIdx = i;
            sKey.track = sl->track();
            sKey.pageY = sl->pagePos().y();
            sKey.lines = static_cast<int>(sl->lines().size());
            sKey.lineDistance = staff->lineDistance(tickFrac);
            sKey.mag = sl->mag();
            sKey.spatium = sl->spatium();
            sKey.barLineSpan = staff->barLineSpan();
            sKey.barLineFrom = staff->barLineFrom();
            sKey.barLineTo = staff->barLineTo();
            sKey.clef = staff->clef(tickFrac);
            sKey.keySig = staff->keySigEvent(tickFrac);
            if (mu::engraving::TimeSig* ts = staff->timeSig(tickFrac)) {
                sKey.hasLocalTimeSig = true;
                sKey.timeSigSig = ts->sig();
                sKey.timeSigType = ts->timeSigType();
                sKey.timeSigNumStr = ts->numeratorString();
                sKey.timeSigDenStr = ts->denominatorString();
            }
            sKey.isFirstPartStaff = (staff->part()->staff(0) == staff);
            sKey.staffName = resolveStaffName(staff, tickFrac);
            key.staves.push_back(std::move(sKey));
        }

        if (visibleStaffLines.empty()) {
            return surface;
        }

        if (!bandMatches || !(key == m_cachedLayoutKey)) {
            rebuildStavesImage(score, currentMeasure, visibleStaffLines, key, pixelScale, bandTop, bandHeight, inkColor);
            if (!m_stavesCacheValid) {
                return surface;
            }
        }

        m_lastMeasure = currentMeasure;
        m_lastShowInvisible = showInvisible;
    }

    const QPixmap& wallpaper = notationConfiguration()->foregroundWallpaper();
    const bool useSolidBg = notationConfiguration()->foregroundUseColor() || wallpaper.isNull();
    const Color bgColor = notationConfiguration()->foregroundColor();
    const int measureNo = currentMeasure->no();
    const qreal wpOffX = useSolidBg ? 0.0 : std::lrint(ctx.xOffset - ctx.leftInset);
    const qreal wpOffY = useSolidBg ? 0.0 : std::lrint(ctx.yOffset);

    const bool composedValid = m_composedCacheValid
                               && m_cachedMeasureNo == measureNo
                               && m_cachedUseSolidBg == useSolidBg
                               && (useSolidBg
                                   ? (m_cachedBgColor == bgColor)
                                   : (m_cachedWallpaperKey == wallpaper.cacheKey()
                                      && muse::RealIsEqual(m_cachedWallpaperOffsetX, wpOffX)
                                      && muse::RealIsEqual(m_cachedWallpaperOffsetY, wpOffY)));

    if (!composedValid) {
        rebuildComposedImage(score, measureNo, pixelScale, m_cachedBandTop, ctx, inkColor, useSolidBg, bgColor, wallpaper);
    }

    const qreal screenLeftPhys = std::round(ctx.leftInset * dpr);
    const qreal screenTopPhys = std::round((m_cachedBandTop * ctx.scaling + ctx.yOffset) * dpr);

    surface.visible = true;
    surface.imageRevision = m_imageRevision;
    surface.image = &m_composedImage;
    surface.screenLogicalRect = QRectF(screenLeftPhys / dpr,
                                       screenTopPhys / dpr,
                                       static_cast<qreal>(m_composedImage.width()) / dpr,
                                       static_cast<qreal>(m_composedImage.height()) / dpr);
    return surface;
}

void ContinuousPanel::paint(Painter& painter, const NotationViewContext& ctx)
{
    TRACEFUNC;

    NotationViewContext resolvedCtx = ctx;
    if (resolvedCtx.dpr <= 0.0 && !muse::RealIsNull(ctx.scaling)) {
        const qreal worldScale = painter.worldTransform().m11();
        resolvedCtx.dpr = worldScale > 0.0 ? (worldScale / ctx.scaling) : 1.0;
    }

    const RenderSurface surface = prepareSurface(resolvedCtx);
    if (!surface.visible || !surface.image || surface.image->isNull()) {
        return;
    }

    const qreal dpr = resolvedCtx.dpr > 0.0 ? resolvedCtx.dpr : 1.0;
    const qreal invScale = 1.0 / (resolvedCtx.scaling * dpr);
    const qreal offsetPanel = (resolvedCtx.leftInset - resolvedCtx.xOffset) / resolvedCtx.scaling;

    painter.save();
    painter.translate(PointF(offsetPanel, m_cachedBandTop));
    painter.scale(invScale, invScale);
    painter.drawPixmap(PointF(0.0, 0.0), QPixmap::fromImage(*surface.image));
    painter.restore();
}

qreal ContinuousPanel::styleMM(const mu::engraving::Sid styleId) const
{
    return score()->style().styleMM(styleId).val();
}

const mu::engraving::Score* ContinuousPanel::score() const
{
    return m_notation->elements()->msScore();
}
