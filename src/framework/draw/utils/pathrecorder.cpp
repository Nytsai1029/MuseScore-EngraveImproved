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
#include "pathrecorder.h"

#include <algorithm>
#include <cmath>

#include <QPaintDevice>
#include <QPaintEngine>
#include <QPainter>
#include <QPainterPathStroker>
#include <QSvgRenderer>

#include "../painter.h"

using namespace muse;
using namespace muse::draw;

namespace {
PainterPath fromQPainterPath(const QPainterPath& path)
{
    PainterPath result;
    for (int i = 0; i < path.elementCount(); ++i) {
        const QPainterPath::Element element = path.elementAt(i);
        switch (element.type) {
        case QPainterPath::MoveToElement:
            result.moveTo(element.x, element.y);
            break;
        case QPainterPath::LineToElement:
            result.lineTo(element.x, element.y);
            break;
        case QPainterPath::CurveToElement:
            if (i + 2 < path.elementCount()) {
                const QPainterPath::Element control = path.elementAt(i + 1);
                const QPainterPath::Element end = path.elementAt(i + 2);
                result.cubicTo(element.x, element.y, control.x, control.y, end.x, end.y);
                i += 2;
            }
            break;
        case QPainterPath::CurveToDataElement:
            break;
        }
    }
    result.setFillRule(path.fillRule() == Qt::WindingFill ? PainterPath::FillRule::WindingFill : PainterPath::FillRule::OddEvenFill);
    return result;
}

class RecordingEngine : public QPaintEngine
{
public:
    RecordingEngine(PathRecorder::Items& items)
        : QPaintEngine(PrimitiveTransform | PainterPaths | PatternTransform | AlphaBlend | Antialiasing | ConstantOpacity),
        m_items(items) {}

    bool begin(QPaintDevice*) override { return true; }
    bool end() override { return true; }
    Type type() const override { return User; }
    void drawPixmap(const QRectF&, const QPixmap&, const QRectF&) override {}
    void updateState(const QPaintEngineState&) override {}

    void drawPath(const QPainterPath& path) override
    {
        const QPen pen = painter()->pen();
        const QBrush brush = painter()->brush();
        const QTransform transform = painter()->combinedTransform();
        const bool isStroked = pen.style() != Qt::NoPen;
        const bool isFilled = brush.style() != Qt::NoBrush;

        // One item if it is stroked and filled in one color, as items have only one
        const bool isOneItem = isStroked && isFilled && pen.color() == brush.color() && pen.style() == Qt::SolidLine;
        if (isFilled && !isOneItem) {
            add(transform.map(path), brush.color(), 0.0, true);
        }
        if (!isStroked) {
            return;
        }
        const double width = pen.widthF() > 0.0 ? pen.widthF() : 1.0;
        const double scale = std::sqrt(std::abs(transform.determinant()));
        if (pen.style() == Qt::SolidLine) {
            add(transform.map(path), pen.color(), width * scale, isOneItem);
        } else {
            QPainterPathStroker stroker(pen);
            stroker.setWidth(width);
            QPainterPath outline = stroker.createStroke(path);
            outline.setFillRule(Qt::WindingFill);
            add(transform.map(outline), pen.color(), 0.0, true);
        }
    }

    void drawPolygon(const QPointF* points, int count, PolygonDrawMode mode) override
    {
        QPainterPath path;
        if (count > 0) {
            path.moveTo(points[0]);
        }
        for (int i = 1; i < count; ++i) {
            path.lineTo(points[i]);
        }
        if (mode == PolylineMode) {
            const QBrush brush = painter()->brush();
            painter()->setBrush(Qt::NoBrush);
            drawPath(path);
            painter()->setBrush(brush);
            return;
        }
        path.closeSubpath();
        path.setFillRule(mode == WindingMode ? Qt::WindingFill : Qt::OddEvenFill);
        drawPath(path);
    }

private:
    void add(const QPainterPath& path, QColor color, double strokeWidth, bool filled)
    {
        if (path.isEmpty()) {
            return;
        }
        color.setAlphaF(color.alphaF() * painter()->opacity());
        if (color.alpha() == 0) {
            return;
        }
        m_items.push_back({ fromQPainterPath(path), Color::fromQColor(color), strokeWidth, filled });
    }

    PathRecorder::Items& m_items;
};

class RecordingDevice : public QPaintDevice
{
public:
    RecordingDevice(PathRecorder::Items& items, double dpi)
        : m_engine(items), m_dpi(dpi) {}

    QPaintEngine* paintEngine() const override { return &m_engine; }

protected:
    int metric(PaintDeviceMetric metric) const override
    {
        static constexpr int SIZE = 100000;
        switch (metric) {
        case PdmWidth:
        case PdmHeight:
            return SIZE;
        case PdmWidthMM:
        case PdmHeightMM:
            return int(SIZE / m_dpi * 25.4);
        case PdmDpiX:
        case PdmDpiY:
        case PdmPhysicalDpiX:
        case PdmPhysicalDpiY:
            return int(std::lround(m_dpi));
        case PdmDepth:
            return 32;
        case PdmNumColors:
            return INT_MAX;
        case PdmDevicePixelRatio:
            return 1;
        case PdmDevicePixelRatioScaled:
            return int(QPaintDevice::devicePixelRatioFScale());
        default:
            return 0;
        }
    }

private:
    mutable RecordingEngine m_engine;
    double m_dpi = 0.0;
};
}

PathRecorder::Items PathRecorder::record(const std::function<void(Painter*)>& draw, double dpi)
{
    Items items;
    RecordingDevice device(items, dpi);
    Painter painter(&device, "pathrecorder", Painter::TextDrawingMode::Paths);
    painter.setAntialiasing(true);
    draw(&painter);
    painter.endDraw();
    return items;
}

PathRecorder::Items PathRecorder::fromSvg(const ByteArray& svg, SizeF* size)
{
    QSvgRenderer renderer;
    if (!renderer.load(svg.toQByteArray())) {
        return {};
    }

    static constexpr double SVG_DPI = 96.0;
    Items items;
    RecordingDevice device(items, SVG_DPI);
    QPainter painter(&device);
    const QRectF box = renderer.viewBoxF();
    renderer.render(&painter, box);
    painter.end();
    if (size) {
        *size = SizeF(box.width(), box.height());
    }
    return items;
}

ByteArray PathRecorder::toSvg(const Items& items, const RectF& viewBox)
{
    auto number = [](double value) {
        return QByteArray::number(value, 'f', 3); // whatever the locale
    };

    QByteArray svg = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<svg xmlns=\"http://www.w3.org/2000/svg\" version=\"1.1\" width=\""
                     + number(viewBox.width()) + "\" height=\"" + number(viewBox.height()) + "\" viewBox=\"" + number(viewBox.x()) + ' '
                     + number(viewBox.y()) + ' ' + number(viewBox.width()) + ' ' + number(viewBox.height()) + "\">\n";
    for (const Item& item : items) {
        const QColor color = item.color.toQColor();
        const QByteArray name = color.name(QColor::HexRgb).toLatin1();
        const QByteArray opacity = number(color.alphaF());

        svg += "<path d=\"";
        for (size_t i = 0; i < item.path.elementCount(); ++i) {
            const PainterPath::Element element = item.path.elementAt(i);
            svg += element.isMoveTo() ? "M" : element.isLineTo() ? "L" : element.isCurveTo() ? "C" : " ";
            svg += number(element.x) + ' ' + number(element.y);
        }
        svg += "\" fill=\"" + (item.filled ? name : QByteArray("none")) + '"';
        if (item.filled) {
            svg += QByteArray(" fill-rule=\"")
                   + (item.path.fillRule() == PainterPath::FillRule::WindingFill ? "nonzero" : "evenodd") + '"';
        }
        if (item.strokeWidth > 0.0) {
            svg += " stroke=\"" + name + "\" stroke-width=\"" + number(item.strokeWidth)
                   + "\" stroke-linecap=\"round\" stroke-linejoin=\"round\"";
        }
        if (color.alpha() != 255) {
            svg += " opacity=\"" + opacity + '"';
        }
        svg += "/>\n";
    }
    svg += "</svg>\n";
    return ByteArray::fromQByteArray(svg);
}

RectF PathRecorder::boundingRect(const Items& items)
{
    RectF box;
    for (const Item& item : items) {
        const double halfStroke = item.strokeWidth * 0.5;
        box.unite(item.path.boundingRect().adjusted(-halfStroke, -halfStroke, halfStroke, halfStroke));
    }
    return box;
}
