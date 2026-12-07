/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore BVBA and others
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
#include "quickpaintedview.h"

#include <QMetaMethod>
#include <QMetaObject>

using namespace muse::uicomponents;

QuickPaintedView::QuickPaintedView(QQuickItem* parent)
    : QQuickPaintedItem(parent)
{
    //! NOTE It is necessary that when UI scaling is displayed without a blur
    setAntialiasing(false);
    setSmooth(false);
}

int QuickPaintedView::paintRevision() const
{
    return m_paintRevision;
}

bool QuickPaintedView::mipmapEnabled() const
{
    return mipmap();
}

void QuickPaintedView::setMipmapEnabled(bool enabled)
{
    if (mipmap() == enabled) {
        return;
    }

    setMipmap(enabled);
    emit mipmapEnabledChanged();
    update();
}

void QuickPaintedView::notifyPaintRevision()
{
    // updatePaintNode runs on the scene graph render thread under Qt's threaded loop;
    // coalesce queued notifications back to the GUI thread only when observed.
    if (m_hasPaintRevisionObservers.load(std::memory_order_relaxed)
        && !m_paintRevisionPending.exchange(true, std::memory_order_acq_rel)) {
        QMetaObject::invokeMethod(this, [this]() {
            m_paintRevisionPending.store(false, std::memory_order_release);
            ++m_paintRevision;
            emit paintRevisionChanged();
        }, Qt::QueuedConnection);
    }
}

QSGNode* QuickPaintedView::updatePaintNode(QSGNode* old, UpdatePaintNodeData* data)
{
    //! NOTE It is necessary that when UI scaling is displayed without a blur
    setTextureSize(QSize(width(), height()));
    QSGNode* n = QQuickPaintedItem::updatePaintNode(old, data);

    notifyPaintRevision();

    return n;
}

void QuickPaintedView::connectNotify(const QMetaMethod& signal)
{
    QQuickPaintedItem::connectNotify(signal);

    if (signal == QMetaMethod::fromSignal(&QuickPaintedView::paintRevisionChanged)) {
        m_hasPaintRevisionObservers.store(true, std::memory_order_relaxed);
    }
}

void QuickPaintedView::disconnectNotify(const QMetaMethod& signal)
{
    QQuickPaintedItem::disconnectNotify(signal);

    if (!isSignalConnected(QMetaMethod::fromSignal(&QuickPaintedView::paintRevisionChanged))) {
        m_hasPaintRevisionObservers.store(false, std::memory_order_relaxed);
    }
}
