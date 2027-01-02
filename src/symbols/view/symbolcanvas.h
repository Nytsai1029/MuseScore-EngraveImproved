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

#include <QColor>

#include "async/asyncable.h"
#include "uicomponents/view/quickpaintedview.h"

#include "symboleditormodel.h"

namespace mu::symbols {
//! Where a symbol is drawn: with the staff, the point it is attached by and a grid behind it
class SymbolCanvas : public muse::uicomponents::QuickPaintedView, public muse::async::Asyncable
{
    Q_OBJECT

    Q_PROPERTY(mu::symbols::SymbolEditorModel * model READ model WRITE setModel NOTIFY modelChanged)
    Q_PROPERTY(QColor backgroundColor MEMBER m_backgroundColor NOTIFY colorsChanged)
    Q_PROPERTY(QColor inkColor MEMBER m_inkColor NOTIFY colorsChanged)
    Q_PROPERTY(QColor accentColor MEMBER m_accentColor NOTIFY colorsChanged)
    Q_PROPERTY(QColor guideColor MEMBER m_guideColor NOTIFY colorsChanged)
    //! What lies over the lower edge, in pixels: the drawing is placed above it
    Q_PROPERTY(double bottomInset MEMBER m_bottomInset NOTIFY bottomInsetChanged)
    Q_PROPERTY(int zoomPercent READ zoomPercent NOTIFY zoomChanged)

public:
    explicit SymbolCanvas(QQuickItem* parent = nullptr);

    SymbolEditorModel* model() const;
    void setModel(SymbolEditorModel* model);
    int zoomPercent() const;

    Q_INVOKABLE void zoomIn();
    Q_INVOKABLE void zoomOut();
    Q_INVOKABLE void fit();

    void paint(QPainter* painter) override;

signals:
    void modelChanged();
    void colorsChanged();
    void zoomChanged();
    void bottomInsetChanged();

private:
    using Part = SymbolEditorDocument::Part;

    bool event(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void hoverMoveEvent(QHoverEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void geometryChange(const QRectF& newGeometry, const QRectF& oldGeometry) override;

    //! What the key does, or nothing
    std::function<void()> actionOf(const QKeyEvent* event) const;

    muse::PointF toCanvas(const QPointF& pos) const;
    QPointF fromCanvas(const muse::PointF& pos) const;
    SymbolCanvasController::Pointer pointerOf(const QPointF& pos, Qt::KeyboardModifiers modifiers) const;
    void zoom(double factor, const QPointF& center);
    void setScale(double scale);

    std::vector<double> staffLines() const;
    //! What should be seen at the beginning
    muse::RectF stage() const;
    //! The line stays where it is while its parts are edited, each of which has its own origin
    void followLine();

    void paintBackground(QPainter* painter) const;
    void paintSurroundings(QPainter* painter) const;
    void paintContent(QPainter* painter) const;
    void paintParts(QPainter* painter) const;
    void paintTools(QPainter* painter) const;
    void paintNodes(QPainter* painter) const;

    SymbolEditorModel* m_model = nullptr;
    QColor m_backgroundColor = Qt::white;
    QColor m_inkColor = Qt::black;
    QColor m_accentColor = Qt::blue;
    QColor m_guideColor = Qt::red;

    double m_bottomInset = 0.0;
    double m_scale = 0.0; // pixels for a spatium; 0: not known yet
    QPointF m_origin;
    bool m_isFitted = true; // until the user moves the view
    Part m_shownPart = Part::Main;
    bool m_isLineShown = false;
    muse::PointF m_lineStart;
    bool m_isPanning = false;
    QPointF m_lastPos;
};
}
