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
#include "paint.h"

#include <algorithm>
#include <cstdint>

#include "draw/painter.h"
#include "dom/score.h"
#include "dom/page.h"
#include "dom/engravingitem.h"

#include "tdraw.h"
#include "debugpaint.h"

#include "log.h"

using namespace muse::draw;
using namespace mu::engraving;
using namespace mu::engraving::rendering::score;

void Paint::paintScore(Painter* painter, Score* score, const IScoreRenderer::PaintOptions& opt)
{
    TRACEFUNC;
    if (!score) {
        return;
    }

    const std::vector<Page*>& pages = score->pages();
    if (pages.empty()) {
        return;
    }

    //! NOTE This is DPI of paint device,  ex screen, image, printer and etc.
    //! Should be set, but if not set, we will use our default DPI.
    const int DEVICE_DPI = opt.deviceDpi > 0 ? opt.deviceDpi : mu::engraving::DPI;

    //! NOTE Depending on the view mode,
    //! if the view mode is PAGE, then this is one page size (ex A4),
    //! if someone a continuous mode, then this is the size of the entire score.
    SizeF pageSize = pageSizeInch(score);

    // Setup Painter
    painter->setAntialiasing(true);

    //! NOTE To draw on the screen, no need to adjust the viewport,
    //! to draw on others (pdf, png, printer), we need to set the viewport
    if (opt.isSetViewport) {
        painter->setViewport(RectF(0.0, 0.0, std::lrint(pageSize.width() * DEVICE_DPI), std::lrint(pageSize.height() * DEVICE_DPI)));
        painter->setWindow(RectF(0.0, 0.0, std::lrint(pageSize.width() * engraving::DPI), std::lrint(pageSize.height() * engraving::DPI)));
    }

    // Setup score draw system
    mu::engraving::MScore::pixelRatio = mu::engraving::DPI / DEVICE_DPI;
    mu::engraving::MScore::pdfPrinting = opt.isPrinting;

    const bool wasPrinting = score->printing();
    score->setPrinting(opt.isPrinting);

    // Setup page counts
    int fromPage = opt.fromPage >= 0 ? opt.fromPage : 0;
    int toPage = (opt.toPage >= 0 && opt.toPage < int(pages.size())) ? opt.toPage : (int(pages.size()) - 1);

    const bool hasFrameRect = opt.frameRect.isValid();
    const bool isVerticalPageLayout = (pages.size() > 1)
                                      && (pages[1]->pos().y() > pages[0]->pos().y())
                                      && (pages[1]->pos().x() == pages[0]->pos().x());

    if (hasFrameRect && opt.trimMarginPixelSize < 0 && (toPage - fromPage) > 16) {
        auto beginIt = pages.begin() + fromPage;
        auto endIt = pages.begin() + toPage + 1;
        if (isVerticalPageLayout) {
            auto it = std::lower_bound(beginIt, endIt, opt.frameRect.top(), [](const Page* p, double frameTop) {
                return (p->ldata()->bbox().bottom() + p->pos().y()) < frameTop;
            });
            fromPage = static_cast<int>(it - pages.begin());
        } else {
            auto it = std::lower_bound(beginIt, endIt, opt.frameRect.left(), [](const Page* p, double frameLeft) {
                return (p->ldata()->bbox().right() + p->pos().x()) < frameLeft;
            });
            fromPage = static_cast<int>(it - pages.begin());
        }
    }

    for (int copy = 0; copy < opt.copyCount; ++copy) {
        bool firstPage = true;
        for (int pi = fromPage; pi <= toPage; ++pi) {
            Page* page = pages.at(pi);

            PointF pagePos = page->pos();
            RectF pageRect = page->ldata()->bbox();

            //! NOTE Trim page margins, if need
            if (opt.trimMarginPixelSize >= 0) {
                double trimMargin = static_cast<double>(opt.trimMarginPixelSize);
                pageRect = page->tbbox().adjusted(-trimMargin, -trimMargin, trimMargin, trimMargin);
            }

            //! NOTE Check draw rect, usually for optimisation drawing on screen (draw only what we see)
            RectF drawRect;
            RectF pageAbsRect = pageRect.translated(pagePos);
            if (hasFrameRect) {
                if (isVerticalPageLayout) {
                    if (pageAbsRect.bottom() < opt.frameRect.top()) {
                        continue;
                    }

                    if (pageAbsRect.top() > opt.frameRect.bottom()) {
                        break;
                    }

                    if (pageAbsRect.right() < opt.frameRect.left() || pageAbsRect.left() > opt.frameRect.right()) {
                        continue;
                    }
                } else {
                    if (pageAbsRect.right() < opt.frameRect.left()) {
                        continue;
                    }

                    if (pageAbsRect.left() > opt.frameRect.right()) {
                        break;
                    }

                    if (pageAbsRect.bottom() < opt.frameRect.top() || pageAbsRect.top() > opt.frameRect.bottom()) {
                        continue;
                    }
                }

                drawRect = opt.frameRect;
            } else {
                drawRect = pageAbsRect;
            }

            //! NOTE Notify about new page (usually for paged paint device, ex pdf, printer)
            if (!firstPage) {
                if (opt.onNewPage) {
                    opt.onNewPage();
                }
            }
            firstPage = false;

            painter->beginObject("page_" + std::to_string(pi));

            if (opt.isPrinting && painter->hasClipping()) {
                // prevent elements from being drawn off the edge of the page (e.g. too many staves),
                // for now only in "Publish" mode (opt.isPrinting == true)
                painter->setClipRect(pageAbsRect.intersected(drawRect));
            }

            if (opt.isMultiPage) {
                painter->translate(pagePos);
            } else if (opt.trimMarginPixelSize >= 0) {
                painter->translate(-pageRect.topLeft());
            }

            // Draw page sheet
            if (opt.onPaintPageSheet) {
                opt.onPaintPageSheet(painter, page, pageRect);
            } else if (opt.printPageBackground) {
                painter->fillRect(pageRect, Color::WHITE);
            }

            // Draw page elements
            bool disableClipping = false;

            if (!painter->hasClipping()) {
                painter->setClipping(true);
                painter->setClipRect(pageRect);
                disableClipping = true;
            }

            std::vector<EngravingItem*> elements = page->items(drawRect.translated(-pagePos));
            paintItemsInPlace(*painter, elements);
            //DebugPaint::paintPageTree(*painter, page);

            if (disableClipping) {
                painter->setClipping(false);
            }

            if (!opt.isPrinting) {
                DebugPaint::paintPageDebug(*painter, page, elements);
            }

            painter->endObject(); // page

            if (opt.isMultiPage) {
                painter->translate(-pagePos);
            } else if (opt.trimMarginPixelSize >= 0) {
                painter->translate(pageRect.topLeft());
            }

            if ((copy + 1) < opt.copyCount) {
                //! NOTE Notify about new page (usually for paged paint device, ex pdf, printer)
                //! for next copy
                if (opt.onNewPage) {
                    opt.onNewPage();
                }
            }
        }
    }

    score->setPrinting(wasPrinting);
}

SizeF Paint::pageSizeInch(const Score* score)
{
    if (!score) {
        return SizeF();
    }

    //! NOTE If now it is not PAGE view mode,
    //! then the page sizes will differ from the standard sizes (in PAGE view mode)
    if (score->npages() > 0) {
        const Page* page = score->pages().front();
        return SizeF(page->ldata()->bbox().width() / mu::engraving::DPI, page->ldata()->bbox().height() / mu::engraving::DPI);
    }

    return SizeF(score->style().styleD(Sid::pageWidth), score->style().styleD(Sid::pageHeight));
}

SizeF Paint::pageSizeInch(const Score* score, const IScoreRenderer::PaintOptions& opt)
{
    if (!score) {
        return SizeF();
    }

    int pageNo = opt.fromPage >= 0 ? opt.fromPage : 0;
    if (pageNo >= int(score->npages())) {
        return SizeF();
    }

    const Page* page = score->pages().at(pageNo);

    RectF pageRect = page->ldata()->bbox();

    //! NOTE Trim page margins, if need
    if (opt.trimMarginPixelSize >= 0) {
        double trimMargin = static_cast<double>(opt.trimMarginPixelSize);
        pageRect = page->tbbox().adjusted(-trimMargin, -trimMargin, trimMargin, trimMargin);
    }

    return pageRect.size() / mu::engraving::DPI;
}

void Paint::paintItem(Painter& painter, const EngravingItem* item)
{
    if (item->ldata()->isSkipDraw()) {
        return;
    }
    item->itemDiscovered = false;
    PointF itemPosition(item->pagePos());

    painter.translate(itemPosition);
    TDraw::drawItem(item, &painter);
    painter.translate(-itemPosition);
}

namespace {
struct PaintSortEntry {
    int z = 0;
    uint8_t flags = 0; // bit 1: selected, bit 0: visible (matches elementLessThan ordering)
    track_idx_t track = 0;
    const EngravingItem* item = nullptr;
};

void sortAndPaint(Painter& painter, const std::vector<EngravingItem*>& items)
{
    std::vector<PaintSortEntry> sorted;
    sorted.reserve(items.size());
    for (const EngravingItem* item : items) {
        if (!item->isInteractionAvailable()) {
            continue;
        }
        const uint8_t flags = static_cast<uint8_t>((item->selected() ? 2u : 0u) | (item->visible() ? 1u : 0u));
        sorted.push_back({ item->z(), flags, item->track(), item });
    }

    std::sort(sorted.begin(), sorted.end(), [](const PaintSortEntry& a, const PaintSortEntry& b) {
        if (a.z != b.z) {
            return a.z < b.z;
        }
        if (a.flags != b.flags) {
            return a.flags < b.flags;
        }
        return a.track < b.track;
    });

    for (const PaintSortEntry& entry : sorted) {
        Paint::paintItem(painter, entry.item);
    }
}
}

void Paint::paintItems(Painter& painter, const std::vector<EngravingItem*>& items)
{
    TRACEFUNC;
    sortAndPaint(painter, items);
}

void Paint::paintItemsInPlace(Painter& painter, std::vector<EngravingItem*>& items)
{
    TRACEFUNC;
    sortAndPaint(painter, items);
}
