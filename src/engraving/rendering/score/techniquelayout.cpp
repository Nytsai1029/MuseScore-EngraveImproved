/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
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
#include "techniquelayout.h"

#include <algorithm>

#include "dom/staff.h"
#include "dom/symbol.h"
#include "dom/system.h"
#include "dom/textline.h"
#include "symbols/symboldrawing.h"

#include "alignmentlayout.h"
#include "autoplace.h"
#include "tlayout.h"

using namespace mu::engraving;
using namespace mu::engraving::rendering::score;

static constexpr double GAP = 0.5; // spatium, between a symbol and the line beside it

double TechniqueLayout::opticalCenterY(const Symbol* symbol)
{
    const SymbolDefinitionPtr definition = symbol->definition();
    return definition ? SymbolDrawing::opticalCenterY(definition->layers, SymbolDrawing::params(symbol)) : 0.0;
}

double TechniqueLayout::distanceFromStaff(const EngravingItem* item, const SymbolDefinitionPtr& definition)
{
    // From the edge of the staff line, like automatic placement
    const double halfLine = item->style().styleS(Sid::staffLineWidth).val() * 0.5;
    return ((definition ? definition->distance : 0.0) + halfLine) * item->spatium();
}

static bool isLaidOutAsAWhole(const Spanner* spanner)
{
    return spanner->isMusicShape() || (spanner->isTextLine() && toTextLine(spanner)->definition());
}

void TechniqueLayout::extendLayoutRange(const Score* score, Fraction& startTick, Fraction& endTick)
{
    for (bool isExtended = true; isExtended;) {
        isExtended = false;
        const Measure* first = score->tick2measure(startTick);
        const Measure* last = score->tick2measure(endTick);
        if (!first || !last) {
            return;
        }
        if (first->prevMeasure()) {
            first = first->prevMeasure(); // the layout begins there
        }
        // Those that only touch it belong to it too: they share a symbol
        for (const auto& interval : score->spannerMap().findOverlapping(first->tick().ticks(), last->endTick().ticks())) {
            const Spanner* spanner = interval.value;
            if (!isLaidOutAsAWhole(spanner)) {
                continue;
            }
            if (spanner->tick() < first->tick()) {
                startTick = spanner->tick();
                isExtended = true;
            }
            const Measure* end = score->tick2measure(spanner->tick2());
            if (end && end->tick() > last->tick()) {
                endTick = std::max(endTick, spanner->tick2());
                isExtended = true;
            }
        }
    }
}

bool TechniqueLayout::isInLayoutRange(const Spanner* spanner, const LayoutContext& ctx)
{
    if (!ctx.conf().isLinearMode()) {
        return true;
    }
    const Measure* last = spanner->score()->tick2measure(ctx.state().endTick());
    return spanner->tick2() >= ctx.state().startTick() && (!last || spanner->tick() <= last->endTick());
}

static double leftOf(const Symbol* symbol)
{
    return symbol->systemPos().x() + symbol->ldata()->bbox().left();
}

static double rightOf(const Symbol* symbol)
{
    return symbol->systemPos().x() + symbol->ldata()->bbox().right();
}

//! The symbol at an end of the line, unless it has another line on that side already
static Symbol* symbolAt(const TextLineSegment* segment, const Fraction& tick, bool isStart)
{
    std::vector<EngravingItem*> items;
    for (const SegmentType type : { SegmentType::ChordRest, SegmentType::TimeTick }) {
        const Segment* beat = segment->score()->tick2segment(tick, true, type);
        if (beat && beat->system() == segment->system()) { // not one that a multimeasure rest stands for
            items.insert(items.end(), beat->annotations().begin(), beat->annotations().end());
        }
    }
    for (EngravingItem* item : items) {
        Symbol* symbol = item->isSymbol() ? toSymbol(item) : nullptr;
        if (!symbol) {
            continue;
        }
        const EngravingItem* snapped = isStart ? symbol->ldata()->itemSnappedAfter() : symbol->ldata()->itemSnappedBefore();
        if ((!snapped || snapped == segment) && symbol->staffIdx() == segment->staffIdx() && symbol->definition()
            && symbol->placement() == segment->textLine()->placement() && symbol->visible() == segment->visible()) {
            return symbol;
        }
    }
    return nullptr;
}

//! Takes from the line what the symbols at its ends take up
static void fitBetweenSymbols(TextLineSegment* segment)
{
    const TextLine* line = segment->textLine();
    const double gap = GAP * segment->spatium();
    Symbol* before = segment->isSingleBeginType() ? symbolAt(segment, line->tick(), true) : nullptr;
    Symbol* after = segment->isSingleEndType() ? symbolAt(segment, line->tick2(), false) : nullptr;

    double left = segment->ldata()->pos().x();
    double right = left + segment->ipos2().x();
    if (before) {
        left = std::max(left, rightOf(before) + gap);
    }
    if (after) {
        right = leftOf(after) - gap;
    }
    segment->setPos2(PointF(right - left, segment->ipos2().y()));
    segment->mutldata()->setPosX(left);
    TLayout::layoutDefinedLineSegment(segment);

    if (right <= left) {
        return; // no room for a line: the symbols go their own ways
    }
    if (before) {
        segment->mutldata()->connectItemSnappedBefore(before);
    }
    if (after) {
        segment->mutldata()->connectItemSnappedAfter(after);
    }
}

//! Beside the staff, at the distance the definition asks for
static void placeAtStaff(TextLineSegment* segment)
{
    const RectF box = segment->ldata()->bbox();
    const double distance = TechniqueLayout::distanceFromStaff(segment, segment->textLine()->definition());
    const double staffHeight = segment->staff() ? segment->staff()->staffHeight(segment->tick()) : 0.0;
    segment->mutldata()->setPosY(segment->textLine()->placeAbove() ? -distance - box.bottom() : staffHeight + distance - box.top());
}

void TechniqueLayout::layout(System* system, const std::vector<Symbol*>& symbols, const std::vector<Spanner*>& lines, LayoutContext& ctx)
{
    std::vector<EngravingItem*> toAlign;

    for (Symbol* symbol : symbols) {
        symbol->mutldata()->disconnectSnappedItems();
        TLayout::layoutItem(symbol, ctx);
    }

    std::vector<TextLineSegment*> segments;
    for (Spanner* line : lines) {
        if (!isInLayoutRange(line, ctx)) {
            // Its symbols and the notes are not laid out now: it only moves with them to the left or right
            const double y = line->segmentsEmpty() ? 0.0 : line->frontSegment()->ldata()->pos().y();
            TextLineSegment* segment = toTextLineSegment(TLayout::layoutSystem(line, system, ctx));
            fitBetweenSymbols(segment);
            segment->mutldata()->setPosY(y);
            continue;
        }
        TextLineSegment* segment = toTextLineSegment(TLayout::layoutSystem(line, system, ctx));
        segment->mutldata()->disconnectSnappedItems();
        segments.push_back(segment);
    }
    for (TextLineSegment* segment : segments) {
        fitBetweenSymbols(segment);
        placeAtStaff(segment);
    }

    for (Symbol* symbol : symbols) {
        const SymbolDefinitionPtr definition = symbol->definition();
        if (!definition || !definition->avoidsCollisions) {
            Autoplace::setOffsetChanged(symbol, symbol->mutldata(), false);
            continue;
        }
        Autoplace::autoplaceSegmentElement(symbol, symbol->mutldata());
        if (symbol->autoplace()) {
            toAlign.push_back(symbol);
        }
    }
    for (TextLineSegment* segment : segments) {
        if (!segment->textLine()->definition()->avoidsCollisions) {
            Autoplace::setOffsetChanged(segment, segment->mutldata(), false);
            continue;
        }
        Autoplace::autoplaceSpannerSegment(segment, segment->mutldata(), segment->spatium());
        const staff_idx_t staffIdx = segment->effectiveStaffIdx();
        if (segment->autoplace() && segment->addToSkyline() && staffIdx != muse::nidx) {
            system->staff(staffIdx)->skyline().add(segment->shape().translate(segment->pos()));
            toAlign.push_back(segment);
        }
    }

    AlignmentLayout::alignItemsWithTheirSnappingChain(toAlign, system);
}
