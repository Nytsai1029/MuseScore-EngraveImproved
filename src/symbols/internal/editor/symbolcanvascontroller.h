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
#pragma once

#include <functional>
#include <optional>
#include <vector>

#include "engraving/symbols/symboldrawing.h"

#include "lineendhandles.h"
#include "pathnodes.h"
#include "symboleditordocument.h"

namespace mu::symbols {
//! What the mouse and the keys do on the canvas of the editor. All places are in spatium
class SymbolCanvasController
{
public:
    enum class Tool : unsigned char {
        Select,
        Nodes,
        Text,
        Line,
        Rectangle,
        Ellipse,
        Pen,
        Freehand
    };

    struct Pointer {
        muse::PointF pos;
        bool isShift = false;   // adds to the selection, keeps proportions, straight lines
        bool isAlt = false;     // no snapping
    };

    enum class HandleType : unsigned char {
        TopLeft, Top, TopRight, Left, Right, BottomLeft, Bottom, BottomRight,
        Rotate,
        Point,      // of a profile or a contour
        StemUp,
        StemDown,
        EndSize,    // of an end of a line that is no drawing
        EndWidth,
        EndNotch
    };

    struct Handle {
        HandleType type = HandleType::Point;
        muse::PointF pos;
        size_t index = 0;
        bool isSelected = false;
    };

    //! Lines the thing that is being moved has snapped to
    struct Guides {
        std::optional<double> x;
        std::optional<double> y;
    };

    using LayerBox = std::function<muse::RectF (const SymbolLayer&)>;
    using LineParts = mu::engraving::SymbolDrawing::LineParts;
    using EditedPart = SymbolEditorDocument::Part;

    static constexpr double GRID = 0.25;
    //! How long the body of a line and a shape are on the canvas; in the score the music decides
    static constexpr double LINE_LENGTH = 10.0;
    static constexpr size_t MAX_POINTS = 64;
    //! To be typed over
    static SymbolLayer newText();
    //! The notes that a box is shown around, and where the line behind it ends
    static const muse::RectF BOX_CONTENT;
    static constexpr double BOX_LINE_END = 14.0;

    //! \p layerBox: the space a layer takes on the canvas
    SymbolCanvasController(SymbolEditorDocument* document, const LayerBox& layerBox);

    //! Where the parts of a line of LINE_LENGTH are. Without it there is nothing to click on
    void setLineParts(const std::function<LineParts(const SymbolDefinition&)>& lineParts) { m_lineParts = lineParts; }

    Tool tool() const { return m_tool; }
    //! Finishes what is being drawn
    void setTool(Tool tool);

    //! \p size: of a pixel of the screen, for everything that has to be near enough to be hit
    void setPixel(double size) { m_pixel = size; }
    void setSnapping(bool isOn) { m_isSnapping = isOn; }
    //! The y of the five lines of the staff, if there is one
    void setStaffLines(const std::vector<double>& lines) { m_staffLines = lines; }

    void press(const Pointer& pointer);
    void move(const Pointer& pointer);
    void release(const Pointer& pointer);
    void doubleClick(const Pointer& pointer);
    void hover(const Pointer& pointer);

    //! Whether there was something to finish or to cancel
    bool finish();
    bool cancel();
    //! The node, the point or the layers that are selected
    void removeSelected();
    //! While the pen draws: the last node. Otherwise the last change
    void undo();
    void nudge(const muse::PointF& delta);

    //! To paint
    muse::RectF selectionBox() const;
    std::vector<Handle> handles() const;
    const Guides& guides() const { return m_guides; }
    std::optional<muse::RectF> marquee() const;
    //! What is being drawn and is not in the document yet
    muse::draw::PainterPath drawing() const;
    //! The nodes of the selected outline (tool Nodes) or of what the pen draws, on the canvas
    PathNodes nodes() const;
    std::optional<PathNodes::Ref> selectedNode() const { return m_node; }
    bool isPenDrawing() const { return !m_penNodes.empty(); }
    //! Whether finishing now adds something to the document
    bool hasUnfinishedPath() const { return m_penNodes.size() > 1; }

    //! The parts of a line are on one canvas. What has layers is where its layers are, and the line goes with it
    bool isLineShown() const { return m_document->isLinePart(); }
    muse::PointF lineStart() const;
    //! What can be clicked for the part
    muse::RectF partBox(EditedPart part) const;
    std::optional<EditedPart> hoveredPart() const { return m_hoveredPart; }

    //! The points of a thickness profile or of a contour, on the canvas
    std::vector<muse::PointF> points() const;
    std::optional<size_t> selectedPoint() const { return m_point; }

    //! A text was put on the canvas, or double-clicked: it is to be typed now
    std::function<void ()> textRequested;
    //! The tool, or something that is only painted
    std::function<void ()> changed;

private:
    enum class Action : unsigned char {
        None,
        MoveLayers,
        Scale,
        Rotate,
        Marquee,
        MovePoint,
        MoveStem,
        MoveEnd,
        MoveNode,
        MoveNodeHandle,
        DrawShape,
        PenHandle,
        Freehand
    };

    void notify();
    //! The document can change without the canvas: by redo, or by the list of the layers
    void syncWithDocument();
    double near(double pixels) const { return pixels * m_pixel; }
    muse::PointF snapped(const muse::PointF& pos, const Pointer& pointer) const;
    muse::PointF snappedDelta(const muse::PointF& delta, const Pointer& pointer);
    muse::RectF boxOf(const SymbolLayers& layers, const SymbolEditorDocument::Selection& selection) const;

    std::optional<size_t> layerAt(const muse::PointF& pos) const;
    std::optional<Handle> handleAt(const muse::PointF& pos) const;

    std::optional<EditedPart> partAt(const muse::PointF& pos) const;
    //! Whether another part was clicked. It is the one that is edited then, and \p pointer is where it lies on its canvas
    bool pressPart(Pointer& pointer);
    //! The end that is edited, if it has a form that can be dragged
    const mu::engraving::SymbolLineCap* drawnEnd() const;
    //! From the canvas to where the handles of an end are, and back
    muse::PointF toEnd(const muse::PointF& pos) const;
    muse::PointF fromEnd(const muse::PointF& pos) const;
    void moveEnd(const Pointer& pointer);

    void pressSelect(const Pointer& pointer);
    void pressNodes(const Pointer& pointer);
    void pressPen(const Pointer& pointer);
    void pressPoints(const Pointer& pointer);

    void moveScale(const Pointer& pointer);
    void moveRotate(const Pointer& pointer);
    void moveNode(const Pointer& pointer);
    void movePoint(const Pointer& pointer);

    muse::draw::PainterPath shapePath(const muse::PointF& from, const muse::PointF& to) const;
    muse::PointF constrained(const muse::PointF& from, const muse::PointF& to, bool isShift) const;
    void addPath(const muse::draw::PainterPath& path);
    void finishPen(bool isClosed);
    void finishFreehand();

    //! A profile or a contour is edited by its points
    bool hasPoints() const;
    bool isProfile() const;
    void setPoints(SymbolDefinition& definition, const std::vector<muse::PointF>& points) const;
    void insertPoint(const muse::PointF& pos);

    mu::engraving::SymbolHead* headOf(SymbolDefinition& definition) const;

    SymbolEditorDocument* m_document = nullptr;
    LayerBox m_layerBox;
    std::function<LineParts(const SymbolDefinition&)> m_lineParts;
    std::optional<EditedPart> m_hoveredPart;

    Tool m_tool = Tool::Select;
    double m_pixel = 0.02;
    bool m_isSnapping = true;
    std::vector<double> m_staffLines;

    Action m_action = Action::None;
    bool m_isMoved = false; // since the button was pressed
    Handle m_handle;
    Pointer m_start;
    Pointer m_current;
    muse::RectF m_startBox;
    Guides m_guides;

    std::optional<PathNodes::Ref> m_node;
    PathNodes::Handle m_nodeHandle = PathNodes::Handle::Out;
    PathNodes m_startNodes;
    std::optional<size_t> m_point;
    std::vector<muse::PointF> m_startPoints;

    std::vector<PathNode> m_penNodes;
    std::optional<muse::PointF> m_penHover;
    std::vector<muse::PointF> m_freehand;
};
}
