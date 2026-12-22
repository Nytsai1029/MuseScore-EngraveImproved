/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore BVBA and others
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
#include <gtest/gtest.h>

#include <memory>

#include <QImage>
#include <QPainter>
#include <QQuickItem>
#include <QQuickWindow>
#include <QThread>

#include "draw/painter.h"

#include "view/scoretilecache.h"

using namespace mu::notation;

namespace {
constexpr int VIEW_WIDTH = 1500;
constexpr int VIEW_HEIGHT = 1000;
constexpr int TILE_PAINT_MSEC = 3;

const QColor CANVAS(255, 255, 255);
const QColor SCORE(20, 40, 60);

//! NOTE A view whose score is one colour all over, so that a missing tile is a hole in the picture
class TileItem : public QQuickItem
{
public:
    TileItem()
    {
        setFlag(ItemHasContents);
        setSize(QSizeF(VIEW_WIDTH, VIEW_HEIGHT));

        params.isInited = true;
        params.viewWidth = VIEW_WIDTH;
        params.viewHeight = VIEW_HEIGHT;
        params.tx = -40.0;
        params.ty = -30.0;
        params.bgColorTop = CANVAS;
        params.paintScoreTile = [this](muse::draw::Painter* painter, const muse::RectF& rect) {
            ++paintedTiles;
            QThread::msleep(TILE_PAINT_MSEC);
            painter->fillRect(rect, muse::draw::Color::fromQColor(scoreColor));
        };
    }

    QSGNode* updatePaintNode(QSGNode* oldNode, UpdatePaintNodeData*) override
    {
        params.dpr = window()->effectiveDevicePixelRatio();
        return cache.sync(oldNode, window(), params);
    }

    ScoreTileCache cache;
    ScoreTileCache::SyncParams params;
    int paintedTiles = 0;
    QColor scoreColor = SCORE;
};
}

class Notation_ScoreTileCacheTests : public ::testing::Test
{
public:
    static void SetUpTestSuite()
    {
        QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    }

    void SetUp() override
    {
        m_window = std::make_unique<QQuickWindow>();
        m_window->resize(VIEW_WIDTH, VIEW_HEIGHT);
        m_item = new TileItem();
        m_item->setParentItem(m_window->contentItem());
    }

    //! NOTE Draws one frame and returns how many tiles have been painted for it
    int drawFrame()
    {
        const int before = m_item->paintedTiles;
        m_item->update();
        m_picture = m_window->grabWindow();
        return m_item->paintedTiles - before;
    }

    bool hasHole() const
    {
        for (int y = 2; y < m_picture.height() - 2; y += 7) {
            for (int x = 2; x < m_picture.width() - 2; x += 7) {
                if (m_picture.pixelColor(x, y).red() > 128) {
                    return true;
                }
            }
        }
        return false;
    }

    std::unique_ptr<QQuickWindow> m_window;
    TileItem* m_item = nullptr;
    QImage m_picture;
};

TEST_F(Notation_ScoreTileCacheTests, SharpTilesReplaceScaledOnesAllAtOnce)
{
    //! [GIVEN] The score is on screen
    const int allTiles = drawFrame();
    ASSERT_GE(allTiles, 6);
    ASSERT_FALSE(m_picture.isNull());
    ASSERT_FALSE(hasHole());
    EXPECT_FALSE(m_item->cache.needsMoreFrames());

    //! [WHEN] It is zoomed in
    m_item->params.scaling = 1.25;
    m_item->params.interactiveZoom = true;

    //! [THEN] The tiles which are there are scaled, and nothing is painted
    EXPECT_EQ(drawFrame(), 0);
    EXPECT_FALSE(hasHole());

    //! [WHEN] The zoom is over
    m_item->params.interactiveZoom = false;

    //! [THEN] The sharp tiles are painted a few in each frame, while the scaled ones stay without a hole
    int frames = 0;
    int painted = 0;
    do {
        const int inFrame = drawFrame();
        EXPECT_LE(inFrame, 2);
        EXPECT_FALSE(hasHole()) << "frame " << frames;
        painted += inFrame;
        ++frames;
    } while (m_item->cache.needsMoreFrames() && frames < 100);

    EXPECT_GE(painted, 6);
    EXPECT_GE(frames, 4);
    EXPECT_FALSE(m_item->cache.needsMoreFrames());

    //! [THEN] Nothing is left to paint
    EXPECT_EQ(drawFrame(), 0);
    EXPECT_FALSE(hasHole());
}

TEST_F(Notation_ScoreTileCacheTests, NoTileIsPaintedForAZoomWhichGoesOn)
{
    drawFrame();
    m_item->params.scaling = 1.25;
    m_item->params.interactiveZoom = true;
    drawFrame();

    //! [GIVEN] The sharp tiles are on their way
    m_item->params.interactiveZoom = false;
    drawFrame();
    ASSERT_TRUE(m_item->cache.needsMoreFrames());

    //! [WHEN] The zoom goes on
    m_item->params.interactiveZoom = true;
    m_item->params.scaling = 1.4;

    //! [THEN] The scaled tiles are still there, and no time is spent on others
    EXPECT_EQ(drawFrame(), 0);
    EXPECT_FALSE(hasHole());
    EXPECT_FALSE(m_item->cache.needsMoreFrames());
}

TEST_F(Notation_ScoreTileCacheTests, FarZoomDoesNotPaintAllTilesInOneFrame)
{
    const int allTiles = drawFrame();

    //! [WHEN] The score is zoomed in more than the scaled tiles are good for
    m_item->params.interactiveZoom = true;
    m_item->params.scaling = 3.0;

    int frames = 0;
    do {
        EXPECT_LT(drawFrame(), allTiles);
        EXPECT_FALSE(hasHole()) << "frame " << frames;
        ++frames;
    } while (m_item->cache.needsMoreFrames() && frames < 100);

    //! [THEN] They have been replaced on the way
    EXPECT_GE(frames, 4);
    EXPECT_FALSE(m_item->cache.needsMoreFrames());
}

TEST_F(Notation_ScoreTileCacheTests, EditIsShownAtOnce)
{
    const int allTiles = drawFrame();
    m_item->params.scaling = 1.25;
    m_item->params.interactiveZoom = true;
    drawFrame();
    m_item->params.interactiveZoom = false;
    drawFrame();
    ASSERT_TRUE(m_item->cache.needsMoreFrames());

    //! [WHEN] The score is changed while the sharp tiles are on their way
    m_item->cache.invalidateRect(muse::RectF(100.0, 100.0, 50.0, 50.0));

    //! [THEN] The next frame has the new score, and nothing from before
    EXPECT_GE(drawFrame(), allTiles / 2);
    EXPECT_FALSE(m_item->cache.needsMoreFrames());
    EXPECT_FALSE(hasHole());
}

TEST_F(Notation_ScoreTileCacheTests, EditDuringAFarZoomLeavesNoOldTile)
{
    drawFrame();

    //! [GIVEN] New tiles are on their way during a far zoom
    m_item->params.interactiveZoom = true;
    m_item->params.scaling = 3.0;
    const int before = drawFrame();
    ASSERT_GE(before, 1);
    ASSERT_TRUE(m_item->cache.needsMoreFrames());

    //! [WHEN] The whole score gets another colour
    m_item->scoreColor = QColor(90, 20, 20);
    m_item->cache.invalidateRect(muse::RectF(-1000.0, -1000.0, 4000.0, 4000.0));

    int frames = 0;
    do {
        drawFrame();
        ++frames;
    } while (m_item->cache.needsMoreFrames() && frames < 100);

    //! [THEN] No tile from before the change is left
    EXPECT_FALSE(hasHole());
    for (int y = 2; y < m_picture.height() - 2; y += 7) {
        for (int x = 2; x < m_picture.width() - 2; x += 7) {
            ASSERT_GT(m_picture.pixelColor(x, y).red(), 60) << x << " " << y;
        }
    }
}
