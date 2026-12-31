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
#include "linemiddletextlayout.h"

#include <algorithm>
#include <cmath>

#include "dom/measure.h"
#include "dom/segment.h"
#include "dom/system.h"
#include "dom/text.h"
#include "dom/textlinebase.h"
#include "style/style.h"

using namespace mu::engraving;
using namespace mu::engraving::rendering::score;

//! How much the gaps between the dashes may differ from what is set, so that the dashes reach the texts on all sides
static constexpr double GAP_TOLERANCE = 0.1;

//---------------------------------------------------------
//   The music
//---------------------------------------------------------

std::vector<LineMiddleTextLayout::Beat> LineMiddleTextLayout::beatsOf(const System* system)
{
    std::vector<Beat> beats;
    for (const MeasureBase* measure : system->measures()) {
        if (!measure->isMeasure()) {
            continue;
        }
        for (const Segment& segment : toMeasure(measure)->segments()) {
            if (segment.isChordRestType() && segment.enabled()) {
                beats.push_back({ segment.tick(), measure->x() + segment.x() });
            }
        }
    }
    beats.push_back({ system->endTick(), system->endingXForOpenEndedLines() });
    return beats;
}

double LineMiddleTextLayout::xOfTick(const std::vector<Beat>& beats, const Fraction& tick)
{
    for (size_t i = 0; i < beats.size(); ++i) {
        const Beat& b = beats[i];
        if (i == 0 ? tick <= b.tick : tick == b.tick) {
            return b.x;
        }
        if (tick < b.tick) {
            const Beat& a = beats[i - 1];
            return a.x + (b.x - a.x) * ((tick - a.tick) / (b.tick - a.tick)).toDouble();
        }
    }
    return beats.back().x;
}

Fraction LineMiddleTextLayout::tickAtX(const std::vector<Beat>& beats, double x, double snapDistance)
{
    if (x <= beats.front().x) {
        return beats.front().tick;
    }
    for (size_t i = 1; i < beats.size(); ++i) {
        const Beat& a = beats[i - 1];
        const Beat& b = beats[i];
        if (x > b.x && i + 1 < beats.size()) {
            continue;
        }
        if (x - a.x <= snapDistance && x - a.x <= b.x - x) {
            return a.tick;
        }
        if (b.x - x <= snapDistance) {
            return b.tick;
        }
        const double part = (x - a.x) / (b.x - a.x);
        return a.tick + Fraction::fromTicks(static_cast<int>(std::lround(part * (b.tick - a.tick).ticks())));
    }
    return beats.back().tick;
}

//! A styled offset only gets there after this layout
static double offsetXOf(const TextLineBaseSegment* item)
{
    return item->isStyled(Pid::OFFSET) ? item->textLineBase()->propertyDefault(Pid::OFFSET).value<PointF>().x() : item->offset().x();
}

double LineMiddleTextLayout::shiftOf(const TextLineBaseSegment* item)
{
    const double start = offsetXOf(item);
    const double end = start + item->userOff2().x();
    if (start * end <= 0.0) {
        return 0.0;
    }
    return std::abs(start) < std::abs(end) ? start : end;
}

//---------------------------------------------------------
//   The texts
//---------------------------------------------------------

void LineMiddleTextLayout::updateTexts(TextLineBaseSegment* item)
{
    item->setLinePieces({}, 0.0);
    const TextLineBase* line = item->textLineBase();
    std::vector<size_t> indices;
    if (line->hasMiddleTexts()) {
        const System* system = item->system();
        const bool isInMusic = system && system->firstMeasure();
        const std::vector<Fraction> ticks = isInMusic ? line->middleTextTicks() : std::vector<Fraction>();
        for (size_t i = 0; i < line->middleTexts().size(); ++i) {
            const bool isHere = !isInMusic
                                || ((item->isSingleBeginType() || ticks[i] >= system->firstMeasure()->tick())
                                    && (item->isSingleEndType() || ticks[i] < system->endTick()));
            if (isHere && !line->middleTexts()[i].text.empty()) {
                indices.push_back(i);
            }
        }
    }
    item->setMiddleTexts(indices);
}

void LineMiddleTextLayout::makeRoomForEndText(TextLineBaseSegment* item)
{
    const TextLineBase* line = item->textLineBase();
    const System* system = item->system();
    if (!line->hasMiddleTexts() || item->endText()->empty() || !system || !system->firstMeasure()) {
        return;
    }
    const double gap = line->absoluteFromSpatium(line->gapBetweenTextAndLine());
    double limit = system->endingXForOpenEndedLines();
    const EngravingItem* next = item->ldata()->itemSnappedAfter();
    if (next && next->findAncestor(ElementType::SYSTEM) == system) {
        limit = std::min(limit, next->pageX() - system->pageX() + next->ldata()->bbox().left() - gap);
    }
    const double afterBeginText = item->text()->empty() ? 0.0 : item->text()->ldata()->bbox().right() + gap;
    const double end = limit - item->ldata()->pos().x() - item->endText()->ldata()->bbox().right();
    item->rpos2().setX(std::min(item->ipos2().x(), std::max(end, afterBeginText)));
}

static double baselineOf(const Text* text)
{
    const std::vector<TextBlock>& blocks = text->ldata()->blocks;
    return blocks.empty() ? 0.0 : blocks.front().y();
}

double LineMiddleTextLayout::hyphenHeight(const Text* text)
{
    const muse::draw::FontMetrics metrics = text->fontMetrics();
    const double height = -metrics.boundingRect(u"-").center().y();
    return height > 0.0 ? height : 0.5 * metrics.xHeight();
}

void LineMiddleTextLayout::placeTexts(TextLineBaseSegment* item, double left, double right)
{
    const std::vector<TextLineBaseSegment::MiddleText>& texts = item->middleTexts();
    if (texts.empty()) {
        return;
    }
    const TextLineBase* line = item->textLineBase();
    const double gap = line->absoluteFromSpatium(line->gapBetweenTextAndLine());
    const size_t count = texts.size();
    std::vector<RectF> boxes;
    double textWidth = 0.0;
    for (const TextLineBaseSegment::MiddleText& middle : texts) {
        boxes.push_back(middle.text->ldata()->bbox());
        textWidth += boxes.back().width() + 2.0 * gap;
    }

    // Of the left edges
    std::vector<double> x(count);
    const System* system = item->system();
    if (system && system->firstMeasure()) {
        const std::vector<Fraction> ticks = line->middleTextTicks();
        const std::vector<Beat> beats = beatsOf(system);
        const double origin = item->ldata()->pos().x() + offsetXOf(item) - shiftOf(item);
        for (size_t i = 0; i < count; ++i) {
            x[i] = xOfTick(beats, ticks[texts[i].index]) - origin + boxes[i].left();
        }
    } else {
        // There is no music around it: all pieces of the line are as long
        const double piece = std::max(0.0, right - left - textWidth) / double(count + 1);
        double next = left;
        for (size_t i = 0; i < count; ++i) {
            x[i] = next + piece + gap;
            next = x[i] + boxes[i].width() + gap;
        }
    }

    double limit = right;
    for (size_t i = count; i-- > 0;) {
        x[i] = std::min(x[i], limit - boxes[i].width());
        limit = x[i] - gap;
    }
    limit = left;
    for (size_t i = 0; i < count; ++i) {
        x[i] = std::max(x[i], limit);
        limit = x[i] + boxes[i].width() + gap;
    }

    // All texts of the line stand on one baseline, however each of them alone would be aligned
    const Text* reference = item->text()->empty() ? texts.front().text : item->text();
    auto toBaseline = [reference](const Text* text) { return baselineOf(reference) - baselineOf(text); };
    if (!item->endText()->empty()) {
        item->endText()->mutldata()->moveY(toBaseline(item->endText()));
    }

    const PointF end = item->pos2();
    for (size_t i = 0; i < count; ++i) {
        const double originX = x[i] - boxes[i].left();
        const double y = line->diagonal() && !muse::RealIsNull(end.x()) ? end.y() * originX / end.x() : 0.0;
        texts[i].text->mutldata()->setPos(originX, y + toBaseline(texts[i].text));
        item->mutldata()->addBbox(boxes[i].translated(texts[i].text->pos()));
    }
}

//---------------------------------------------------------
//   The line
//---------------------------------------------------------

static double lengthOf(const LineF& line)
{
    return std::hypot(line.p2().x() - line.p1().x(), line.p2().y() - line.p1().y());
}

//! What is left of the line if there are dashes at both of its ends, and between them as many as there is room for
static double restOf(double length, double dash, double period)
{
    return length - dash - std::floor((length - dash) / period + 1e-6) * period;
}

//! From dash to dash: near to what is set, and so that as little as possible is left of all pieces
static double commonPeriod(const std::vector<LineF>& pieces, double dash, double period)
{
    auto badness = [&](double tried) {
        double sum = 0.0;
        for (const LineF& piece : pieces) {
            const double rest = lengthOf(piece) < dash ? 0.0 : restOf(lengthOf(piece), dash, tried);
            sum += rest * rest;
        }
        return sum;
    };
    double best = period;
    double least = badness(period);
    for (const LineF& piece : pieces) {
        const double length = lengthOf(piece) - dash;
        for (int n = std::max(1, int(std::ceil(length / (period * (1.0 + GAP_TOLERANCE)))));
             n <= length / (period * (1.0 - GAP_TOLERANCE)); ++n) {
            const double tried = length / n;
            const double sum = badness(tried);
            if (sum < least) {
                best = tried;
                least = sum;
            }
        }
    }
    return best;
}

void LineMiddleTextLayout::breakLine(TextLineBaseSegment* item)
{
    if (item->middleTexts().empty() || item->npoints() < 2) {
        return;
    }
    const TextLineBase* line = item->textLineBase();
    const double gap = line->absoluteFromSpatium(line->gapBetweenTextAndLine());
    const bool isSolid = line->lineStyle() == LineType::SOLID;

    // As in TDraw::drawTextLineBaseSegment: some hooks are lines of their own, others are one with the line
    int first = 0;
    int last = item->npoints() - 1;
    const bool hasStartHook = item->isSingleBeginType() && line->beginHookType() != HookType::NONE;
    const bool hasEndHook = item->isSingleEndType() && line->endHookType() != HookType::NONE;
    const bool isStartHookJoined = hasStartHook && isSolid && line->beginHookType() != HookType::HOOK_90T;
    const bool isEndHookJoined = hasEndHook && isSolid && line->endHookType() != HookType::HOOK_90T;
    first += isStartHookJoined ? 1 : hasStartHook ? 2 : 0;
    last -= isEndHookJoined ? 1 : hasEndHook ? 2 : 0;
    const PointF start = item->points()[first];
    const PointF end = item->points()[last];

    auto at = [&](double x) {
        const double width = end.x() - start.x();
        return muse::RealIsNull(width) ? start : start + (end - start) * ((x - start.x()) / width);
    };
    std::vector<LineF> pieces;
    double from = start.x();
    for (const TextLineBaseSegment::MiddleText& middle : item->middleTexts()) {
        const RectF box = middle.text->ldata()->bbox().translated(middle.text->pos());
        pieces.emplace_back(at(from), at(std::max(from, std::min(box.left() - gap, end.x()))));
        from = std::max(from, box.right() + gap);
    }
    pieces.emplace_back(at(std::min(from, end.x())), end);

    std::vector<PolygonF> drawn;
    double dashGap = 0.0;
    const double lineWidth = line->absoluteFromSpatium(line->lineWidth());
    if (isSolid || lineWidth <= 0.0) {
        for (size_t i = 0; i < pieces.size(); ++i) {
            PolygonF piece;
            if (i == 0 && isStartHookJoined) {
                piece << item->points()[0];
            }
            piece << pieces[i].p1() << pieces[i].p2();
            if (i + 1 == pieces.size() && isEndHookJoined) {
                piece << item->points()[item->npoints() - 1];
            }
            if (piece.size() > 2 || lengthOf(pieces[i]) > lineWidth) {
                drawn.push_back(piece);
            }
        }
    } else {
        static constexpr double DOT = 0.01; // see TDraw
        const bool isDotted = line->lineStyle() == LineType::DOTTED;
        const double dash = lineWidth * (isDotted ? DOT : line->dashLineLen());
        const double nominalGap = lineWidth * (isDotted ? line->style().styleD(Sid::lineDottedGapLen) : line->dashGapLen());
        const double period = commonPeriod(pieces, dash, std::max(dash + nominalGap, 0.1 * lineWidth));
        dashGap = (period - dash) / lineWidth;

        // What is left of a piece goes to the side of a text, or is shared by two of them
        auto isBesideLine = [](TextPlace place) { return place == TextPlace::AUTO || place == TextPlace::LEFT; };
        const bool isTextAtStart = !item->text()->empty() && !hasStartHook
                                   && isBesideLine(item->isSingleBeginType() ? line->beginTextPlace() : line->continueTextPlace());
        const bool isTextAtEnd = !item->endText()->empty() && !hasEndHook && isBesideLine(line->endTextPlace());
        for (size_t i = 0; i < pieces.size(); ++i) {
            const double length = lengthOf(pieces[i]);
            if (length < dash) {
                continue;
            }
            const bool isFixedAtStart = i == 0 && !isTextAtStart;
            const bool isFixedAtEnd = i + 1 == pieces.size() && !isTextAtEnd;
            const double rest = restOf(length, dash, period);
            const double before = isFixedAtStart ? 0.0 : isFixedAtEnd ? rest : 0.5 * rest;
            const PointF direction = (pieces[i].p2() - pieces[i].p1()) * (1.0 / length);
            PolygonF piece;
            piece << pieces[i].p1() + direction * before << pieces[i].p1() + direction * (before + length - rest);
            drawn.push_back(piece);
        }
    }
    item->setLinePieces(drawn, dashGap);
}
