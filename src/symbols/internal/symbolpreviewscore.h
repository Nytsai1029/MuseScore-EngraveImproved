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

#include <memory>
#include <vector>

#include "engraving/rendering/iscorerenderer.h"
#include "modularity/ioc.h"

#include "../symbolstypes.h"

class QPainter;
class QRectF;

namespace mu::engraving {
class MasterScore;
class MStyle;
class Note;
class Symbol;
}

namespace mu::symbols {
//! Two measures of music with a symbol in them, to see what it will look like in the score. The score itself lays
//! symbols out; the other kinds are drawn where the score would put them
class SymbolPreviewScore : public muse::Injectable
{
    muse::Inject<mu::engraving::rendering::IScoreRenderer> scoreRenderer = { this };

public:
    explicit SymbolPreviewScore(const muse::modularity::ContextPtr& iocCtx);
    ~SymbolPreviewScore();

    bool isLoaded() const { return m_score != nullptr; }

    //! \p style: the fonts are taken from it
    void setDefinition(const SymbolDefinition& definition, const mu::engraving::MStyle& style);

    //! In black, as large as it can be in the rectangle
    void paint(QPainter* painter, const QRectF& rect, double maxPixelsPerSpatium) const;

    const mu::engraving::MasterScore* score() const { return m_score.get(); }
    const std::vector<mu::engraving::Symbol*>& symbols() const { return m_symbols; }

private:
    void load();
    void applyStyle(const mu::engraving::MStyle& style);
    std::vector<mu::engraving::Note*> notes() const;
    //! What is drawn over the music, with the room it takes on the page. Nothing for symbols
    muse::RectF overlayBox() const;
    void paintOverlay(muse::draw::Painter* painter) const;
    void paintHeads(QPainter* painter, const QRectF& rect, double maxPixelsPerSpatium) const;

    std::unique_ptr<mu::engraving::MasterScore> m_score;
    std::vector<mu::engraving::Symbol*> m_symbols;
    SymbolDefinition m_definition;
};
}
