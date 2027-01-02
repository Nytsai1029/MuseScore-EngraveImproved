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

#include <cmath>
#include <random>

#include "engraving/dom/masterscore.h"
#include "engraving/dom/mscore.h"
#include "engraving/symbols/symboldefinitionrw.h"
#include "engraving/symbols/symboldrawing.h"
#include "engraving/symbols/symbolpath.h"

#include "symbols/internal/editor/layergeometry.h"
#include "symbols/internal/editor/svgimport.h"
#include "symbols/internal/editor/symbolcanvascontroller.h"
#include "symbols/internal/editor/symboleditordocument.h"

using namespace mu::symbols;
using namespace mu::engraving;
using namespace muse;
using namespace muse::draw;

using Tool = SymbolCanvasController::Tool;
using HandleType = SymbolCanvasController::HandleType;
using EditedPart = SymbolEditorDocument::Part;

class Symbols_EditorTests : public ::testing::Test
{
protected:
    Symbols_EditorTests()
        : m_canvas(&m_document, &Symbols_EditorTests::boxOf)
    {
        SymbolDefinition definition;
        definition.id = u"id";
        m_document.open(definition);
        m_canvas.setPixel(0.02); // 50 pixels to a spatium
    }

    static RectF boxOf(const SymbolLayer& layer)
    {
        const RectF box = SymbolDrawing::layerBBox(layer, SymbolDrawing::params(gpaletteScore->style(), SPATIUM20));
        return RectF(box.x() / SPATIUM20, box.y() / SPATIUM20, box.width() / SPATIUM20, box.height() / SPATIUM20);
    }

    //! Without the width of the line
    RectF pathBox(size_t layer = 0) const
    {
        return LayerGeometry::pathOnCanvas(m_document.layers().at(layer)).boundingRect();
    }

    void drag(const PointF& from, const PointF& to, bool isShift = false, bool isAlt = false)
    {
        m_canvas.press({ from, isShift, isAlt });
        m_canvas.move({ (from + to) * 0.5, isShift, isAlt });
        m_canvas.move({ to, isShift, isAlt });
        m_canvas.release({ to, isShift, isAlt });
    }

    void click(const PointF& pos, bool isShift = false)
    {
        m_canvas.press({ pos, isShift });
        m_canvas.release({ pos, isShift });
    }

    PointF handle(HandleType type, size_t index = 0) const
    {
        for (const SymbolCanvasController::Handle& handle : m_canvas.handles()) {
            if (handle.type == type && handle.index == index) {
                return handle.pos;
            }
        }
        ADD_FAILURE() << "no such handle";
        return PointF();
    }

    void draw(Tool tool, const PointF& from, const PointF& to, bool isShift = false)
    {
        m_canvas.setTool(tool);
        drag(from, to, isShift);
        m_canvas.setTool(Tool::Select);
    }

    void openKind(SymbolKind kind, const std::function<void(SymbolDefinition&)>& change = nullptr)
    {
        SymbolDefinition definition;
        definition.id = u"id";
        definition.kind = kind;
        if (change) {
            change(definition);
        }
        m_document.open(definition);
    }

    static void expectPoint(const PointF& point, double x, double y, double tolerance = 1e-6)
    {
        EXPECT_NEAR(point.x(), x, tolerance);
        EXPECT_NEAR(point.y(), y, tolerance);
    }

    SymbolEditorDocument m_document;
    SymbolCanvasController m_canvas;
};

//---------------------------------------------------------
//   Drawing
//---------------------------------------------------------

TEST_F(Symbols_EditorTests, rectangleSnapsToTheGrid)
{
    draw(Tool::Rectangle, PointF(0.04, -2.05), PointF(1.97, -0.98));
    ASSERT_EQ(m_document.layers().size(), size_t(1));
    expectPoint(pathBox().topLeft(), 0.0, -2.0);
    expectPoint(pathBox().bottomRight(), 2.0, -1.0);
    expectPoint(m_document.layers().front().pos, 1.0, -1.5);
    EXPECT_EQ(m_document.selection().size(), size_t(1));
}

TEST_F(Symbols_EditorTests, altKeyDrawsWithoutSnapping)
{
    m_canvas.setTool(Tool::Rectangle);
    drag(PointF(0.04, -2.05), PointF(1.97, -0.98), false, true);
    expectPoint(pathBox().topLeft(), 0.04, -2.05);
}

TEST_F(Symbols_EditorTests, staffLinesAttractToo)
{
    m_canvas.setStaffLines({ 0.1, 1.1 });
    draw(Tool::Rectangle, PointF(0.0, -1.0), PointF(1.0, 0.13));
    EXPECT_NEAR(pathBox().bottom(), 0.1, 1e-6);
}

TEST_F(Symbols_EditorTests, shiftKeyMakesASquareACircleAndStraightLines)
{
    draw(Tool::Rectangle, PointF(0.0, 0.0), PointF(2.0, 1.0), true);
    EXPECT_NEAR(pathBox().width(), pathBox().height(), 1e-6);
    draw(Tool::Ellipse, PointF(5.0, 0.0), PointF(6.0, 3.0), true);
    EXPECT_NEAR(pathBox(1).width(), 3.0, 1e-3);
    EXPECT_NEAR(pathBox(1).height(), 3.0, 1e-3);
    draw(Tool::Line, PointF(0.0, 5.0), PointF(3.0, 5.25), true);
    EXPECT_NEAR(pathBox(2).height(), 0.0, 1e-6);
}

TEST_F(Symbols_EditorTests, clickWithoutDraggingDrawsNothing)
{
    for (Tool tool : { Tool::Line, Tool::Rectangle, Tool::Ellipse, Tool::Freehand }) {
        m_canvas.setTool(tool);
        click(PointF(1.0, 1.0));
    }
    EXPECT_TRUE(m_document.layers().empty());
    EXPECT_FALSE(m_document.canUndo());
}

TEST_F(Symbols_EditorTests, textAsksToBeTyped)
{
    bool isAsked = false;
    m_canvas.textRequested = [&isAsked]() { isAsked = true; };
    m_canvas.setTool(Tool::Text);
    click(PointF(1.0, 1.0));
    ASSERT_EQ(m_document.layers().size(), size_t(1));
    EXPECT_EQ(m_document.layers().front().type, SymbolLayer::Type::Text);
    EXPECT_TRUE(isAsked);
    EXPECT_EQ(m_canvas.tool(), Tool::Select);
}

TEST_F(Symbols_EditorTests, penDrawsCornersAndCurves)
{
    m_canvas.setTool(Tool::Pen);
    click(PointF(0.0, 0.0));
    click(PointF(2.0, 0.0));
    drag(PointF(2.0, 2.0), PointF(1.0, 2.0)); // with handles
    EXPECT_TRUE(m_document.layers().empty()); // not before it is finished
    EXPECT_TRUE(m_canvas.finish());

    ASSERT_EQ(m_document.layers().size(), size_t(1));
    const PathNodes nodes(LayerGeometry::pathOnCanvas(m_document.layers().front()));
    ASSERT_EQ(nodes.contours().size(), size_t(1));
    ASSERT_EQ(nodes.contours().front().nodes.size(), size_t(3));
    EXPECT_FALSE(nodes.contours().front().isClosed);
    ASSERT_TRUE(nodes.contours().front().nodes.at(2).in);
    expectPoint(*nodes.contours().front().nodes.at(2).in, 3.0, 2.0);
}

TEST_F(Symbols_EditorTests, penClosesAtTheFirstNodeAndTakesBackTheLast)
{
    m_canvas.setTool(Tool::Pen);
    click(PointF(0.0, 0.0));
    click(PointF(2.0, 0.0));
    click(PointF(5.0, 5.0));
    m_canvas.undo();
    click(PointF(2.0, 2.0));
    click(PointF(0.05, 0.05)); // near the first one
    ASSERT_EQ(m_document.layers().size(), size_t(1));
    const PathNodes nodes(LayerGeometry::pathOnCanvas(m_document.layers().front()));
    EXPECT_TRUE(nodes.contours().front().isClosed);
    EXPECT_EQ(nodes.contours().front().nodes.size(), size_t(3));
    EXPECT_FALSE(m_canvas.isPenDrawing());
}

TEST_F(Symbols_EditorTests, freehandStrokeStaysWithinTheTolerance)
{
    std::vector<PointF> points;
    for (int i = 0; i <= 150; ++i) {
        points.emplace_back(i * 0.03, std::sin(i * 0.06) * 1.5 + (i % 2) * 0.01);
    }
    m_canvas.setTool(Tool::Freehand);
    m_canvas.press({ points.front() });
    for (const PointF& point : points) {
        m_canvas.move({ point });
    }
    m_canvas.release({ points.back() });

    ASSERT_EQ(m_document.layers().size(), size_t(1));
    const PathNodes nodes(LayerGeometry::pathOnCanvas(m_document.layers().front()));
    ASSERT_EQ(nodes.contours().size(), size_t(1));
    EXPECT_FALSE(nodes.contours().front().isClosed);
    EXPECT_LT(nodes.contours().front().nodes.size(), size_t(20));
    for (const PointF& point : points) {
        EXPECT_LE(nodes.nearest(point)->distance, 2.0 * 0.02 + 0.01); // two pixels, and the steps of nearest()
    }
}

TEST_F(Symbols_EditorTests, freehandRingIsClosed)
{
    m_canvas.setTool(Tool::Freehand);
    m_canvas.press({ PointF(2.0, 0.0) });
    for (int i = 1; i < 60; ++i) {
        m_canvas.move({ PointF(2.0 * std::cos(i * M_PI / 30.0), 2.0 * std::sin(i * M_PI / 30.0)) });
    }
    m_canvas.release({ PointF(2.0, -0.2) });
    ASSERT_EQ(m_document.layers().size(), size_t(1));
    EXPECT_TRUE(PathNodes(m_document.layers().front().path).contours().front().isClosed);
}

//---------------------------------------------------------
//   Moving, scaling, rotating
//---------------------------------------------------------

TEST_F(Symbols_EditorTests, layerIsMoved)
{
    draw(Tool::Rectangle, PointF(1.0, 1.0), PointF(3.0, 2.0));
    drag(PointF(1.0, 1.25), PointF(6.0, 5.3)); // by its left side
    expectPoint(pathBox().topLeft(), 6.0, 5.0);
    m_canvas.undo();
    expectPoint(pathBox().topLeft(), 1.0, 1.0);
}

TEST_F(Symbols_EditorTests, movedLayerSnapsToTheAxisAndTheStaff)
{
    m_canvas.setStaffLines({ 0.6 });
    draw(Tool::Rectangle, PointF(3.0, 5.0), PointF(4.5, 6.0));
    m_canvas.press({ PointF(3.0, 5.25) });
    m_canvas.move({ PointF(-0.7, -0.2) }); // its middle is close to 0, its bottom to the line
    EXPECT_TRUE(m_canvas.guides().x && m_canvas.guides().y);
    m_canvas.release({ PointF(-0.7, -0.2) });
    EXPECT_NEAR(pathBox().center().x(), 0.0, 0.08);
    EXPECT_FALSE(m_canvas.guides().x);
}

TEST_F(Symbols_EditorTests, outlineIsStretchedAndKeepsItsLineWidth)
{
    draw(Tool::Rectangle, PointF(0.0, 0.0), PointF(2.0, 1.0));
    const double width = m_document.layers().front().strokeWidth;
    drag(handle(HandleType::Right), PointF(4.0 + width * 0.5, 0.5), false, true);
    EXPECT_NEAR(pathBox().height(), 1.0, 1e-6);
    EXPECT_GT(pathBox().width(), 3.7);
    EXPECT_DOUBLE_EQ(m_document.layers().front().strokeWidth, width);
    EXPECT_NEAR(boxOf(m_document.layers().front()).left(), -width * 0.5, 0.05); // the other side stays
}

TEST_F(Symbols_EditorTests, glyphIsScaledAsAWhole)
{
    SymbolLayer glyph;
    glyph.glyph = u"stringsDownBow";
    m_document.addLayers({ glyph });
    const RectF before = m_canvas.selectionBox();
    const PointF corner = handle(HandleType::BottomRight);
    drag(corner, corner + PointF(before.width(), before.height()), false, true);
    EXPECT_NEAR(m_document.layers().front().scale, 2.0, 1e-3);
    const RectF after = m_canvas.selectionBox();
    expectPoint(after.topLeft(), before.x(), before.y(), 0.02);
    EXPECT_NEAR(after.width(), 2.0 * before.width(), 0.02);
}

TEST_F(Symbols_EditorTests, layerIsRotatedAroundItsMiddle)
{
    draw(Tool::Rectangle, PointF(0.0, 0.0), PointF(4.0, 1.0));
    drag(handle(HandleType::Rotate), PointF(8.0, 0.5)); // from above to the right
    EXPECT_NEAR(m_document.layers().front().angle, 90.0, 1e-6);
    expectPoint(pathBox().center(), 2.0, 0.5);
    EXPECT_NEAR(pathBox().height(), 4.0, 1e-6);

    m_canvas.undo();
    drag(handle(HandleType::Rotate), PointF(5.0, -2.2), true); // in steps
    EXPECT_NEAR(std::remainder(m_document.layers().front().angle, 15.0), 0.0, 1e-6);
}

TEST_F(Symbols_EditorTests, rotatedOutlineCanBeStretched)
{
    draw(Tool::Rectangle, PointF(0.0, 0.0), PointF(4.0, 1.0));
    m_document.changeSelected([](SymbolLayer& layer) { layer.angle = 30.0; });
    const RectF before = pathBox();
    LayerGeometry::scale(const_cast<SymbolLayer&>(m_document.layers().front()), 2.0, 1.0, before.topLeft());
    EXPECT_NEAR(pathBox().width(), 2.0 * before.width(), 1e-6);
    EXPECT_NEAR(pathBox().height(), before.height(), 1e-6);
    expectPoint(pathBox().topLeft(), before.left(), before.top());
}

TEST_F(Symbols_EditorTests, dragThatIsCancelledChangesNothing)
{
    draw(Tool::Rectangle, PointF(1.0, 1.0), PointF(3.0, 2.0));
    const SymbolDefinition before = m_document.definition();
    m_canvas.press({ PointF(1.0, 1.5) });
    m_canvas.move({ PointF(9.0, 9.0) });
    EXPECT_FALSE(SymbolDefinitionRW::isSame(before, m_document.definition()));
    EXPECT_TRUE(m_canvas.cancel());
    EXPECT_TRUE(SymbolDefinitionRW::isSame(before, m_document.definition()));
    m_document.undo();
    EXPECT_TRUE(m_document.layers().empty()); // the drag is no step
}

//---------------------------------------------------------
//   Selecting
//---------------------------------------------------------

TEST_F(Symbols_EditorTests, layersAreSelected)
{
    draw(Tool::Rectangle, PointF(0.0, 0.0), PointF(1.0, 1.0));
    draw(Tool::Rectangle, PointF(3.0, 0.0), PointF(4.0, 1.0));
    draw(Tool::Rectangle, PointF(6.0, 0.0), PointF(7.0, 1.0));

    click(PointF(0.0, 0.5));
    EXPECT_EQ(m_document.selection(), SymbolEditorDocument::Selection({ 0 }));
    click(PointF(3.0, 0.5), true);
    EXPECT_EQ(m_document.selection(), SymbolEditorDocument::Selection({ 0, 1 }));
    click(PointF(0.0, 0.5), true);
    EXPECT_EQ(m_document.selection(), SymbolEditorDocument::Selection({ 1 }));
    click(PointF(9.0, 9.0));
    EXPECT_TRUE(m_document.selection().empty());
    drag(PointF(2.5, -0.5), PointF(7.5, 1.5));
    EXPECT_EQ(m_document.selection(), SymbolEditorDocument::Selection({ 1, 2 }));
    click(PointF(0.5, 0.5)); // inside of an outline there is nothing
    EXPECT_TRUE(m_document.selection().empty());
}

TEST_F(Symbols_EditorTests, upperLayerIsHitFirst)
{
    draw(Tool::Rectangle, PointF(0.0, 0.0), PointF(2.0, 2.0));
    draw(Tool::Rectangle, PointF(0.0, 0.0), PointF(2.0, 2.0));
    click(PointF(9.0, 9.0));
    click(PointF(0.0, 1.0));
    EXPECT_EQ(m_document.selection(), SymbolEditorDocument::Selection({ 1 }));
}

//---------------------------------------------------------
//   Nodes
//---------------------------------------------------------

TEST_F(Symbols_EditorTests, nodesAreMovedAddedAndRemoved)
{
    draw(Tool::Rectangle, PointF(0.0, 0.0), PointF(4.0, 2.0));
    m_canvas.doubleClick({ PointF(0.0, 1.0) });
    ASSERT_EQ(m_canvas.tool(), Tool::Nodes);
    ASSERT_EQ(m_canvas.nodes().contours().front().nodes.size(), size_t(4));

    drag(PointF(4.0, 2.0), PointF(5.0, 3.0));
    expectPoint(pathBox().bottomRight(), 5.0, 3.0);

    click(PointF(2.0, 5.0));
    click(PointF(2.0, 0.0));
    m_canvas.doubleClick({ PointF(2.0, 0.0) }); // in the middle of the upper side
    ASSERT_EQ(m_canvas.nodes().contours().front().nodes.size(), size_t(5));

    click(PointF(2.0, 0.0));
    m_canvas.removeSelected();
    EXPECT_EQ(m_canvas.nodes().contours().front().nodes.size(), size_t(4));
    EXPECT_EQ(m_document.layers().size(), size_t(1));
}

TEST_F(Symbols_EditorTests, insertedNodeKeepsTheCurve)
{
    PathNodes nodes(SymbolPath::fromString(u"M0 0C0 2 4 2 4 0L4 4Z").value());
    const PathNodes before = nodes;
    nodes.insertNode(*nodes.nearest(PointF(1.0, 1.2)));
    ASSERT_EQ(nodes.contours().front().nodes.size(), size_t(4));
    for (double x = 0.1; x < 4.0; x += 0.3) {
        for (double y : { 0.5, 1.4 }) {
            EXPECT_NEAR(nodes.nearest(PointF(x, y))->distance, before.nearest(PointF(x, y))->distance, 0.02);
        }
    }
}

TEST_F(Symbols_EditorTests, pathSurvivesBeingTakenApart)
{
    for (const char16_t* text : { u"M0 0L2 0L2 1Z", u"M0 0L2 0L2 1", u"M0 0C1 1 2 1 3 0L4 4", u"M0 0L1 0L1 1ZM5 5L6 5L6 6Z" }) {
        const PainterPath path = SymbolPath::fromString(text).value();
        EXPECT_EQ(SymbolPath::toString(PathNodes(path).toPath()), SymbolPath::toString(path));
    }
}

TEST_F(Symbols_EditorTests, handlesOfASmoothNodeTurnTogether)
{
    PathNodes nodes(SymbolPath::fromString(u"M0 0C0 -1 1 -2 2 -2C4 -2 5 -1 5 0").value());
    const PathNodes::Ref middle { 0, 1 };
    ASSERT_TRUE(nodes.node(middle).isSmooth());
    nodes.moveHandle(middle, PathNodes::Handle::Out, PointF(2.0, 0.0), true);
    expectPoint(*nodes.node(middle).in, 2.0, -3.0);
    EXPECT_TRUE(nodes.node(middle).isSmooth());
    nodes.moveHandle(middle, PathNodes::Handle::Out, PointF(4.0, 0.0), false);
    expectPoint(*nodes.node(middle).in, 2.0, -3.0);
    EXPECT_FALSE(nodes.node(middle).isSmooth());

    nodes.toggleSmooth(middle);
    EXPECT_TRUE(nodes.node(middle).isSmooth());
    nodes.toggleSmooth(middle);
    EXPECT_FALSE(nodes.node(middle).in || nodes.node(middle).out);
}

//---------------------------------------------------------
//   Other kinds
//---------------------------------------------------------

TEST_F(Symbols_EditorTests, thicknessOfALineIsDrawnByItsPoints)
{
    openKind(SymbolKind::Line, [](SymbolDefinition& definition) {
        definition.body.type = SymbolLineBody::Type::Profile;
        definition.body.profile = { PointF(0.0, 0.0), PointF(1.0, 1.0) };
    });
    ASSERT_EQ(m_canvas.points().size(), size_t(2));

    m_canvas.doubleClick({ PointF(5.0, -1.0) });
    ASSERT_EQ(m_document.definition().body.profile.size(), size_t(3));
    expectPoint(m_document.definition().body.profile.at(1), 0.5, 2.0);

    drag(PointF(5.0, -1.0), PointF(20.0, 3.0)); // not beyond the next one, and not below the middle
    expectPoint(m_document.definition().body.profile.at(1), 1.0, 0.0);
    m_canvas.undo();

    drag(PointF(0.0, 0.0), PointF(3.0, -1.0)); // the first one stays at the start
    expectPoint(m_document.definition().body.profile.at(0), 0.0, 2.0);
    m_canvas.removeSelected(); // and can not be removed
    EXPECT_EQ(m_document.definition().body.profile.size(), size_t(3));
}

TEST_F(Symbols_EditorTests, contourIsDrawnByItsPoints)
{
    openKind(SymbolKind::Shape, [](SymbolDefinition& definition) {
        definition.shape.type = SymbolShapeStyle::Type::Contour;
        definition.shape.points = { PointF(0.0, 0.0), PointF(1.0, 4.0) };
    });
    drag(PointF(0.0, 0.0), PointF(1.0, 2.0));
    expectPoint(m_document.definition().shape.points.front(), 0.1, 2.0);
    m_canvas.doubleClick({ PointF(5.0, 1.0) });
    ASSERT_EQ(m_document.definition().shape.points.size(), size_t(3));
    expectPoint(m_document.definition().shape.points.at(1), 0.5, 1.0);
    m_canvas.removeSelected();
    EXPECT_EQ(m_document.definition().shape.points.size(), size_t(2));

    m_canvas.setTool(Tool::Freehand);
    m_canvas.press({ PointF(0.0, 0.0) });
    for (int i = 1; i <= 100; ++i) {
        m_canvas.move({ PointF(i * 0.1, std::sin(i * 0.1) * 3.0) });
    }
    m_canvas.release({ PointF(10.0, 0.0) });
    EXPECT_GT(m_document.definition().shape.points.size(), size_t(3));
    EXPECT_LE(m_document.definition().shape.points.size(), SymbolCanvasController::MAX_POINTS);
}

TEST_F(Symbols_EditorTests, lineBehindABoxIsDrawnByItsPoints)
{
    openKind(SymbolKind::Shape, [](SymbolDefinition& definition) {
        definition.shape.hasOwnLine = true;
        definition.body.type = SymbolLineBody::Type::Profile;
        definition.body.profile = { PointF(0.0, 0.0), PointF(1.0, 1.0) };
    });
    EXPECT_TRUE(m_canvas.points().empty()); // of the box itself
    m_document.setPart(EditedPart::BoxLine);
    ASSERT_EQ(m_canvas.points().size(), size_t(2));
    m_canvas.doubleClick({ PointF(5.0, -1.0) });
    expectPoint(m_document.definition().body.profile.at(1), 0.5, 2.0);

    // A part that is not there any more is not shown any more
    m_document.change([](SymbolDefinition& definition) { definition.shape.type = SymbolShapeStyle::Type::Contour; });
    EXPECT_EQ(m_document.part(), EditedPart::Main);
    m_canvas.undo();
    EXPECT_EQ(m_document.part(), EditedPart::BoxLine);
}

TEST_F(Symbols_EditorTests, stemPointIsMoved)
{
    openKind(SymbolKind::Notehead, [](SymbolDefinition& definition) {
        definition.heads.at(2).stemUp = PointF(1.0, -0.25);
    });
    ASSERT_EQ(m_document.part(), EditedPart::HeadQuarter);
    drag(PointF(1.0, -0.25), PointF(1.5, 0.5));
    expectPoint(m_document.definition().heads.at(2).stemUp, 1.5, 0.5);
    expectPoint(m_document.definition().heads.at(1).stemUp, 0.0, 0.0);
}

TEST_F(Symbols_EditorTests, everyPartHasItsOwnLayers)
{
    openKind(SymbolKind::Line, [](SymbolDefinition& definition) { definition.endCap.type = SymbolLineCap::Type::Layers; });
    EXPECT_FALSE(m_document.hasLayers());
    m_document.setPart(EditedPart::EndCap);
    draw(Tool::Rectangle, PointF(0.0, 0.0), PointF(1.0, 1.0));
    EXPECT_EQ(m_document.definition().endCap.layers.size(), size_t(1));
    EXPECT_TRUE(m_document.definition().startCap.layers.empty());

    openKind(SymbolKind::Notehead);
    m_document.setPart(EditedPart::HeadHalf);
    draw(Tool::Ellipse, PointF(0.0, -0.5), PointF(1.0, 0.5));
    EXPECT_EQ(m_document.definition().heads.at(1).layers.size(), size_t(1));
    EXPECT_TRUE(m_document.definition().heads.at(2).layers.empty());
}

//---------------------------------------------------------
//   Undo, clipboard, order
//---------------------------------------------------------

TEST_F(Symbols_EditorTests, undoAndRedoRestoreExactly)
{
    std::vector<SymbolDefinition> states { m_document.definition() };
    auto step = [&](const std::function<void()>& func) {
        func();
        states.push_back(m_document.definition());
    };

    step([&]() { draw(Tool::Rectangle, PointF(0.0, 0.0), PointF(2.0, 1.0)); });
    step([&]() { draw(Tool::Ellipse, PointF(3.0, 0.0), PointF(5.0, 1.0)); });
    step([&]() { drag(PointF(3.0, 0.5), PointF(4.0, 3.5)); });
    step([&]() { drag(handle(HandleType::Rotate), m_canvas.selectionBox().center() + PointF(3.0, 1.0)); });
    step([&]() { drag(handle(HandleType::BottomRight), PointF(9.0, 9.0)); });
    step([&]() { m_document.duplicateSelected(); });
    step([&]() { m_document.moveLayer(2, 0); });
    step([&]() { m_canvas.removeSelected(); });
    step([&]() { m_document.change([](SymbolDefinition& definition) { definition.name = u"New"; }); });
    step([&]() { m_document.change([](SymbolDefinition& definition) { definition.kind = SymbolKind::Notehead; }); });

    for (int round = 0; round < 2; ++round) {
        for (size_t i = states.size() - 1; i-- > 0;) {
            ASSERT_TRUE(m_document.canUndo());
            m_canvas.undo();
            EXPECT_TRUE(SymbolDefinitionRW::isSame(m_document.definition(), states.at(i))) << "undo to " << i;
        }
        EXPECT_FALSE(m_document.canUndo());
        for (size_t i = 1; i < states.size(); ++i) {
            ASSERT_TRUE(m_document.canRedo());
            m_document.redo();
            EXPECT_TRUE(SymbolDefinitionRW::isSame(m_document.definition(), states.at(i))) << "redo to " << i;
        }
        EXPECT_FALSE(m_document.canRedo());
    }

    m_document.undo();
    m_document.change([](SymbolDefinition& definition) { definition.name = u"Other"; });
    EXPECT_FALSE(m_document.canRedo());
}

TEST_F(Symbols_EditorTests, typingIsOneStep)
{
    for (const char16_t* name : { u"P", u"Po", u"Pon" }) {
        m_document.change([name](SymbolDefinition& definition) { definition.name = name; }, "name");
    }
    m_document.change([](SymbolDefinition& definition) { definition.category = u"C"; }, "category");
    m_document.undo();
    EXPECT_EQ(m_document.definition().name, String(u"Pon"));
    m_document.undo();
    EXPECT_TRUE(m_document.definition().name.empty());
    EXPECT_FALSE(m_document.canUndo());
    EXPECT_FALSE(m_document.isChanged());
}

TEST_F(Symbols_EditorTests, nudgingIsOneStep)
{
    draw(Tool::Rectangle, PointF(0.0, 0.0), PointF(1.0, 1.0));
    for (int i = 0; i < 5; ++i) {
        m_canvas.nudge(PointF(0.1, 0.0));
    }
    EXPECT_NEAR(pathBox().left(), 0.5, 1e-6);
    m_canvas.undo();
    EXPECT_NEAR(pathBox().left(), 0.0, 1e-6);
}

TEST_F(Symbols_EditorTests, layersAreCopied)
{
    draw(Tool::Rectangle, PointF(0.0, 0.0), PointF(2.0, 1.0));
    SymbolLayer text;
    text.type = SymbolLayer::Type::Text;
    text.text = u"近码 <&>";
    m_document.addLayers({ text });
    m_document.selectAll();
    const ByteArray data = m_document.copySelected();

    EXPECT_TRUE(m_document.paste(data));
    ASSERT_EQ(m_document.layers().size(), size_t(4));
    EXPECT_EQ(m_document.selection(), SymbolEditorDocument::Selection({ 2, 3 }));
    EXPECT_EQ(m_document.layers().at(3).text, text.text);
    EXPECT_NE(m_document.layers().at(2).pos, m_document.layers().at(0).pos); // beside it, or it would not be seen
    EXPECT_TRUE(m_document.paste(data));
    EXPECT_NE(m_document.layers().at(4).pos, m_document.layers().at(2).pos);

    // Into another symbol: at the same place
    openKind(SymbolKind::Notehead);
    EXPECT_TRUE(m_document.paste(data));
    EXPECT_EQ(m_document.definition().heads.at(2).layers.size(), size_t(2));
    expectPoint(pathBox().topLeft(), 0.0, 0.0, 1e-4);

    EXPECT_FALSE(m_document.paste(ByteArray("nonsense")));
    EXPECT_FALSE(m_document.paste(ByteArray()));
    m_document.select({});
    EXPECT_TRUE(m_document.copySelected().empty());
}

TEST_F(Symbols_EditorTests, noMoreLayersThanAFileCanHold)
{
    draw(Tool::Rectangle, PointF(0.0, 0.0), PointF(2.0, 1.0));
    for (int i = 0; i < 12; ++i) {
        m_document.selectAll();
        m_document.duplicateSelected(); // twice as many each time
    }
    EXPECT_EQ(m_document.layers().size(), SymbolEditorDocument::MAX_LAYERS);

    const auto saved = std::make_shared<const SymbolDefinition>(m_document.definition());
    const auto read = SymbolDefinitionRW::fromData(SymbolDefinitionRW::toData({ saved }));
    ASSERT_TRUE(read && read->size() == 1);
    EXPECT_EQ(read->front()->layers.size(), m_document.layers().size());
}

TEST_F(Symbols_EditorTests, layersChangeTheirOrder)
{
    for (const char16_t* glyph : { u"noteheadBlack", u"noteheadHalf", u"noteheadWhole" }) {
        SymbolLayer layer;
        layer.glyph = glyph;
        m_document.addLayers({ layer });
    }
    m_document.moveLayer(0, 2);
    EXPECT_EQ(m_document.layers().at(2).glyph, String(u"noteheadBlack"));
    EXPECT_EQ(m_document.selection(), SymbolEditorDocument::Selection({ 2 }));
    m_document.moveLayer(2, 9); // there is no such place
    m_document.moveSelectedLayer(1);
    EXPECT_EQ(m_document.layers().at(2).glyph, String(u"noteheadBlack"));
    for (const size_t place : { 1, 0, 0 }) {
        m_document.moveSelectedLayer(-1);
        EXPECT_EQ(m_document.layers().at(place).glyph, String(u"noteheadBlack"));
        EXPECT_EQ(m_document.selection(), SymbolEditorDocument::Selection({ place }));
    }
}

TEST_F(Symbols_EditorTests, undoWhileTheButtonIsHeld)
{
    m_canvas.setTool(Tool::Pen);
    m_canvas.press({ PointF(1.0, 1.0) });
    m_canvas.undo(); // the only node is gone
    m_canvas.move({ PointF(3.0, 3.0) });
    m_canvas.release({ PointF(3.0, 3.0) });
    EXPECT_FALSE(m_canvas.isPenDrawing());
    EXPECT_FALSE(m_document.canUndo());

    // Closing asks only if there is something to lose
    m_canvas.press({ PointF(1.0, 1.0) });
    m_canvas.release({ PointF(1.0, 1.0) });
    EXPECT_FALSE(m_canvas.hasUnfinishedPath());
    m_canvas.press({ PointF(3.0, 3.0) });
    m_canvas.release({ PointF(3.0, 3.0) });
    EXPECT_TRUE(m_canvas.hasUnfinishedPath());
    m_canvas.cancel();
    EXPECT_FALSE(m_canvas.hasUnfinishedPath());

    // A drag is taken back as a whole
    draw(Tool::Rectangle, PointF(0.0, 0.0), PointF(4.0, 2.0));
    const SymbolDefinition before = m_document.definition();
    m_canvas.setTool(Tool::Nodes);
    m_canvas.press({ PointF(4.0, 2.0) });
    m_canvas.move({ PointF(6.0, 6.0) });
    m_canvas.undo();
    m_canvas.move({ PointF(7.0, 7.0) });
    m_canvas.release({ PointF(7.0, 7.0) });
    EXPECT_TRUE(SymbolDefinitionRW::isSame(before, m_document.definition()));
}

TEST_F(Symbols_EditorTests, anythingCanBeDoneInAnyOrder)
{
    std::mt19937 random;
    auto number = [&random](int max) { return static_cast<int>(random() % max); };
    auto place = [&]() { return PointF(number(100) * 0.1 - 5.0, number(100) * 0.1 - 5.0); };

    for (int round = 0; round < 60; ++round) {
        random.seed(round);
        const SymbolKind kind = static_cast<SymbolKind>(round % 4);
        openKind(kind, [](SymbolDefinition& definition) {
            definition.body.type = SymbolLineBody::Type::Profile;
            definition.body.profile = { PointF(0.0, 0.0), PointF(1.0, 1.0) };
            definition.shape.type = SymbolShapeStyle::Type::Contour;
            definition.shape.points = { PointF(0.0, 0.0), PointF(1.0, 4.0) };
        });
        for (int i = 0; i < 400; ++i) {
            const SymbolCanvasController::Pointer pointer { place(), number(4) == 0, number(4) == 0 };
            switch (number(16)) {
            case 0: m_canvas.setTool(static_cast<Tool>(number(8)));
                break;
            case 1: m_canvas.press(pointer);
                break;
            case 2:
            case 3: m_canvas.move(pointer);
                break;
            case 4: m_canvas.release(pointer);
                break;
            case 5: m_canvas.doubleClick(pointer);
                break;
            case 6: m_canvas.undo();
                break;
            case 7: m_document.redo();
                break;
            case 8: m_canvas.removeSelected();
                break;
            case 9: m_canvas.cancel();
                break;
            case 10: m_canvas.nudge(PointF(0.1, 0.1));
                break;
            case 11: m_document.setPart(static_cast<EditedPart>(kind == SymbolKind::Notehead ? 3 + number(4)
                                                          : kind == SymbolKind::Line ? number(3) : 0));
                break;
            case 12: m_canvas.hover(pointer);
                break;
            case 13: m_canvas.finish();
                break;
            case 14: m_document.selectAll();
                break;
            case 15: m_document.paste(m_document.copySelected());
                break;
            }
            m_canvas.handles();
            m_canvas.drawing();
            m_canvas.nodes();
            for (size_t layer : m_document.selection()) {
                ASSERT_LT(layer, m_document.layers().size());
            }
        }
    }
}

//---------------------------------------------------------
//   SVG
//---------------------------------------------------------

TEST_F(Symbols_EditorTests, svgIsScaledAndStandsOnTheAxis)
{
    const SymbolLayers layers = SvgImport::layers(ByteArray(
        "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 200 100'>"
        "<rect x='0' y='0' width='200' height='100' fill='white'/>"
        "<rect x='20' y='10' width='160' height='80' fill='black'/>"
        "<path d='M20 10L180 90' stroke='#000' stroke-width='8' fill='none'/></svg>"));
    ASSERT_EQ(layers.size(), size_t(2)); // without the white ground

    RectF box;
    for (const SymbolLayer& layer : layers) {
        const double half = layer.strokeWidth * 0.5;
        box.unite(LayerGeometry::pathOnCanvas(layer).boundingRect().adjusted(-half, -half, half, half));
    }
    EXPECT_NEAR(std::max(box.width(), box.height()), SvgImport::SIZE, 1e-6);
    EXPECT_NEAR(box.center().x(), 0.0, 1e-6);
    EXPECT_NEAR(box.bottom(), 0.0, 1e-6);
    EXPECT_TRUE(layers.at(0).filled);
    EXPECT_FALSE(layers.at(1).filled);
    EXPECT_NEAR(layers.at(1).strokeWidth, 8.0 * SvgImport::SIZE / 168.0, 1e-3); // 160 and the ends of the line
}

TEST_F(Symbols_EditorTests, svgOfManyPartsHasFewLayers)
{
    std::string svg = "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 1000 10'>";
    for (int i = 0; i < 400; ++i) {
        svg += "<rect x='" + std::to_string(i * 2) + "' y='0' width='1' height='10'/>";
    }
    const SymbolLayers layers = SvgImport::layers(ByteArray((svg + "</svg>").c_str()));
    EXPECT_FALSE(layers.empty());
    EXPECT_LE(layers.size(), SvgImport::MAX_LAYERS);
}

TEST_F(Symbols_EditorTests, svgIsNoLargerThanAFileCanHold)
{
    // Many parts with many points each
    auto drawing = [](int parts, int points) {
        std::string svg = "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 1000 1000'>";
        for (int i = 0; i < parts; ++i) {
            svg += "<path d='M0 " + std::to_string(i);
            for (int j = 1; j < points; ++j) {
                svg += " L" + std::to_string(j % 1000) + " " + std::to_string((i + j * 7) % 1000);
            }
            svg += "'/>";
        }
        return ByteArray((svg + "</svg>").c_str());
    };
    auto definition = std::make_shared<SymbolDefinition>();
    definition->id = u"large";
    definition->layers = SvgImport::layers(drawing(200, 400));
    ASSERT_GE(definition->layers.size(), size_t(2));
    const auto reopened = SymbolDefinitionRW::fromData(SymbolDefinitionRW::toData({ definition }));
    ASSERT_TRUE(reopened && reopened->size() == 1);
    EXPECT_EQ(reopened->front()->layers.size(), definition->layers.size());
}

TEST_F(Symbols_EditorTests, otherFilesAreNoSvg)
{
    EXPECT_TRUE(SvgImport::layers(ByteArray("nonsense")).empty());
    EXPECT_TRUE(SvgImport::layers(ByteArray()).empty());
    EXPECT_TRUE(SvgImport::layers(ByteArray("<svg xmlns='http://www.w3.org/2000/svg'/>")).empty());
}
