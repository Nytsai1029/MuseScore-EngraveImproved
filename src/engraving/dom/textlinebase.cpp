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

#include "textlinebase.h"

#include <algorithm>
#include <cmath>

#include "global/containers.h"

#include "draw/types/pen.h"

#include "../symbols/symbollibrary.h"
#include "../symbols/symbolpath.h"

#include "factory.h"
#include "hairpin.h"
#include "linemiddletextdrag.h"
#include "masterscore.h"
#include "measure.h"
#include "mscoreview.h"
#include "musicshapedrag.h"
#include "score.h"
#include "segment.h"
#include "system.h"
#include "text.h"

#include "translation.h"
#include "log.h"

using namespace mu;
using namespace mu::engraving;

namespace mu::engraving {
//---------------------------------------------------------
//   TextLineBaseSegment
//---------------------------------------------------------

TextLineBaseSegment::TextLineBaseSegment(const ElementType& type, Spanner* sp, System* parent, ElementFlags f)
    : LineSegment(type, sp, parent, f)
{
    m_text    = Factory::createText(this, TextStyleType::DEFAULT, false);
    m_endText = Factory::createText(this, TextStyleType::DEFAULT, false);
    m_text->setParent(this);
    m_endText->setParent(this);
    m_text->setFlag(ElementFlag::MOVABLE, false);
    m_endText->setFlag(ElementFlag::MOVABLE, false);
}

TextLineBaseSegment::TextLineBaseSegment(const TextLineBaseSegment& seg)
    : LineSegment(seg)
{
    m_text    = seg.m_text->clone();
    m_endText = seg.m_endText->clone();
    m_text->setParent(this);
    m_endText->setParent(this);
    for (const MiddleText& middle : seg.m_middleTexts) {
        m_middleTexts.push_back({ middle.index, middle.text->clone() });
        m_middleTexts.back().text->setParent(this);
    }
    // set the right _text
    renderer()->layoutTextLineBaseSegment(this);
}

TextLineBaseSegment::~TextLineBaseSegment()
{
    delete m_text;
    delete m_endText;
    for (const MiddleText& middle : m_middleTexts) {
        delete middle.text;
    }
}

//---------------------------------------------------------
//   setSelected
//---------------------------------------------------------

void TextLineBaseSegment::setSelected(bool f)
{
    SpannerSegment::setSelected(f);
    m_text->setSelected(f);
    m_endText->setSelected(f);
    for (const MiddleText& middle : m_middleTexts) {
        middle.text->setSelected(f);
    }
}

//---------------------------------------------------------
//   Texts between the ends
//---------------------------------------------------------

void TextLineBaseSegment::setMiddleTexts(const std::vector<size_t>& indices)
{
    while (m_middleTexts.size() > indices.size()) {
        delete m_middleTexts.back().text;
        m_middleTexts.pop_back();
    }
    while (m_middleTexts.size() < indices.size()) {
        Text* text = Factory::createText(this, TextStyleType::DEFAULT, false);
        text->setParent(this);
        text->setFlag(ElementFlag::MOVABLE, false);
        text->setSelected(selected());
        m_middleTexts.push_back({ 0, text });
    }
    for (size_t i = 0; i < indices.size(); ++i) {
        m_middleTexts[i].index = indices[i];
    }
}

const TextLineBaseSegment::MiddleText* TextLineBaseSegment::middleTextOf(Grip grip) const
{
    const int i = static_cast<int>(grip) - LineSegment::gripsCount();
    return i >= 0 && i < int(m_middleTexts.size()) ? &m_middleTexts[i] : nullptr;
}

Grip TextLineBaseSegment::gripOfMiddleTextAt(const PointF& canvasPos) const
{
    const PointF pos = canvasPos - this->canvasPos();
    for (const MiddleText& middle : m_middleTexts) {
        if (middle.text->ldata()->bbox().translated(middle.text->pos()).contains(pos)) {
            return gripOfMiddleText(middle.index);
        }
    }
    return Grip::NO_GRIP;
}

Grip TextLineBaseSegment::gripOfMiddleText(size_t index) const
{
    for (size_t i = 0; i < m_middleTexts.size(); ++i) {
        if (m_middleTexts[i].index == index) {
            return Grip(LineSegment::gripsCount() + int(i));
        }
    }
    return Grip::NO_GRIP;
}

RectF TextLineBaseSegment::boundingBoxOfLine(const PointF& p1, const PointF& p2, double lw2, bool isDottedLine)
{
    if (isDottedLine) {
        return RectF(p1, p2).normalized().adjusted(-lw2, -lw2, lw2, lw2);
    }

    PointF a = lw2 * (p2 - p1).normalized();
    PointF b(-a.y(), a.x());
    return RectF(p1 - b, p1 + b).normalized().united(RectF(p2 - b, p2 + b).normalized());
}

//---------------------------------------------------------
//   Grips of the thickness profile
//---------------------------------------------------------

std::vector<size_t> TextLineBaseSegment::profilePointsHere() const
{
    std::vector<size_t> points;
    const SymbolDefinitionPtr definition = textLineBase()->definition();
    if (!definition || definition->body.type != SymbolLineBody::Type::Profile) {
        return points;
    }
    const std::vector<PointF> profile = textLineBase()->lineProfile();
    for (size_t i = 0; i < profile.size(); ++i) {
        if (profile[i].x() >= m_definedLine.from && profile[i].x() <= m_definedLine.to) {
            points.push_back(i);
        }
    }
    return points;
}

size_t TextLineBaseSegment::profilePointOf(Grip grip) const
{
    const int index = static_cast<int>(grip) - LineSegment::gripsCount();
    if (index < 0) {
        return muse::nidx;
    }
    const std::vector<size_t> points = profilePointsHere();
    return index < int(points.size()) ? points[index] : muse::nidx;
}

int TextLineBaseSegment::gripsCount() const
{
    return LineSegment::gripsCount() + int(profilePointsHere().size() + m_middleTexts.size());
}

std::vector<PointF> TextLineBaseSegment::gripsPositions(const EditData& ed) const
{
    std::vector<PointF> grips = LineSegment::gripsPositions(ed);
    grips.resize(LineSegment::gripsCount());
    const std::vector<PointF> profile = textLineBase()->lineProfile();
    for (const size_t i : profilePointsHere()) {
        const double part = m_definedLine.to > m_definedLine.from
                            ? (profile[i].x() - m_definedLine.from) / (m_definedLine.to - m_definedLine.from) : 0.0;
        const PointF onLine = m_definedLine.start + (m_definedLine.end - m_definedLine.start) * part;
        grips.push_back(pagePos() + onLine - PointF(0.0, profile[i].y() * spatium() * 0.5));
    }
    for (const MiddleText& middle : m_middleTexts) {
        grips.push_back(pagePos() + PointF(middle.text->pos().x() + middle.text->ldata()->bbox().left(), middle.text->pos().y()));
    }
    if (!m_middleTexts.empty()) {
        // The one for the whole of it is on the longest piece of the line, so that it is on none of the texts
        double longest = 0.0;
        for (const PolygonF& piece : m_linePieces) {
            const RectF box = piece.boundingRect();
            if (box.width() > longest) {
                longest = box.width();
                grips[int(Grip::MIDDLE)] = pagePos() + box.center();
            }
        }
    }
    return grips;
}

std::vector<LineF> TextLineBaseSegment::gripAnchorLines(Grip grip) const
{
    if (const MiddleText* middle = middleTextOf(grip)) {
        return LineMiddleTextDrag::anchorLines(this, middle->index);
    }
    return profilePointOf(grip) == muse::nidx ? LineSegment::gripAnchorLines(grip) : std::vector<LineF>();
}

void TextLineBaseSegment::startEditDrag(EditData& ed)
{
    if (const MiddleText* middle = middleTextOf(ed.curGrip)) {
        textLineBase()->m_middleTextDrag = std::make_shared<LineMiddleTextDrag>(this, middle->index);
        return;
    }
    textLineBase()->m_middleTextDrag = nullptr;
    LineSegment::startEditDrag(ed);
    if (ElementEditDataPtr eed = ed.getData(this)) {
        if (profilePointOf(ed.curGrip) != muse::nidx) {
            eed->pushProperty(Pid::LINE_PROFILE);
        }
    }
}

void TextLineBaseSegment::editDrag(EditData& ed)
{
    if (const std::shared_ptr<LineMiddleTextDrag> drag = textLineBase()->m_middleTextDrag) {
        drag->moveBy(ed.evtDelta);
        // In another system, the text and its grip belong to another segment
        TextLineBaseSegment* dragged = drag->segment();
        if (dragged != this || dragged->gripOfMiddleText(drag->index()) != ed.curGrip) {
            score()->select(dragged);
            if (ed.view()) {
                ed.view()->changeEditGrip(dragged, dragged->gripOfMiddleText(drag->index()));
            }
        }
        return;
    }
    const size_t index = profilePointOf(ed.curGrip);
    if (index == muse::nidx) {
        LineSegment::editDrag(ed);
        return;
    }

    std::vector<PointF> profile = textLineBase()->lineProfile();
    PointF& point = profile[index];
    point.setY(std::max(0.0, point.y() - 2.0 * ed.evtDelta.y() / spatium()));

    // The ends stay at the ends, the points between them stay in their order
    const double length = m_definedLine.length();
    if (index > 0 && index + 1 < profile.size() && length > 0.0) {
        static constexpr double MIN_STEP = 0.01;
        const double x = point.x() + ed.evtDelta.x() / length * (m_definedLine.to - m_definedLine.from);
        const double min = profile[index - 1].x() + MIN_STEP;
        const double max = profile[index + 1].x() - MIN_STEP;
        point.setX(min < max ? std::clamp(x, min, max) : point.x());
    }
    textLineBase()->setLineProfile(profile);
    triggerLayout();
}

void TextLineBaseSegment::endEditDrag(EditData& ed)
{
    if (const std::shared_ptr<LineMiddleTextDrag> drag = std::move(textLineBase()->m_middleTextDrag)) {
        drag->finish();
        return;
    }
    const ElementEditDataPtr eed = ed.getData(this);
    if (eed) {
        for (const PropertyData& data : eed->propertyData) {
            if (data.id == Pid::LINE_PROFILE) {
                // As one change of the line, which its linked lines follow
                TextLineBase* line = textLineBase();
                const PropertyValue changed = line->getProperty(Pid::LINE_PROFILE);
                line->setProperty(Pid::LINE_PROFILE, data.data);
                line->undoChangeProperty(Pid::LINE_PROFILE, changed);
            }
        }
        muse::remove_if(eed->propertyData, [](const PropertyData& data) { return data.id == Pid::LINE_PROFILE; });
    }
    LineSegment::endEditDrag(ed);
}

//! The keys that move the ends of a line to other beats do so for the texts between them
bool TextLineBaseSegment::edit(EditData& ed)
{
    const MiddleText* middle = middleTextOf(ed.curGrip);
    if (!middle) {
        return LineSegment::edit(ed);
    }
    if (!isEditAllowed(ed) || (ed.key != Key_Left && ed.key != Key_Right)) {
        return false;
    }
    TextLineBase* line = textLineBase();
    const size_t index = middle->index;
    const std::vector<Fraction> ticks = line->middleTextTicks();
    const Fraction beat = ed.key == Key_Left ? MusicShapeDrag::previousBeat(score(), ticks[index])
                          : MusicShapeDrag::nextBeat(score(), ticks[index]);
    const Fraction first = index > 0 ? ticks[index - 1] : line->tick();
    const Fraction last = index + 1 < ticks.size() ? ticks[index + 1] : line->tick2();
    if (beat <= first || beat >= last) {
        return true;
    }

    LineMiddleTexts texts = line->placedMiddleTexts();
    texts[index].position = (beat - line->tick()).reduced();
    line->undoChangeProperty(Pid::MIDDLE_TEXTS, texts);
    renderer()->layoutItem(line);
    for (SpannerSegment* segment : line->spannerSegments()) {
        TextLineBaseSegment* other = static_cast<TextLineBaseSegment*>(segment);
        const Grip grip = other->gripOfMiddleText(index);
        if (grip != Grip::NO_GRIP && (other != this || grip != ed.curGrip) && ed.view()) {
            ed.view()->changeEditGrip(other, grip);
            break;
        }
    }
    return true;
}

//! A line of the user has its place from its definition, not from the style of text lines
PropertyValue TextLineBaseSegment::styleValue(Pid pid, Sid sid) const
{
    if (const SymbolDefinitionPtr definition = spanner() ? textLineBase()->definition() : nullptr) {
        if (pid == Pid::OFFSET) {
            return PropertyValue::fromValue(PointF());
        }
        if (pid == Pid::MIN_DISTANCE) {
            return Spatium(definition->distance);
        }
    }
    return LineSegment::styleValue(pid, sid);
}

bool TextLineBaseSegment::setProperty(Pid id, const PropertyValue& v)
{
    if (id == Pid::COLOR) {
        Color color = v.value<Color>();

        if (m_text) {
            m_text->setColor(color);
        }

        if (m_endText) {
            m_endText->setColor(color);
        }

        for (const MiddleText& middle : m_middleTexts) {
            middle.text->setColor(color);
        }
    }

    return LineSegment::setProperty(id, v);
}

//---------------------------------------------------------
//   spatiumChanged
//---------------------------------------------------------

void TextLineBaseSegment::spatiumChanged(double ov, double nv)
{
    LineSegment::spatiumChanged(ov, nv);

    textLineBase()->spatiumChanged(ov, nv);
    m_text->spatiumChanged(ov, nv);
    m_endText->spatiumChanged(ov, nv);
    for (const MiddleText& middle : m_middleTexts) {
        middle.text->spatiumChanged(ov, nv);
    }
}

static constexpr std::array<Pid, 29> TextLineBasePropertyId = { {
    Pid::LINE_VISIBLE,
    Pid::BEGIN_HOOK_TYPE,
    Pid::BEGIN_HOOK_HEIGHT,
    Pid::END_HOOK_TYPE,
    Pid::END_HOOK_HEIGHT,
    Pid::GAP_BETWEEN_TEXT_AND_LINE,
    Pid::BEGIN_TEXT,
    Pid::BEGIN_TEXT_ALIGN,
    Pid::BEGIN_TEXT_PLACE,
    Pid::BEGIN_FONT_FACE,
    Pid::BEGIN_FONT_SIZE,
    Pid::BEGIN_FONT_STYLE,
    Pid::BEGIN_TEXT_OFFSET,
    Pid::CONTINUE_TEXT,
    Pid::CONTINUE_TEXT_ALIGN,
    Pid::CONTINUE_TEXT_PLACE,
    Pid::CONTINUE_FONT_FACE,
    Pid::CONTINUE_FONT_SIZE,
    Pid::CONTINUE_FONT_STYLE,
    Pid::CONTINUE_TEXT_OFFSET,
    Pid::END_TEXT,
    Pid::END_TEXT_ALIGN,
    Pid::END_TEXT_PLACE,
    Pid::END_FONT_FACE,
    Pid::END_FONT_SIZE,
    Pid::END_FONT_STYLE,
    Pid::END_TEXT_OFFSET,
    Pid::MASK_BARLINES,
    Pid::LINE_AT_TEXT_MIDDLE,
} };

const std::array<Pid, 29>&TextLineBase::textLineBasePropertyIds()
{
    return TextLineBasePropertyId;
}

double TextLineBase::textLetterSpacing() const
{
    switch (type()) {
    case ElementType::HAIRPIN:              return style().styleD(Sid::hairpinLetterSpacing);
    case ElementType::GRADUAL_TEMPO_CHANGE: return style().styleD(Sid::tempoChangeLetterSpacing);
    case ElementType::OTTAVA:               return style().styleD(Sid::ottavaLetterSpacing);
    case ElementType::VOLTA:                return style().styleD(Sid::voltaLetterSpacing);
    case ElementType::PEDAL:                return style().styleD(Sid::pedalLetterSpacing);
    case ElementType::LET_RING:             return style().styleD(Sid::letRingLetterSpacing);
    case ElementType::PALM_MUTE:            return style().styleD(Sid::palmMuteLetterSpacing);
    case ElementType::NOTELINE:             return style().styleD(Sid::noteLineLetterSpacing);
    case ElementType::TEXTLINE:             return systemFlag() ? 0.0 : style().styleD(Sid::textLineLetterSpacing);
    default:                                return 0.0;
    }
}

void TextLineBase::reset()
{
    String beginText = _beginText;
    String contText = _continueText;
    String endText = _endText;
    bool beginStyled = isStyled(Pid::BEGIN_TEXT);
    bool contStyled = isStyled(Pid::CONTINUE_TEXT);
    bool endStyled = isStyled(Pid::END_TEXT);

    SLine::reset();
    if (!beginStyled) {
        undoChangeProperty(Pid::BEGIN_TEXT, beginText, PropertyFlags::UNSTYLED);
    }
    if (!contStyled) {
        undoChangeProperty(Pid::CONTINUE_TEXT, contText, PropertyFlags::UNSTYLED);
    }
    if (!endStyled) {
        undoChangeProperty(Pid::END_TEXT, endText, PropertyFlags::UNSTYLED);
    }
}

//---------------------------------------------------------
//   propertyDelegate
//---------------------------------------------------------

EngravingItem* TextLineBaseSegment::propertyDelegate(Pid pid)
{
    for (Pid id : TextLineBasePropertyId) {
        if (pid == id) {
            return spanner();
        }
    }
    if (pid == Pid::MIDDLE_TEXTS) {
        return spanner();
    }
    return LineSegment::propertyDelegate(pid);
}

//---------------------------------------------------------
//   TextLineBase
//---------------------------------------------------------

TextLineBase::TextLineBase(const ElementType& type, EngravingItem* parent, ElementFlags f)
    : SLine(type, parent, f)
{
    setBeginHookHeight(Spatium(1.9));
    setEndHookHeight(Spatium(1.9));
    setGapBetweenTextAndLine(Spatium(0.5));
}

//---------------------------------------------------------
//   spatiumChanged
//---------------------------------------------------------

void TextLineBase::spatiumChanged(double /*ov*/, double /*nv*/)
{
}

//---------------------------------------------------------
//   getProperty
//---------------------------------------------------------

SymbolDefinitionPtr TextLineBase::definition() const
{
    if (m_definitionId.empty()) {
        return nullptr;
    }
    const SymbolDefinitionPtr definition = score()->masterScore()->symbolLibrary()->definition(m_definitionId);
    return definition && definition->kind == SymbolKind::Line ? definition : nullptr;
}

String TextLineBase::middleText() const
{
    const SymbolDefinitionPtr shown = definition();
    return shown && beginText().empty() ? shown->body.middleText() : beginText();
}

std::vector<PointF> TextLineBase::lineProfile() const
{
    if (!m_lineProfile.empty()) {
        return m_lineProfile;
    }
    const SymbolDefinitionPtr shown = definition();
    return shown ? shown->body.profile : std::vector<PointF>();
}

void TextLineBase::setLineProfile(const std::vector<PointF>& profile)
{
    m_lineProfile = profile;
    SymbolLineBody::normalizeProfile(m_lineProfile);
}

//---------------------------------------------------------
//   Texts between the ends
//---------------------------------------------------------

bool TextLineBase::canHaveMiddleTexts() const
{
    return isGradualTempoChange() || (isHairpin() && toHairpin(this)->isLineType()) || (isTextLine() && m_definitionId.empty());
}

std::vector<Fraction> TextLineBase::middleTextTicks() const
{
    const size_t count = m_middleTexts.size();
    std::vector<Fraction> ticks(count);
    const Fraction last = tick2() - Fraction::eps();
    Fraction previous = tick();
    size_t i = 0;
    while (i < count) {
        // The texts up to the next one that has a place of its own share the time until there
        size_t next = i;
        while (next < count && !m_middleTexts[next].position) {
            ++next;
        }
        const Fraction end = next < count ? tick() + *m_middleTexts[next].position : tick2();
        const Fraction until = std::clamp(end, previous, std::max(previous, tick2()));
        const Fraction share = (until - previous) / int(next - i + 1);
        for (size_t k = i; k < next; ++k) {
            ticks[k] = nearestBeat(previous + share * int(k - i + 1), previous, until);
        }
        if (next < count) {
            ticks[next] = until;
            previous = until;
            ++next;
        }
        i = next;
    }
    for (size_t k = 0; k < count; ++k) {
        ticks[k] = std::max(std::min(ticks[k], last), k > 0 ? ticks[k - 1] : tick());
    }
    return ticks;
}

LineMiddleTexts TextLineBase::placedMiddleTexts() const
{
    LineMiddleTexts texts = m_middleTexts;
    const std::vector<Fraction> ticks = middleTextTicks();
    for (size_t i = 0; i < texts.size(); ++i) {
        texts[i].position = (ticks[i] - tick()).reduced();
    }
    return texts;
}

size_t TextLineBase::undoAddMiddleText(const String& text, const std::optional<Fraction>& tick)
{
    LineMiddleTexts texts = tick ? placedMiddleTexts() : m_middleTexts;
    LineMiddleText added;
    added.text = text;
    size_t index = texts.size();
    if (tick) {
        added.position = (*tick - this->tick()).reduced();
        const std::vector<Fraction> ticks = middleTextTicks();
        index = std::upper_bound(ticks.cbegin(), ticks.cend(), *tick) - ticks.cbegin();
    }
    texts.insert(texts.begin() + index, added);
    undoChangeProperty(Pid::MIDDLE_TEXTS, texts);
    return index;
}

void TextLineBase::undoRemoveMiddleText(size_t index)
{
    LineMiddleTexts texts = m_middleTexts;
    IF_ASSERT_FAILED(index < texts.size()) {
        return;
    }
    texts.erase(texts.begin() + index);
    undoChangeProperty(Pid::MIDDLE_TEXTS, texts);
}

//! Of the beats between two others. The time itself if there is none
Fraction TextLineBase::nearestBeat(const Fraction& tick, const Fraction& after, const Fraction& before) const
{
    const Segment* left = before > after && !score()->isPaletteScore() ? score()->tick2leftSegment(tick) : nullptr;
    const Segment* right = left ? left->next1(SegmentType::ChordRest) : nullptr;
    auto isBetween = [&](const Segment* segment) { return segment && segment->tick() > after && segment->tick() < before; };
    if (isBetween(left) && isBetween(right)) {
        return tick - left->tick() <= right->tick() - tick ? left->tick() : right->tick();
    }
    return isBetween(left) ? left->tick() : isBetween(right) ? right->tick() : tick;
}

void TextLineBase::undoMoveMiddleTexts(const std::function<Fraction(const Fraction&)>& moved)
{
    LineMiddleTexts texts = m_middleTexts;
    for (LineMiddleText& text : texts) {
        if (text.position) {
            text.position = moved(*text.position);
        }
    }
    if (texts != m_middleTexts) {
        undoChangeProperty(Pid::MIDDLE_TEXTS, texts);
    }
}

void TextLineBase::undoKeepBeats(const Fraction& oldStart)
{
    // It can be before the start then: it is back if the start is
    undoMoveMiddleTexts([&](const Fraction& position) { return (position + oldStart - tick()).reduced(); });
}

void TextLineBase::undoScaleMiddleTexts(const Fraction& scale)
{
    undoMoveMiddleTexts([&](const Fraction& position) { return (position * scale).reduced(); });
}

void TextLineBase::undoFollowInsertedTime(const Fraction& at, const Fraction& len)
{
    const bool isInserted = len > Fraction(0, 1);
    if ((isInserted ? at : at - len) <= tick() || at >= tick2()) {
        return; // it moves as a whole, or not at all
    }
    auto moved = [&](const Fraction& time) {
        return isInserted ? (time >= at ? time + len : time) : time <= at ? time : std::max(time + len, at);
    };
    const Fraction newStart = isInserted ? tick() : moved(tick());
    undoMoveMiddleTexts([&](const Fraction& position) { return (moved(tick() + position) - newStart).reduced(); });
}

PointF TextLineBase::linePos(Grip grip, System** system) const
{
    PointF pos = SLine::linePos(grip, system);
    if (grip == Grip::END && hasMiddleTexts() && !endText().empty() && anchor() == Anchor::SEGMENT) {
        // The text at the end stands on its beat, like the ones before it, and not before the barline there
        const Segment* beat = endSegment();
        if (beat && beat->tick() == tick2() && (beat->isChordRestType() || beat->isTimeTickType())
            && beat->measure()->system() == *system) {
            pos.setX(beat->x() + beat->measure()->x());
        }
    }
    return pos;
}

String TextLineBase::accessibleInfo() const
{
    const SymbolDefinitionPtr shown = definition();
    if (!shown) {
        return SLine::accessibleInfo();
    }
    const String name = String(u"%1: %2").arg(muse::mtrc("engraving", "Line"), shown->displayName().translated());
    const String text = middleText();
    return text.empty() ? name : name + u", " + text;
}

PropertyValue TextLineBase::styleValue(Pid pid, Sid sid) const
{
    if (const SymbolDefinitionPtr shown = definition()) {
        if (pid == Pid::OFFSET) {
            return PropertyValue::fromValue(PointF());
        }
        if (pid == Pid::PLACEMENT) {
            return shown->placement;
        }
    }
    return SLine::styleValue(pid, sid);
}

PropertyValue TextLineBase::getProperty(Pid id) const
{
    switch (id) {
    case Pid::SYMBOL_DEFINITION:
        return canHaveDefinition() ? PropertyValue(m_definitionId) : PropertyValue();
    case Pid::LINE_PROFILE:
        return canHaveDefinition() ? PropertyValue(SymbolPath::pointsToString(m_lineProfile)) : PropertyValue();
    case Pid::MIDDLE_TEXTS:
        return m_middleTexts;
    case Pid::BEGIN_TEXT:
        return beginText();
    case Pid::BEGIN_TEXT_ALIGN:
        return PropertyValue::fromValue(beginTextAlign());
    case Pid::CONTINUE_TEXT_ALIGN:
        return PropertyValue::fromValue(continueTextAlign());
    case Pid::END_TEXT_ALIGN:
        return PropertyValue::fromValue(endTextAlign());
    case Pid::BEGIN_TEXT_PLACE:
        return _beginTextPlace;
    case Pid::BEGIN_HOOK_TYPE:
        return _beginHookType;
    case Pid::BEGIN_HOOK_HEIGHT:
        return _beginHookHeight;
    case Pid::BEGIN_FONT_FACE:
        return _beginFontFamily;
    case Pid::BEGIN_FONT_SIZE:
        return _beginFontSize;
    case Pid::BEGIN_FONT_STYLE:
        return int(_beginFontStyle);
    case Pid::BEGIN_TEXT_OFFSET:
        return _beginTextOffset;
    case Pid::CONTINUE_TEXT:
        return continueText();
    case Pid::CONTINUE_TEXT_PLACE:
        return _continueTextPlace;
    case Pid::CONTINUE_FONT_FACE:
        return _continueFontFamily;
    case Pid::CONTINUE_FONT_SIZE:
        return _continueFontSize;
    case Pid::CONTINUE_FONT_STYLE:
        return int(_continueFontStyle);
    case Pid::CONTINUE_TEXT_OFFSET:
        return _continueTextOffset;
    case Pid::END_TEXT:
        return endText();
    case Pid::END_TEXT_PLACE:
        return _endTextPlace;
    case Pid::END_HOOK_TYPE:
        return _endHookType;
    case Pid::END_HOOK_HEIGHT:
        return _endHookHeight;
    case Pid::GAP_BETWEEN_TEXT_AND_LINE:
        return _gapBetweenTextAndLine;
    case Pid::END_FONT_FACE:
        return _endFontFamily;
    case Pid::END_FONT_SIZE:
        return _endFontSize;
    case Pid::END_FONT_STYLE:
        return int(_endFontStyle);
    case Pid::END_TEXT_OFFSET:
        return _endTextOffset;
    case Pid::LINE_VISIBLE:
        return lineVisible();
    case Pid::TEXT_SIZE_SPATIUM_DEPENDENT:
        return textSizeSpatiumDependent();
    case Pid::MASK_BARLINES:
        return maskBarlines();
    case Pid::LINE_AT_TEXT_MIDDLE:
        return lineAtTextMiddle();
    default:
        return SLine::getProperty(id);
    }
}

//---------------------------------------------------------
//   setProperty
//---------------------------------------------------------

bool TextLineBase::setProperty(Pid id, const PropertyValue& v)
{
    switch (id) {
    case Pid::SYMBOL_DEFINITION:
        if (!canHaveDefinition()) {
            return false;
        }
        m_definitionId = v.value<String>();
        styleChanged();
        break;
    case Pid::LINE_PROFILE:
        setLineProfile(SymbolPath::pointsFromString(v.value<String>()).value_or(std::vector<PointF>()));
        break;
    case Pid::MIDDLE_TEXTS:
        setMiddleTexts(v.value<LineMiddleTexts>());
        break;
    case Pid::BEGIN_TEXT_PLACE:
        _beginTextPlace = v.value<TextPlace>();
        break;
    case Pid::BEGIN_TEXT_ALIGN:
        _beginTextAlign = v.value<Align>();
        break;
    case Pid::CONTINUE_TEXT_ALIGN:
        _continueTextAlign = v.value<Align>();
        break;
    case Pid::END_TEXT_ALIGN:
        _endTextAlign = v.value<Align>();
        break;
    case Pid::CONTINUE_TEXT_PLACE:
        _continueTextPlace = v.value<TextPlace>();
        break;
    case Pid::END_TEXT_PLACE:
        _endTextPlace = v.value<TextPlace>();
        break;
    case Pid::BEGIN_HOOK_HEIGHT:
        _beginHookHeight = v.value<Spatium>();
        break;
    case Pid::END_HOOK_HEIGHT:
        _endHookHeight = v.value<Spatium>();
        break;
    case Pid::BEGIN_HOOK_TYPE:
        _beginHookType = v.value<HookType>();
        break;
    case Pid::END_HOOK_TYPE:
        _endHookType = v.value<HookType>();
        break;
    case Pid::BEGIN_TEXT:
        setBeginText(v.value<String>());
        break;
    case Pid::BEGIN_TEXT_OFFSET:
        setBeginTextOffset(v.value<PointF>());
        break;
    case Pid::GAP_BETWEEN_TEXT_AND_LINE:
        _gapBetweenTextAndLine = v.value<Spatium>();
        break;
    case Pid::CONTINUE_TEXT_OFFSET:
        setContinueTextOffset(v.value<PointF>());
        break;
    case Pid::END_TEXT_OFFSET:
        setEndTextOffset(v.value<PointF>());
        break;
    case Pid::CONTINUE_TEXT:
        setContinueText(v.value<String>());
        break;
    case Pid::END_TEXT:
        setEndText(v.value<String>());
        break;
    case Pid::LINE_VISIBLE:
        setLineVisible(v.toBool());
        break;
    case Pid::BEGIN_FONT_FACE:
        setBeginFontFamily(v.value<String>());
        break;
    case Pid::BEGIN_FONT_SIZE:
        if (v.toReal() <= 0) {
            ASSERT_X(String(u"font size is %1").arg(v.toReal()));
        }
        setBeginFontSize(v.toReal());
        break;
    case Pid::BEGIN_FONT_STYLE:
        setBeginFontStyle(FontStyle(v.toInt()));
        break;
    case Pid::CONTINUE_FONT_FACE:
        setContinueFontFamily(v.value<String>());
        break;
    case Pid::CONTINUE_FONT_SIZE:
        setContinueFontSize(v.toReal());
        break;
    case Pid::CONTINUE_FONT_STYLE:
        setContinueFontStyle(FontStyle(v.toInt()));
        break;
    case Pid::END_FONT_FACE:
        setEndFontFamily(v.value<String>());
        break;
    case Pid::END_FONT_SIZE:
        setEndFontSize(v.toReal());
        break;
    case Pid::END_FONT_STYLE:
        setEndFontStyle(FontStyle(v.toInt()));
        break;
    case Pid::TEXT_SIZE_SPATIUM_DEPENDENT:
        setTextSizeSpatiumDependent(v.toBool());
        break;
    case Pid::MASK_BARLINES:
        setMaskBarlines(v.toBool());
        break;
    case Pid::LINE_AT_TEXT_MIDDLE:
        setLineAtTextMiddle(v.toBool());
        break;
    default:
        return SLine::setProperty(id, v);
    }
    triggerLayout();
    return true;
}

mu::engraving::PropertyValue TextLineBase::propertyDefault(Pid propertyId) const
{
    switch (propertyId) {
    case Pid::GAP_BETWEEN_TEXT_AND_LINE:
        return Spatium(0.5);
    case Pid::MASK_BARLINES:
    case Pid::LINE_AT_TEXT_MIDDLE:
        return false;
    case Pid::SYMBOL_DEFINITION:
    case Pid::LINE_PROFILE:
        return String();
    case Pid::MIDDLE_TEXTS:
        return LineMiddleTexts();
    default:
        return SLine::propertyDefault(propertyId);
    }
}
}
