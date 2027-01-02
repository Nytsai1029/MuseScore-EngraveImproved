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
#include "symbolcanvas.h"

#include <algorithm>
#include <cmath>

#include <QCursor>
#include <QKeyEvent>
#include <QPainter>
#include <QPainterPath>

#include "engraving/dom/mscore.h"
#include "engraving/iengravingfont.h"
#include "engraving/symbols/symboldrawing.h"

#include "../internal/symbolpainter.h"

using namespace mu::symbols;
using namespace mu::engraving;
using namespace muse;
using namespace muse::draw;

using Tool = SymbolCanvasController::Tool;
using HandleType = SymbolCanvasController::HandleType;

static constexpr double SMALLEST_SCALE = 6.0;
static constexpr double GREATEST_SCALE = 1200.0;
static constexpr double NORMAL_SCALE = 50.0; // 100 %
static constexpr double ZOOM_STEP = 1.25;
static constexpr double HANDLE_SIZE = 7.0;
static constexpr double NUDGE = 0.1;
static constexpr double GREAT_NUDGE = 1.0;
static constexpr double SHAPE_LENGTH = SymbolCanvasController::LINE_LENGTH;
static const RectF CANVAS_BOX(1.0, -0.5, 6.0, 5.0);
static constexpr double BOX_LINE_END = 14.0; // long enough to see how it is drawn

SymbolCanvas::SymbolCanvas(QQuickItem* parent)
    : QuickPaintedView(parent)
{
    setAcceptedMouseButtons(Qt::LeftButton | Qt::MiddleButton);
    setAcceptHoverEvents(true);
    setFlag(ItemIsFocusScope, false);
    connect(this, &SymbolCanvas::colorsChanged, this, [this]() { update(); });
    connect(this, &SymbolCanvas::bottomInsetChanged, this, &SymbolCanvas::fit);
}

SymbolEditorModel* SymbolCanvas::model() const
{
    return m_model;
}

void SymbolCanvas::setModel(SymbolEditorModel* model)
{
    if (m_model == model) {
        return;
    }
    m_model = model;
    emit modelChanged();
    if (!m_model) {
        return;
    }

    m_model->canvasChanged().onNotify(this, [this]() {
        m_model->canvas()->setStaffLines(staffLines());
        // The view stays where it is while something is drawn, and moves to another drawing
        if (m_shownPart != m_model->document()->part()) {
            fit();
        }
        setCursor(m_model->canvas()->tool() == Tool::Select || m_model->canvas()->tool() == Tool::Nodes
                  ? Qt::ArrowCursor : Qt::CrossCursor);
        update();
    });
    m_model->canvas()->setStaffLines(staffLines());
    fit();
}

//---------------------------------------------------------
//   The view
//---------------------------------------------------------

PointF SymbolCanvas::toCanvas(const QPointF& pos) const
{
    return PointF::fromQPointF((pos - m_origin) / m_scale);
}

QPointF SymbolCanvas::fromCanvas(const PointF& pos) const
{
    return pos.toQPointF() * m_scale + m_origin;
}

int SymbolCanvas::zoomPercent() const
{
    return static_cast<int>(std::lround(m_scale / NORMAL_SCALE * 100.0));
}

void SymbolCanvas::setScale(double scale)
{
    m_scale = std::clamp(scale, SMALLEST_SCALE, GREATEST_SCALE);
    if (m_model) {
        m_model->canvas()->setPixel(1.0 / m_scale);
    }
    emit zoomChanged();
}

RectF SymbolCanvas::stage() const
{
    const SymbolDefinition& definition = m_model->document()->definition();
    RectF stage(-4.0, -5.0, 8.0, 10.0);
    switch (m_model->document()->part()) {
    case Part::Main:
        if (definition.kind == SymbolKind::Line) {
            stage = RectF(-1.0, -4.0, SHAPE_LENGTH + 2.0, 8.0);
        } else if (definition.kind == SymbolKind::Shape) {
            const bool isBox = definition.shape.type == SymbolShapeStyle::Type::Box;
            stage = RectF(-1.0, -3.0, (isBox ? BOX_LINE_END : SHAPE_LENGTH) + 2.0, 10.0);
        } else if (definition.anchor == SymbolDefinition::Anchor::Note) {
            stage = RectF(-4.0, -4.0, 8.0, 8.0);
        }
        break;
    case Part::BoxLine:
        stage = RectF(-1.0, -4.0, SHAPE_LENGTH + 2.0, 8.0);
        break;
    case Part::StartCap:
    case Part::Middle:
    case Part::EndCap:
        stage = RectF(-4.0, -3.0, 8.0, 6.0);
        break;
    default:
        stage = RectF(-3.0, -3.5, 7.0, 7.0);
        break;
    }

    // And all that is there already
    SymbolEditorDocument* document = m_model->document();
    const SymbolDrawing::Params params = SymbolDrawing::params(m_model->style(), SPATIUM20);
    for (const SymbolLayer& layer : document->layers()) {
        const RectF box = SymbolDrawing::layerBBox(layer, params);
        stage.unite(RectF(box.topLeft() / SPATIUM20, box.size() / SPATIUM20).adjusted(-0.5, -0.5, 0.5, 0.5));
    }
    return stage;
}

void SymbolCanvas::fit()
{
    m_isFitted = true;
    m_shownPart = m_model ? m_model->document()->part() : Part::Main;
    if (!m_model || width() <= 0.0 || height() <= 0.0) {
        return;
    }
    const RectF stage = this->stage();
    const double freeHeight = std::max(1.0, height() - m_bottomInset);
    setScale(std::min({ width() / stage.width(), freeHeight / stage.height(), NORMAL_SCALE * 1.5 }));
    m_origin = QPointF(width() * 0.5, freeHeight * 0.5) - stage.center().toQPointF() * m_scale;
    update();
}

void SymbolCanvas::zoom(double factor, const QPointF& center)
{
    const PointF fixed = toCanvas(center);
    setScale(m_scale * factor);
    m_origin = center - fixed.toQPointF() * m_scale;
    m_isFitted = false;
    update();
}

void SymbolCanvas::zoomIn()
{
    zoom(ZOOM_STEP, QPointF(width() * 0.5, height() * 0.5));
}

void SymbolCanvas::zoomOut()
{
    zoom(1.0 / ZOOM_STEP, QPointF(width() * 0.5, height() * 0.5));
}

void SymbolCanvas::geometryChange(const QRectF& newGeometry, const QRectF& oldGeometry)
{
    QuickPaintedView::geometryChange(newGeometry, oldGeometry);
    if (newGeometry.size() != oldGeometry.size() && (m_isFitted || m_scale <= 0.0)) {
        fit();
    }
}

//---------------------------------------------------------
//   The mouse and the keys
//---------------------------------------------------------

SymbolCanvasController::Pointer SymbolCanvas::pointerOf(const QPointF& pos, Qt::KeyboardModifiers modifiers) const
{
    return { toCanvas(pos), modifiers.testFlag(Qt::ShiftModifier), modifiers.testFlag(Qt::AltModifier) };
}

void SymbolCanvas::mousePressEvent(QMouseEvent* event)
{
    forceActiveFocus();
    if (event->button() == Qt::MiddleButton) {
        m_isPanning = true;
        m_lastPos = event->position();
    } else if (m_model) {
        m_model->canvas()->press(pointerOf(event->position(), event->modifiers()));
    }
    event->accept();
}

void SymbolCanvas::mouseMoveEvent(QMouseEvent* event)
{
    if (m_isPanning) {
        m_origin += event->position() - m_lastPos;
        m_lastPos = event->position();
        m_isFitted = false;
        update();
    } else if (m_model) {
        m_model->canvas()->move(pointerOf(event->position(), event->modifiers()));
    }
}

void SymbolCanvas::mouseReleaseEvent(QMouseEvent* event)
{
    if (m_isPanning) {
        m_isPanning = false;
    } else if (m_model) {
        m_model->canvas()->release(pointerOf(event->position(), event->modifiers()));
    }
}

void SymbolCanvas::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (m_model && event->button() == Qt::LeftButton) {
        m_model->canvas()->doubleClick(pointerOf(event->position(), event->modifiers()));
    }
}

void SymbolCanvas::hoverMoveEvent(QHoverEvent* event)
{
    if (m_model) {
        m_model->canvas()->hover(pointerOf(event->position(), event->modifiers()));
    }
}

void SymbolCanvas::wheelEvent(QWheelEvent* event)
{
    static constexpr double WHEEL_STEP = 120.0;
    static constexpr double SCROLL_SPEED = 0.5;

    const QPoint pixels = event->pixelDelta();
    const QPoint steps = event->angleDelta();
    if (event->modifiers().testFlag(Qt::ControlModifier)) {
        zoom(std::pow(ZOOM_STEP, steps.y() / WHEEL_STEP), event->position());
    } else {
        m_origin += pixels.isNull() ? QPointF(steps) * SCROLL_SPEED : QPointF(pixels);
        m_isFitted = false;
        update();
    }
    event->accept();
}

std::function<void()> SymbolCanvas::actionOf(const QKeyEvent* event) const
{
    if (!m_model) {
        return nullptr;
    }
    SymbolEditorModel* model = m_model;
    SymbolCanvasController* canvas = m_model->canvas();
    const int key = event->key();
    const Qt::KeyboardModifiers modifiers = event->modifiers() & ~Qt::KeypadModifier;

    if (modifiers == Qt::ControlModifier || modifiers == (Qt::ControlModifier | Qt::ShiftModifier)) {
        const bool isShift = modifiers.testFlag(Qt::ShiftModifier);
        switch (key) {
        case Qt::Key_Z: return isShift ? std::function<void()>([model]() { model->redo(); }) : [model]() { model->undo(); };
        case Qt::Key_Y: return [model]() { model->redo(); };
        case Qt::Key_C: return [model]() { model->copy(); };
        case Qt::Key_X: return [model]() { model->cut(); };
        case Qt::Key_V: return [model]() { model->paste(); };
        case Qt::Key_D: return [model]() { model->duplicateSelected(); };
        case Qt::Key_A: return [model]() { model->selectAll(); };
        case Qt::Key_BracketRight: return [model]() { model->moveSelectedLayer(1); };
        case Qt::Key_BracketLeft: return [model]() { model->moveSelectedLayer(-1); };
        default: return nullptr;
        }
    }

    if (modifiers == Qt::NoModifier || modifiers == Qt::ShiftModifier) {
        const double step = modifiers == Qt::ShiftModifier ? GREAT_NUDGE : NUDGE;
        switch (key) {
        case Qt::Key_Left: return [canvas, step]() { canvas->nudge(PointF(-step, 0.0)); };
        case Qt::Key_Right: return [canvas, step]() { canvas->nudge(PointF(step, 0.0)); };
        case Qt::Key_Up: return [canvas, step]() { canvas->nudge(PointF(0.0, -step)); };
        case Qt::Key_Down: return [canvas, step]() { canvas->nudge(PointF(0.0, step)); };
        default: break;
        }
    }

    if (modifiers != Qt::NoModifier) {
        return nullptr;
    }
    auto tool = [model](Tool tool) {
        return [model, tool]() { model->setTool(static_cast<int>(tool)); };
    };
    switch (key) {
    case Qt::Key_Delete:
    case Qt::Key_Backspace: return [canvas]() { canvas->removeSelected(); };
    case Qt::Key_Return:
    case Qt::Key_Enter: return canvas->isPenDrawing() ? std::function<void()>([canvas]() { canvas->finish(); }) : nullptr;
    case Qt::Key_V: return tool(Tool::Select);
    case Qt::Key_N: return tool(Tool::Nodes);
    case Qt::Key_T: return tool(Tool::Text);
    case Qt::Key_L: return tool(Tool::Line);
    case Qt::Key_R: return tool(Tool::Rectangle);
    case Qt::Key_E: return tool(Tool::Ellipse);
    case Qt::Key_P: return tool(Tool::Pen);
    case Qt::Key_F: return tool(Tool::Freehand);
    default: return nullptr;
    }
}

bool SymbolCanvas::event(QEvent* event)
{
    // Or the shortcuts of the window would take the keys
    if (event->type() == QEvent::ShortcutOverride) {
        const auto* keyEvent = static_cast<QKeyEvent*>(event);
        if (keyEvent->key() == Qt::Key_Escape ? m_model && (m_model->canvas()->isPenDrawing() || m_model->tool() != 0 || m_model->selectedCount() > 0)
            : actionOf(keyEvent) != nullptr) {
            event->accept();
            return true;
        }
    }
    return QuickPaintedView::event(event);
}

void SymbolCanvas::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape && m_model) {
        event->setAccepted(m_model->canvas()->cancel());
        return;
    }
    if (const std::function<void()> action = actionOf(event)) {
        action();
        event->accept();
        return;
    }
    QuickPaintedView::keyPressEvent(event);
}

//---------------------------------------------------------
//   Painting
//---------------------------------------------------------

static QColor faded(const QColor& color, double opacity)
{
    QColor result = color;
    result.setAlphaF(static_cast<float>(color.alphaF() * opacity));
    return result;
}

std::vector<double> SymbolCanvas::staffLines() const
{
    static constexpr double HEIGHT = 4.0;

    const SymbolDefinition& definition = m_model->document()->definition();
    double top = -HEIGHT * 0.5;
    switch (m_model->document()->part()) {
    case Part::StartCap:
    case Part::Middle:
    case Part::EndCap:
        return {};
    case Part::Main:
        if (definition.kind == SymbolKind::Line) {
            return {};
        }
        if (definition.kind == SymbolKind::Shape) {
            top = 0.0;
        } else if (definition.anchor == SymbolDefinition::Anchor::Beat) {
            top = definition.placement == PlacementV::ABOVE ? definition.distance : -definition.distance - HEIGHT;
        }
        break;
    default:
        break;
    }
    return { top, top + 1.0, top + 2.0, top + 3.0, top + HEIGHT };
}

void SymbolCanvas::paint(QPainter* painter)
{
    if (!m_model || m_scale <= 0.0) {
        return;
    }
    painter->setRenderHint(QPainter::Antialiasing);
    paintBackground(painter);
    paintSurroundings(painter);
    paintContent(painter);
    paintTools(painter);
    paintNodes(painter);
}

void SymbolCanvas::paintBackground(QPainter* painter) const
{
    static constexpr double MIN_GRID_PIXELS = 9.0;

    painter->fillRect(QRectF(0.0, 0.0, width(), height()), m_backgroundColor);

    const PointF topLeft = toCanvas(QPointF(0.0, 0.0));
    const PointF bottomRight = toCanvas(QPointF(width(), height()));
    auto paintGrid = [&](double step, double opacity) {
        if (step * m_scale < MIN_GRID_PIXELS) {
            return;
        }
        painter->setPen(QPen(faded(m_inkColor, opacity), 1.0));
        for (double x = std::ceil(topLeft.x() / step) * step; x <= bottomRight.x(); x += step) {
            const double pixel = std::round(fromCanvas(PointF(x, 0.0)).x()) + 0.5;
            painter->drawLine(QPointF(pixel, 0.0), QPointF(pixel, height()));
        }
        for (double y = std::ceil(topLeft.y() / step) * step; y <= bottomRight.y(); y += step) {
            const double pixel = std::round(fromCanvas(PointF(0.0, y)).y()) + 0.5;
            painter->drawLine(QPointF(0.0, pixel), QPointF(width(), pixel));
        }
    };
    paintGrid(SymbolCanvasController::GRID, 0.035);
    paintGrid(1.0, 0.06);
}

//! The staff, a note or a line the symbol belongs to
void SymbolCanvas::paintSurroundings(QPainter* painter) const
{
    static constexpr double STAFF_LINE = 0.11;
    static constexpr double STAFF_OPACITY = 0.28;

    const SymbolDefinition& definition = m_model->document()->definition();
    const Part part = m_model->document()->part();

    painter->setPen(QPen(faded(m_inkColor, STAFF_OPACITY), STAFF_LINE * m_scale));
    for (double line : staffLines()) {
        const double y = fromCanvas(PointF(0.0, line)).y();
        painter->drawLine(QPointF(0.0, y), QPointF(width(), y));
    }

    const SymbolPainter::DeviceScope scope(painter);
    painter->save();
    painter->translate(m_origin);
    painter->scale(m_scale / SPATIUM20, m_scale / SPATIUM20);
    {
        Painter p(painter, "symbolcanvas");
        const SymbolDrawing::Params params = SymbolDrawing::params(m_model->style(), SPATIUM20);
        const Color color = Color::fromQColor(faded(m_inkColor, 0.28));

        if (part == Part::Main && definition.kind == SymbolKind::Symbol && definition.anchor == SymbolDefinition::Anchor::Note) {
            const RectF head = params.font->bbox(SymId::noteheadBlack, 1.0);
            p.setPen(color);
            params.font->draw(SymId::noteheadBlack, &p, 1.0, PointF(-head.center().x(), 0.0));
        } else if (part == Part::StartCap || part == Part::EndCap) {
            SymbolDefinition body;
            body.kind = SymbolKind::Line;
            body.body = definition.body;
            const double length = (part == Part::StartCap ? 8.0 : -8.0) * SPATIUM20;
            SymbolPainter::drawLine(body, PointF(std::min(0.0, length), 0.0), PointF(std::max(0.0, length), 0.0), params, &p, color);
        } else if (part == Part::Middle) {
            // With room for what is drawn, which stays where it is on the canvas
            SymbolDefinition body;
            body.kind = SymbolKind::Line;
            body.body = definition.body;
            body.body.middle.clear();
            const RectF box = SymbolDrawing::shape(definition.body.middle, params).bbox();
            const double gap = definition.body.middleGap * SPATIUM20;
            const double length = 4.0 * SPATIUM20;
            if (definition.body.middlePlace == SymbolLineBody::MiddlePlace::InLine) {
                SymbolPainter::drawLine(body, PointF(box.left() - gap - length, 0.0), PointF(box.left() - gap, 0.0), params, &p, color);
                SymbolPainter::drawLine(body, PointF(box.right() + gap, 0.0), PointF(box.right() + gap + length, 0.0), params, &p, color);
            } else {
                const double y = definition.body.middlePlace == SymbolLineBody::MiddlePlace::Above ? box.bottom() + gap : box.top() - gap;
                SymbolPainter::drawLine(body, PointF(box.left() - length, y), PointF(box.right() + length, y), params, &p, color);
            }
        } else if (part >= Part::HeadWhole && !definition.isCluster) {
            const SymbolHead& head = definition.heads.at(static_cast<size_t>(part) - static_cast<size_t>(Part::HeadWhole));
            static constexpr double STEM = 3.5;
            p.setPen(Pen(color, STAFF_LINE * SPATIUM20));
            p.drawLine(LineF(head.stemUp.x() * SPATIUM20, head.stemUp.y() * SPATIUM20, head.stemUp.x() * SPATIUM20, -STEM * SPATIUM20));
            p.drawLine(LineF(head.stemDown.x() * SPATIUM20, head.stemDown.y() * SPATIUM20, head.stemDown.x() * SPATIUM20, STEM * SPATIUM20));
        }
    }
    painter->restore();

    // The point it is attached by
    static constexpr double CROSS = 7.0;
    const QPointF origin = fromCanvas(PointF());
    painter->setPen(QPen(faded(m_guideColor, 0.85), 1.5));
    painter->drawLine(origin - QPointF(CROSS, 0.0), origin + QPointF(CROSS, 0.0));
    painter->drawLine(origin - QPointF(0.0, CROSS), origin + QPointF(0.0, CROSS));
}

void SymbolCanvas::paintContent(QPainter* painter) const
{
    const SymbolEditorDocument* document = m_model->document();
    const SymbolDefinition& definition = document->definition();

    const SymbolPainter::DeviceScope scope(painter);
    painter->save();
    painter->translate(m_origin);
    painter->scale(m_scale / SPATIUM20, m_scale / SPATIUM20);
    {
        Painter p(painter, "symbolcanvas");
        const SymbolDrawing::Params params = SymbolDrawing::params(m_model->style(), SPATIUM20);
        const Color color = Color::fromQColor(m_inkColor);
        if (document->hasLayers()) {
            SymbolDrawing::draw(document->layers(), params, &p, color);
        } else if (definition.kind == SymbolKind::Line || document->part() == Part::BoxLine) {
            SymbolPainter::drawLine(definition, PointF(), PointF(SHAPE_LENGTH * SPATIUM20, 0.0), params, &p, color);
        } else if (definition.shape.type == SymbolShapeStyle::Type::Contour) {
            SymbolPainter::drawShape(definition, RectF(0.0, 0.0, SHAPE_LENGTH * SPATIUM20, 0.0), 0.0, params, &p, color);
        } else {
            // Around notes, at the distance it keeps from them
            const RectF notes(CANVAS_BOX.topLeft() * SPATIUM20, CANVAS_BOX.size() * SPATIUM20);
            const double padding = definition.shape.padding * SPATIUM20;
            const double verticalPadding = definition.shape.verticalPadding.value_or(definition.shape.padding) * SPATIUM20;
            const Color noteColor = Color::fromQColor(faded(m_inkColor, 0.4));
            SymbolHead head;
            SymbolLayer glyph;
            glyph.glyph = u"noteheadBlack";
            head.layers = { glyph };
            head.stemUp = PointF(1.18, -0.168);
            for (const PointF& pos : { PointF(0.0, 4.5), PointF(2.4, 3.5), PointF(4.8, 4.0) }) {
                SymbolPainter::drawHead(head, notes.topLeft() + pos * SPATIUM20, 3.5, params, &p, noteColor);
            }
            const RectF box = notes.adjusted(-padding, -verticalPadding, padding, verticalPadding);
            SymbolPainter::drawShape(definition, box, BOX_LINE_END * SPATIUM20 - box.right(), params, &p, color);
        }
    }
    painter->restore();
}

void SymbolCanvas::paintTools(QPainter* painter) const
{
    const SymbolCanvasController* canvas = m_model->canvas();
    painter->setBrush(Qt::NoBrush);

    const SymbolCanvasController::Guides& guides = canvas->guides();
    painter->setPen(QPen(m_guideColor, 1.0));
    if (guides.x) {
        const double x = fromCanvas(PointF(*guides.x, 0.0)).x();
        painter->drawLine(QPointF(x, 0.0), QPointF(x, height()));
    }
    if (guides.y) {
        const double y = fromCanvas(PointF(0.0, *guides.y)).y();
        painter->drawLine(QPointF(0.0, y), QPointF(width(), y));
    }

    const PainterPath drawing = canvas->drawing();
    if (!drawing.isEmpty()) {
        QTransform transform;
        transform.translate(m_origin.x(), m_origin.y());
        transform.scale(m_scale, m_scale);
        painter->setPen(QPen(m_accentColor, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter->drawPath(transform.map(PainterPath::toQPainterPath(drawing)));
    }

    if (const std::optional<RectF> marquee = canvas->marquee()) {
        painter->setPen(QPen(m_accentColor, 1.0));
        painter->setBrush(faded(m_accentColor, 0.10));
        painter->drawRect(QRectF(fromCanvas(marquee->topLeft()), fromCanvas(marquee->bottomRight())));
    }

    const std::vector<SymbolCanvasController::Handle> handles = canvas->handles();
    const RectF box = canvas->selectionBox();
    if (canvas->tool() == Tool::Select && !m_model->document()->selection().empty()) {
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(m_accentColor, 1.0));
        const QRectF frame(fromCanvas(box.topLeft()), fromCanvas(box.bottomRight()));
        painter->drawRect(frame);
        for (const SymbolCanvasController::Handle& handle : handles) {
            if (handle.type == HandleType::Rotate) {
                painter->drawLine(QPointF(frame.center().x(), frame.top()), fromCanvas(handle.pos));
            }
        }
    }

    for (const SymbolCanvasController::Handle& handle : handles) {
        const QPointF pos = fromCanvas(handle.pos);
        const bool isStem = handle.type == HandleType::StemUp || handle.type == HandleType::StemDown;
        const bool isRound = isStem || handle.type == HandleType::Rotate || handle.type == HandleType::Point;
        const QColor color = isStem ? m_guideColor : m_accentColor;
        painter->setPen(QPen(color, 1.5));
        painter->setBrush(handle.isSelected ? color : m_backgroundColor);
        const QRectF rect(pos.x() - HANDLE_SIZE * 0.5, pos.y() - HANDLE_SIZE * 0.5, HANDLE_SIZE, HANDLE_SIZE);
        if (isRound) {
            painter->drawEllipse(rect.adjusted(-1.0, -1.0, 1.0, 1.0));
        } else {
            painter->drawRect(rect);
        }
    }
}

void SymbolCanvas::paintNodes(QPainter* painter) const
{
    const SymbolCanvasController* canvas = m_model->canvas();
    const PathNodes nodes = canvas->nodes();
    const std::optional<PathNodes::Ref> selected = canvas->selectedNode();

    for (size_t c = 0; c < nodes.contours().size(); ++c) {
        const std::vector<PathNode>& contour = nodes.contours().at(c).nodes;
        for (size_t i = 0; i < contour.size(); ++i) {
            const PathNode& node = contour.at(i);
            const QPointF pos = fromCanvas(node.pos);
            for (const std::optional<PointF>& handle : { node.in, node.out }) {
                if (!handle) {
                    continue;
                }
                const QPointF end = fromCanvas(*handle);
                painter->setPen(QPen(faded(m_accentColor, 0.6), 1.0));
                painter->drawLine(pos, end);
                painter->setBrush(m_accentColor);
                painter->drawEllipse(end, 3.0, 3.0);
            }
            const bool isSelected = selected && *selected == PathNodes::Ref { c, i };
            painter->setPen(QPen(m_accentColor, 1.5));
            painter->setBrush(isSelected ? m_accentColor : m_backgroundColor);
            if (node.isSmooth()) {
                painter->drawEllipse(pos, HANDLE_SIZE * 0.5 + 0.5, HANDLE_SIZE * 0.5 + 0.5);
            } else {
                painter->drawRect(QRectF(pos.x() - HANDLE_SIZE * 0.5, pos.y() - HANDLE_SIZE * 0.5, HANDLE_SIZE, HANDLE_SIZE));
            }
        }
    }
    painter->setBrush(Qt::NoBrush);
}
