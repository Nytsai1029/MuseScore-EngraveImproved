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
#ifndef MUSE_UICOMPONENTS_QUICKPAINTEDVIEW_H
#define MUSE_UICOMPONENTS_QUICKPAINTEDVIEW_H

#include <atomic>

#include <QQuickPaintedItem>

namespace muse::uicomponents {
class QuickPaintedView : public QQuickPaintedItem
{
    Q_OBJECT

    Q_PROPERTY(int paintRevision READ paintRevision NOTIFY paintRevisionChanged)
    Q_PROPERTY(bool mipmapEnabled READ mipmapEnabled WRITE setMipmapEnabled NOTIFY mipmapEnabledChanged)

public:
    QuickPaintedView(QQuickItem* parent = nullptr);

    int paintRevision() const;

    bool mipmapEnabled() const;
    void setMipmapEnabled(bool enabled);

signals:
    void paintRevisionChanged();
    void mipmapEnabledChanged();

protected:
    QSGNode* updatePaintNode(QSGNode* old, UpdatePaintNodeData* d) override;
    void connectNotify(const QMetaMethod& signal) override;
    void disconnectNotify(const QMetaMethod& signal) override;
    void notifyPaintRevision();

private:
    int m_paintRevision = 0;
    std::atomic<bool> m_hasPaintRevisionObservers { false };
    std::atomic<bool> m_paintRevisionPending { false };
};
}

#endif // MUSE_UICOMPONENTS_QUICKPAINTEDVIEW_H
