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
#include "scoretilecache.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <unordered_map>

#include <QElapsedTimer>
#include <QImage>
#include <QMatrix4x4>
#include <QPainter>
#include <QQuickWindow>
#include <QSGClipNode>
#include <QSGGeometryNode>
#include <QSGImageNode>
#include <QSGSimpleRectNode>
#include <QSGTexture>
#include <QSGTransformNode>
#include <QSGVertexColorMaterial>
#include <QTransform>

#include "draw/painter.h"

#include "log.h"

using namespace muse;
using namespace mu::notation;

namespace {
constexpr double PAGE_BOUNDS_PAD_LOGICAL = 64.0;
constexpr double PREFETCH_MAX_TILE_MS = 4.0;
constexpr double INTERACTIVE_ZOOM_MIN_RATIO = 0.45;
constexpr double INTERACTIVE_ZOOM_MAX_RATIO = 2.25;
constexpr double INTERACTIVE_ZOOM_FILL_BUDGET_MS = 4.0;
constexpr int INTERACTIVE_ZOOM_MAX_TILES_PER_FRAME = 2;

//! NOTE How long the sharp tiles for a new zoom may be painted in one frame, while the old ones are still shown
constexpr double REFINE_BUDGET_MS = 4.0;

//! NOTE The refined tiles are drawn once out of sight, so that their textures are uploaded one frame after another
constexpr float REFINE_PARKING_OFFSET = 1e6f;

struct TileCoord {
    int col = 0;
    int row = 0;

    bool operator==(const TileCoord& o) const { return col == o.col && row == o.row; }
};

struct TileCoordHash {
    size_t operator()(const TileCoord& c) const noexcept
    {
        const uint64_t k = (static_cast<uint64_t>(static_cast<uint32_t>(c.col)) << 32)
                           | static_cast<uint64_t>(static_cast<uint32_t>(c.row));
        return std::hash<uint64_t>{}(k);
    }
};

struct CachedTile {
    std::unique_ptr<QSGTexture> texture;
    RectF logicalRect;
    uint64_t lastUsedTick = 0;
    uint64_t generation = 0;
};

struct MountedTileInfo {
    TileCoord coord;
    uint64_t generation = 0;

    bool operator==(const MountedTileInfo& o) const { return coord == o.coord && generation == o.generation; }
};

struct TileRange {
    int colMin = 0;
    int colMax = -1;
    int rowMin = 0;
    int rowMax = -1;
};

inline uint32_t toScaleKey(qreal pixelScale)
{
    return static_cast<uint32_t>(std::lround(pixelScale * 10000.0));
}

inline bool isUsableZoomRatio(qreal ratio)
{
    return ratio >= INTERACTIVE_ZOOM_MIN_RATIO && ratio <= INTERACTIVE_ZOOM_MAX_RATIO;
}

inline void setPremultipliedVertexColor(QSGGeometry::ColoredPoint2D& v, const QColor& c)
{
    const int a = c.alpha();
    v.a = static_cast<unsigned char>(a);
    if (a == 255) {
        v.r = static_cast<unsigned char>(c.red());
        v.g = static_cast<unsigned char>(c.green());
        v.b = static_cast<unsigned char>(c.blue());
    } else {
        v.r = static_cast<unsigned char>((c.red() * a + 127) / 255);
        v.g = static_cast<unsigned char>((c.green() * a + 127) / 255);
        v.b = static_cast<unsigned char>((c.blue() * a + 127) / 255);
    }
}

bool tileIntersectsAnyPage(const RectF& tileRect, const std::vector<RectF>& pageRects)
{
    if (pageRects.empty()) {
        return true;
    }

    const RectF padded = tileRect.adjusted(-PAGE_BOUNDS_PAD_LOGICAL, -PAGE_BOUNDS_PAD_LOGICAL,
                                           PAGE_BOUNDS_PAD_LOGICAL, PAGE_BOUNDS_PAD_LOGICAL);
    for (const RectF& pr : pageRects) {
        if (pr.intersects(padded)) {
            return true;
        }
    }
    return false;
}

class ScoreSceneRootNode final : public QSGClipNode
{
public:
    ScoreSceneRootNode()
    {
        setIsRectangular(true);

        m_bgContainer = new QSGNode();
        m_tileTransformNode = new QSGTransformNode();
        m_refineParkingNode = new QSGTransformNode();
        m_overlayContainer = new QSGNode();
        m_continuousPanelContainer = new QSGNode();

        QMatrix4x4 parking;
        parking.translate(REFINE_PARKING_OFFSET, REFINE_PARKING_OFFSET, 0.0f);
        m_refineParkingNode->setMatrix(parking);

        appendChildNode(m_bgContainer);
        appendChildNode(m_tileTransformNode);
        appendChildNode(m_refineParkingNode);
        appendChildNode(m_overlayContainer);
        appendChildNode(m_continuousPanelContainer);
    }

    ~ScoreSceneRootNode() override
    {
        // Delete child QSGImageNodes BEFORE textures owned by m_tileMap / unique_ptrs are destroyed.
        clearMountedTiles();
        clearRefinement();
        clearOverlayNode();
        clearContinuousPanelNode();
        clearBgNodes();
        m_tileMap.clear();
    }

    void unparkRefinedTiles()
    {
        while (QSGNode* child = m_refineParkingNode->firstChild()) {
            m_refineParkingNode->removeChildNode(child);
            delete child;
        }
    }

    void clearRefinement()
    {
        unparkRefinedTiles();
        m_refineTileMap.clear();
        m_refineScaleKey = 0;
        m_refinePixelScale = 0.0;
    }

    //! NOTE The refined tiles take the place of the scaled ones, all at once
    void adoptRefinement()
    {
        clearMountedTiles();
        unparkRefinedTiles();
        m_tileMap = std::move(m_refineTileMap);
        m_scaleKey = m_refineScaleKey;
        m_cachedPixelScale = m_refinePixelScale;
        clearRefinement();
    }

    void clearBgNodes()
    {
        while (QSGNode* child = m_bgContainer->firstChild()) {
            m_bgContainer->removeChildNode(child);
            delete child;
        }
        m_solidBgNode = nullptr;
        m_gradientBgNode = nullptr;
        m_wallpaperBgNode = nullptr;
        m_wallpaperTex.reset();
        m_bgModeCached = -1;
    }

    void clearMountedTiles()
    {
        while (QSGNode* child = m_tileTransformNode->firstChild()) {
            m_tileTransformNode->removeChildNode(child);
            delete child;
        }
        m_mountedTiles.clear();
        m_mountedLinear = false;
    }

    void updateMountedFiltering(bool linear)
    {
        if (m_mountedLinear == linear) {
            return;
        }
        const QSGTexture::Filtering filter = linear ? QSGTexture::Linear : QSGTexture::Nearest;
        for (QSGNode* child = m_tileTransformNode->firstChild(); child; child = child->nextSibling()) {
            if (child->type() == QSGNode::GeometryNodeType) {
                auto* imgNode = static_cast<QSGImageNode*>(child);
                imgNode->setFiltering(filter);
                imgNode->markDirty(QSGNode::DirtyMaterial);
            }
        }
        m_mountedLinear = linear;
    }

    void clearOverlayNode()
    {
        if (m_overlayNode) {
            m_overlayContainer->removeChildNode(m_overlayNode);
            delete m_overlayNode;
            m_overlayNode = nullptr;
        }
        m_overlayTex.reset();
        m_overlayFillsView = false;
    }

    void clearContinuousPanelNode()
    {
        if (m_continuousPanelNode) {
            m_continuousPanelContainer->removeChildNode(m_continuousPanelNode);
            delete m_continuousPanelNode;
            m_continuousPanelNode = nullptr;
        }
        m_continuousPanelTex.reset();
        m_continuousPanelRevision = 0;
    }

    void evictAllTiles()
    {
        clearRefinement();
        clearMountedTiles();
        m_tileMap.clear();
        m_cachedPixelScale = 0.0;
        m_scaleKey = 0;
    }

    QSGNode* m_bgContainer = nullptr;
    QSGSimpleRectNode* m_solidBgNode = nullptr;
    QSGGeometryNode* m_gradientBgNode = nullptr;
    QSizeF m_gradientBgSize;
    QColor m_gradientBgTop;
    QColor m_gradientBgBottom;
    QSGImageNode* m_wallpaperBgNode = nullptr;
    std::unique_ptr<QSGTexture> m_wallpaperTex;
    int m_bgModeCached = -1;
    qint64 m_bgWallpaperKey = 0;
    qreal m_bgWallpaperOffX = 0.0;
    qreal m_bgWallpaperOffY = 0.0;
    QSize m_bgWallpaperSize;

    QSGTransformNode* m_tileTransformNode = nullptr;
    std::unordered_map<TileCoord, CachedTile, TileCoordHash> m_tileMap;
    std::vector<MountedTileInfo> m_mountedTiles;
    uint64_t m_lruTick = 0;
    uint64_t m_nextGeneration = 1;
    uint32_t m_scaleKey = 0;
    qreal m_cachedPixelScale = 0.0;
    uint32_t m_dprKey = 0;
    uint64_t m_styleEpoch = 0;
    bool m_mipmapEnabled = false;
    bool m_mountedLinear = false;
    bool m_hasPrevTransform = false;
    qreal m_prevTxPhys = 0.0;
    qreal m_prevTyPhys = 0.0;
    qreal m_prevMatTx = 0.0;
    qreal m_prevMatTy = 0.0;
    qreal m_prevMatScale = 1.0;
    double m_lastTilePaintMs = 0.0;
    QImage m_scratchTileImg;

    QSGTransformNode* m_refineParkingNode = nullptr;
    std::unordered_map<TileCoord, CachedTile, TileCoordHash> m_refineTileMap;
    uint32_t m_refineScaleKey = 0;
    qreal m_refinePixelScale = 0.0;

    QSGNode* m_overlayContainer = nullptr;
    QSGImageNode* m_overlayNode = nullptr;
    std::unique_ptr<QSGTexture> m_overlayTex;
    QImage m_scratchOverlayImg;
    bool m_overlayFillsView = false;
    QRectF m_overlayWorldRect;

    QSGNode* m_continuousPanelContainer = nullptr;
    QSGImageNode* m_continuousPanelNode = nullptr;
    std::unique_ptr<QSGTexture> m_continuousPanelTex;
    uint64_t m_continuousPanelRevision = 0;
    bool m_continuousPanelMipmap = false;
    bool m_continuousPanelLinear = false;
};
}

void ScoreTileCache::invalidateAll()
{
    m_invalidateAll = true;
    m_dirtyRects.clear();
}

void ScoreTileCache::invalidateRect(const RectF& logicalRect)
{
    if (m_invalidateAll) {
        return;
    }

    if (!logicalRect.isValid() || logicalRect.isEmpty()) {
        invalidateAll();
        return;
    }

    if (m_dirtyRects.size() >= 32) {
        invalidateAll();
        return;
    }

    m_dirtyRects.push_back(logicalRect);
}

void ScoreTileCache::bumpStyleEpoch()
{
    ++m_styleEpoch;
    invalidateAll();
}

QSGNode* ScoreTileCache::sync(QSGNode* oldNode, QQuickWindow* window, const SyncParams& params)
{
    TRACEFUNC;

    m_hadVisualChange = false;
    m_needsMoreFrames = false;

    if (!window) {
        return oldNode;
    }

    ScoreSceneRootNode* root = nullptr;
    if (oldNode && oldNode->type() == QSGNode::ClipNodeType) {
        root = static_cast<ScoreSceneRootNode*>(oldNode);
    } else {
        delete oldNode;
        root = new ScoreSceneRootNode();
        m_hadVisualChange = true;
    }

    const qreal w = std::max<qreal>(0.0, params.viewWidth);
    const qreal h = std::max<qreal>(0.0, params.viewHeight);
    const QRectF clipRect(0.0, 0.0, w, h);
    if (root->clipRect() != clipRect) {
        root->setClipRect(clipRect);
        m_hadVisualChange = true;
    }

    // ---------------------------------------------------------
    // Layer 0: GPU Canvas Background (solid / vertical gradient / wallpaper)
    // ---------------------------------------------------------
    if (w > 0.0 && h > 0.0) {
        const int modeInt = static_cast<int>(params.bgMode);
        if (root->m_bgModeCached != modeInt) {
            root->clearBgNodes();
            root->m_bgModeCached = modeInt;
            m_hadVisualChange = true;
        }

        if (params.bgMode == BackgroundMode::Solid) {
            if (!root->m_solidBgNode) {
                root->m_solidBgNode = new QSGSimpleRectNode(clipRect, params.bgColorTop);
                root->m_bgContainer->appendChildNode(root->m_solidBgNode);
                m_hadVisualChange = true;
            } else {
                if (root->m_solidBgNode->rect() != clipRect) {
                    root->m_solidBgNode->setRect(clipRect);
                    m_hadVisualChange = true;
                }
                if (root->m_solidBgNode->color() != params.bgColorTop) {
                    root->m_solidBgNode->setColor(params.bgColorTop);
                    m_hadVisualChange = true;
                }
            }
        } else if (params.bgMode == BackgroundMode::Gradient) {
            const bool needCreate = !root->m_gradientBgNode;
            if (needCreate) {
                auto* geom = new QSGGeometry(QSGGeometry::defaultAttributes_ColoredPoint2D(), 4);
                geom->setDrawingMode(QSGGeometry::DrawTriangleStrip);
                auto* mat = new QSGVertexColorMaterial();
                root->m_gradientBgNode = new QSGGeometryNode();
                root->m_gradientBgNode->setGeometry(geom);
                root->m_gradientBgNode->setFlag(QSGNode::OwnsGeometry);
                root->m_gradientBgNode->setMaterial(mat);
                root->m_gradientBgNode->setFlag(QSGNode::OwnsMaterial);
            }
            const QSizeF curSize(w, h);
            if (needCreate || root->m_gradientBgSize != curSize
                || root->m_gradientBgTop != params.bgColorTop
                || root->m_gradientBgBottom != params.bgColorBottom) {
                auto* v = root->m_gradientBgNode->geometry()->vertexDataAsColoredPoint2D();
                v[0].set(0.0f, 0.0f, 0, 0, 0, 255);
                v[1].set(static_cast<float>(w), 0.0f, 0, 0, 0, 255);
                v[2].set(0.0f, static_cast<float>(h), 0, 0, 0, 255);
                v[3].set(static_cast<float>(w), static_cast<float>(h), 0, 0, 0, 255);
                setPremultipliedVertexColor(v[0], params.bgColorTop);
                setPremultipliedVertexColor(v[1], params.bgColorTop);
                setPremultipliedVertexColor(v[2], params.bgColorBottom);
                setPremultipliedVertexColor(v[3], params.bgColorBottom);
                if (!needCreate) {
                    root->m_gradientBgNode->markDirty(QSGNode::DirtyGeometry);
                }
                root->m_gradientBgSize = curSize;
                root->m_gradientBgTop = params.bgColorTop;
                root->m_gradientBgBottom = params.bgColorBottom;
                m_hadVisualChange = true;
            }
            if (needCreate) {
                root->m_bgContainer->appendChildNode(root->m_gradientBgNode);
            }
        } else if (params.bgMode == BackgroundMode::Wallpaper && !params.bgWallpaper.isNull()) {
            const qreal dpr = params.dpr > 0.0 ? params.dpr : 1.0;
            const QSize physSize(std::max(1, static_cast<int>(std::ceil(w * dpr))),
                                 std::max(1, static_cast<int>(std::ceil(h * dpr))));
            const qreal offX = -params.tx;
            const qreal offY = -params.ty;
            const qint64 wpKey = params.bgWallpaper.cacheKey();

            const bool wallpaperDirty = !root->m_wallpaperBgNode
                                        || !root->m_wallpaperTex
                                        || root->m_bgWallpaperKey != wpKey
                                        || root->m_bgWallpaperSize != physSize
                                        || !muse::RealIsEqual(root->m_bgWallpaperOffX, offX)
                                        || !muse::RealIsEqual(root->m_bgWallpaperOffY, offY);
            if (wallpaperDirty) {
                QImage wpImg(physSize, QImage::Format_ARGB32_Premultiplied);
                wpImg.setDevicePixelRatio(dpr);
                QPainter wpPainter(&wpImg);
                wpPainter.drawTiledPixmap(clipRect, params.bgWallpaper, QPointF(offX, offY));
                wpPainter.end();

                QQuickWindow::CreateTextureOptions opts = QQuickWindow::TextureIsOpaque;
                if (params.mipmapEnabled) {
                    opts |= QQuickWindow::TextureHasMipmaps;
                }
                std::unique_ptr<QSGTexture> tex(window->createTextureFromImage(wpImg, opts));
                if (tex) {
                    const bool created = !root->m_wallpaperBgNode;
                    if (created) {
                        root->m_wallpaperBgNode = window->createImageNode();
                        root->m_wallpaperBgNode->setOwnsTexture(false);
                    }
                    root->m_wallpaperBgNode->setTexture(tex.get());
                    root->m_wallpaperBgNode->setRect(clipRect);
                    root->m_wallpaperBgNode->setFiltering(params.mipmapEnabled ? QSGTexture::Linear : QSGTexture::Nearest);
                    root->m_wallpaperBgNode->setMipmapFiltering(tex->hasMipmaps() ? QSGTexture::Linear : QSGTexture::None);
                    root->m_wallpaperTex = std::move(tex);
                    if (created) {
                        root->m_bgContainer->appendChildNode(root->m_wallpaperBgNode);
                    }
                    root->m_bgWallpaperKey = wpKey;
                    root->m_bgWallpaperSize = physSize;
                    root->m_bgWallpaperOffX = offX;
                    root->m_bgWallpaperOffY = offY;
                    m_hadVisualChange = true;
                }
            }
        }
    }

    if (!params.isInited || w <= 0.0 || h <= 0.0 || params.scaling <= 0.0 || !params.paintScoreTile) {
        if (!root->m_mountedTiles.empty()) {
            root->clearMountedTiles();
            m_hadVisualChange = true;
        }
        if (root->m_overlayNode) {
            root->clearOverlayNode();
            m_hadVisualChange = true;
        }
        if (root->m_continuousPanelNode) {
            root->clearContinuousPanelNode();
            m_hadVisualChange = true;
        }
        return root;
    }

    // ---------------------------------------------------------
    // Layer 1: World-Aligned Score Tile Grid (512 logical / 1024 physical @ 2x)
    // ---------------------------------------------------------
    const qreal dpr = params.dpr > 0.0 ? params.dpr : 1.0;
    const qreal pixelScale = params.scaling * dpr;
    const uint32_t scaleKey = toScaleKey(pixelScale);
    const uint32_t dprKey = static_cast<uint32_t>(std::lround(dpr * 1000.0));
    const int tilePhys = std::max(64, static_cast<int>(std::lround(TILE_LOGICAL_SIZE * dpr)));
    const double invPixelScale = 1.0 / pixelScale;

    // Physical-pixel snapped transform at rest guarantees 1:1 texel alignment and zero subpixel seams;
    // while scaled tiles are shown, the exact continuous GPU scale + translation is applied instead.
    const qreal txPhys = std::round(params.tx * dpr);
    const qreal tyPhys = std::round(params.ty * dpr);

    const bool hardEvict = m_invalidateAll
                           || root->m_dprKey != dprKey
                           || root->m_styleEpoch != m_styleEpoch
                           || root->m_mipmapEnabled != params.mipmapEnabled;

    // An edit is shown at once, so nothing stays on screen from before it (except during a zoom, as the tiles
    // which the edit has touched are then painted again one after another)
    const bool canKeepScaledTiles = !hardEvict
                                    && !root->m_tileMap.empty()
                                    && root->m_cachedPixelScale > 0.0
                                    && (params.interactiveZoom || m_dirtyRects.empty());

    auto visibleTiles = [&](qreal tilePixelScale) {
        TileRange range;
        if (toScaleKey(tilePixelScale) != scaleKey) {
            const double tileSize = static_cast<double>(tilePhys) / tilePixelScale;
            range.colMin = static_cast<int>(std::floor(-params.tx / params.scaling / tileSize));
            range.colMax = static_cast<int>(std::floor(((w - params.tx) / params.scaling - 1e-6) / tileSize));
            range.rowMin = static_cast<int>(std::floor(-params.ty / params.scaling / tileSize));
            range.rowMax = static_cast<int>(std::floor(((h - params.ty) / params.scaling - 1e-6) / tileSize));
        } else {
            range.colMin = static_cast<int>(std::floor((-txPhys) / tilePhys));
            range.colMax = static_cast<int>(std::floor((w * dpr - txPhys - 1.0) / tilePhys));
            range.rowMin = static_cast<int>(std::floor((-tyPhys) / tilePhys));
            range.rowMax = static_cast<int>(std::floor((h * dpr - tyPhys - 1.0) / tilePhys));
        }
        return range;
    };

    auto paintTile = [&](const TileCoord& coord, const RectF& tileLogicalRect, qreal tilePixelScale) -> CachedTile {
        QElapsedTimer timer;
        timer.start();

        if (root->m_scratchTileImg.width() != tilePhys || root->m_scratchTileImg.height() != tilePhys) {
            root->m_scratchTileImg = QImage(tilePhys, tilePhys, QImage::Format_ARGB32_Premultiplied);
            root->m_scratchTileImg.setDevicePixelRatio(1.0);
        }
        root->m_scratchTileImg.fill(Qt::transparent);

        {
            QPainter qp(&root->m_scratchTileImg);
            qp.setRenderHint(QPainter::Antialiasing, true);
            qp.setRenderHint(QPainter::TextAntialiasing, true);
            // Match QSGDefaultPainterNode's (m_matrix * baseTransform) so worldTransform().m11() == tilePixelScale.
            qp.setWorldTransform(QTransform(tilePixelScale, 0.0, 0.0, tilePixelScale,
                                            -static_cast<qreal>(coord.col) * tilePhys,
                                            -static_cast<qreal>(coord.row) * tilePhys));
            muse::draw::Painter mup(&qp, "ScoreTile");
            params.paintScoreTile(&mup, tileLogicalRect);
        }

        QQuickWindow::CreateTextureOptions opts = QQuickWindow::TextureHasAlphaChannel;
        if (params.mipmapEnabled) {
            opts |= QQuickWindow::TextureHasMipmaps;
        }

        CachedTile entry;
        entry.texture.reset(window->createTextureFromImage(root->m_scratchTileImg, opts));
        entry.logicalRect = tileLogicalRect;
        entry.lastUsedTick = ++root->m_lruTick;
        entry.generation = root->m_nextGeneration++;

        root->m_lastTilePaintMs = static_cast<double>(timer.nsecsElapsed()) * 1e-6;
        return entry;
    };

    // Paints the next sharp tiles for the scale within the budget; returns true when all the visible ones are ready.
    auto refineTiles = [&](qreal tilePixelScale) {
        const uint32_t refineKey = toScaleKey(tilePixelScale);
        if (root->m_refineScaleKey != refineKey) {
            root->clearRefinement();
            root->m_refineScaleKey = refineKey;
            root->m_refinePixelScale = tilePixelScale;
        }

        const double tileSize = static_cast<double>(tilePhys) / root->m_refinePixelScale;
        const TileRange range = visibleTiles(root->m_refinePixelScale);
        const qreal nodeSpan = static_cast<qreal>(tilePhys) / dpr;

        QElapsedTimer refineTimer;
        refineTimer.start();
        double longestTileMs = 0.0;
        bool painted = false;

        for (int row = range.rowMin; row <= range.rowMax; ++row) {
            for (int col = range.colMin; col <= range.colMax; ++col) {
                const TileCoord coord { col, row };
                const RectF rect(col * tileSize, row * tileSize, tileSize, tileSize);
                if (root->m_refineTileMap.count(coord) || !tileIntersectsAnyPage(rect, params.pageRects)) {
                    continue;
                }

                const double elapsedMs = static_cast<double>(refineTimer.nsecsElapsed()) * 1e-6;
                if (painted && elapsedMs + longestTileMs > REFINE_BUDGET_MS) {
                    return false;
                }

                CachedTile tile = paintTile(coord, rect, root->m_refinePixelScale);
                painted = true;
                longestTileMs = std::max(longestTileMs, root->m_lastTilePaintMs);

                if (tile.texture) {
                    QSGImageNode* parked = window->createImageNode();
                    parked->setOwnsTexture(false);
                    parked->setTexture(tile.texture.get());
                    parked->setRect(QRectF(col * nodeSpan, row * nodeSpan, nodeSpan, nodeSpan));
                    parked->setMipmapFiltering(tile.texture->hasMipmaps() ? QSGTexture::Linear : QSGTexture::None);
                    root->m_refineParkingNode->appendChildNode(parked);
                }
                root->m_refineTileMap.insert_or_assign(coord, std::move(tile));
            }
        }

        // The last textures are uploaded in this frame, so the tiles are swapped in the next one
        return !painted;
    };

    if (!m_dirtyRects.empty()) {
        root->clearRefinement();
    }

    if (canKeepScaledTiles && root->m_scaleKey != scaleKey) {
        qreal refinePixelScale = 0.0;
        if (!params.interactiveZoom) {
            refinePixelScale = pixelScale;
        } else if (!isUsableZoomRatio(pixelScale / root->m_cachedPixelScale)) {
            // The zoom has gone too far for the tiles which are shown: replace them on the way. The scale goes on
            // changing, so a set which has been started is finished as long as it is close enough
            const bool canContinue = root->m_refinePixelScale > 0.0
                                     && isUsableZoomRatio(pixelScale / root->m_refinePixelScale);
            refinePixelScale = canContinue ? root->m_refinePixelScale : pixelScale;
        }

        if (refinePixelScale <= 0.0) {
            root->clearRefinement();
        } else if (refineTiles(refinePixelScale)) {
            root->adoptRefinement();
            m_hadVisualChange = true;
        } else {
            m_needsMoreFrames = true;
        }
    } else {
        root->clearRefinement();
    }

    const bool scaleMismatch = (root->m_scaleKey != scaleKey);
    const bool useLiveScaledTiles = canKeepScaledTiles && scaleMismatch;
    const qreal liveScaleRatio = useLiveScaledTiles ? (pixelScale / root->m_cachedPixelScale) : 1.0;

    // While the sharp tiles are on their way, no time is spent on more tiles for the old scale
    const bool fillScaledTiles = useLiveScaledTiles && !m_needsMoreFrames;

    const bool fullEvict = hardEvict || (scaleMismatch && !useLiveScaledTiles);

    if (fullEvict) {
        root->evictAllTiles();
        root->m_scaleKey = scaleKey;
        root->m_cachedPixelScale = pixelScale;
        root->m_dprKey = dprKey;
        root->m_styleEpoch = m_styleEpoch;
        root->m_mipmapEnabled = params.mipmapEnabled;
        m_invalidateAll = false;
        m_dirtyRects.clear();
        m_hadVisualChange = true;
    } else if (!m_dirtyRects.empty()) {
        // Detach mounted nodes first so no mounted QSGImageNode references an erased texture.
        bool anyEvicted = false;
        const double dirtyPad = 4.0 / std::max<double>(1e-6, root->m_cachedPixelScale);
        for (auto it = root->m_tileMap.begin(); it != root->m_tileMap.end(); ) {
            bool hit = false;
            for (const RectF& dr : m_dirtyRects) {
                if (it->second.logicalRect.intersects(dr.adjusted(-dirtyPad, -dirtyPad, dirtyPad, dirtyPad))) {
                    hit = true;
                    break;
                }
            }
            if (hit) {
                if (!anyEvicted) {
                    root->clearMountedTiles();
                    anyEvicted = true;
                }
                it = root->m_tileMap.erase(it);
            } else {
                ++it;
            }
        }
        m_dirtyRects.clear();
        if (anyEvicted) {
            m_hadVisualChange = true;
        }
    }

    const qreal activePixelScale = useLiveScaledTiles ? root->m_cachedPixelScale : pixelScale;
    const double tileLogicalSize = static_cast<double>(tilePhys) / activePixelScale;
    const qreal renderRatio = liveScaleRatio;

    const qreal deltaTxPhys = root->m_hasPrevTransform ? (txPhys - root->m_prevTxPhys) : 0.0;
    const qreal deltaTyPhys = root->m_hasPrevTransform ? (tyPhys - root->m_prevTyPhys) : 0.0;

    const qreal matTx = useLiveScaledTiles ? params.tx : (txPhys / dpr);
    const qreal matTy = useLiveScaledTiles ? params.ty : (tyPhys / dpr);

    if (!root->m_hasPrevTransform
        || !muse::RealIsEqual(matTx, root->m_prevMatTx)
        || !muse::RealIsEqual(matTy, root->m_prevMatTy)
        || !muse::RealIsEqual(renderRatio, root->m_prevMatScale)) {
        QMatrix4x4 mat;
        mat.translate(static_cast<float>(matTx), static_cast<float>(matTy), 0.0f);
        if (useLiveScaledTiles) {
            mat.scale(static_cast<float>(renderRatio), static_cast<float>(renderRatio), 1.0f);
        }
        root->m_tileTransformNode->setMatrix(mat);
        root->m_tileTransformNode->markDirty(QSGNode::DirtyMatrix);
        root->m_prevTxPhys = txPhys;
        root->m_prevTyPhys = tyPhys;
        root->m_prevMatTx = matTx;
        root->m_prevMatTy = matTy;
        root->m_prevMatScale = renderRatio;
        root->m_hasPrevTransform = true;
        m_hadVisualChange = true;
    }

    const TileRange visible = visibleTiles(activePixelScale);
    const int colMin = visible.colMin;
    const int colMax = visible.colMax;
    const int rowMin = visible.rowMin;
    const int rowMax = visible.rowMax;

    auto rasterizeTile = [&](const TileCoord& coord, const RectF& tileLogicalRect) -> CachedTile* {
        CachedTile entry = paintTile(coord, tileLogicalRect, activePixelScale);
        if (!entry.texture) {
            return nullptr;
        }
        auto [it, _] = root->m_tileMap.insert_or_assign(coord, std::move(entry));
        return &it->second;
    };

    std::vector<MountedTileInfo> desiredMounted;
    const size_t estimatedTiles = static_cast<size_t>(std::max(0, colMax - colMin + 1))
                                  * static_cast<size_t>(std::max(0, rowMax - rowMin + 1));
    desiredMounted.reserve(estimatedTiles);

    int missesThisFrame = 0;
    QElapsedTimer zoomFillTimer;
    if (useLiveScaledTiles) {
        zoomFillTimer.start();
    }

    for (int row = rowMin; row <= rowMax; ++row) {
        const double logicalTop = static_cast<double>(row) * tileLogicalSize;
        for (int col = colMin; col <= colMax; ++col) {
            const double logicalLeft = static_cast<double>(col) * tileLogicalSize;
            const RectF tileLogicalRect(logicalLeft, logicalTop, tileLogicalSize, tileLogicalSize);

            if (!tileIntersectsAnyPage(tileLogicalRect, params.pageRects)) {
                continue;
            }

            const TileCoord coord { col, row };
            auto it = root->m_tileMap.find(coord);
            CachedTile* cached = nullptr;
            if (it != root->m_tileMap.end()) {
                it->second.lastUsedTick = ++root->m_lruTick;
                cached = &it->second;
            } else if (useLiveScaledTiles) {
                // During interactive zoom-out, progressively fill newly revealed edge tiles within
                // a tight frame budget so zooming stays locked at 120 FPS without stalling.
                const double elapsedMs = static_cast<double>(zoomFillTimer.nsecsElapsed()) * 1e-6;
                if (fillScaledTiles && missesThisFrame < INTERACTIVE_ZOOM_MAX_TILES_PER_FRAME
                    && (missesThisFrame == 0 || elapsedMs < INTERACTIVE_ZOOM_FILL_BUDGET_MS)) {
                    cached = rasterizeTile(coord, tileLogicalRect);
                    ++missesThisFrame;
                } else {
                    m_needsMoreFrames = true;
                }
            } else {
                cached = rasterizeTile(coord, tileLogicalRect);
                ++missesThisFrame;
            }

            if (cached) {
                desiredMounted.push_back(MountedTileInfo { coord, cached->generation });
            }
        }
    }

    // Progressive 1-tile prefetch ahead of scroll direction on zero-miss non-zoom frames.
    if (!useLiveScaledTiles && missesThisFrame == 0 && root->m_lastTilePaintMs < PREFETCH_MAX_TILE_MS
        && (deltaTxPhys != 0.0 || deltaTyPhys != 0.0)) {
        const bool preferHorizontal = std::abs(deltaTxPhys) >= std::abs(deltaTyPhys);
        bool prefetched = false;

        if (preferHorizontal && deltaTxPhys != 0.0) {
            // Canvas moving left (deltaTxPhys < 0) reveals colMax + 1 on the right.
            const int prefetchCol = deltaTxPhys < 0.0 ? (colMax + 1) : (colMin - 1);
            for (int row = rowMin; row <= rowMax && !prefetched; ++row) {
                const TileCoord coord { prefetchCol, row };
                if (root->m_tileMap.find(coord) != root->m_tileMap.end()) {
                    continue;
                }
                const RectF rect(static_cast<double>(prefetchCol) * tileLogicalSize,
                                 static_cast<double>(row) * tileLogicalSize,
                                 tileLogicalSize, tileLogicalSize);
                if (tileIntersectsAnyPage(rect, params.pageRects)) {
                    rasterizeTile(coord, rect);
                    prefetched = true;
                }
            }
        } else if (deltaTyPhys != 0.0) {
            const int prefetchRow = deltaTyPhys < 0.0 ? (rowMax + 1) : (rowMin - 1);
            for (int col = colMin; col <= colMax && !prefetched; ++col) {
                const TileCoord coord { col, prefetchRow };
                if (root->m_tileMap.find(coord) != root->m_tileMap.end()) {
                    continue;
                }
                const RectF rect(static_cast<double>(col) * tileLogicalSize,
                                 static_cast<double>(prefetchRow) * tileLogicalSize,
                                 tileLogicalSize, tileLogicalSize);
                if (tileIntersectsAnyPage(rect, params.pageRects)) {
                    rasterizeTile(coord, rect);
                    prefetched = true;
                }
            }
        }
    }

    // Remount Layer 1 QSGImageNodes ONLY when the visible tile set or texture generation changed.
    // Enable Linear filtering whenever mipmapEnabled is active so 1.0x backdrop captures receive true
    // trilinear downsampling (preventing Nearest-neighbor row-dropping flicker on scrolling staff lines)
    // while keeping 1:1 physical-pixel-snapped sharpness unchanged on the main Retina view.
    const bool wantTileLinear = useLiveScaledTiles || params.mipmapEnabled;
    if (desiredMounted != root->m_mountedTiles) {
        root->clearMountedTiles();
        const qreal tileNodeSpan = static_cast<qreal>(tilePhys) / dpr;
        const QSGTexture::Filtering tileFilter = wantTileLinear ? QSGTexture::Linear : QSGTexture::Nearest;

        for (const MountedTileInfo& info : desiredMounted) {
            auto it = root->m_tileMap.find(info.coord);
            if (it == root->m_tileMap.end() || !it->second.texture) {
                continue;
            }
            QSGImageNode* imgNode = window->createImageNode();
            imgNode->setOwnsTexture(false);
            imgNode->setTexture(it->second.texture.get());
            imgNode->setRect(QRectF(static_cast<qreal>(info.coord.col) * tileNodeSpan,
                                    static_cast<qreal>(info.coord.row) * tileNodeSpan,
                                    tileNodeSpan, tileNodeSpan));
            imgNode->setFiltering(tileFilter);
            imgNode->setMipmapFiltering(it->second.texture->hasMipmaps() ? QSGTexture::Linear : QSGTexture::None);
            imgNode->setAnisotropyLevel(QSGTexture::AnisotropyNone);
            root->m_tileTransformNode->appendChildNode(imgNode);
        }

        root->m_mountedTiles = std::move(desiredMounted);
        root->m_mountedLinear = wantTileLinear;
        m_hadVisualChange = true;
    } else if (root->m_mountedLinear != wantTileLinear) {
        root->updateMountedFiltering(wantTileLinear);
        m_hadVisualChange = true;
    }

    // LRU eviction (strictly preserves all currently mounted visible tiles).
    const size_t maxAllowed = std::max(MAX_CACHED_TILES, root->m_mountedTiles.size() + 4);
    while (root->m_tileMap.size() > maxAllowed) {
        auto oldestIt = root->m_tileMap.end();
        uint64_t oldestTick = UINT64_MAX;
        for (auto it = root->m_tileMap.begin(); it != root->m_tileMap.end(); ++it) {
            const bool isMounted = std::any_of(root->m_mountedTiles.begin(), root->m_mountedTiles.end(),
                                               [&](const MountedTileInfo& m) { return m.coord == it->first; });
            if (isMounted) {
                continue;
            }
            if (it->second.lastUsedTick < oldestTick) {
                oldestTick = it->second.lastUsedTick;
                oldestIt = it;
            }
        }
        if (oldestIt == root->m_tileMap.end()) {
            break;
        }
        root->m_tileMap.erase(oldestIt);
    }

    // ---------------------------------------------------------
    // Layer 2: Tight-Bbox Interactive Overlay (0 ms / 0 VRAM when inactive)
    // ---------------------------------------------------------
    if (!params.hasActiveOverlay || !params.paintOverlay) {
        if (root->m_overlayNode) {
            root->clearOverlayNode();
            m_hadVisualChange = true;
        }
    } else if (useLiveScaledTiles && root->m_overlayNode && root->m_overlayFillsView
               && params.overlayLogicalRect.isEmpty()) {
        // An overlay over the whole view (a selected range) is as costly as the score itself, so it is scaled together
        // with the tiles, and painted again when they are sharp
        const QRectF& world = root->m_overlayWorldRect;
        const QRectF scaledRect(world.left() * params.scaling + params.tx, world.top() * params.scaling + params.ty,
                                world.width() * params.scaling, world.height() * params.scaling);
        if (root->m_overlayNode->rect() != scaledRect) {
            root->m_overlayNode->setRect(scaledRect);
            root->m_overlayNode->setFiltering(QSGTexture::Linear);
            m_hadVisualChange = true;
        }
    } else {
        const bool fillsView = params.overlayLogicalRect.isEmpty();
        QRectF screenRect(0.0, 0.0, w, h);
        if (params.overlayLogicalRect.isValid() && !params.overlayLogicalRect.isEmpty()) {
            const qreal left = params.overlayLogicalRect.left() * params.scaling + txPhys / dpr;
            const qreal top = params.overlayLogicalRect.top() * params.scaling + tyPhys / dpr;
            const qreal right = params.overlayLogicalRect.right() * params.scaling + txPhys / dpr;
            const qreal bottom = params.overlayLogicalRect.bottom() * params.scaling + tyPhys / dpr;
            screenRect = QRectF(left - 8.0, top - 8.0, (right - left) + 16.0, (bottom - top) + 16.0)
                             .intersected(QRectF(0.0, 0.0, w, h));
        }

        const int physLeft = std::max(0, static_cast<int>(std::floor(screenRect.left() * dpr)));
        const int physTop = std::max(0, static_cast<int>(std::floor(screenRect.top() * dpr)));
        const int physRight = std::min(static_cast<int>(std::ceil(w * dpr)),
                                       static_cast<int>(std::ceil(screenRect.right() * dpr)));
        const int physBottom = std::min(static_cast<int>(std::ceil(h * dpr)),
                                        static_cast<int>(std::ceil(screenRect.bottom() * dpr)));
        const int physW = physRight - physLeft;
        const int physH = physBottom - physTop;

        if (physW <= 0 || physH <= 0) {
            if (root->m_overlayNode) {
                root->clearOverlayNode();
                m_hadVisualChange = true;
            }
        } else {
            if (root->m_scratchOverlayImg.width() != physW || root->m_scratchOverlayImg.height() != physH) {
                root->m_scratchOverlayImg = QImage(physW, physH, QImage::Format_ARGB32_Premultiplied);
                root->m_scratchOverlayImg.setDevicePixelRatio(1.0);
            }
            root->m_scratchOverlayImg.fill(Qt::transparent);

            const RectF overlayLogical((physLeft - txPhys) * invPixelScale,
                                       (physTop - tyPhys) * invPixelScale,
                                       physW * invPixelScale,
                                       physH * invPixelScale);

            {
                QPainter qp(&root->m_scratchOverlayImg);
                qp.setRenderHint(QPainter::Antialiasing, true);
                qp.setRenderHint(QPainter::TextAntialiasing, true);
                qp.setWorldTransform(QTransform(pixelScale, 0.0, 0.0, pixelScale,
                                                txPhys - static_cast<qreal>(physLeft),
                                                tyPhys - static_cast<qreal>(physTop)));
                muse::draw::Painter mup(&qp, "ScoreOverlay");

                // EditModeRenderer::drawTextBaseSelection uses CompositionMode::HardLight, which must
                // blend against underlying page/glyph pixels rather than transparent rgba(0,0,0,0).
                if (params.isTextEditing) {
                    params.paintScoreTile(&mup, overlayLogical);
                }

                params.paintOverlay(&mup, overlayLogical);
            }

            QQuickWindow::CreateTextureOptions opts = QQuickWindow::TextureHasAlphaChannel;
            if (params.mipmapEnabled) {
                opts |= QQuickWindow::TextureHasMipmaps;
            }
            std::unique_ptr<QSGTexture> tex(window->createTextureFromImage(root->m_scratchOverlayImg, opts));
            if (tex) {
                const bool created = !root->m_overlayNode;
                if (created) {
                    root->m_overlayNode = window->createImageNode();
                    root->m_overlayNode->setOwnsTexture(false);
                }
                root->m_overlayNode->setTexture(tex.get());
                root->m_overlayNode->setRect(QRectF(static_cast<qreal>(physLeft) / dpr,
                                                    static_cast<qreal>(physTop) / dpr,
                                                    static_cast<qreal>(physW) / dpr,
                                                    static_cast<qreal>(physH) / dpr));
                root->m_overlayNode->setFiltering(params.mipmapEnabled ? QSGTexture::Linear : QSGTexture::Nearest);
                root->m_overlayNode->setMipmapFiltering(tex->hasMipmaps() ? QSGTexture::Linear : QSGTexture::None);
                root->m_overlayTex = std::move(tex);
                root->m_overlayFillsView = fillsView;
                root->m_overlayWorldRect = overlayLogical.toQRectF();
                if (created) {
                    root->m_overlayContainer->appendChildNode(root->m_overlayNode);
                }
                m_hadVisualChange = true;
            }
        }
    }

    // ---------------------------------------------------------
    // Layer 3: Screen-Pinned Cached ContinuousPanel (LayoutMode::LINE only)
    // ---------------------------------------------------------
    if (!params.continuousPanel.visible || !params.continuousPanel.image || params.continuousPanel.image->isNull()) {
        if (root->m_continuousPanelNode) {
            root->clearContinuousPanelNode();
            m_hadVisualChange = true;
        }
    } else {
        const bool needUpload = !root->m_continuousPanelNode
                                || !root->m_continuousPanelTex
                                || root->m_continuousPanelRevision != params.continuousPanel.imageRevision
                                || root->m_continuousPanelMipmap != params.mipmapEnabled;

        const bool wantPanelLinear = params.continuousPanel.interactiveScaled || params.mipmapEnabled;
        if (needUpload) {
            QQuickWindow::CreateTextureOptions opts = QQuickWindow::TextureHasAlphaChannel;
            if (params.mipmapEnabled) {
                opts |= QQuickWindow::TextureHasMipmaps;
            }
            std::unique_ptr<QSGTexture> tex(window->createTextureFromImage(*params.continuousPanel.image, opts));
            if (tex) {
                const bool created = !root->m_continuousPanelNode;
                if (created) {
                    root->m_continuousPanelNode = window->createImageNode();
                    root->m_continuousPanelNode->setOwnsTexture(false);
                }
                root->m_continuousPanelNode->setTexture(tex.get());
                root->m_continuousPanelNode->setRect(params.continuousPanel.screenLogicalRect);
                root->m_continuousPanelNode->setFiltering(wantPanelLinear ? QSGTexture::Linear : QSGTexture::Nearest);
                root->m_continuousPanelNode->setMipmapFiltering(tex->hasMipmaps() ? QSGTexture::Linear : QSGTexture::None);
                root->m_continuousPanelTex = std::move(tex);
                if (created) {
                    root->m_continuousPanelContainer->appendChildNode(root->m_continuousPanelNode);
                }
                root->m_continuousPanelRevision = params.continuousPanel.imageRevision;
                root->m_continuousPanelMipmap = params.mipmapEnabled;
                root->m_continuousPanelLinear = wantPanelLinear;
                m_hadVisualChange = true;
            }
        } else if (root->m_continuousPanelNode && root->m_continuousPanelLinear != wantPanelLinear) {
            root->m_continuousPanelNode->setFiltering(wantPanelLinear ? QSGTexture::Linear : QSGTexture::Nearest);
            root->m_continuousPanelNode->markDirty(QSGNode::DirtyMaterial);
            root->m_continuousPanelLinear = wantPanelLinear;
            m_hadVisualChange = true;
        }

        if (root->m_continuousPanelNode && root->m_continuousPanelNode->rect() != params.continuousPanel.screenLogicalRect) {
            root->m_continuousPanelNode->setRect(params.continuousPanel.screenLogicalRect);
            m_hadVisualChange = true;
        }
    }

    return root;
}
