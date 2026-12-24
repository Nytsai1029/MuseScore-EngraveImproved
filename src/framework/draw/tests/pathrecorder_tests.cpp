/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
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

#include "draw/painter.h"
#include "draw/utils/pathrecorder.h"

using namespace muse;
using namespace muse::draw;

class Draw_PathRecorderTests : public ::testing::Test
{
};

static ByteArray svg(const std::string& content)
{
    const std::string text = "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 100 50\">" + content + "</svg>";
    return ByteArray(text.c_str(), text.size());
}

static void expectBox(const RectF& box, double x, double y, double width, double height)
{
    EXPECT_NEAR(box.x(), x, 0.05);
    EXPECT_NEAR(box.y(), y, 0.05);
    EXPECT_NEAR(box.width(), width, 0.05);
    EXPECT_NEAR(box.height(), height, 0.05);
}

TEST_F(Draw_PathRecorderTests, strokesAndFillsAreToldApart)
{
    const PathRecorder::Items items = PathRecorder::record([](Painter* painter) {
        painter->setPen(Pen(Color::BLACK, 2.0));
        painter->setBrush(BrushStyle::NoBrush);
        painter->drawRect(RectF(0.0, 0.0, 10.0, 5.0));
        painter->setNoPen();
        painter->setBrush(Brush(Color::BLACK));
        painter->drawRect(RectF(20.0, 0.0, 10.0, 5.0));
        painter->setPen(Pen(Color::BLACK, 1.0));
        painter->drawRect(RectF(40.0, 0.0, 10.0, 5.0));
    }, 360.0);

    ASSERT_EQ(items.size(), size_t(3));
    EXPECT_FALSE(items[0].filled);
    EXPECT_NEAR(items[0].strokeWidth, 2.0, 1e-9);
    EXPECT_TRUE(items[1].filled);
    EXPECT_DOUBLE_EQ(items[1].strokeWidth, 0.0);
    EXPECT_TRUE(items[2].filled);
    EXPECT_NEAR(items[2].strokeWidth, 1.0, 1e-9);
    expectBox(PathRecorder::boundingRect(items), -1.0, -1.0, 51.5, 7.0);
}

TEST_F(Draw_PathRecorderTests, transformationsAreApplied)
{
    const PathRecorder::Items items = PathRecorder::record([](Painter* painter) {
        painter->save();
        painter->translate(100.0, 50.0);
        painter->rotate(90.0);
        painter->scale(2.0, 2.0);
        painter->setPen(Pen(Color::BLACK, 1.0));
        painter->drawLine(PointF(0.0, 0.0), PointF(10.0, 0.0));
        painter->restore();
    }, 360.0);

    ASSERT_EQ(items.size(), size_t(1));
    EXPECT_NEAR(items[0].strokeWidth, 2.0, 1e-9);
    expectBox(items[0].path.boundingRect(), 100.0, 50.0, 0.0, 20.0);
}

TEST_F(Draw_PathRecorderTests, dashesBecomeOutlines)
{
    const PathRecorder::Items items = PathRecorder::record([](Painter* painter) {
        Pen pen(Color::BLACK, 1.0, PenStyle::SolidLine, PenCapStyle::FlatCap);
        pen.setDashPattern({ 2.0, 3.0 });
        painter->setPen(pen);
        painter->drawLine(PointF(0.0, 0.0), PointF(20.0, 0.0));
    }, 360.0);

    ASSERT_EQ(items.size(), size_t(1));
    EXPECT_TRUE(items[0].filled);
    size_t dashes = 0;
    for (size_t i = 0; i < items[0].path.elementCount(); ++i) {
        dashes += items[0].path.elementAt(i).isMoveTo() ? 1 : 0;
    }
    EXPECT_EQ(dashes, size_t(4));
}

TEST_F(Draw_PathRecorderTests, svgShapesAreRead)
{
    SizeF size;
    const PathRecorder::Items items = PathRecorder::fromSvg(svg(
        "<g transform=\"translate(10 5)\"><rect width=\"20\" height=\"10\" fill=\"#ff0000\"/></g>"
        "<circle cx=\"60\" cy=\"25\" r=\"10\" fill=\"none\" stroke=\"black\" stroke-width=\"2\"/>"
        "<path d=\"M0 40 Q 10 30 20 40\" fill=\"none\" stroke=\"black\"/>"), &size);

    ASSERT_EQ(items.size(), size_t(3));
    EXPECT_NEAR(size.width(), 100.0, 1e-9);
    EXPECT_NEAR(size.height(), 50.0, 1e-9);
    expectBox(items[0].path.boundingRect(), 10.0, 5.0, 20.0, 10.0);
    EXPECT_TRUE(items[0].filled);
    EXPECT_EQ(items[0].color, Color(255, 0, 0));
    expectBox(items[1].path.boundingRect(), 50.0, 15.0, 20.0, 20.0);
    EXPECT_NEAR(items[1].strokeWidth, 2.0, 1e-6);
}

//! What is written looks the same when it is read again
TEST_F(Draw_PathRecorderTests, svgRoundTrip)
{
    const PathRecorder::Items items = PathRecorder::record([](Painter* painter) {
        PainterPath path;
        path.moveTo(3.0, 4.0);
        path.cubicTo(10.0, -5.0, 20.0, 15.0, 30.0, 4.0);
        painter->setPen(Pen(Color::BLACK, 1.5));
        painter->drawPath(path);
        painter->setNoPen();
        painter->setBrush(Brush(Color(0, 0, 255, 128)));
        painter->drawEllipse(RectF(5.0, 5.0, 8.0, 6.0));
    }, 360.0);
    const RectF box = PathRecorder::boundingRect(items);

    const PathRecorder::Items found = PathRecorder::fromSvg(PathRecorder::toSvg(items, box));
    ASSERT_EQ(found.size(), items.size());
    for (size_t i = 0; i < items.size(); ++i) {
        const RectF a = items[i].path.boundingRect();
        const RectF b = found[i].path.boundingRect();
        expectBox(b, a.x(), a.y(), a.width(), a.height());
        EXPECT_EQ(found[i].filled, items[i].filled);
        EXPECT_NEAR(found[i].strokeWidth, items[i].strokeWidth, 0.01);
        EXPECT_NEAR(found[i].color.alpha(), items[i].color.alpha(), 1);
    }
}

TEST_F(Draw_PathRecorderTests, damagedSvgGivesNothing)
{
    for (const char* text : { "", "no svg", "<svg", "<html/>" }) {
        EXPECT_TRUE(PathRecorder::fromSvg(ByteArray(text)).empty()) << text;
    }
    EXPECT_TRUE(PathRecorder::fromSvg(svg("")).empty());
}
