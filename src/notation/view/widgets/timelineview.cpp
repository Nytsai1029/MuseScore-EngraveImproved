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

#include "timelineview.h"

#include "timeline.h"

#include <cmath>
#include <functional>

#include <QApplication>
#include <QChildEvent>
#include <QEvent>
#include <QQuickWindow>
#include <QSplitter>
#include <QTimer>

#include "log.h"

namespace mu::notation {
class TimelineAdapter : public QSplitter, public muse::uicomponents::IDisplayableWidget
{
public:
    TimelineAdapter()
        : QSplitter(nullptr)
    {
        setFocusPolicy(Qt::NoFocus);
        setHandleWidth(0);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setObjectName("TimelineAdapter");

        m_msTimeline = new Timeline(this);
    }

    void updateView()
    {
        m_msTimeline->updateGridFromCmdState();
    }

    void setNotation(INotationPtr notation)
    {
        m_msTimeline->setNotation(notation);
    }

    void setOnEventCallback(std::function<void()> cb)
    {
        m_onEvent = std::move(cb);
    }

private:
    QWidget* qWidget() override
    {
        return this;
    }

    bool handleEvent(QEvent* e) override
    {
        bool handled = false;
        if (QMouseEvent* me = dynamic_cast<QMouseEvent*>(e)) {
            handled = handleMouseEvent(me);
        } else {
            handled = m_msTimeline->handleEvent(e);
        }

        if (m_onEvent) {
            m_onEvent();
        }

        return handled;
    }

    bool handleMouseEvent(QMouseEvent* event)
    {
        QPoint pos = event ? event->pos() : QPoint();

        if (event->type() == QEvent::MouseButtonPress) {
            m_mouseDownWidget = childAt(pos);
        } else if (event->type() == QEvent::MouseButtonRelease) {
            m_mouseDownWidget = nullptr;
        }

        bool result = false;

        if (QWidget* receiver = m_mouseDownWidget ? m_mouseDownWidget : childAt(pos)) {
            QMouseEvent mappedEvent(event->type(), receiver->mapFrom(this, event->position()),
                                    event->scenePosition(), event->globalPosition(),
                                    event->button(), event->buttons(), event->modifiers(),
                                    event->source(), event->pointingDevice());
            result = qApp->notify(receiver, &mappedEvent);
            event->setAccepted(mappedEvent.isAccepted());
        }

        return result;
    }

    Timeline* m_msTimeline = nullptr;
    QWidget* m_mouseDownWidget = nullptr;
    std::function<void()> m_onEvent;
};
}

using namespace mu::notation;

TimelineView::TimelineView(QQuickItem* parent)
    : WidgetView(parent), muse::Injectable(muse::iocCtxForQmlObject(this))
{
    m_drawTimer.setSingleShot(true);
    m_drawTimer.setInterval(16); // coalesce bursts up to ~60 fps; zero idle timer

    connect(&m_drawTimer, &QTimer::timeout, this, &TimelineView::doDraw);
    connect(this, &QQuickItem::visibleChanged, this, [this]() {
        if (isVisible() && m_dirty) {
            scheduleDraw();
        }
    });
    connect(this, &QQuickItem::windowChanged, this, [this](QQuickWindow*) {
        scheduleDraw();
    });
}

void TimelineView::scheduleDraw()
{
    m_dirty = true;
    if (!isVisible()) {
        return;
    }

    if (!m_drawTimer.isActive()) {
        m_drawTimer.start();
    }
}

void TimelineView::geometryChange(const QRectF& newGeometry, const QRectF& oldGeometry)
{
    WidgetView::geometryChange(newGeometry, oldGeometry);
    if (newGeometry.size() != oldGeometry.size()) {
        scheduleDraw();
    }
}

void TimelineView::installWidgetEventFilters(QWidget* rootWidget)
{
    if (!rootWidget) {
        return;
    }

    rootWidget->installEventFilter(this);
    const QList<QWidget*> children = rootWidget->findChildren<QWidget*>();
    for (QWidget* child : children) {
        child->installEventFilter(this);
    }
}

bool TimelineView::eventFilter(QObject* watched, QEvent* event)
{
    switch (event->type()) {
    case QEvent::UpdateRequest:
    case QEvent::Paint:
    case QEvent::Resize:
    case QEvent::Show:
    case QEvent::PaletteChange:
    case QEvent::StyleChange:
        scheduleDraw();
        break;
    case QEvent::ChildAdded:
        if (auto* ce = static_cast<QChildEvent*>(event); ce->child() && ce->child()->isWidgetType()) {
            installWidgetEventFilters(static_cast<QWidget*>(ce->child()));
            scheduleDraw();
        }
        break;
    default:
        break;
    }

    return WidgetView::eventFilter(watched, event);
}

void TimelineView::doDraw()
{
    if (!isVisible()) {
        return;
    }

    m_dirty = false;
    m_dpr = window() ? window()->effectiveDevicePixelRatio() : 1.0;

    const int physW = std::max(0, static_cast<int>(std::lround(width() * m_dpr)));
    const int physH = std::max(0, static_cast<int>(std::lround(height() * m_dpr)));
    if (physW <= 0 || physH <= 0) {
        return;
    }

    if (m_image.width() != physW || m_image.height() != physH || !qFuzzyCompare(m_image.devicePixelRatio(), m_dpr)) {
        m_image = QImage(physW, physH, QImage::Format_ARGB32_Premultiplied);
        m_image.setDevicePixelRatio(m_dpr);
    }
    m_image.fill(Qt::transparent);

    if (qWidget()) {
        qWidget()->render(&m_image, QPoint(), QRegion(), QWidget::DrawWindowBackground | QWidget::DrawChildren);
    }

    update();
}

void TimelineView::paint(QPainter* painter)
{
    if (!m_image.isNull()) {
        painter->drawImage(0, 0, m_image);
    }
}

void TimelineView::componentComplete()
{
    WidgetView::componentComplete();

    auto timeline = std::make_shared<TimelineAdapter>();
    timeline->setOnEventCallback([this]() {
        scheduleDraw();
    });

    auto updateView = [this, timeline]() {
        if (timeline) {
            timeline->updateView();
        }
        scheduleDraw();
    };

    auto initTimeline = [this, updateView, timeline] {
        INotationPtr notation = globalContext()->currentNotation();
        timeline->setNotation(notation);

        updateView();

        if (!notation) {
            return;
        }

        notation->undoStack()->stackChanged().onNotify(this, [=] {
            updateView();
        });

        notation->interaction()->selectionChanged().onNotify(this, [=] {
            updateView();
        });

        notation->notationChanged().onNotify(this, [=] {
            updateView();
        });
    };

    globalContext()->currentNotationChanged().onNotify(this, [initTimeline]() {
        initTimeline();
    });

    setWidget(timeline);
    installWidgetEventFilters(qWidget());

    initTimeline();
}
