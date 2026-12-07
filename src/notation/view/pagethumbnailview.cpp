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
#include "pagethumbnailview.h"

#include <cmath>
#include <cstdint>
#include <deque>
#include <unordered_map>

#include <QPainter>
#include <QPointer>
#include <QQuickWindow>

#include "draw/painter.h"

#include "engraving/dom/mscore.h"

using namespace mu::notation;

//! NOTE The picture is not made smaller than this, so it stays sharp when the item is small
static constexpr int MIN_RENDER_DPI = 24;
static constexpr int INVALIDATE_INTERVAL_MS = 400;
static constexpr int MAX_THUMBNAILS_PER_TICK = 2;
static constexpr size_t MAX_CACHED_THUMBNAILS = 64;

namespace {
struct ThumbnailCacheKey {
    const void* scorePtr = nullptr;
    uint64_t revision = 0;
    int pageIndex = 0;
    int dpi = 0;

    bool operator==(const ThumbnailCacheKey& o) const
    {
        return scorePtr == o.scorePtr && revision == o.revision && pageIndex == o.pageIndex && dpi == o.dpi;
    }
};

struct ThumbnailCacheKeyHash {
    size_t operator()(const ThumbnailCacheKey& k) const noexcept
    {
        size_t h = std::hash<const void*>{}(k.scorePtr);
        h ^= std::hash<uint64_t>{}(k.revision) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        h ^= std::hash<int>{}(k.pageIndex) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        h ^= std::hash<int>{}(k.dpi) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        return h;
    }
};

struct ThumbnailCacheEntry {
    QImage image;
    uint64_t lruTick = 0;
};

struct ThumbnailScheduler {
    std::deque<QPointer<PageThumbnailView>> queue;
    bool scheduled = false;
    uint64_t lruTick = 0;
    std::unordered_map<const void*, uint64_t> scoreRevisions;
    std::unordered_map<ThumbnailCacheKey, ThumbnailCacheEntry, ThumbnailCacheKeyHash> cache;

    static ThumbnailScheduler& instance()
    {
        static ThumbnailScheduler s;
        return s;
    }

    void bumpScoreRevision(const void* scorePtr)
    {
        if (!scorePtr) {
            return;
        }
        ++scoreRevisions[scorePtr];
    }

    uint64_t scoreRevision(const void* scorePtr) const
    {
        auto it = scoreRevisions.find(scorePtr);
        return it != scoreRevisions.end() ? it->second : 0;
    }

    QImage lookup(const ThumbnailCacheKey& key)
    {
        auto it = cache.find(key);
        if (it == cache.end()) {
            return QImage();
        }
        it->second.lruTick = ++lruTick;
        return it->second.image;
    }

    void store(const ThumbnailCacheKey& key, const QImage& img)
    {
        cache[key] = ThumbnailCacheEntry { img, ++lruTick };
        while (cache.size() > MAX_CACHED_THUMBNAILS) {
            auto oldest = cache.end();
            uint64_t minTick = UINT64_MAX;
            for (auto it = cache.begin(); it != cache.end(); ++it) {
                if (it->second.lruTick < minTick) {
                    minTick = it->second.lruTick;
                    oldest = it;
                }
            }
            if (oldest == cache.end()) {
                break;
            }
            cache.erase(oldest);
        }
    }
};
}

PageThumbnailView::PageThumbnailView(QQuickItem* parent)
    : QQuickPaintedItem(parent), muse::Injectable(muse::iocCtxForQmlObject(this))
{
    setMipmap(true);

    m_invalidateTimer.setSingleShot(true);
    m_invalidateTimer.setInterval(INVALIDATE_INTERVAL_MS);
    connect(&m_invalidateTimer, &QTimer::timeout, this, &PageThumbnailView::invalidate);

    connect(this, &QQuickItem::visibleChanged, this, [this]() {
        if (isVisible() && m_isDirty) {
            enqueueRender();
        }
    });
    connect(this, &QQuickItem::windowChanged, this, [this](QQuickWindow* win) {
        if (win && isVisible() && m_isDirty) {
            enqueueRender();
        }
    });
}

PageThumbnailView::~PageThumbnailView()
{
    if (m_notation) {
        m_notation->notationChanged().resetOnNotify(this);
    }
}

void PageThumbnailView::componentComplete()
{
    QQuickPaintedItem::componentComplete();

    globalContext()->currentNotationChanged().onNotify(this, [this]() {
        onCurrentNotationChanged();
    });

    onCurrentNotationChanged();
}

void PageThumbnailView::onCurrentNotationChanged()
{
    if (m_notation) {
        m_notation->notationChanged().resetOnNotify(this);
    }

    m_notation = globalContext()->currentNotation();
    if (m_notation) {
        const void* scorePtr = m_notation->elements() ? static_cast<const void*>(m_notation->elements()->msScore()) : nullptr;
        m_notation->notationChanged().onNotify(this, [this, scorePtr]() {
            ThumbnailScheduler::instance().bumpScoreRevision(scorePtr);
            if (!isVisible()) {
                m_isDirty = true;
                return;
            }
            m_invalidateTimer.start();
        });
    }

    invalidate();
}

int PageThumbnailView::pageIndex() const
{
    return m_pageIndex;
}

void PageThumbnailView::setPageIndex(int index)
{
    if (m_pageIndex == index) {
        return;
    }

    m_pageIndex = index;
    emit pageIndexChanged();

    invalidate();
}

void PageThumbnailView::geometryChange(const QRectF& newGeometry, const QRectF& oldGeometry)
{
    QQuickPaintedItem::geometryChange(newGeometry, oldGeometry);

    if (newGeometry.size() != oldGeometry.size()) {
        invalidate();
    }
}

void PageThumbnailView::invalidate()
{
    m_isDirty = true;
    if (!isVisible()) {
        return;
    }
    enqueueRender();
}

void PageThumbnailView::enqueueRender()
{
    if (!isVisible() || width() <= 0 || height() <= 0) {
        return;
    }

    // Fast path: check LRU cache immediately so scrolling the Pages sidebar is instant.
    INotationPtr notation = m_notation ? m_notation : globalContext()->currentNotation();
    if (notation && notation->elements()) {
        const void* scorePtr = notation->elements()->msScore();
        INotationPaintingPtr painting = notation->painting();
        if (scorePtr && painting && m_pageIndex >= 0 && m_pageIndex < painting->pageCount()) {
            INotationPainting::Options opt;
            opt.fromPage = m_pageIndex;
            opt.toPage = m_pageIndex;
            const muse::SizeF pageSizeInch = painting->pageSizeInch(opt);
            if (pageSizeInch.width() > 0) {
                const qreal pixelRatio = window() ? window()->effectiveDevicePixelRatio() : 1.0;
                const int dpi = std::max(MIN_RENDER_DPI, static_cast<int>(std::ceil(width() * pixelRatio / pageSizeInch.width())));
                const ThumbnailCacheKey key { scorePtr, ThumbnailScheduler::instance().scoreRevision(scorePtr), m_pageIndex, dpi };
                QImage cached = ThumbnailScheduler::instance().lookup(key);
                if (!cached.isNull()) {
                    m_image = cached;
                    m_isDirty = false;
                    update();
                    return;
                }
            }
        }
    }

    if (m_queued) {
        return;
    }
    m_queued = true;

    auto& sched = ThumbnailScheduler::instance();
    sched.queue.emplace_back(this);

    if (!sched.scheduled) {
        sched.scheduled = true;
        QTimer::singleShot(0, &PageThumbnailView::processRenderQueue);
    }
}

void PageThumbnailView::processRenderQueue()
{
    auto& s = ThumbnailScheduler::instance();
    s.scheduled = false;

    int budget = MAX_THUMBNAILS_PER_TICK;
    while (budget > 0 && !s.queue.empty()) {
        QPointer<PageThumbnailView> view = s.queue.front();
        s.queue.pop_front();
        if (!view) {
            continue;
        }
        view->m_queued = false;
        if (!view->isVisible() || !view->m_isDirty) {
            continue;
        }
        view->render();
        view->update();
        --budget;
    }

    if (!s.queue.empty()) {
        s.scheduled = true;
        QTimer::singleShot(0, &PageThumbnailView::processRenderQueue);
    }
}

void PageThumbnailView::render()
{
    m_image = QImage();
    m_isDirty = false;

    INotationPtr notation = m_notation ? m_notation : globalContext()->currentNotation();
    if (!notation || width() <= 0 || height() <= 0) {
        return;
    }

    INotationPaintingPtr painting = notation->painting();
    if (m_pageIndex < 0 || m_pageIndex >= painting->pageCount()) {
        return;
    }

    INotationPainting::Options options;
    options.fromPage = m_pageIndex;
    options.toPage = m_pageIndex;
    options.printPageBackground = false; // the picture is filled below

    const muse::SizeF pageSizeInch = painting->pageSizeInch(options);
    if (pageSizeInch.width() <= 0 || pageSizeInch.height() <= 0) {
        return;
    }

    const qreal pixelRatio = window() ? window()->effectiveDevicePixelRatio() : 1.0;
    const int dpi = std::max(MIN_RENDER_DPI, static_cast<int>(std::ceil(width() * pixelRatio / pageSizeInch.width())));
    options.deviceDpi = dpi;

    const void* scorePtr = notation->elements() ? static_cast<const void*>(notation->elements()->msScore()) : nullptr;
    const ThumbnailCacheKey key { scorePtr, ThumbnailScheduler::instance().scoreRevision(scorePtr), m_pageIndex, dpi };
    if (QImage cached = ThumbnailScheduler::instance().lookup(key); !cached.isNull()) {
        m_image = cached;
        return;
    }

    QImage image(std::lrint(pageSizeInch.width() * dpi), std::lrint(pageSizeInch.height() * dpi),
                 QImage::Format_ARGB32_Premultiplied);

    //! NOTE: the painting is scaled by the resolution of the picture
    image.setDotsPerMeterX(std::lrint((dpi * 1000) / mu::engraving::INCH));
    image.setDotsPerMeterY(std::lrint((dpi * 1000) / mu::engraving::INCH));
    image.fill(Qt::white);

    {
        muse::draw::Painter painter(&image, "pagethumbnail");
        painting->paintPng(&painter, options);
    }

    m_image = image;
    if (scorePtr) {
        ThumbnailScheduler::instance().store(key, image);
    }
}

void PageThumbnailView::paint(QPainter* painter)
{
    if (m_image.isNull()) {
        painter->fillRect(QRectF(0, 0, width(), height()), Qt::white);
        return;
    }

    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
    painter->drawImage(QRectF(0, 0, width(), height()), m_image);
}
