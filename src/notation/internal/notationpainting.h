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
#ifndef MU_NOTATION_NOTATIONPAINTING_H
#define MU_NOTATION_NOTATIONPAINTING_H

#include "../inotationpainting.h"

#include "async/asyncable.h"
#include "modularity/ioc.h"
#include "global/iinteractive.h"
#include "../inotationconfiguration.h"
#include "engraving/iengravingconfiguration.h"
#include "engraving/rendering/iscorerenderer.h"
#include "ui/iuiconfiguration.h"
#include "ledgerguides.h"

namespace mu::engraving {
class Score;
class Page;
}

namespace mu::notation {
class Notation;
class NotationPainting : public INotationPainting, public muse::async::Asyncable
{
    INJECT(INotationConfiguration, configuration)
    INJECT(engraving::IEngravingConfiguration, engravingConfiguration)
    INJECT(engraving::rendering::IScoreRenderer, scoreRenderer)
    INJECT(muse::ui::IUiConfiguration, uiConfiguration)
    INJECT(muse::IInteractive, interactive)

public:
    NotationPainting(Notation* notation);

    void setViewMode(const ViewMode& viewMode) override;
    ViewMode viewMode() const override;
    muse::async::Notification viewModeChanged() const override;

    int pageCount() const override;
    muse::SizeF pageSizeInch() const override;
    muse::SizeF pageSizeInch(const Options& opt) const override;

    void paintView(muse::draw::Painter* painter, const muse::RectF& frameRect, bool isPrinting) override;
    void paintScoreOnly(muse::draw::Painter* painter, const muse::RectF& frameRect, bool isPrinting) override;
    void paintInteraction(muse::draw::Painter* painter) override;
    void paintPdf(muse::draw::Painter* painter, const Options& opt) override;
    void paintPrint(muse::draw::Painter* painter, const Options& opt) override;
    void paintPng(muse::draw::Painter* painter, const Options& opt) override;

private:
    mu::engraving::Score* score() const;

    bool isPaintPageBorder() const;
    void doPaint(muse::draw::Painter* painter, const Options& opt, bool includeInteraction = true);
    void paintPageBorder(muse::draw::Painter* painter, const mu::engraving::Page* page) const;
    void paintPageSheet(muse::draw::Painter* painter, const engraving::Page* page, const muse::RectF& pageRect,
                        bool printPageBackground) const;
    void paintLedgerGuides(muse::draw::Painter* painter, const engraving::Page* page,
                           const muse::RectF& visibleRect) const;

    Notation* m_notation = nullptr;

    muse::async::Notification m_viewModeChanged;
    mutable LedgerGuidesCache m_ledgerGuidesCache;
    mutable uint64_t m_ledgerGuidesVisualRevision = 0;
};
}

#endif // MU_NOTATION_NOTATIONPAINTING_H
