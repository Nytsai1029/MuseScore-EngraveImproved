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

#include "draw/types/geometry.h"

#include "notationtypes.h"

namespace muse::draw {
class Painter;
}

namespace mu::notation {
//! NOTE The note spacing tool of the Engrave mode. Notes and rests which are struck together make a column. A column is
//! selected by selecting its notes, so the properties, the undo history and the other tools know what is selected
class INotationNoteSpacing
{
public:
    virtual ~INotationNoteSpacing() = default;

    //! The Engrave mode is open, and the tool is chosen there
    virtual bool isActive() const = 0;

    enum class ColumnSelectType {
        Replace,
        Add,    // or take it out, if it is selected
        Range
    };

    //! Returns whether there is a column at the position (or its handle). The tolerance is in the units of the score
    virtual bool selectColumnAt(const muse::PointF& pos, double tolerance, ColumnSelectType type) = 0;
    virtual void selectNextColumn(MoveDirection direction) = 0;

    struct DragOptions {
        bool columnOnly = false;    // or everything after it too, so that only the distance before it changes
        double snapDistance = 0.0;  // how near an even spacing attracts the column
    };

    //! Moves the column which was selected last by the distance, counted from where the drag started
    virtual void drag(double distance, const DragOptions& options) = 0;
    virtual void endDrag() = 0;
    virtual bool isDragStarted() const = 0;

    virtual void nudge(MoveDirection direction, double stepSp, bool columnOnly) = 0;

    //! Spreads the selected columns of each measure evenly between the first and the last one; a column on its own,
    //! between its neighbours
    virtual void spaceEvenly() = 0;
    virtual bool canSpaceEvenly() const = 0;

    virtual void resetSpacing() = 0;
    virtual bool canResetSpacing() const = 0;

    virtual void paint(muse::draw::Painter* painter, double scaling, const muse::RectF& viewRect) const = 0;
};

using INotationNoteSpacingPtr = std::shared_ptr<INotationNoteSpacing>;
}
