/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited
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

#include <cstdint>
#include <functional>
#include <vector>

#include <QColor>
#include <QPixmap>
#include <QRectF>

#include "draw/types/geometry.h"
#include "continuouspanel.h"

class QQuickWindow;
class QSGNode;

namespace muse::draw {
class Painter;
}

namespace mu::notation {
class ScoreTileCache
{
public:
    enum class BackgroundMode {
        Solid,
        Gradient,
        Wallpaper
    };

    struct SyncParams {
        bool isInited = false;
        qreal viewWidth = 0.0;
        qreal viewHeight = 0.0;
        qreal dpr = 1.0;
        qreal scaling = 1.0;
        qreal tx = 0.0;
        qreal ty = 0.0;
        bool mipmapEnabled = false;
        bool interactiveZoom = false;

        BackgroundMode bgMode = BackgroundMode::Solid;
        QColor bgColorTop;
        QColor bgColorBottom;
        QPixmap bgWallpaper;

        std::vector<muse::RectF> pageRects;
        std::function<void(muse::draw::Painter*, const muse::RectF&)> paintScoreTile;

        bool hasActiveOverlay = false;
        bool isTextEditing = false;
        muse::RectF overlayLogicalRect; // empty => full viewport
        std::function<void(muse::draw::Painter*, const muse::RectF&)> paintOverlay;

        ContinuousPanel::RenderSurface continuousPanel;
    };

    ScoreTileCache() = default;

    void invalidateAll();
    void invalidateRect(const muse::RectF& logicalRect);
    void bumpStyleEpoch();

    QSGNode* sync(QSGNode* oldNode, QQuickWindow* window, const SyncParams& params);

    bool hadVisualChange() const { return m_hadVisualChange; }
    bool needsMoreFrames() const { return m_needsMoreFrames; }
    bool isFullInvalidationPending() const { return m_invalidateAll; }
    size_t pendingDirtyRectCount() const { return m_dirtyRects.size(); }
    void resetPendingInvalidations() { m_invalidateAll = false; m_dirtyRects.clear(); }

private:
    static constexpr int TILE_LOGICAL_SIZE = 512;
    static constexpr size_t MAX_CACHED_TILES = 48;

    uint64_t m_styleEpoch = 1;
    bool m_invalidateAll = true;
    std::vector<muse::RectF> m_dirtyRects;
    bool m_hadVisualChange = true;
    bool m_needsMoreFrames = false;
};
}
