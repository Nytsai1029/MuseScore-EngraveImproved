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
#include <QQuickPaintedItem>
#include <QVariant>

#include "async/asyncable.h"
#include "context/iglobalcontext.h"
#include "modularity/ioc.h"

#include "../symbolstypes.h"

namespace mu::symbols {
//! A picture of a definition, for lists and buttons
class SymbolView : public QQuickPaintedItem, public muse::Injectable, public muse::async::Asyncable
{
    Q_OBJECT

    Q_PROPERTY(QVariant definition READ definition WRITE setDefinition NOTIFY definitionChanged)
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY colorChanged)
    //! In pixels: small symbols are not drawn larger than this
    Q_PROPERTY(double maxStaffSpace READ maxStaffSpace WRITE setMaxStaffSpace NOTIFY maxStaffSpaceChanged)

    muse::Inject<context::IGlobalContext> globalContext = { this };

public:
    explicit SymbolView(QQuickItem* parent = nullptr);

    QVariant definition() const;
    void setDefinition(const QVariant& definition);

    QColor color() const;
    void setColor(const QColor& color);

    double maxStaffSpace() const;
    void setMaxStaffSpace(double size);

    void paint(QPainter* painter) override;

signals:
    void definitionChanged();
    void colorChanged();
    void maxStaffSpaceChanged();

private:
    SymbolDefinitionPtr m_definition;
    QColor m_color = Qt::black;
    double m_maxStaffSpace = 8.0;
};
}
