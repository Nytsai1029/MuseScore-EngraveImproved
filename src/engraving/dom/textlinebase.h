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

#ifndef MU_ENGRAVING_TEXTLINEBASE_H
#define MU_ENGRAVING_TEXTLINEBASE_H

#include <functional>
#include <memory>

#include "../types/types.h"

#include "../symbols/symboldrawing.h"
#include "../types/linemiddletext.h"

#include "line.h"
#include "property.h"

namespace mu::engraving {
class EngravingItem;
class LineMiddleTextDrag;
class Text;
class TextLineBase;

//---------------------------------------------------------
//   @@ TextLineBaseSegment
//---------------------------------------------------------

class TextLineBaseSegment : public LineSegment
{
    OBJECT_ALLOCATOR(engraving, TextLineBaseSegment)

public:
    TextLineBaseSegment(const ElementType& type, Spanner*, System* parent, ElementFlags f = ElementFlag::NOTHING);
    TextLineBaseSegment(const TextLineBaseSegment&);
    ~TextLineBaseSegment();

    TextLineBase* textLineBase() const { return (TextLineBase*)spanner(); }

    void setSelected(bool f) override;

    void spatiumChanged(double /*oldValue*/, double /*newValue*/) override;

    EngravingItem* propertyDelegate(Pid) override;

    bool setProperty(Pid id, const PropertyValue& v) override;

    bool twoLines() const { return m_twoLines; }
    void setTwoLines(bool val) { m_twoLines = val; }

    Text* text() const { return m_text; }
    Text* endText() const { return m_endText; }

    const PointF* points() const { return &m_points[0]; }
    PointF* pointsRef() { return &m_points[0]; }
    const PolygonF& joinedHairpin() const { return m_joinedHairpin; }
    PolygonF& joinedHairpinRef() { return m_joinedHairpin; }
    int npoints() const { return m_npoints; }
    int& npointsRef() { return m_npoints; }

    double lineLength() const { return m_lineLength; }
    void setLineLength(double l) { m_lineLength = l; }

    static RectF boundingBoxOfLine(const PointF& p1, const PointF& p2, double lw2, bool isDottedLine);

    //! Where the line runs if it is drawn after a definition of the user
    const SymbolLineGeometry& definedLine() const { return m_definedLine; }
    void setDefinedLine(const SymbolLineGeometry& line) { m_definedLine = line; }

    //! A text between the ends of the line that stands in this segment
    struct MiddleText {
        size_t index = 0; // of the texts of the line
        Text* text = nullptr;
    };
    const std::vector<MiddleText>& middleTexts() const { return m_middleTexts; }
    void setMiddleTexts(const std::vector<size_t>& indices);
    Grip gripOfMiddleText(size_t index) const;
    //! Of the text that is at a place on the canvas
    Grip gripOfMiddleTextAt(const PointF& canvasPos) const;
    //! The text that a grip belongs to, or nothing
    const MiddleText* middleTextOf(Grip grip) const;

    //! What is drawn of the line beside those texts, without the hooks that are drawn on their own. All of it has the same
    //! gap between its dashes (in line widths)
    const std::vector<PolygonF>& linePieces() const { return m_linePieces; }
    double pieceDashGap() const { return m_pieceDashGap; }
    void setLinePieces(const std::vector<PolygonF>& pieces, double dashGap) { m_linePieces = pieces; m_pieceDashGap = dashGap; }

    int gripsCount() const override;
    std::vector<PointF> gripsPositions(const EditData& = EditData()) const override;
    std::vector<LineF> gripAnchorLines(Grip) const override;

protected:
    void startEditDrag(EditData&) override;
    void editDrag(EditData&) override;
    void endEditDrag(EditData&) override;
    bool edit(EditData&) override;
    PropertyValue styleValue(Pid, Sid) const override;

    Text* m_text = nullptr;
    Text* m_endText = nullptr;
    PointF m_points[10];
    PolygonF m_joinedHairpin;
    int m_npoints = 0;
    double m_lineLength = 0;
    bool m_twoLines = false;

private:
    //! The points of the thickness profile that this segment shows: each has a grip, after the ones of the line
    std::vector<size_t> profilePointsHere() const;
    //! The point that a grip belongs to, or nidx
    size_t profilePointOf(Grip grip) const;

    SymbolLineGeometry m_definedLine;
    std::vector<MiddleText> m_middleTexts;
    std::vector<PolygonF> m_linePieces;
    double m_pieceDashGap = 0.0;
};

//---------------------------------------------------------
//   @@ TextLineBase
//---------------------------------------------------------

class TextLineBase : public SLine
{
    OBJECT_ALLOCATOR(engraving, TextLineBase)

    M_PROPERTY(bool,       lineVisible,           setLineVisible)
    M_PROPERTY2(HookType,  beginHookType,         setBeginHookType,     HookType::NONE)
    M_PROPERTY2(HookType,  endHookType,           setEndHookType,       HookType::NONE)
    M_PROPERTY(Spatium,    beginHookHeight,       setBeginHookHeight)
    M_PROPERTY(Spatium,    endHookHeight,         setEndHookHeight)
    M_PROPERTY(Spatium,    gapBetweenTextAndLine,  setGapBetweenTextAndLine)

    M_PROPERTY2(TextPlace, beginTextPlace,        setBeginTextPlace,    TextPlace::AUTO)
    M_PROPERTY(String,     beginText,             setBeginText)
    M_PROPERTY(Align,      beginTextAlign,        setBeginTextAlign)
    M_PROPERTY(String,     beginFontFamily,       setBeginFontFamily)
    M_PROPERTY(double,     beginFontSize,         setBeginFontSize)
    M_PROPERTY(FontStyle,  beginFontStyle,        setBeginFontStyle)
    M_PROPERTY(PointF,     beginTextOffset,       setBeginTextOffset)

    M_PROPERTY2(TextPlace, continueTextPlace,     setContinueTextPlace, TextPlace::AUTO)
    M_PROPERTY(String,     continueText,          setContinueText)
    M_PROPERTY(Align,      continueTextAlign,     setContinueTextAlign)
    M_PROPERTY(String,     continueFontFamily,    setContinueFontFamily)
    M_PROPERTY(double,     continueFontSize,      setContinueFontSize)
    M_PROPERTY(FontStyle,  continueFontStyle,     setContinueFontStyle)
    M_PROPERTY(PointF,     continueTextOffset,    setContinueTextOffset)

    M_PROPERTY2(TextPlace, endTextPlace,          setEndTextPlace,      TextPlace::AUTO)
    M_PROPERTY(String,     endText,               setEndText)
    M_PROPERTY(Align,      endTextAlign,          setEndTextAlign)
    M_PROPERTY(String,     endFontFamily,         setEndFontFamily)
    M_PROPERTY(double,     endFontSize,           setEndFontSize)
    M_PROPERTY(FontStyle,  endFontStyle,          setEndFontStyle)
    M_PROPERTY(PointF,     endTextOffset,         setEndTextOffset)
    M_PROPERTY(bool,       textSizeSpatiumDependent, setTextSizeSpatiumDependent)
    M_PROPERTY2(bool,      maskBarlines,          setMaskBarlines,      false)
    M_PROPERTY2(bool,      lineAtTextMiddle,      setLineAtTextMiddle,  false)

public:
    TextLineBase(const ElementType& type, EngravingItem* parent, ElementFlags = ElementFlag::NOTHING);

    void spatiumChanged(double /*oldValue*/, double /*newValue*/) override;

    PropertyValue getProperty(Pid id) const override;
    bool setProperty(Pid propertyId, const PropertyValue&) override;
    PropertyValue propertyDefault(Pid) const override;

    static const std::array<Pid, 29>& textLineBasePropertyIds();

    //! Of all its texts. A line has no value of its own: it is the one of the text style with its name, if there is one
    double textLetterSpacing() const;

    //! The line of the user it is drawn as: its id in the library of the score, or empty. Only for lines that
    //! have no meaning of their own (text lines and note-anchored lines)
    const String& definitionId() const { return m_definitionId; }
    //! Nothing for an ordinary line, and if the library does not have the definition: it is then drawn as it is
    SymbolDefinitionPtr definition() const;
    bool canHaveDefinition() const { return isTextLine() || isNoteLine(); }

    //! What is in the middle of a line that has a definition: its own text (Pid::BEGIN_TEXT, there without any
    //! formatting), or the one of the definition
    String middleText() const;

    //! Its own thickness profile, or the one of its definition
    std::vector<PointF> lineProfile() const;
    void setLineProfile(const std::vector<PointF>& profile);

    //! Lines that go from beat to beat, and whose ends can have a text
    bool canHaveMiddleTexts() const;
    bool hasMiddleTexts() const { return !m_middleTexts.empty() && canHaveMiddleTexts(); }
    const LineMiddleTexts& middleTexts() const { return m_middleTexts; }
    void setMiddleTexts(const LineMiddleTexts& texts) { m_middleTexts = texts; }
    //! Behind the others if it gets no place. Returns its index
    size_t undoAddMiddleText(const String& text, const std::optional<Fraction>& tick = std::nullopt);
    void undoRemoveMiddleText(size_t index);
    //! The time at which each of them stands. It is in the order of the texts, and between the ends of the line
    std::vector<Fraction> middleTextTicks() const;
    //! With the places where they stand now, so that they do not move when one of them does
    LineMiddleTexts placedMiddleTexts() const;
    //! They stay with their music if time is inserted or removed
    void undoFollowInsertedTime(const Fraction& tick, const Fraction& len);
    void undoKeepBeats(const Fraction& oldStart) override;
    void undoScaleMiddleTexts(const Fraction& scale);

    PointF linePos(Grip grip, System** system) const override;

    void reset() override;

    String accessibleInfo() const override;

protected:
    friend class TextLineBaseSegment;

    PropertyValue styleValue(Pid, Sid) const override;

private:
    Fraction nearestBeat(const Fraction& tick, const Fraction& after, const Fraction& before) const;
    void undoMoveMiddleTexts(const std::function<Fraction(const Fraction&)>& moved);

    String m_definitionId;
    std::vector<PointF> m_lineProfile;
    LineMiddleTexts m_middleTexts;
    std::shared_ptr<LineMiddleTextDrag> m_middleTextDrag; // while one is dragged, by whichever of the segments
};

inline bool isSystemTextLine(const EngravingItem* element)
{
    return element && element->isTextLineBase() && element->systemFlag();
}
} // namespace mu::engraving

#endif
