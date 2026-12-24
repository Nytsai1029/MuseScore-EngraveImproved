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
#include "masterscore.h"
#include "score.h"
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
    // set the right _text
    renderer()->layoutTextLineBaseSegment(this);
}

TextLineBaseSegment::~TextLineBaseSegment()
{
    delete m_text;
    delete m_endText;
}

//---------------------------------------------------------
//   setSelected
//---------------------------------------------------------

void TextLineBaseSegment::setSelected(bool f)
{
    SpannerSegment::setSelected(f);
    m_text->setSelected(f);
    m_endText->setSelected(f);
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
    return LineSegment::gripsCount() + int(profilePointsHere().size());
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
    return grips;
}

std::vector<LineF> TextLineBaseSegment::gripAnchorLines(Grip grip) const
{
    return profilePointOf(grip) == muse::nidx ? LineSegment::gripAnchorLines(grip) : std::vector<LineF>();
}

void TextLineBaseSegment::startEditDrag(EditData& ed)
{
    LineSegment::startEditDrag(ed);
    if (ElementEditDataPtr eed = ed.getData(this)) {
        if (profilePointOf(ed.curGrip) != muse::nidx) {
            eed->pushProperty(Pid::LINE_PROFILE);
        }
    }
}

void TextLineBaseSegment::editDrag(EditData& ed)
{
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
}

static constexpr std::array<Pid, 28> TextLineBasePropertyId = { {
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
} };

const std::array<Pid, 28>&TextLineBase::textLineBasePropertyIds()
{
    return TextLineBasePropertyId;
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
        return false;
    case Pid::SYMBOL_DEFINITION:
    case Pid::LINE_PROFILE:
        return String();
    default:
        return SLine::propertyDefault(propertyId);
    }
}
}
