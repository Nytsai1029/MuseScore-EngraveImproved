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
 */

#ifndef MU_NOTATION_CONTINUOUSPANEL_H
#define MU_NOTATION_CONTINUOUSPANEL_H

#include <cstdint>
#include <functional>
#include <vector>

#include <QImage>
#include <QRectF>
#include <QString>

#include "modularity/ioc.h"
#include "notation/inotationconfiguration.h"
#include "engraving/iengravingconfiguration.h"
#include "engraving/rendering/iscorerenderer.h"
#include "engraving/dom/key.h"
#include "engraving/types/types.h"

#include "draw/types/color.h"
#include "draw/types/geometry.h"
#include "notation/inotation.h"

namespace mu::engraving {
class Measure;
class Score;
class StaffLines;
}

namespace muse::draw {
class Painter;
}

namespace mu::notation {
class ContinuousPanel : public muse::Injectable
{
    muse::Inject<INotationConfiguration> notationConfiguration = { this };
    muse::Inject<engraving::IEngravingConfiguration> engravingConfiguration = { this };
    muse::Inject<engraving::rendering::IScoreRenderer> scoreRender = { this };

public:
    ContinuousPanel(const muse::modularity::ContextPtr& iocCtx)
        : muse::Injectable(iocCtx) {}

    void setNotation(INotationPtr notation);
    void invalidate();

    struct NotationViewContext {
        qreal xOffset = 0.;
        qreal yOffset = 0.;
        qreal scaling = 0.;
        qreal leftInset = 0.;
        qreal dpr = 0.;
        bool interactiveZoom = false;
        muse::RectF viewportLogicalRect;
        std::function<muse::PointF(const muse::PointF&)> fromLogical;
    };

    struct RenderSurface {
        bool visible = false;
        bool interactiveScaled = false;
        uint64_t imageRevision = 0;
        const QImage* image = nullptr;
        QRectF screenLogicalRect;
    };

    //! Prepares and caches the continuous panel bitmap for SceneGraph Layer 3 or direct painting.
    RenderSurface prepareSurface(const NotationViewContext& ctx);

    void paint(muse::draw::Painter& painter, const NotationViewContext& ctx);

private:
    struct StaffStateKey {
        engraving::staff_idx_t staffIdx = 0;
        engraving::track_idx_t track = 0;
        qreal pageY = 0.0;
        int lines = 0;
        double lineDistance = 0.0;
        double mag = 1.0;
        double spatium = 0.0;
        int barLineSpan = 0;
        int barLineFrom = 0;
        int barLineTo = 0;
        engraving::ClefType clef = engraving::ClefType::INVALID;
        engraving::KeySigEvent keySig;
        bool hasLocalTimeSig = false;
        engraving::Fraction timeSigSig;
        engraving::TimeSigType timeSigType = engraving::TimeSigType::NORMAL;
        muse::String timeSigNumStr;
        muse::String timeSigDenStr;
        bool isFirstPartStaff = false;
        QString staffName;

        bool operator==(const StaffStateKey& other) const
        {
            return staffIdx == other.staffIdx
                   && track == other.track
                   && muse::RealIsEqual(pageY, other.pageY)
                   && lines == other.lines
                   && muse::RealIsEqual(lineDistance, other.lineDistance)
                   && muse::RealIsEqual(mag, other.mag)
                   && muse::RealIsEqual(spatium, other.spatium)
                   && barLineSpan == other.barLineSpan
                   && barLineFrom == other.barLineFrom
                   && barLineTo == other.barLineTo
                   && clef == other.clef
                   && keySig == other.keySig
                   && hasLocalTimeSig == other.hasLocalTimeSig
                   && timeSigSig == other.timeSigSig
                   && timeSigType == other.timeSigType
                   && timeSigNumStr == other.timeSigNumStr
                   && timeSigDenStr == other.timeSigDenStr
                   && isFirstPartStaff == other.isFirstPartStaff
                   && staffName == other.staffName;
        }
    };

    struct PanelLayoutKey {
        const engraving::Score* scorePtr = nullptr;
        uint64_t epoch = 0;
        double spatium = 0.0;
        double clefLeftMargin = 0.0;
        double keysigLeftMargin = 0.0;
        double timesigLeftMargin = 0.0;
        qreal panelY = 0.0;
        qreal panelHeight = 0.0;
        engraving::Fraction measureTimeSig;
        std::vector<StaffStateKey> staves;

        bool operator==(const PanelLayoutKey& other) const
        {
            return scorePtr == other.scorePtr
                   && epoch == other.epoch
                   && muse::RealIsEqual(spatium, other.spatium)
                   && muse::RealIsEqual(clefLeftMargin, other.clefLeftMargin)
                   && muse::RealIsEqual(keysigLeftMargin, other.keysigLeftMargin)
                   && muse::RealIsEqual(timesigLeftMargin, other.timesigLeftMargin)
                   && muse::RealIsEqual(panelY, other.panelY)
                   && muse::RealIsEqual(panelHeight, other.panelHeight)
                   && measureTimeSig == other.measureTimeSig
                   && staves == other.staves;
        }
    };

    qreal styleMM(const mu::engraving::Sid styleId) const;
    const mu::engraving::Score* score() const;
    void resetCache();
    void rebuildStavesImage(const mu::engraving::Score* score, const mu::engraving::Measure* currentMeasure,
                            const std::vector<const mu::engraving::StaffLines*>& visibleStaffLines,
                            const PanelLayoutKey& layoutKey, qreal pixelScale, qreal bandTop, qreal bandHeight,
                            const muse::draw::Color& inkColor);
    void rebuildComposedImage(const mu::engraving::Score* score, int measureNo, qreal pixelScale,
                              qreal bandTop, const NotationViewContext& ctx, const muse::draw::Color& inkColor,
                              bool useSolidBg, const muse::draw::Color& bgColor, const QPixmap& wallpaper);

    INotationPtr m_notation;
    qreal m_width = 0;
    muse::RectF m_rect;

    uint64_t m_epoch = 1;
    uint64_t m_imageRevision = 0;

    // Tier-1 layout & measure fast-path state
    bool m_stavesCacheValid = false;
    PanelLayoutKey m_cachedLayoutKey;
    const engraving::Measure* m_lastMeasure = nullptr;
    bool m_lastShowInvisible = false;
    qreal m_cachedBgWidth = 0.0;
    qreal m_cachedWidthClef = 0.0;
    qreal m_cachedBandTop = 0.0;
    qreal m_cachedBandHeight = 0.0;
    uint32_t m_cachedPixelScaleKey = 0;
    muse::draw::Color m_cachedInkColor;

    // Tier-2 raster cache
    QImage m_stavesImage;
    QImage m_composedImage;
    bool m_composedCacheValid = false;
    int m_cachedMeasureNo = -1;
    bool m_cachedUseSolidBg = true;
    muse::draw::Color m_cachedBgColor;
    qint64 m_cachedWallpaperKey = 0;
    qreal m_cachedWallpaperOffsetX = 0.0;
    qreal m_cachedWallpaperOffsetY = 0.0;
    QRect m_lastMeasureTextPhysRect;
};
}

#endif // MU_NOTATION_CONTINUOUSPANEL_H
