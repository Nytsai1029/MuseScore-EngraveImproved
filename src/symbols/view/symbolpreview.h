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

#include <QVariant>

#include "async/asyncable.h"
#include "context/iglobalcontext.h"
#include "modularity/ioc.h"
#include "uicomponents/view/quickpaintedview.h"

#include "../internal/symbolpreviewscore.h"
#include "../isymbollibraryservice.h"

namespace mu::symbols {
//! The definition in two measures of music
class SymbolPreview : public muse::uicomponents::QuickPaintedView, public muse::Injectable, public muse::async::Asyncable
{
    Q_OBJECT

    Q_PROPERTY(QVariant definition READ definition WRITE setDefinition NOTIFY definitionChanged)

    muse::Inject<context::IGlobalContext> globalContext = { this };
    muse::Inject<ISymbolLibraryService> library = { this };

public:
    explicit SymbolPreview(QQuickItem* parent = nullptr);

    QVariant definition() const;
    void setDefinition(const QVariant& definition);

    void paint(QPainter* painter) override;

signals:
    void definitionChanged();

private:
    void show();

    SymbolDefinitionPtr m_definition;
    std::unique_ptr<SymbolPreviewScore> m_score; // made when it is needed: it takes a moment to load
};
}
