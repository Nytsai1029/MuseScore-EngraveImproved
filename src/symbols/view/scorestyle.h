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

#include "context/iglobalcontext.h"
#include "engraving/dom/masterscore.h"
#include "engraving/style/style.h"
#include "notation/inotation.h"

namespace mu::symbols {
inline mu::engraving::Score* currentScore(const context::IGlobalContext* context)
{
    const notation::INotationPtr notation = context ? context->currentNotation() : nullptr;
    return notation ? notation->elements()->msScore() : nullptr;
}

//! The style symbols are shown with: of the current score, or of a new one
inline const mu::engraving::MStyle& currentScoreStyle(const context::IGlobalContext* context)
{
    const mu::engraving::Score* score = currentScore(context);
    return score ? score->style() : mu::engraving::gpaletteScore->style();
}
}
