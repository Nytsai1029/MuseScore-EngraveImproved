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

#include <optional>
#include <vector>

#include "global/types/bytearray.h"

#include "symboldefinition.h"

namespace mu::engraving {
class XmlReader;
class XmlWriter;

//! One notation of definitions for the score file, the clipboard, the library of the user and files to share
class SymbolDefinitionRW
{
public:
    static constexpr const char* LIST_TAG = "SymbolDefinitions";
    static constexpr const char* FILE_SUFFIX = "msym";

    //! Writes the element LIST_TAG, or nothing if there are no definitions
    static void write(XmlWriter& xml, const std::vector<SymbolDefinitionPtr>& definitions);
    //! Reads what is in the element LIST_TAG, on which the reader stands. What is damaged is left out and logged
    static std::vector<SymbolDefinitionPtr> read(XmlReader& xml);

    static muse::ByteArray toData(const std::vector<SymbolDefinitionPtr>& definitions);
    //! Nothing if the data is not a list of definitions at all, or of a later format
    static std::optional<std::vector<SymbolDefinitionPtr> > fromData(const muse::ByteArray& data);
    //! A later version of the app has written it
    static bool isOfLaterVersion(const muse::ByteArray& data);

    //! Whether what is drawn is read again as it is: neither too large nor too much
    static bool isWithinLimits(const SymbolDefinition& definition);

    static bool isSame(const SymbolDefinition& a, const SymbolDefinition& b);
    //! Whether items look the same with either of them: whatever their ids, names and words are
    static bool isSameLook(const SymbolDefinition& a, const SymbolDefinition& b);
};
}
