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
#include "symbolcanvascontroller.h"

#include <algorithm>
#include <cmath>

#include "draw/utils/curvefitting.h"

#include "layergeometry.h"

using namespace mu::symbols;
using namespace mu::engraving;
using namespace muse;
using namespace muse::draw;

using EditedPart = SymbolEditorDocument::Part;

// In pixels
static constexpr double HIT = 7.0;
static constexpr double SNAP = 5.0;
static constexpr double DRAG = 3.0;
static constexpr double ROTATE_HANDLE = 22.0;
static constexpr double FREEHAND_TOLERANCE = 2.0;

static constexpr double MIN_FACTOR = 0.02;
static constexpr double ROTATION_STEP = 15.0;
static constexpr double DEFAULT_TEXT_SIZE = 10.0;

const RectF SymbolCanvasController::BOX_CONTENT(1.0, -0.5, 6.0, 5.0);

static double distanceBetween(const PointF& a, const PointF& b)
{
    return std::hypot(a.x() - b.x(), a.y() - b.y());
}

SymbolCanvasController::SymbolCanvasController(SymbolEditorDocument* document, const LayerBox& layerBox)
    : m_document(document), m_layerBox(layerBox)
{
}

SymbolLayer SymbolCanvasController::newText()
{
    SymbolLayer layer;
    layer.type = SymbolLayer::Type::Text;
    layer.text = u"abc";
    layer.fontSize = DEFAULT_TEXT_SIZE;
    return layer;
}

void SymbolCanvasController::notify()
{
    if (changed) {
        changed();
    }
}

void SymbolCanvasController::syncWithDocument()
{
    switch (m_action) {
    case Action::MoveLayers:
    case Action::Scale:
    case Action::Rotate:
    case Action::MovePoint:
    case Action::MoveStem:
    case Action::MoveEnd:
    case Action::MoveNode:
    case Action::MoveNodeHandle:
        if (!m_document->isDragging()) {
            m_action = Action::None;
        }
        break;
    default:
        break;
    }

    if (m_point && *m_point >= points().size()) {
        m_point.reset();
    }
    if (m_node) {
        const PathNodes nodes = this->nodes();
        if (isPenDrawing() || m_node->contour >= nodes.contours().size()
            || m_node->node >= nodes.contours().at(m_node->contour).nodes.size()) {
            m_node.reset();
        }
    }

    // What was being moved can be gone
    const bool isNodeMissing = (m_action == Action::MoveNode || m_action == Action::MoveNodeHandle) && !m_node;
    const bool isPointMissing = m_action == Action::MovePoint && !m_point;
    if (isNodeMissing || isPointMissing) {
        m_action = Action::None;
        m_document->cancelDrag();
    }
}

void SymbolCanvasController::setTool(Tool tool)
{
    if (m_tool == tool) {
        return;
    }
    finish();
    if (m_action != Action::None) {
        release(m_current);
    }
    m_tool = tool;
    m_node.reset();
    m_point.reset();
    notify();
}

//---------------------------------------------------------
//   Where things are
//---------------------------------------------------------

RectF SymbolCanvasController::boxOf(const SymbolLayers& layers, const SymbolEditorDocument::Selection& selection) const
{
    RectF box;
    for (size_t i : selection) {
        if (i < layers.size()) {
            box.unite(m_layerBox(layers.at(i)));
        }
    }
    return box;
}

RectF SymbolCanvasController::selectionBox() const
{
    return boxOf(m_document->layers(), m_document->selection());
}

std::vector<SymbolCanvasController::Handle> SymbolCanvasController::handles() const
{
    std::vector<Handle> result;

    const std::vector<PointF> points = this->points();
    for (size_t i = 0; i < points.size(); ++i) {
        result.push_back({ HandleType::Point, points.at(i), i, m_point == i });
    }

    if (const SymbolLineCap* end = drawnEnd()) {
        for (const LineEndHandles::Handle& handle : LineEndHandles::of(*end, m_document->definition().body)) {
            const HandleType type = handle.type == LineEndHandles::Type::Size ? HandleType::EndSize
                                    : handle.type == LineEndHandles::Type::Width ? HandleType::EndWidth : HandleType::EndNotch;
            result.push_back({ type, fromEnd(handle.pos) });
        }
    }

    if (m_tool != Tool::Select || !m_document->hasLayers()) {
        return result;
    }

    SymbolDefinition definition = m_document->definition();
    if (const SymbolHead* head = headOf(definition); head && !definition.isCluster) {
        result.push_back({ HandleType::StemUp, head->stemUp });
        result.push_back({ HandleType::StemDown, head->stemDown });
    }

    const RectF box = selectionBox();
    if (m_document->selection().empty() || (box.width() <= 0.0 && box.height() <= 0.0)) {
        return result;
    }
    const double x = box.center().x();
    const double y = box.center().y();
    result.push_back({ HandleType::Rotate, PointF(x, box.top() - near(ROTATE_HANDLE)) });
    result.push_back({ HandleType::TopLeft, box.topLeft() });
    result.push_back({ HandleType::TopRight, box.topRight() });
    result.push_back({ HandleType::BottomLeft, box.bottomLeft() });
    result.push_back({ HandleType::BottomRight, box.bottomRight() });

    // Only an outline can be stretched in one direction
    const SymbolLayer* layer = m_document->selectedLayer();
    if (layer && layer->type == SymbolLayer::Type::Path) {
        result.push_back({ HandleType::Top, PointF(x, box.top()) });
        result.push_back({ HandleType::Bottom, PointF(x, box.bottom()) });
        result.push_back({ HandleType::Left, PointF(box.left(), y) });
        result.push_back({ HandleType::Right, PointF(box.right(), y) });
    }
    return result;
}

std::optional<SymbolCanvasController::Handle> SymbolCanvasController::handleAt(const PointF& pos) const
{
    std::optional<Handle> nearest;
    for (const Handle& handle : handles()) {
        const double distance = distanceBetween(handle.pos, pos);
        if (distance <= near(HIT) && (!nearest || distance < distanceBetween(nearest->pos, pos))) {
            nearest = handle;
        }
    }
    return nearest;
}

std::optional<size_t> SymbolCanvasController::layerAt(const PointF& pos) const
{
    const SymbolLayers& layers = m_document->layers();
    std::optional<size_t> inBox;
    for (size_t i = layers.size(); i-- > 0;) {
        const SymbolLayer& layer = layers.at(i);
        const double reach = near(HIT);
        if (!m_layerBox(layer).adjusted(-reach, -reach, reach, reach).contains(pos)) {
            continue;
        }
        if (layer.type != SymbolLayer::Type::Path) {
            return i;
        }
        // An outline is hit where something is drawn; what is behind it can be reached through it
        const PainterPath path = LayerGeometry::pathOnCanvas(layer);
        const std::optional<PathNodes::Place> place = PathNodes(path).nearest(pos);
        const bool isOnLine = place && place->distance <= layer.strokeWidth * layer.scale * 0.5 + reach;
        if (isOnLine || (layer.filled && PainterPath::toQPainterPath(path).contains(pos.toQPointF()))) {
            return i;
        }
        if (!inBox && m_document->selection().count(i)) {
            inBox = i; // what is selected already can be moved from anywhere inside
        }
    }
    return inBox;
}

std::optional<RectF> SymbolCanvasController::marquee() const
{
    if (m_action != Action::Marquee) {
        return std::nullopt;
    }
    return RectF(m_start.pos, m_current.pos).normalized();
}

//---------------------------------------------------------
//   Snapping
//---------------------------------------------------------

PointF SymbolCanvasController::snapped(const PointF& pos, const Pointer& pointer) const
{
    if (!m_isSnapping || pointer.isAlt) {
        return pos;
    }
    PointF result(std::round(pos.x() / GRID) * GRID, std::round(pos.y() / GRID) * GRID);
    for (double line : m_staffLines) {
        if (std::abs(line - pos.y()) < std::abs(result.y() - pos.y())) {
            result.setY(line);
        }
    }
    return result;
}

PointF SymbolCanvasController::snappedDelta(const PointF& delta, const Pointer& pointer)
{
    m_guides = Guides();
    if (!m_isSnapping || pointer.isAlt) {
        return delta;
    }

    // The place of the first layer goes to the grid
    const SymbolLayers& layers = m_document->layersBeforeDrag();
    const PointF first = layers.at(*m_document->selection().cbegin()).pos;
    PointF result(std::round((first.x() + delta.x()) / GRID) * GRID - first.x(),
                  std::round((first.y() + delta.y()) / GRID) * GRID - first.y());

    // But its edges and its middle go to the axis and to the lines of the staff, if they are close
    double nearest = near(SNAP);
    for (double x : { m_startBox.center().x(), m_startBox.left(), m_startBox.right() }) {
        const double distance = std::abs(x + delta.x());
        if (distance < nearest) {
            nearest = distance;
            result.setX(-x);
            m_guides.x = 0.0;
        }
    }
    std::vector<double> lines = m_staffLines;
    lines.push_back(0.0);
    nearest = near(SNAP);
    for (double line : lines) {
        for (double y : { m_startBox.bottom(), m_startBox.top(), m_startBox.center().y() }) {
            const double distance = std::abs(y + delta.y() - line);
            if (distance < nearest) {
                nearest = distance;
                result.setY(line - y);
                m_guides.y = line;
            }
        }
    }
    return result;
}

PointF SymbolCanvasController::constrained(const PointF& from, const PointF& to, bool isShift) const
{
    if (!isShift) {
        return to;
    }
    const PointF delta = to - from;
    if (m_tool == Tool::Rectangle || m_tool == Tool::Ellipse) {
        const double side = std::max(std::abs(delta.x()), std::abs(delta.y()));
        return from + PointF(std::copysign(side, delta.x()), std::copysign(side, delta.y()));
    }
    const double angle = std::round(std::atan2(delta.y(), delta.x()) / (M_PI / 4.0)) * (M_PI / 4.0);
    const double length = std::hypot(delta.x(), delta.y());
    return from + PointF(std::cos(angle), std::sin(angle)) * length;
}

//---------------------------------------------------------
//   The mouse
//---------------------------------------------------------

void SymbolCanvasController::press(const Pointer& pointer)
{
    syncWithDocument();
    if (m_action != Action::None) {
        release(m_current); // another button, while the first one is still held
    }

    m_start = pointer;
    m_current = pointer;
    m_guides = Guides();
    m_isMoved = false;

    // The points of a line or of a shape can be moved whatever the tool is
    if (hasPoints() && m_tool != Tool::Freehand && m_tool != Tool::Pen) {
        pressPoints(pointer);
        notify();
        return;
    }
    // Without layers there is nothing to draw on
    if (m_tool == Tool::Select || (isLineShown() && !m_document->hasLayers() && !hasPoints())) {
        pressSelect(pointer);
        notify();
        return;
    }

    switch (m_tool) {
    case Tool::Select:
        break;
    case Tool::Nodes:
        pressNodes(pointer);
        break;
    case Tool::Text: {
        SymbolLayer layer = newText();
        layer.pos = snapped(pointer.pos, pointer);
        setTool(Tool::Select);
        m_document->addLayers({ layer });
        if (textRequested && m_document->hasLayers()) {
            textRequested();
        }
    } break;
    case Tool::Line:
    case Tool::Rectangle:
    case Tool::Ellipse:
        if (m_document->hasLayers()) {
            m_action = Action::DrawShape;
            m_start.pos = snapped(pointer.pos, pointer);
            m_current.pos = m_start.pos;
        }
        break;
    case Tool::Pen:
        pressPen(pointer);
        break;
    case Tool::Freehand:
        m_action = Action::Freehand;
        m_freehand = { pointer.pos };
        break;
    }
    notify();
}

void SymbolCanvasController::pressSelect(const Pointer& pointer)
{
    if (const std::optional<Handle> handle = handleAt(pointer.pos)) {
        m_handle = *handle;
        m_startBox = selectionBox();
        m_action = handle->type == HandleType::Rotate ? Action::Rotate
                   : handle->type == HandleType::StemUp || handle->type == HandleType::StemDown ? Action::MoveStem
                   : drawnEnd() ? Action::MoveEnd : Action::Scale;
        m_document->beginDrag();
        return;
    }

    const std::optional<size_t> layer = layerAt(pointer.pos);
    Pointer inPart = pointer;
    if (!layer && !pointer.isShift && pressPart(inPart)) {
        m_start = inPart;
        m_current = inPart;
        if (!m_document->hasLayers() && !hasPoints()) {
            return; // nothing of it can be dragged before it is seen
        }
        if (hasPoints()) {
            pressPoints(inPart);
        } else if (layerAt(inPart.pos)) {
            pressSelect(inPart);
        }
        return;
    }

    SymbolEditorDocument::Selection selection = m_document->selection();
    const bool isOnlyText = isLineShown() && m_document->layers().size() == 1
                            && m_document->layers().front().type == SymbolLayer::Type::Text;
    if (!layer && isOnlyText) {
        return; // what its part is about
    }
    if (!layer) {
        if (!pointer.isShift) {
            m_document->select({});
        }
        m_action = m_document->hasLayers() ? Action::Marquee : Action::None;
        return;
    }

    if (pointer.isShift) {
        if (selection.erase(*layer) == 0) {
            selection.insert(*layer);
        }
        m_document->select(selection);
        return;
    }
    if (!selection.count(*layer)) {
        m_document->select({ *layer });
    }
    m_startBox = selectionBox();
    m_action = Action::MoveLayers;
    m_document->beginDrag();
}

void SymbolCanvasController::move(const Pointer& pointer)
{
    syncWithDocument();
    m_isMoved = m_isMoved || distanceBetween(pointer.pos, m_start.pos) >= near(DRAG);
    m_current = pointer;

    switch (m_action) {
    case Action::None:
        break;
    case Action::MoveLayers:
        if (m_isMoved) {
            const PointF delta = snappedDelta(pointer.pos - m_start.pos, pointer);
            m_document->dragSelected([&delta](SymbolLayer& layer) { LayerGeometry::translate(layer, delta); });
        }
        break;
    case Action::Scale:
        moveScale(pointer);
        break;
    case Action::Rotate:
        moveRotate(pointer);
        break;
    case Action::Marquee:
        break;
    case Action::MovePoint:
        movePoint(pointer);
        break;
    case Action::MoveStem:
        m_document->drag([this, &pointer](SymbolDefinition& definition) {
            SymbolHead* head = headOf(definition);
            (m_handle.type == HandleType::StemUp ? head->stemUp : head->stemDown) = m_handle.pos + pointer.pos - m_start.pos;
        });
        break;
    case Action::MoveEnd:
        moveEnd(pointer);
        break;
    case Action::MoveNode:
    case Action::MoveNodeHandle:
        moveNode(pointer);
        break;
    case Action::DrawShape:
        m_current.pos = constrained(m_start.pos, snapped(pointer.pos, pointer), pointer.isShift);
        break;
    case Action::PenHandle:
        if (m_isMoved) {
            PathNode& node = m_penNodes.back();
            node.out = pointer.pos;
            node.in = node.pos * 2.0 - pointer.pos;
        }
        break;
    case Action::Freehand:
        m_freehand.push_back(pointer.pos);
        break;
    }
    notify();
}

void SymbolCanvasController::moveScale(const Pointer& pointer)
{
    // The width of a line does not change, so an outline is scaled without the half of it that sticks out
    const SymbolLayer* layer = m_document->selectedLayer();
    const bool isStretchable = layer && layer->type == SymbolLayer::Type::Path;
    const double inset = isStretchable ? layer->strokeWidth * layer->scale * 0.5 : 0.0;
    const RectF box = m_startBox.adjusted(inset, inset, -inset, -inset);
    const HandleType type = m_handle.type;
    const bool isLeft = type == HandleType::TopLeft || type == HandleType::Left || type == HandleType::BottomLeft;
    const bool isRight = type == HandleType::TopRight || type == HandleType::Right || type == HandleType::BottomRight;
    const bool isTop = type == HandleType::TopLeft || type == HandleType::Top || type == HandleType::TopRight;
    const bool isBottom = type == HandleType::BottomLeft || type == HandleType::Bottom || type == HandleType::BottomRight;

    // The side opposite to the handle stays where it is
    const PointF origin(isLeft ? box.right() : isRight ? box.left() : box.center().x(),
                        isTop ? box.bottom() : isBottom ? box.top() : box.center().y());
    const PointF pos = snapped(pointer.pos, pointer) + PointF(isLeft ? inset : isRight ? -inset : 0.0,
                                                              isTop ? inset : isBottom ? -inset : 0.0);

    auto factor = [](double moved, double fixed, double start) {
        const double size = start - fixed;
        return std::abs(size) > 1e-6 ? std::max(MIN_FACTOR, (moved - fixed) / size) : 1.0;
    };
    double factorX = isLeft ? factor(pos.x(), origin.x(), box.left()) : isRight ? factor(pos.x(), origin.x(), box.right()) : 1.0;
    double factorY = isTop ? factor(pos.y(), origin.y(), box.top()) : isBottom ? factor(pos.y(), origin.y(), box.bottom()) : 1.0;

    // By a corner everything keeps its proportions, unless it is one outline
    const bool isCorner = (isLeft || isRight) && (isTop || isBottom);
    if (isCorner && (!isStretchable || pointer.isShift)) {
        factorX = factorY = std::max(factorX, factorY);
    }
    m_document->dragSelected([&](SymbolLayer& scaled) { LayerGeometry::scale(scaled, factorX, factorY, origin); });
}

void SymbolCanvasController::moveRotate(const Pointer& pointer)
{
    const PointF center = m_startBox.center();
    const PointF delta = pointer.pos - center;
    double angle = std::atan2(delta.y(), delta.x()) * 180.0 / M_PI + 90.0; // the handle is above
    if (pointer.isShift) {
        angle = std::round(angle / ROTATION_STEP) * ROTATION_STEP;
    }
    m_document->dragSelected([&](SymbolLayer& layer) { LayerGeometry::rotate(layer, angle, center); });
}

void SymbolCanvasController::release(const Pointer& pointer)
{
    syncWithDocument();
    const Action action = m_action;
    m_action = Action::None;
    m_guides = Guides();

    switch (action) {
    case Action::None:
    case Action::PenHandle:
        break;
    case Action::MoveLayers:
    case Action::Scale:
    case Action::Rotate:
    case Action::MovePoint:
    case Action::MoveStem:
    case Action::MoveEnd:
    case Action::MoveNode:
    case Action::MoveNodeHandle:
        m_document->endDrag();
        break;
    case Action::Marquee: {
        const RectF box = RectF(m_start.pos, m_current.pos).normalized();
        SymbolEditorDocument::Selection selection = pointer.isShift ? m_document->selection() : SymbolEditorDocument::Selection();
        for (size_t i = 0; i < m_document->layers().size(); ++i) {
            if (box.contains(m_layerBox(m_document->layers().at(i)))) {
                selection.insert(i);
            }
        }
        m_document->select(selection);
    } break;
    case Action::DrawShape:
        if (distanceBetween(m_start.pos, m_current.pos) >= near(DRAG)) {
            addPath(shapePath(m_start.pos, m_current.pos));
        }
        break;
    case Action::Freehand:
        finishFreehand();
        break;
    }
    notify();
}

void SymbolCanvasController::doubleClick(const Pointer& pointer)
{
    syncWithDocument();
    if (hasPoints()) {
        if (!handleAt(pointer.pos)) {
            insertPoint(pointer.pos);
        }
        notify();
        return;
    }

    if (m_tool == Tool::Pen) {
        finish();
        return;
    }

    if (m_tool == Tool::Nodes) {
        PathNodes nodes = this->nodes();
        const std::optional<PathNodes::Place> place = nodes.nearest(pointer.pos);
        if (m_node) {
            nodes.toggleSmooth(*m_node);
        } else if (place && place->distance <= near(HIT)) {
            m_node = nodes.insertNode(*place);
        } else {
            return;
        }
        m_document->changeSelected([&nodes](SymbolLayer& layer) { LayerGeometry::setPathOnCanvas(layer, nodes.toPath()); });
        notify();
        return;
    }

    const std::optional<size_t> layer = m_tool == Tool::Select ? layerAt(pointer.pos) : std::nullopt;
    if (!layer) {
        return;
    }
    m_document->select({ *layer });
    const SymbolLayer::Type type = m_document->layers().at(*layer).type;
    if (type == SymbolLayer::Type::Path) {
        setTool(Tool::Nodes);
    } else if (type == SymbolLayer::Type::Text && textRequested) {
        textRequested();
    }
}

void SymbolCanvasController::hover(const Pointer& pointer)
{
    if (m_tool == Tool::Pen && isPenDrawing()) {
        m_penHover = snapped(pointer.pos, pointer);
        notify();
    }

    std::optional<EditedPart> part = m_tool == Tool::Select && !handleAt(pointer.pos) && !layerAt(pointer.pos) ? partAt(pointer.pos)
                                     : std::nullopt;
    if (part == m_document->part()) {
        part.reset();
    }
    if (part != m_hoveredPart) {
        m_hoveredPart = part;
        notify();
    }
}

//---------------------------------------------------------
//   Parts of a line
//---------------------------------------------------------

PointF SymbolCanvasController::lineStart() const
{
    if (!m_lineParts || !isLineShown()) {
        return PointF();
    }
    const LineParts parts = m_lineParts(m_document->definition());
    switch (m_document->part()) {
    case EditedPart::StartCap: return m_document->hasLayers() ? -parts.startOffset : PointF();
    case EditedPart::EndCap: return m_document->hasLayers() ? -parts.endOffset : PointF();
    case EditedPart::Middle: return -parts.middleOffset;
    default: break;
    }
    return PointF();
}

RectF SymbolCanvasController::partBox(EditedPart part) const
{
    static constexpr double LEAST = 0.4; // of what is thin, or not there

    if (!m_lineParts || !isLineShown()) {
        return RectF();
    }
    const LineParts parts = m_lineParts(m_document->definition());
    auto atLeast = [](const RectF& box, const PointF& place) {
        const RectF least(place.x() - LEAST, place.y() - LEAST, 2.0 * LEAST, 2.0 * LEAST);
        return box.isNull() ? least : RectF(box.left(), std::min(box.top(), box.center().y() - LEAST), box.width(),
                                            std::max(box.height(), 2.0 * LEAST));
    };

    RectF box;
    switch (part) {
    case EditedPart::StartCap:
        box = atLeast(parts.start, PointF());
        break;
    case EditedPart::EndCap:
        box = atLeast(parts.end, PointF(LINE_LENGTH, 0.0));
        break;
    case EditedPart::Middle:
        box = m_document->definition().body.middle.empty() ? RectF() : parts.middle;
        break;
    case EditedPart::Main:
    case EditedPart::BoxLine:
        box = atLeast(parts.body, PointF(LINE_LENGTH * 0.5, 0.0));
        break;
    default:
        break;
    }
    return box.isNull() ? box : box.translated(lineStart());
}

std::optional<SymbolCanvasController::EditedPart> SymbolCanvasController::partAt(const PointF& pos) const
{
    const SymbolDefinition& definition = m_document->definition();
    const bool isBox = definition.kind == SymbolKind::Shape && definition.shape.type == SymbolShapeStyle::Type::Box;
    if (isBox && m_document->part() == EditedPart::Main) {
        const double right = BOX_CONTENT.right() + definition.shape.padding + definition.shape.strokeWidth;
        const bool isOnLine = pos.x() > right && pos.x() < BOX_LINE_END + 1.0 && std::abs(pos.y() - BOX_CONTENT.center().y()) < 1.5;
        return m_lineParts && isOnLine ? std::make_optional(EditedPart::BoxLine) : std::nullopt;
    }
    if (!isLineShown()) {
        return std::nullopt;
    }
    const double reach = near(HIT);
    for (const EditedPart part : { EditedPart::Middle, EditedPart::StartCap, EditedPart::EndCap,
                                   isBox ? EditedPart::BoxLine : EditedPart::Main }) {
        const RectF box = partBox(part);
        if (!box.isNull() && box.adjusted(-reach, -reach, reach, reach).contains(pos)) {
            return part;
        }
    }
    return std::nullopt;
}

bool SymbolCanvasController::pressPart(Pointer& pointer)
{
    const std::optional<EditedPart> part = partAt(pointer.pos);
    if (!part || part == m_document->part()) {
        return false;
    }
    const bool wasLineShown = isLineShown();
    const PointF onLine = pointer.pos - lineStart();
    m_hoveredPart.reset();
    m_point.reset();
    m_document->setPart(*part);
    if (wasLineShown) {
        pointer.pos = onLine + lineStart();
    }
    return true;
}

const SymbolLineCap* SymbolCanvasController::drawnEnd() const
{
    const EditedPart part = m_document->part();
    if ((part != EditedPart::StartCap && part != EditedPart::EndCap) || m_document->hasLayers()) {
        return nullptr;
    }
    const SymbolDefinition& definition = m_document->definition();
    return part == EditedPart::StartCap ? &definition.startCap : &definition.endCap;
}

PointF SymbolCanvasController::toEnd(const PointF& pos) const
{
    return m_document->part() == EditedPart::StartCap ? PointF(-pos.x(), pos.y()) : pos - PointF(LINE_LENGTH, 0.0);
}

PointF SymbolCanvasController::fromEnd(const PointF& pos) const
{
    return m_document->part() == EditedPart::StartCap ? PointF(-pos.x(), pos.y()) : pos + PointF(LINE_LENGTH, 0.0);
}

void SymbolCanvasController::moveEnd(const Pointer& pointer)
{
    const PointF pos = toEnd(m_handle.pos + pointer.pos - m_start.pos);
    const LineEndHandles::Type type = m_handle.type == HandleType::EndSize ? LineEndHandles::Type::Size
                                      : m_handle.type == HandleType::EndWidth ? LineEndHandles::Type::Width : LineEndHandles::Type::Notch;
    const bool isStart = m_document->part() == EditedPart::StartCap;
    const bool isFree = pointer.isAlt || !m_isSnapping;
    m_document->drag([&](SymbolDefinition& definition) {
        LineEndHandles::drag(isStart ? definition.startCap : definition.endCap, definition.body, type, pos, isFree);
    });
}

//---------------------------------------------------------
//   Nodes of an outline
//---------------------------------------------------------

PathNodes SymbolCanvasController::nodes() const
{
    if (isPenDrawing()) {
        PainterPath path;
        path.moveTo(m_penNodes.front().pos);
        for (size_t i = 1; i < m_penNodes.size(); ++i) {
            const PathNode& from = m_penNodes.at(i - 1);
            const PathNode& to = m_penNodes.at(i);
            if (from.out || to.in) {
                path.cubicTo(from.out.value_or(from.pos), to.in.value_or(to.pos), to.pos);
            } else {
                path.lineTo(to.pos);
            }
        }
        return PathNodes(path);
    }

    const SymbolLayer* layer = m_document->selectedLayer();
    if (m_tool != Tool::Nodes || !layer || layer->type != SymbolLayer::Type::Path) {
        return PathNodes();
    }
    return PathNodes(LayerGeometry::pathOnCanvas(*layer));
}

void SymbolCanvasController::pressNodes(const Pointer& pointer)
{
    const PathNodes nodes = this->nodes();

    struct Hit {
        PathNodes::Ref ref;
        std::optional<PathNodes::Handle> handle;
        double distance = 0.0;
    };
    std::optional<Hit> hit;
    auto check = [&](const PathNodes::Ref& ref, std::optional<PathNodes::Handle> handle, const PointF& pos) {
        const double distance = distanceBetween(pos, pointer.pos);
        if (distance <= near(HIT) && (!hit || distance < hit->distance)) {
            hit = Hit { ref, handle, distance };
        }
    };
    for (size_t c = 0; c < nodes.contours().size(); ++c) {
        for (size_t i = 0; i < nodes.contours().at(c).nodes.size(); ++i) {
            const PathNode& node = nodes.contours().at(c).nodes.at(i);
            check({ c, i }, std::nullopt, node.pos);
            if (node.in) {
                check({ c, i }, PathNodes::Handle::In, *node.in);
            }
            if (node.out) {
                check({ c, i }, PathNodes::Handle::Out, *node.out);
            }
        }
    }

    if (hit) {
        m_node = hit->ref;
        m_startNodes = nodes;
        m_action = hit->handle ? Action::MoveNodeHandle : Action::MoveNode;
        m_nodeHandle = hit->handle.value_or(PathNodes::Handle::Out);
        m_document->beginDrag();
        return;
    }

    m_node.reset();
    const std::optional<size_t> layer = layerAt(pointer.pos);
    m_document->select(layer ? SymbolEditorDocument::Selection { *layer } : SymbolEditorDocument::Selection());
}

void SymbolCanvasController::moveNode(const Pointer& pointer)
{
    PathNodes nodes = m_startNodes;
    if (m_action == Action::MoveNode) {
        nodes.moveNode(*m_node, snapped(m_startNodes.node(*m_node).pos + pointer.pos - m_start.pos, pointer));
    } else {
        const bool isMirrored = m_startNodes.node(*m_node).isSmooth() && !pointer.isAlt;
        nodes.moveHandle(*m_node, m_nodeHandle, pointer.pos, isMirrored);
    }
    m_document->dragSelected([&nodes](SymbolLayer& layer) { LayerGeometry::setPathOnCanvas(layer, nodes.toPath()); });
}

//---------------------------------------------------------
//   Drawing
//---------------------------------------------------------

PainterPath SymbolCanvasController::shapePath(const PointF& from, const PointF& to) const
{
    PainterPath path;
    const RectF box = RectF(from, to).normalized();
    switch (m_tool) {
    case Tool::Rectangle:
        path.moveTo(box.topLeft());
        path.lineTo(box.topRight());
        path.lineTo(box.bottomRight());
        path.lineTo(box.bottomLeft());
        path.closeSubpath();
        break;
    case Tool::Ellipse:
        path.addEllipse(box);
        break;
    default:
        path.moveTo(from);
        path.lineTo(to);
        break;
    }
    return path;
}

PainterPath SymbolCanvasController::drawing() const
{
    if (m_action == Action::DrawShape) {
        return shapePath(m_start.pos, m_current.pos);
    }
    if (m_action == Action::Freehand) {
        PainterPath path;
        path.moveTo(m_freehand.front());
        for (const PointF& point : m_freehand) {
            path.lineTo(point);
        }
        return path;
    }
    if (isPenDrawing()) {
        PainterPath path = nodes().toPath();
        if (m_penHover && m_action != Action::PenHandle) {
            const PathNode& last = m_penNodes.back();
            if (path.isEmpty()) {
                path.moveTo(last.pos);
            }
            if (last.out) {
                path.cubicTo(*last.out, *m_penHover, *m_penHover);
            } else {
                path.lineTo(*m_penHover);
            }
        }
        return path;
    }
    return PainterPath();
}

void SymbolCanvasController::addPath(const PainterPath& path)
{
    SymbolLayer layer;
    layer.type = SymbolLayer::Type::Path;
    LayerGeometry::setPathOnCanvas(layer, path);
    m_document->addLayers({ layer });
}

void SymbolCanvasController::pressPen(const Pointer& pointer)
{
    const PointF pos = snapped(pointer.pos, pointer);
    if (hasPoints()) {
        insertPoint(pointer.pos);
        return;
    }
    if (!m_document->hasLayers()) {
        return;
    }
    if (m_penNodes.size() >= 2 && distanceBetween(m_penNodes.front().pos, pointer.pos) <= near(HIT)) {
        finishPen(true);
        return;
    }
    const PointF from = m_penNodes.empty() ? pos : m_penNodes.back().pos;
    m_penNodes.push_back({ m_penNodes.empty() ? pos : constrained(from, pos, pointer.isShift), std::nullopt, std::nullopt });
    m_action = Action::PenHandle;
}

void SymbolCanvasController::finishPen(bool isClosed)
{
    PathNodes drawn = nodes();
    const std::vector<PathNode> penNodes = std::move(m_penNodes);
    m_penNodes.clear();
    m_penHover.reset();
    m_action = Action::None;
    if (penNodes.size() < 2) {
        return;
    }

    PainterPath path = drawn.toPath();
    if (isClosed) {
        const PathNode& last = penNodes.back();
        const PathNode& first = penNodes.front();
        if (last.out || first.in) {
            path.cubicTo(last.out.value_or(last.pos), first.in.value_or(first.pos), first.pos);
        }
        path.closeSubpath();
    }
    addPath(path);
}

void SymbolCanvasController::finishFreehand()
{
    const std::vector<PointF> points = std::move(m_freehand);
    m_freehand.clear();

    double length = 0.0;
    for (size_t i = 1; i < points.size(); ++i) {
        length += distanceBetween(points.at(i - 1), points.at(i));
    }
    if (length < near(DRAG)) {
        return;
    }

    const CurveFitting::Segments segments = CurveFitting::fitOpen(points, { 0.0, near(FREEHAND_TOLERANCE), 60.0 });
    if (segments.empty()) {
        return;
    }

    if (hasPoints()) {
        // A shape is drawn anew with one stroke, and the thickness of a line from its start to its end
        std::vector<PointF> drawn { segments.front().points[0] };
        for (const CurveFitting::Segment& segment : segments) {
            drawn.push_back(segment.points[3]);
        }
        if (isProfile()) {
            std::stable_sort(drawn.begin(), drawn.end(), [](const PointF& a, const PointF& b) { return a.x() < b.x(); });
        }
        drawn.resize(std::min(drawn.size(), MAX_POINTS));
        m_point.reset();
        m_document->change([&](SymbolDefinition& definition) { setPoints(definition, drawn); });
        return;
    }
    if (!m_document->hasLayers()) {
        return;
    }

    const bool isClosed = points.size() > 8 && distanceBetween(points.front(), points.back()) <= near(2.0 * HIT);
    addPath(CurveFitting::toPath(segments, isClosed));
}

bool SymbolCanvasController::finish()
{
    if (!isPenDrawing()) {
        return false;
    }
    finishPen(false);
    notify();
    return true;
}

bool SymbolCanvasController::cancel()
{
    if (isPenDrawing()) {
        return finish();
    }
    if (m_action != Action::None) {
        m_action = Action::None;
        m_freehand.clear();
        m_document->cancelDrag();
        notify();
        return true;
    }
    if (m_node || m_point) {
        m_node.reset();
        m_point.reset();
        notify();
        return true;
    }
    if (m_tool != Tool::Select) {
        setTool(Tool::Select);
        return true;
    }
    if (!m_document->selection().empty()) {
        m_document->select({});
        return true;
    }
    return false;
}

void SymbolCanvasController::undo()
{
    if (isPenDrawing()) {
        m_penNodes.pop_back();
        m_action = Action::None; // the button can still be held
        notify();
        return;
    }
    if (m_action != Action::None) {
        cancel();
        return;
    }
    m_node.reset();
    m_point.reset();
    m_document->undo();
}

void SymbolCanvasController::removeSelected()
{
    syncWithDocument();
    if (isPenDrawing()) {
        undo();
        return;
    }
    if (m_point) {
        std::vector<PointF> points = this->points();
        const bool isEnd = isProfile() && (*m_point == 0 || *m_point == points.size() - 1);
        if (points.size() > 2 && !isEnd) {
            points.erase(points.begin() + *m_point);
            m_point.reset();
            m_document->change([&](SymbolDefinition& definition) { setPoints(definition, points); });
        }
        return;
    }
    if (m_node) {
        PathNodes nodes = this->nodes();
        nodes.removeNode(*m_node);
        m_node.reset();
        if (nodes.contours().empty()) {
            m_document->removeSelected();
        } else {
            m_document->changeSelected([&nodes](SymbolLayer& layer) { LayerGeometry::setPathOnCanvas(layer, nodes.toPath()); });
        }
        return;
    }
    m_document->removeSelected();
}

void SymbolCanvasController::nudge(const PointF& delta)
{
    syncWithDocument();
    if (m_point) {
        std::vector<PointF> points = this->points();
        points.at(*m_point) += delta;
        m_document->change([&](SymbolDefinition& definition) { setPoints(definition, points); }, "nudgePoint" + std::to_string(*m_point));
        return;
    }
    if (m_node) {
        PathNodes nodes = this->nodes();
        nodes.moveNode(*m_node, nodes.node(*m_node).pos + delta);
        m_document->changeSelected([&nodes](SymbolLayer& layer) { LayerGeometry::setPathOnCanvas(layer, nodes.toPath()); }, "nudgeNode");
        return;
    }
    m_document->changeSelected([&delta](SymbolLayer& layer) { LayerGeometry::translate(layer, delta); }, "nudge");
}

//---------------------------------------------------------
//   Points of a profile or a contour, and of a stem
//---------------------------------------------------------

SymbolHead* SymbolCanvasController::headOf(SymbolDefinition& definition) const
{
    const EditedPart part = m_document->part();
    if (definition.kind != SymbolKind::Notehead || part < EditedPart::HeadWhole) {
        return nullptr;
    }
    return &definition.heads.at(static_cast<size_t>(part) - static_cast<size_t>(EditedPart::HeadWhole));
}

bool SymbolCanvasController::isProfile() const
{
    const SymbolDefinition& definition = m_document->definition();
    const bool isLine = definition.kind == SymbolKind::Line ? m_document->part() == EditedPart::Main : m_document->part() == EditedPart::BoxLine;
    return isLine && definition.body.hasProfile();
}

bool SymbolCanvasController::hasPoints() const
{
    const SymbolDefinition& definition = m_document->definition();
    return isProfile() || (definition.kind == SymbolKind::Shape && definition.shape.type == SymbolShapeStyle::Type::Contour);
}

std::vector<PointF> SymbolCanvasController::points() const
{
    if (!hasPoints()) {
        return {};
    }
    std::vector<PointF> result;
    if (isProfile()) {
        // On the upper edge of the band
        for (const PointF& point : m_document->definition().body.profile) {
            result.emplace_back(point.x() * LINE_LENGTH, -point.y() * 0.5);
        }
        return result;
    }
    for (const PointF& point : m_document->definition().shape.points) {
        result.emplace_back(point.x() * LINE_LENGTH, point.y());
    }
    return result;
}

void SymbolCanvasController::setPoints(SymbolDefinition& definition, const std::vector<PointF>& points) const
{
    static constexpr double MAX_HEIGHT = 30.0;

    std::vector<PointF> stored;
    for (const PointF& point : points) {
        const double x = std::clamp(point.x() / LINE_LENGTH, 0.0, 1.0);
        if (isProfile()) {
            stored.emplace_back(x, std::clamp(-point.y() * 2.0, 0.0, MAX_HEIGHT));
        } else {
            stored.emplace_back(x, std::clamp(point.y(), -MAX_HEIGHT, MAX_HEIGHT));
        }
    }
    if (isProfile()) {
        if (!stored.empty()) {
            stored.front().setX(0.0);
            stored.back().setX(1.0);
        }
        definition.body.profile = stored;
    } else {
        definition.shape.points = stored;
    }
}

void SymbolCanvasController::pressPoints(const Pointer& pointer)
{
    const std::optional<Handle> handle = handleAt(pointer.pos);
    if (!handle || handle->type != HandleType::Point) {
        m_point.reset();
        Pointer inPart = pointer;
        if (pressPart(inPart)) {
            m_start = inPart;
            m_current = inPart;
            if (m_document->hasLayers() && layerAt(inPart.pos)) {
                pressSelect(inPart);
            }
        }
        return;
    }
    m_point = handle->index;
    m_startPoints = points();
    m_action = Action::MovePoint;
    m_document->beginDrag();
}

void SymbolCanvasController::movePoint(const Pointer& pointer)
{
    std::vector<PointF> points = m_startPoints;
    PointF pos = snapped(points.at(*m_point) + pointer.pos - m_start.pos, pointer);
    if (isProfile()) {
        // Between its neighbours; the first and the last one stay at the ends
        const double left = *m_point > 0 ? points.at(*m_point - 1).x() : 0.0;
        const double right = *m_point + 1 < points.size() ? points.at(*m_point + 1).x() : LINE_LENGTH;
        pos.setX(std::clamp(pos.x(), left, right));
        pos.setY(std::min(pos.y(), 0.0));
    }
    points.at(*m_point) = pos;
    m_document->drag([&](SymbolDefinition& definition) { setPoints(definition, points); });
}

void SymbolCanvasController::insertPoint(const PointF& pos)
{
    std::vector<PointF> points = this->points();
    if (points.size() >= MAX_POINTS) {
        return;
    }

    size_t index = points.size();
    if (isProfile()) {
        index = std::lower_bound(points.cbegin(), points.cend(), pos.x(), [](const PointF& point, double x) {
            return point.x() < x;
        }) - points.cbegin();
        index = std::clamp(index, std::min<size_t>(1, points.size()), points.empty() ? size_t(0) : points.size() - 1);
    } else if (points.size() >= 2 && m_tool != Tool::Pen) {
        // Into the side which it is closest to
        double nearest = -1.0;
        const size_t sides = m_document->definition().shape.closed ? points.size() : points.size() - 1;
        for (size_t i = 0; i < sides; ++i) {
            const PointF& a = points.at(i);
            const PointF& b = points.at((i + 1) % points.size());
            const double detour = distanceBetween(a, pos) + distanceBetween(pos, b) - distanceBetween(a, b);
            if (nearest < 0.0 || detour < nearest) {
                nearest = detour;
                index = i + 1;
            }
        }
    }
    points.insert(points.begin() + index, pos);
    m_document->change([&](SymbolDefinition& definition) { setPoints(definition, points); });
    m_point = index;
}
