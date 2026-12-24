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
#include "symbolview.h"

#include "../internal/symbolpainter.h"
#include "scorestyle.h"

using namespace mu::symbols;

SymbolView::SymbolView(QQuickItem* parent)
    : QQuickPaintedItem(parent), Injectable(muse::iocCtxForQmlObject(this))
{
}

QVariant SymbolView::definition() const
{
    return QVariant::fromValue(m_definition);
}

void SymbolView::setDefinition(const QVariant& definition)
{
    const SymbolDefinitionPtr value = definition.value<SymbolDefinitionPtr>();
    if (m_definition == value) {
        return;
    }
    m_definition = value;
    emit definitionChanged();
    update();
}

QColor SymbolView::color() const
{
    return m_color;
}

void SymbolView::setColor(const QColor& color)
{
    if (m_color == color) {
        return;
    }
    m_color = color;
    emit colorChanged();
    update();
}

double SymbolView::maxStaffSpace() const
{
    return m_maxStaffSpace;
}

void SymbolView::setMaxStaffSpace(double size)
{
    if (qFuzzyCompare(m_maxStaffSpace, size)) {
        return;
    }
    m_maxStaffSpace = size;
    emit maxStaffSpaceChanged();
    update();
}

void SymbolView::paint(QPainter* painter)
{
    if (m_definition) {
        SymbolPainter::drawIn(*m_definition, currentScoreStyle(globalContext().get()), painter, QRectF(0.0, 0.0, width(), height()),
                              m_color, m_maxStaffSpace);
    }
}
