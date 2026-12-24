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
#include "symboldefinition.h"

#include "global/uuid.h"

using namespace mu::engraving;

const SymbolHead& SymbolDefinition::head(NoteHeadType type) const
{
    const size_t quarter = static_cast<size_t>(NoteHeadType::HEAD_QUARTER);
    size_t index = type == NoteHeadType::HEAD_AUTO ? quarter : static_cast<size_t>(type);
    if (index >= HEAD_COUNT || heads[index].layers.empty()) {
        index = quarter;
    }
    return heads[index];
}

String SymbolDefinition::newId()
{
    return String::fromStdString(muse::Uuid::gen());
}
