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
#include "linemiddletextdrag.h"

#include <cfloat>
#include <cmath>

#include "../rendering/score/linemiddletextlayout.h"

#include "musicshapedrag.h"
#include "score.h"
#include "staff.h"
#include "system.h"
#include "text.h"

using namespace mu::engraving;
using rendering::score::LineMiddleTextLayout;

//! A text that is this near to a beat is meant to stand on it, unless it was moved by no more than that (sp)
static constexpr double SNAP_DISTANCE = 0.3;

static const Text* textOf(const TextLineBaseSegment* segment, size_t index)
{
    for (const TextLineBaseSegment::MiddleText& middle : segment->middleTexts()) {
        if (middle.index == index) {
            return middle.text;
        }
    }
    return nullptr;
}

LineMiddleTextDrag::LineMiddleTextDrag(TextLineBaseSegment* segment, size_t index)
    : m_line(segment->textLineBase()), m_segment(segment), m_index(index), m_before(m_line->middleTexts()),
    m_placed(m_line->placedMiddleTexts())
{
    const Text* text = textOf(segment, index);
    IF_ASSERT_FAILED(text) {
        return;
    }
    m_start = segment->canvasPos() + text->pos();
}

//! The one of the system nearest to that height
TextLineBaseSegment* LineMiddleTextDrag::segmentAt(const PointF& pos) const
{
    auto distance = [&](const SpannerSegment* segment) {
        // Pages can be side by side
        const System* system = segment->system();
        const double left = system->canvasPos().x();
        const double right = left + system->ldata()->bbox().width();
        const double dx = std::max({ left - pos.x(), pos.x() - right, 0.0 });
        return dx + std::abs(segment->canvasPos().y() - pos.y());
    };
    TextLineBaseSegment* nearest = m_segment;
    for (SpannerSegment* segment : m_line->spannerSegments()) {
        if (segment->system() && distance(segment) < distance(nearest)) {
            nearest = static_cast<TextLineBaseSegment*>(segment);
        }
    }
    return nearest;
}

void LineMiddleTextDrag::moveBy(const PointF& delta)
{
    m_delta += delta;
    const PointF target = m_start + m_delta;
    TextLineBaseSegment* segment = segmentAt(target);
    const System* system = segment->system();
    if (!system || !system->firstMeasure()) {
        return;
    }

    const double x = target.x() - system->canvasPos().x() - LineMiddleTextLayout::shiftOf(segment);
    const double snapDistance = SNAP_DISTANCE * m_line->spatium();
    m_hasLeft = m_hasLeft || std::abs(m_delta.x()) > snapDistance || segment != m_segment;
    const std::vector<LineMiddleTextLayout::Beat> beats = LineMiddleTextLayout::beatsOf(system);
    const Fraction tick = LineMiddleTextLayout::tickAtX(beats, x, m_hasLeft ? snapDistance : 0.0);

    // They stay in their order, and inside of the line
    const std::vector<Fraction> ticks = m_line->middleTextTicks();
    const Fraction first = m_index > 0 ? ticks[m_index - 1] : m_line->tick();
    const Fraction last = m_index + 1 < ticks.size() ? ticks[m_index + 1] : m_line->tick2() - Fraction::eps();
    LineMiddleTexts texts = m_placed;
    texts[m_index].position = (std::clamp(tick, first, std::max(first, last)) - m_line->tick()).reduced();
    m_line->setMiddleTexts(texts);
    m_line->triggerLayout();

    if (segment != m_segment) {
        m_line->renderer()->layoutItem(m_line); // the text is in another segment now
        for (SpannerSegment* other : m_line->spannerSegments()) {
            TextLineBaseSegment* textSegment = static_cast<TextLineBaseSegment*>(other);
            if (textOf(textSegment, m_index)) {
                m_segment = textSegment;
            }
        }
    }
}

void LineMiddleTextDrag::finish()
{
    const LineMiddleTexts now = m_line->middleTexts();
    m_line->setMiddleTexts(m_before);
    if (now != m_before) {
        m_line->undoChangeProperty(Pid::MIDDLE_TEXTS, now);
    }
}

Fraction LineMiddleTextDrag::beatAt(const TextLineBaseSegment* segment, const PointF& canvasPos)
{
    const TextLineBase* line = segment->textLineBase();
    const Score* score = segment->score();
    const System* system = segment->system();
    IF_ASSERT_FAILED(system && system->firstMeasure()) {
        return line->tick();
    }
    const double x = canvasPos.x() - system->canvasPos().x() - LineMiddleTextLayout::shiftOf(segment);
    const Fraction beat = LineMiddleTextLayout::tickAtX(LineMiddleTextLayout::beatsOf(system), x, DBL_MAX);
    // Where the ends are, there is a text already
    const Fraction first = MusicShapeDrag::nextBeat(score, line->tick());
    const Fraction last = MusicShapeDrag::previousBeat(score, line->tick2());
    return std::clamp(beat, first, std::max(first, last));
}

std::vector<LineF> LineMiddleTextDrag::anchorLines(const TextLineBaseSegment* segment, size_t index)
{
    const System* system = segment->system();
    const Text* text = textOf(segment, index);
    if (!system || !system->firstMeasure() || !text) {
        return {};
    }
    const Fraction tick = segment->textLineBase()->middleTextTicks()[index];
    double x = 0.0;
    for (const LineMiddleTextLayout::Beat& beat : LineMiddleTextLayout::beatsOf(system)) {
        if (beat.tick <= tick) {
            x = beat.x;
        }
    }
    double y = system->staffCanvasYpage(segment->staffIdx()) + segment->staffOffsetY();
    if (segment->textLineBase()->placeBelow()) {
        y += system->staff(segment->staffIdx())->bbox().height();
    }
    return { LineF(PointF(system->canvasPos().x() + x, y), segment->canvasPos() + text->pos()) };
}
