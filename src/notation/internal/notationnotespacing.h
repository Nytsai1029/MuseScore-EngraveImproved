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

#include <set>
#include <vector>

#include "modularity/ioc.h"
#include "iinteractive.h"
#include "ui/iuiconfiguration.h"

#include "engraving/dom/columndrag.h"

#include "../inotationconfiguration.h"
#include "../inotationnotespacing.h"
#include "igetscore.h"

namespace mu::engraving {
class Segment;
class System;
}

namespace mu::notation {
class NotationInteraction;

class NotationNoteSpacing : public INotationNoteSpacing, public muse::Injectable
{
    muse::Inject<INotationConfiguration> configuration = { this };
    muse::Inject<muse::IInteractive> interactive = { this };
    muse::Inject<muse::ui::IUiConfiguration> uiConfiguration = { this };

public:
    NotationNoteSpacing(const IGetScore* getScore, NotationInteraction* interaction, const muse::modularity::ContextPtr& iocCtx);

    bool isActive() const override;

    bool selectColumnAt(const muse::PointF& pos, double tolerance, ColumnSelectType type) override;
    void selectNextColumn(MoveDirection direction) override;

    void drag(double distance, const DragOptions& options) override;
    void endDrag() override;
    bool isDragStarted() const override;

    void nudge(MoveDirection direction, double stepSp, bool columnOnly) override;

    void spaceEvenly() override;
    bool canSpaceEvenly() const override;

    void resetSpacing() override;
    bool canResetSpacing() const override;

    void paint(muse::draw::Painter* painter, double scaling, const muse::RectF& viewRect) const override;

    //! How far apart two columns next to each other look: from stem to stem under a beam with stems both ways, where
    //! the eye follows the stems, else from notehead to notehead
    static double gap(const engraving::Segment* left, const engraving::Segment* right);

    //! Moves the columns between the first and the last one of the list, in proportion to the width their length asks for
    static void spaceEvenly(const std::vector<engraving::Segment*>& columns);

private:
    using Segment = engraving::Segment;

    struct Handles {
        double y = 0.0;      // of the row of handles
        double bottom = 0.0; // of the lines below them
    };

    mu::engraving::Score* score() const;

    std::vector<Segment*> selectedColumns() const;
    //! The columns to spread, by measure
    std::vector<std::vector<Segment*> > columnsToSpread() const;
    void selectColumns(const std::vector<Segment*>& columns);
    Segment* columnAt(const muse::PointF& pos, double tolerance) const;

    Handles handlesOf(const engraving::System* system) const;
    double columnX(const Segment* column) const;

    void change(const muse::TranslatableString& actionName, const std::function<bool()>& makeChanges);

    const IGetScore* m_getScore = nullptr;
    NotationInteraction* m_interaction = nullptr;

    Segment* m_pressedColumn = nullptr;
    std::optional<engraving::ColumnDrag> m_drag;
    std::vector<std::pair<const Segment*, const Segment*> > m_evenGaps; // which are equal now, by snapping
};
}
