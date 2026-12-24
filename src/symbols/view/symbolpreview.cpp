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
#include "symbolpreview.h"

#include "scorestyle.h"

using namespace mu::symbols;

static constexpr double MAX_STAFF_SPACE = 9.0; // pixels

SymbolPreview::SymbolPreview(QQuickItem* parent)
    : QuickPaintedView(parent), Injectable(muse::iocCtxForQmlObject(this))
{
}

QVariant SymbolPreview::definition() const
{
    return QVariant::fromValue(m_definition);
}

void SymbolPreview::setDefinition(const QVariant& definition)
{
    const SymbolDefinitionPtr value = definition.value<SymbolDefinitionPtr>();
    if (m_definition == value) {
        return;
    }
    m_definition = value;
    if (!m_score) {
        m_score = std::make_unique<SymbolPreviewScore>(iocContext());
        library()->changed().onNotify(this, [this]() { show(); }); // a line of it can be another one now
    }
    show();
    emit definitionChanged();
}

void SymbolPreview::show()
{
    if (m_definition) {
        SymbolDefinitions lines = library()->linesOf({ m_definition });
        const SymbolDefinitions plain = library()->plainLines();
        lines.insert(lines.end(), plain.cbegin(), plain.cend());
        m_score->setDefinition(*m_definition, currentScoreStyle(globalContext().get()), lines);
    }
    update();
}

void SymbolPreview::paint(QPainter* painter)
{
    if (m_score) {
        m_score->paint(painter, QRectF(0.0, 0.0, width(), height()), MAX_STAFF_SPACE);
    }
}
