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
#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <memory>

#include "draw/utils/pathrecorder.h"
#include "global/types/string.h"

#include "dom/factory.h"
#include "dom/masterscore.h"
#include "dom/measure.h"
#include "dom/mscore.h"
#include "dom/musicshape.h"
#include "dom/segment.h"
#include "dom/symbol.h"
#include "dom/system.h"
#include "dom/textline.h"
#include "dom/undo.h"
#include "officialexport/officiallayoutbaker.h"
#include "style/defaultstyle.h"
#include "symbols/symboldefinitionrw.h"
#include "symbols/symboldrawing.h"
#include "symbols/symbollibrary.h"
#include "symbols/symbollineends.h"

#include "utils/scorerw.h"

using namespace muse;
using namespace muse::draw;
using namespace mu::engraving;

using Cap = SymbolLineCap::Type;
using Body = SymbolLineBody::Type;
using Frame = SymbolLayer::Frame;

static const String SCORE(u"symbols_data/twoParts.mscx"); // four measures of four quarters in each of two systems
static const Color RED(200, 0, 0);

//! Lines, symbols and boxes with other styles than the default ones
class Engraving_SymbolStyleTests : public ::testing::Test
{
protected:
    void SetUp() override
    {
        m_useRead302 = MScore::useRead302InTestMode;
        MScore::useRead302InTestMode = false;
        m_score.reset(ScoreRW::readScore(SCORE));
        ASSERT_TRUE(m_score);
        m_spatium = m_score->style().spatium();
    }

    void TearDown() override
    {
        MScore::useRead302InTestMode = m_useRead302;
    }

    TextLine* addLine(const SymbolDefinition& definition, int from, int to)
    {
        m_score->symbolLibrary()->merge({ std::make_shared<const SymbolDefinition>(definition) });
        TextLine* line = Factory::createTextLine(m_score->dummy());
        line->setProperty(Pid::SYMBOL_DEFINITION, definition.id);
        line->setTrack(0);
        line->setTrack2(0);
        line->setTick(Fraction(from, 4));
        line->setTick2(Fraction(to, 4));
        m_score->startCmd(TranslatableString::untranslatable("Symbol style tests"));
        m_score->undoAddElement(line);
        m_score->endCmd();
        return line;
    }

    std::unique_ptr<MasterScore> m_score;
    double m_spatium = 0.0;

private:
    bool m_useRead302 = false;
};

//---------------------------------------------------------
//   Helpers
//---------------------------------------------------------

static const std::vector<Cap> DRAWN_ENDS { Cap::Arrow, Cap::OpenArrow, Cap::HalfArrow, Cap::Circle, Cap::Square, Cap::Diamond, Cap::Bar,
                                           Cap::Hook };
static const std::vector<Body> BODIES { Body::None, Body::Single, Body::Double, Body::Glyphs, Body::Profile, Body::Wave };

static SymbolDrawing::Params paramsOf()
{
    return SymbolDrawing::params(DefaultStyle::defaultStyle(), SPATIUM20);
}

static SymbolDefinition lineDefinition(Body type = Body::Single)
{
    SymbolDefinition line;
    line.id = u"line";
    line.name = u"Line";
    line.kind = SymbolKind::Line;
    line.body.type = type;
    line.body.glyph = u"wiggleTrill";
    line.body.profile = { PointF(0.0, 0.5), PointF(1.0, 1.5) };
    return line;
}

static SymbolLayer textLayer(const String& text)
{
    SymbolLayer layer;
    layer.type = SymbolLayer::Type::Text;
    layer.text = text;
    layer.fontSize = 12.0;
    return layer;
}

static SymbolLineGeometry geometryOf(double spatiums = 20.0)
{
    SymbolLineGeometry line;
    line.end = PointF(spatiums * SPATIUM20, 0.0);
    return line;
}

//! Text in its real size, as in a file
template<typename Func>
static PathRecorder::Items record(Func draw)
{
    const double pixelRatio = MScore::pixelRatio;
    MScore::pixelRatio = 1.0;
    const PathRecorder::Items items = PathRecorder::record(draw, DPI);
    MScore::pixelRatio = pixelRatio;
    return items;
}

static PathRecorder::Items drawn(const SymbolDefinition& line, const SymbolLineGeometry& geometry,
                                 const SymbolDrawing::Params& params = paramsOf(), const Color& color = Color::BLACK)
{
    return record([&](Painter* painter) { SymbolDrawing::drawLine(line, geometry, params, painter, color); });
}

static SymbolDefinition savedAndRead(const SymbolDefinition& definition)
{
    const auto found = SymbolDefinitionRW::fromData(SymbolDefinitionRW::toData({ std::make_shared<const SymbolDefinition>(definition) }));
    EXPECT_TRUE(found && found->size() == 1);
    return found && !found->empty() ? *found->front() : SymbolDefinition();
}

static std::string dataOf(const SymbolDefinition& definition)
{
    const ByteArray data = SymbolDefinitionRW::toData({ std::make_shared<const SymbolDefinition>(definition) });
    return std::string(data.constChar(), data.size());
}

static std::string nameOf(const Cap cap, const Body body)
{
    return "end " + std::to_string(int(cap)) + ", line " + std::to_string(int(body));
}

//---------------------------------------------------------
//   Files
//---------------------------------------------------------

TEST_F(Engraving_SymbolStyleTests, everyStyleSurvivesSaving)
{
    SymbolDefinition line = lineDefinition(Body::Wave);
    line.color = RED;
    line.body.dash = LineType::DASHED;
    line.body.dashLength = 1.25;
    line.body.dashGap = 0.3;
    line.body.hasRoundEnds = true;
    line.body.lineCount = 4;
    line.body.glyphScale = 1.5;
    line.body.glyphGap = -0.2;
    line.body.waveForm = SymbolLineBody::WaveForm::Square;
    line.body.waveLength = 2.5;
    line.body.middle = { textLayer(u"2\u2033") };
    line.body.middle[0].font = u"Times New Roman";
    line.body.middle[0].letterSpacing = 12.0;
    line.body.middle[0].frame = Frame::Circle;
    line.body.middle[0].framePadding = 0.6;
    line.body.middle[0].frameWidth = 0.2;
    line.body.middle[0].color = Color(0, 90, 200, 128);
    line.body.middle[0].isMirrored = true;
    line.body.middlePlace = SymbolLineBody::MiddlePlace::Below;
    line.body.middleAt = 0.25;
    line.body.middleGap = 0.9;
    line.startCap = SymbolLineEnds::ofType(Cap::Circle);
    line.startCap.isFilled = false;
    line.startCap.strokeWidth = 0.3;
    line.startCap.isRepeated = true;
    line.startCap.isRepeatedInBrackets = false;
    line.endCap.type = Cap::HalfArrow;
    line.endCap.size = 2.0;
    line.endCap.width = 0.5;
    line.endCap.notch = 0.4;
    line.endCap.gap = 0.25;
    line.endCap.slant = -15.0;
    line.endCap.isLower = true;

    const SymbolDefinition read = savedAndRead(line);
    EXPECT_EQ(dataOf(read), dataOf(line));
    EXPECT_EQ(read.color, line.color);
    EXPECT_EQ(read.body.type, Body::Wave);
    EXPECT_DOUBLE_EQ(read.body.dashLength, 1.25);
    EXPECT_DOUBLE_EQ(read.body.dashGap, 0.3);
    EXPECT_TRUE(read.body.hasRoundEnds);
    EXPECT_EQ(read.body.lineCount, 4);
    EXPECT_DOUBLE_EQ(read.body.glyphScale, 1.5);
    EXPECT_DOUBLE_EQ(read.body.glyphGap, -0.2);
    EXPECT_EQ(read.body.waveForm, SymbolLineBody::WaveForm::Square);
    EXPECT_DOUBLE_EQ(read.body.waveLength, 2.5);
    EXPECT_EQ(read.body.middlePlace, SymbolLineBody::MiddlePlace::Below);
    EXPECT_DOUBLE_EQ(read.body.middleAt, 0.25);
    EXPECT_DOUBLE_EQ(read.body.middleGap, 0.9);
    ASSERT_EQ(read.body.middle.size(), size_t(1));
    EXPECT_EQ(read.body.middle[0].font, String(u"Times New Roman"));
    EXPECT_DOUBLE_EQ(read.body.middle[0].letterSpacing, 12.0);
    EXPECT_EQ(read.body.middle[0].frame, Frame::Circle);
    EXPECT_DOUBLE_EQ(read.body.middle[0].framePadding, 0.6);
    EXPECT_DOUBLE_EQ(read.body.middle[0].frameWidth, 0.2);
    EXPECT_EQ(read.body.middle[0].color, line.body.middle[0].color);
    EXPECT_TRUE(read.body.middle[0].isMirrored);
    EXPECT_EQ(read.startCap.type, Cap::Circle);
    EXPECT_FALSE(read.startCap.isFilled);
    EXPECT_DOUBLE_EQ(read.startCap.strokeWidth, 0.3);
    EXPECT_TRUE(read.startCap.isRepeated);
    EXPECT_FALSE(read.startCap.isRepeatedInBrackets);
    EXPECT_EQ(read.endCap.type, Cap::HalfArrow);
    EXPECT_DOUBLE_EQ(read.endCap.width, 0.5);
    EXPECT_DOUBLE_EQ(read.endCap.notch, 0.4);
    EXPECT_DOUBLE_EQ(read.endCap.gap, 0.25);
    EXPECT_DOUBLE_EQ(read.endCap.slant, -15.0);
    EXPECT_TRUE(read.endCap.isLower);

    SymbolDefinition box;
    box.id = u"box";
    box.name = u"Box";
    box.kind = SymbolKind::Shape;
    box.shape.dashLength = 0.8;
    box.shape.dashGap = 0.4;
    box.shape.verticalPadding = 0.0;
    box.shape.fillOpacity = 0.5;
    box.shape.fillColor = RED;
    box.shape.hasLeft = false;
    box.shape.hasBottom = false;
    const SymbolDefinition readBox = savedAndRead(box);
    EXPECT_EQ(dataOf(readBox), dataOf(box));
    EXPECT_EQ(readBox.shape.verticalPadding, std::optional<double>(0.0));
    EXPECT_EQ(readBox.shape.fillColor, box.shape.fillColor);
    EXPECT_FALSE(readBox.shape.hasLeft);
    EXPECT_TRUE(readBox.shape.hasTop);
    EXPECT_TRUE(readBox.shape.hasRight);
    EXPECT_FALSE(readBox.shape.hasBottom);

    // A line goes into a drawing, but not into an arrow
    line.endCap.gap = -0.5;
    EXPECT_DOUBLE_EQ(savedAndRead(line).endCap.gap, 0.0);
    line.endCap.type = Cap::Layers;
    EXPECT_DOUBLE_EQ(savedAndRead(line).endCap.gap, -0.5);

    SymbolDefinition path;
    path.id = u"path";
    path.name = u"Path";
    SymbolLayer layer;
    layer.type = SymbolLayer::Type::Path;
    layer.path.moveTo(0.0, 0.0);
    layer.path.lineTo(1.0, 1.0);
    layer.dash = LineType::DOTTED;
    layer.hasRoundEnds = false;
    layer.hasRoundCorners = false;
    path.layers = { layer };
    const SymbolDefinition readPath = savedAndRead(path);
    EXPECT_EQ(readPath.layers.at(0).dash, LineType::DOTTED);
    EXPECT_FALSE(readPath.layers.at(0).hasRoundEnds);
    EXPECT_FALSE(readPath.layers.at(0).hasRoundCorners);
}

TEST_F(Engraving_SymbolStyleTests, oldLooksAreWrittenAsBefore)
{
    SymbolDefinition line = lineDefinition();
    line.body.glyph.clear();
    line.body.profile.clear();
    line.startCap.type = Cap::Hook;
    line.endCap.type = Cap::Arrow;
    const std::string data = dataOf(line);
    EXPECT_NE(data.find("<StartCap type=\"hook\"/>"), std::string::npos) << data;
    EXPECT_NE(data.find("<EndCap type=\"arrow\"/>"), std::string::npos) << data;
    for (const char* name : { "color", "width", "filled", "notch", "dashLength", "lines", "middle", "roundEnds", "wave" }) {
        EXPECT_EQ(data.find(std::string(" ") + name + "="), std::string::npos) << name << data;
    }
}

TEST_F(Engraving_SymbolStyleTests, damagedValuesAreBroughtBack)
{
    const std::string data
        = "<SymbolLibrary version=\"3\"><SymbolDefinitions><Definition id=\"a\" kind=\"line\" color=\"nonsense\"><name>A</name>"
          "<Body type=\"double\" lines=\"900\" dash=\"dashed\" dashLength=\"-4\" dashGap=\"nan\" waveLength=\"0\" middleAt=\"7\"/>"
          "<EndCap type=\"arrow\" width=\"0\" notch=\"5\" slant=\"900\" gap=\"-1\"/></Definition></SymbolDefinitions></SymbolLibrary>";
    const auto found = SymbolDefinitionRW::fromData(ByteArray(data.data(), data.size()));
    ASSERT_TRUE(found && found->size() == 1);
    const SymbolDefinition& line = *found->front();
    EXPECT_FALSE(line.color);
    EXPECT_EQ(line.body.lineCount, SymbolLineBody::MAX_LINES);
    EXPECT_GE(line.body.dashLength, 0.0);
    EXPECT_TRUE(std::isfinite(line.body.dashGap));
    EXPECT_GT(line.body.waveLength, 0.0);
    EXPECT_LE(line.body.middleAt, 1.0);
    EXPECT_GT(line.endCap.width, 0.0);
    EXPECT_LT(line.endCap.notch, 1.0);
    EXPECT_LE(line.endCap.slant, 80.0);
    EXPECT_GE(line.endCap.gap, 0.0);
}

//---------------------------------------------------------
//   What is drawn, and the space it takes
//---------------------------------------------------------

TEST_F(Engraving_SymbolStyleTests, shapeContainsWhatIsDrawn)
{
    // The old outlines of arrows and hooks are a little smaller than what is drawn, and keep their size
    const double tolerance = 0.16 * SPATIUM20;
    for (const Body body : BODIES) {
        for (const Cap cap : DRAWN_ENDS) {
            for (const bool isFilled : { true, false }) {
                for (const double gap : { 0.0, 0.7 }) {
                    for (const bool isBelow : { false, true }) {
                        SymbolDefinition line = lineDefinition(body);
                        line.startCap = SymbolLineEnds::ofType(cap);
                        line.startCap.isFilled = isFilled;
                        line.startCap.gap = gap;
                        line.startCap.size = 1.6;
                        line.endCap = line.startCap;
                        line.endCap.notch = 0.5;
                        line.endCap.slant = 30.0;
                        line.endCap.isLower = true;
                        line.endCap.strokeWidth = 0.3;
                        SymbolLineGeometry geometry = geometryOf();
                        geometry.isBelow = isBelow;
                        const RectF area = SymbolDrawing::lineShape(line, geometry, paramsOf()).bbox();
                        const RectF ink = PathRecorder::boundingRect(drawn(line, geometry));
                        EXPECT_TRUE(area.adjusted(-tolerance, -tolerance, tolerance, tolerance).contains(ink)) << nameOf(cap, body);
                        EXPECT_LT(area.height() - ink.height(), 4.0 * tolerance) << nameOf(cap, body);
                    }
                }
            }
        }
    }
}

TEST_F(Engraving_SymbolStyleTests, endsStayWithinTheLine)
{
    // The line is as long as before, whatever is at its ends
    for (const Cap cap : DRAWN_ENDS) {
        for (const bool isFilled : { true, false }) {
            SymbolDefinition line = lineDefinition();
            line.startCap = SymbolLineEnds::ofType(cap);
            line.startCap.isFilled = isFilled;
            line.endCap = line.startCap;
            const RectF ink = PathRecorder::boundingRect(drawn(line, geometryOf()));
            // The recorder does not count how far the corners of an outline stick out
            const bool hasCorners = !isFilled && (cap == Cap::Arrow || cap == Cap::Diamond);
            const double tolerance = (cap == Cap::OpenArrow || hasCorners ? 0.2 : 0.02) * SPATIUM20;
            EXPECT_NEAR(ink.left(), 0.0, tolerance) << nameOf(cap, Body::Single) << isFilled;
            EXPECT_NEAR(ink.right(), 20.0 * SPATIUM20, tolerance) << nameOf(cap, Body::Single) << isFilled;
        }
    }
}

TEST_F(Engraving_SymbolStyleTests, lineMeetsItsEnd)
{
    for (const Cap cap : DRAWN_ENDS) {
        for (const bool isFilled : { true, false }) {
            for (const double notch : { 0.0, 0.5, 0.9 }) {
                SymbolDefinition line = lineDefinition();
                line.endCap = SymbolLineEnds::ofType(cap);
                line.endCap.size = 2.0;
                line.endCap.isFilled = isFilled;
                line.endCap.notch = SymbolLineEnds::isArrow(cap) ? notch : 0.0;
                const PathRecorder::Items items = drawn(line, geometryOf());
                ASSERT_EQ(items.size(), 2u) << nameOf(cap, Body::Single);
                const double body = items.front().path.boundingRect().right();
                const double end = PathRecorder::boundingRect({ items.back() }).left();
                EXPECT_LT(end, body + 0.05 * SPATIUM20) << nameOf(cap, Body::Single) << " filled " << isFilled << " notch " << notch;

                // Set apart, there is as much between them as it should be
                line.endCap.gap = 0.8;
                const PathRecorder::Items apart = drawn(line, geometryOf());
                if (cap != Cap::Hook && notch == 0.0 && cap != Cap::OpenArrow) {
                    EXPECT_NEAR(PathRecorder::boundingRect({ apart.back() }).left() - apart.front().path.boundingRect().right(),
                                0.8 * SPATIUM20, 0.16 * SPATIUM20) << nameOf(cap, Body::Single) << isFilled;
                }
            }
        }
    }
}

TEST_F(Engraving_SymbolStyleTests, arrowsHaveTheShapeTheyAreGiven)
{
    SymbolDefinition line = lineDefinition();
    line.endCap.type = Cap::Arrow;
    line.endCap.size = 2.0;
    for (const double width : { 0.4, 0.8, 2.0 }) {
        line.endCap.width = width;
        const RectF head = drawn(line, geometryOf()).back().path.boundingRect();
        EXPECT_NEAR(head.width(), 2.0 * SPATIUM20, 0.01);
        EXPECT_NEAR(head.height(), 2.0 * width * SPATIUM20, 0.01);
    }
    // A notch does not change how large it is
    line.endCap.notch = 0.6;
    const RectF head = drawn(line, geometryOf()).back().path.boundingRect();
    EXPECT_NEAR(head.width(), 2.0 * SPATIUM20, 0.01);

    line.endCap.type = Cap::HalfArrow;
    const RectF upper = drawn(line, geometryOf()).back().path.boundingRect();
    line.endCap.isLower = true;
    const RectF lower = drawn(line, geometryOf()).back().path.boundingRect();
    EXPECT_NEAR(upper.top(), -lower.bottom(), 0.01);
    EXPECT_LT(upper.center().y(), 0.0);
}

TEST_F(Engraving_SymbolStyleTests, endAsDrawingLooksTheSame)
{
    for (const Cap cap : DRAWN_ENDS) {
        for (const bool isStart : { true, false }) {
            SymbolDefinition line = lineDefinition(Body::None);
            SymbolLineCap& end = isStart ? line.startCap : line.endCap;
            end = SymbolLineEnds::ofType(cap);
            end.isFilled = cap != Cap::Circle;
            end.notch = 0.3;
            const RectF before = PathRecorder::boundingRect(drawn(line, geometryOf()));
            end.layers = SymbolLineEnds::layers(end, line.body, isStart, false);
            end.type = Cap::Layers;
            const RectF after = PathRecorder::boundingRect(drawn(line, geometryOf()));
            const double tolerance = cap == Cap::OpenArrow ? 0.15 * SPATIUM20 : 0.01;
            EXPECT_NEAR(before.left(), after.left(), tolerance) << nameOf(cap, Body::None);
            EXPECT_NEAR(before.right(), after.right(), tolerance) << nameOf(cap, Body::None);
            EXPECT_NEAR(before.top(), after.top(), 0.01) << nameOf(cap, Body::None);
            EXPECT_NEAR(before.bottom(), after.bottom(), 0.01) << nameOf(cap, Body::None);
        }
    }
}

TEST_F(Engraving_SymbolStyleTests, dashesHaveTheirLengths)
{
    SymbolDefinition line = lineDefinition();
    line.body.dash = LineType::DASHED;
    line.body.dashLength = 1.0;
    line.body.dashGap = 3.0;
    const PathRecorder::Items items = drawn(line, geometryOf());
    EXPECT_EQ(items.size(), 6u); // 1 + 5 * 3.8
    EXPECT_NEAR(items.front().path.boundingRect().width(), SPATIUM20, 0.01);
    EXPECT_NEAR(items.back().path.boundingRect().right(), 20.0 * SPATIUM20, 0.01);

    line.body.dashLength = 0.0;
    line.body.dashGap = 0.0;
    EXPECT_NEAR(drawn(line, geometryOf()).front().path.boundingRect().width(), 5.0 * line.body.width * SPATIUM20, 0.01);
}

TEST_F(Engraving_SymbolStyleTests, severalLinesAreParallel)
{
    SymbolDefinition line = lineDefinition(Body::Double);
    for (int count = 2; count <= SymbolLineBody::MAX_LINES; ++count) {
        line.body.lineCount = count;
        const PathRecorder::Items items = drawn(line, geometryOf());
        ASSERT_EQ(items.size(), size_t(count));
        EXPECT_NEAR(items[1].path.boundingRect().center().y() - items[0].path.boundingRect().center().y(), line.body.gap * SPATIUM20, 0.01);
        EXPECT_NEAR(PathRecorder::boundingRect(items).center().y(), 0.0, 0.01);
    }
}

TEST_F(Engraving_SymbolStyleTests, waveIsAsHighAsItsProfile)
{
    for (const auto form : { SymbolLineBody::WaveForm::Round, SymbolLineBody::WaveForm::Pointed, SymbolLineBody::WaveForm::Square }) {
        SymbolDefinition line = lineDefinition(Body::Wave);
        line.body.waveForm = form;
        line.body.waveLength = 1.25;
        line.body.profile = { PointF(0.0, 0.0), PointF(1.0, 2.0) };
        const PathRecorder::Items items = drawn(line, geometryOf());
        ASSERT_EQ(items.size(), 1u);
        const RectF box = items.front().path.boundingRect();
        EXPECT_NEAR(box.left(), 0.0, 0.01);
        EXPECT_NEAR(box.right(), 20.0 * SPATIUM20, 0.01);
        EXPECT_GT(box.height(), 1.8 * SPATIUM20);
        EXPECT_LE(box.height(), 2.01 * SPATIUM20);

        // Narrow at the start
        SymbolLineGeometry half = geometryOf(10.0);
        half.to = 0.5;
        EXPECT_LT(drawn(line, half).front().path.boundingRect().height(), 1.1 * SPATIUM20);
    }
}

TEST_F(Engraving_SymbolStyleTests, middleStandsWhereItShould)
{
    SymbolDefinition line = lineDefinition();
    line.body.middle = { textLayer(u"accel.") };
    auto textOf = [&]() {
        const Shape shape = SymbolDrawing::lineShape(line, geometryOf(), paramsOf());
        RectF text;
        for (const ShapeElement& element : shape.elements()) {
            text = element.height() > text.height() ? RectF(element) : text;
        }
        return text;
    };
    const double middle = 10.0 * SPATIUM20;
    EXPECT_NEAR(textOf().center().x(), middle, 0.01);

    line.body.middlePlace = SymbolLineBody::MiddlePlace::Above;
    EXPECT_NEAR(-textOf().bottom(), (line.body.middleGap + line.body.width * 0.5) * SPATIUM20, 0.01);
    line.body.middlePlace = SymbolLineBody::MiddlePlace::Below;
    line.body.middleGap = 1.5;
    EXPECT_NEAR(textOf().top(), (1.5 + line.body.width * 0.5) * SPATIUM20, 0.01);

    line.body.middlePlace = SymbolLineBody::MiddlePlace::InLine;
    line.body.middleAt = 0.0;
    EXPECT_NEAR(textOf().left(), 0.0, 0.01);
    line.body.middleAt = 1.0;
    EXPECT_NEAR(textOf().right(), 20.0 * SPATIUM20, 0.01);
    line.body.middleAt = 0.25;
    EXPECT_NEAR(textOf().center().x(), 5.0 * SPATIUM20, 0.01);
}

TEST_F(Engraving_SymbolStyleTests, frameFitsTheText)
{
    SymbolLayer layer = textLayer(u"x");
    const RectF plain = SymbolDrawing::layerBBox(layer, paramsOf());
    for (const Frame frame : { Frame::Box, Frame::RoundedBox, Frame::Circle }) {
        layer.frame = frame;
        const RectF framed = SymbolDrawing::layerBBox(layer, paramsOf());
        EXPECT_TRUE(framed.contains(plain));
        EXPECT_NEAR(framed.center().x(), plain.center().x(), 0.01);
        const PathRecorder::Items items = record([&](Painter* painter) {
            SymbolDrawing::draw({ layer }, paramsOf(), painter, Color::BLACK);
        });
        EXPECT_TRUE(framed.adjusted(-0.01, -0.01, 0.01, 0.01).contains(PathRecorder::boundingRect(items)));
    }
    EXPECT_NEAR(SymbolDrawing::layerBBox(layer, paramsOf()).width(), SymbolDrawing::layerBBox(layer, paramsOf()).height(), 0.01);

    // A small letter and a capital one have frames of the same height
    layer.frame = Frame::Box;
    SymbolLayer capital = layer;
    capital.text = u"H";
    EXPECT_NEAR(SymbolDrawing::layerBBox(layer, paramsOf()).height(), SymbolDrawing::layerBBox(capital, paramsOf()).height(),
                0.1 * SPATIUM20);
}

TEST_F(Engraving_SymbolStyleTests, textIsSpacedAndMirrored)
{
    SymbolLayer layer = textLayer(u"tasto");
    const RectF plain = SymbolDrawing::layerBBox(layer, paramsOf());
    layer.letterSpacing = 50.0;
    EXPECT_GT(SymbolDrawing::layerBBox(layer, paramsOf()).width(), 1.2 * plain.width());
    layer.letterSpacing = 0.0;
    layer.isMirrored = true;
    const RectF mirrored = SymbolDrawing::layerBBox(layer, paramsOf());
    EXPECT_NEAR(mirrored.left(), -plain.right(), 0.01);
    EXPECT_NEAR(mirrored.right(), -plain.left(), 0.01);
    const PathRecorder::Items items = record([&](Painter* painter) {
        SymbolDrawing::draw({ layer }, paramsOf(), painter, Color::BLACK);
    });
    EXPECT_NEAR(PathRecorder::boundingRect(items).left(), mirrored.left(), 0.1 * SPATIUM20);
}

//---------------------------------------------------------
//   Boxes
//---------------------------------------------------------

TEST_F(Engraving_SymbolStyleTests, boxHasTheSidesItIsGiven)
{
    SymbolDefinition box;
    box.kind = SymbolKind::Shape;
    SymbolShapeGeometry geometry;
    geometry.hasBox = true;
    geometry.box = RectF(0.0, 0.0, 10.0 * SPATIUM20, 5.0 * SPATIUM20);
    const SymbolDefinition continuation = *SymbolDrawing::plainContinuation();
    for (const double radius : { 0.0, 1.0 }) {
        for (int sides = 0; sides < 16; ++sides) {
            box.shape.cornerRadius = radius;
            box.shape.hasLeft = sides & 1;
            box.shape.hasTop = sides & 2;
            box.shape.hasRight = sides & 4;
            box.shape.hasBottom = sides & 8;
            const PathRecorder::Items items = record([&](Painter* painter) {
                SymbolDrawing::drawShape(box, geometry, continuation, paramsOf(), painter, Color::BLACK);
            });
            const RectF ink = items.empty() ? RectF() : items.front().path.boundingRect();
            const int count = int(box.shape.hasLeft) + int(box.shape.hasTop) + int(box.shape.hasRight) + int(box.shape.hasBottom);
            EXPECT_EQ(ink.isNull(), count == 0) << sides;
            // As wide as its horizontal sides
            const bool isWide = box.shape.hasTop || box.shape.hasBottom || (box.shape.hasLeft && box.shape.hasRight);
            const bool isHigh = box.shape.hasLeft || box.shape.hasRight || (box.shape.hasTop && box.shape.hasBottom);
            EXPECT_NEAR(ink.width(), isWide ? geometry.box.width() : 0.0, 0.01) << sides;
            EXPECT_NEAR(ink.height(), isHigh ? geometry.box.height() : 0.0, 0.01) << sides;
            EXPECT_EQ(SymbolDrawing::shapeShape(box, geometry, continuation, paramsOf()).elements().size(), size_t(count)) << sides;
        }
    }
}

//---------------------------------------------------------
//   Colors
//---------------------------------------------------------

TEST_F(Engraving_SymbolStyleTests, ownColorGivesWayToSelectionAndProperties)
{
    SymbolDefinition definition = lineDefinition();
    definition.color = RED;
    TextLine* line = addLine(definition, 0, 4);
    auto* segment = static_cast<TextLineBaseSegment*>(line->frontSegment());
    auto colorNow = [&]() {
        const SymbolDrawing::Params params = SymbolDrawing::params(segment);
        return SymbolDrawing::colorOf(line->definition()->color, params, segment->curColor(line->visible(), line->lineColor()));
    };
    EXPECT_EQ(colorNow(), RED);

    m_score->setPrinting(true);
    EXPECT_EQ(colorNow(), RED);
    m_score->setPrinting(false);

    m_score->select(segment);
    EXPECT_NE(colorNow(), RED);
    m_score->deselectAll();
    EXPECT_EQ(colorNow(), RED);

    const Color blue(0, 0, 200);
    line->setLineColor(blue);
    EXPECT_EQ(colorNow(), blue);
}

TEST_F(Engraving_SymbolStyleTests, partsHaveTheirOwnColors)
{
    SymbolDefinition line = lineDefinition();
    line.color = RED;
    line.body.middle = { textLayer(u"2") };
    line.body.middle[0].color = Color(0, 0, 200);
    SymbolDrawing::Params params = paramsOf();
    std::vector<Color> colors;
    for (const PathRecorder::Item& item : drawn(line, geometryOf(), params)) {
        colors.push_back(item.color);
    }
    EXPECT_EQ(colors, std::vector<Color>({ RED, RED, Color(0, 0, 200) }));

    // An item that is drawn in another color is so as a whole
    params.plainColor = Color::BLACK;
    for (const PathRecorder::Item& item : drawn(line, geometryOf(), params, Color(0, 200, 0))) {
        EXPECT_EQ(item.color, Color(0, 200, 0));
    }

    params.isInverted = true;
    params.plainColor = Color::WHITE;
    EXPECT_EQ(drawn(line, geometryOf(), params, Color::WHITE).front().color, RED.inverted());
}

//---------------------------------------------------------
//   In the score
//---------------------------------------------------------

TEST_F(Engraving_SymbolStyleTests, startIsRepeatedInTheNextSystem)
{
    SymbolDefinition definition = lineDefinition();
    definition.startCap.type = Cap::Layers;
    definition.startCap.layers = { textLayer(u"pont.") };
    TextLine* line = addLine(definition, 8, 24);
    ASSERT_EQ(line->spannerSegments().size(), size_t(2));
    auto widestBefore = [&](size_t system) { // what stands left of the line
        const auto* segment = static_cast<const TextLineBaseSegment*>(line->spannerSegments().at(system));
        double right = 0.0;
        for (const PathRecorder::Item& item : drawn(*line->definition(), segment->definedLine(), SymbolDrawing::params(segment))) {
            if (item.path.boundingRect().height() > 0.5 * m_spatium) {
                right = std::max(right, item.path.boundingRect().right());
            }
        }
        return right;
    };
    const double first = widestBefore(0);
    EXPECT_GT(first, m_spatium);
    EXPECT_EQ(widestBefore(1), 0.0);

    auto setDefinition = [&]() {
        m_score->startCmd(TranslatableString::untranslatable("Symbol style tests"));
        m_score->undo(new ChangeSymbolDefinition(m_score.get(), definition.id, std::make_shared<const SymbolDefinition>(definition)));
        m_score->endCmd();
    };
    definition.startCap.isRepeated = true;
    setDefinition();
    EXPECT_GT(widestBefore(1), first + 0.3 * m_spatium); // with brackets
    EXPECT_NEAR(widestBefore(0), first, 0.01);

    definition.startCap.isRepeatedInBrackets = false;
    setDefinition();
    EXPECT_NEAR(widestBefore(1), first, 0.01);

    m_score->undoRedo(true, nullptr);
    EXPECT_GT(widestBefore(1), first + 0.3 * m_spatium);
}

TEST_F(Engraving_SymbolStyleTests, boxKeepsItsDistances)
{
    SymbolDefinition definition;
    definition.id = u"box";
    definition.name = u"Box";
    definition.kind = SymbolKind::Shape;
    auto boxOf = [&](const SymbolDefinition& box) {
        m_score.reset(ScoreRW::readScore(SCORE));
        m_score->symbolLibrary()->merge({ std::make_shared<const SymbolDefinition>(box) });
        MusicShape* shape = Factory::createMusicShape(m_score->dummy());
        shape->setProperty(Pid::SYMBOL_DEFINITION, box.id);
        shape->setTrack(0);
        shape->setTrack2(0);
        shape->setTick(Fraction(1, 4));
        shape->setTick2(Fraction(3, 4));
        m_score->startCmd(TranslatableString::untranslatable("Symbol style tests"));
        m_score->undoAddElement(shape);
        m_score->endCmd();
        return static_cast<const MusicShapeSegment*>(shape->frontSegment())->geometry().box;
    };
    const RectF even = boxOf(definition);
    definition.shape.verticalPadding = definition.shape.padding + 2.0;
    const RectF high = boxOf(definition);
    EXPECT_NEAR(high.height(), even.height() + 4.0 * m_spatium, 0.01);
    EXPECT_NEAR(high.width(), even.width(), 0.01);
}

TEST_F(Engraving_SymbolStyleTests, officialGetsDashesAndColor)
{
    SymbolDefinition definition = lineDefinition();
    definition.body.dash = LineType::DASHED;
    definition.body.width = 0.2;
    definition.body.dashLength = 1.0;
    definition.body.dashGap = 0.5;
    definition.color = RED;
    addLine(definition, 0, 4);
    SymbolDefinition arrow = lineDefinition();
    arrow.id = u"arrow";
    arrow.endCap.type = Cap::Arrow;
    addLine(arrow, 4, 8);
    const OfficialExportReport report = OfficialLayoutBaker::bake(m_score.get());
    EXPECT_EQ(report.dropped.at(DroppedFeature::SymbolsAsImages), 1); // the arrow
    size_t count = 0;
    for (const auto& pair : m_score->spanner()) {
        if (!pair.second->isTextLine()) {
            continue;
        }
        ++count;
        EXPECT_NEAR(pair.second->getProperty(Pid::DASH_LINE_LEN).toDouble(), 5.0, 1e-6);
        EXPECT_NEAR(pair.second->getProperty(Pid::DASH_GAP_LEN).toDouble(), 2.5, 1e-6);
        EXPECT_EQ(pair.second->getProperty(Pid::COLOR).value<Color>(), RED);
    }
    EXPECT_EQ(count, size_t(1));
}
