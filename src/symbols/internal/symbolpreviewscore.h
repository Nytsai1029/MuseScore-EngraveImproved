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

#include <map>
#include <memory>
#include <vector>

#include "engraving/rendering/iscorerenderer.h"
#include "modularity/ioc.h"

#include "../symbolstypes.h"

class QPainter;
class QRectF;

namespace mu::engraving {
class EngravingItem;
class MasterScore;
class MStyle;
}

namespace mu::symbols {
//! A little music with a definition in it, laid out and drawn as in any score
class SymbolPreviewScore : public muse::Injectable
{
    muse::Inject<mu::engraving::rendering::IScoreRenderer> scoreRenderer = { this };

public:
    explicit SymbolPreviewScore(const muse::modularity::ContextPtr& iocCtx);
    ~SymbolPreviewScore();

    //! \p style: the fonts are taken from it. \p lines: those that the definition refers to, and the plain ones
    void setDefinition(const SymbolDefinition& definition, const mu::engraving::MStyle& style, const SymbolDefinitions& lines = {});

    //! In black, as large as it can be in the rectangle
    void paint(QPainter* painter, const QRectF& rect, double maxPixelsPerSpatium) const;

    //! What shows the definition: symbols, lines, boxes, or notes
    const std::vector<mu::engraving::EngravingItem*>& items() const { return m_items; }

private:
    //! Each kind of definition has the music that suits it. Loaded when it is needed
    mu::engraving::MasterScore* scoreFor(const SymbolDefinition& definition, const mu::engraving::MStyle& style);
    std::unique_ptr<mu::engraving::MasterScore> load(const muse::String& name) const;
    void applyStyle(mu::engraving::MasterScore* score, const mu::engraving::MStyle& style) const;
    void insert(const SymbolDefinitionPtr& definition, const SymbolDefinitions& lines);

    std::map<muse::String, std::unique_ptr<mu::engraving::MasterScore> > m_scores;
    mu::engraving::MasterScore* m_score = nullptr; // the one that is shown
    std::vector<mu::engraving::EngravingItem*> m_items;
};
}
