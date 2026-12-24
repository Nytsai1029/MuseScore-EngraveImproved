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

#include "global/types/string.h"
#include "draw/types/painterpath.h"

namespace mu::engraving {
//! The outline of a drawn layer as text, in the notation of SVG: "M0 0L1 0C1 1 2 1 2 0".
//! Reads the absolute commands M, L, C and Z only, which is all that is written
class SymbolPath
{
public:
    static muse::String toString(const muse::draw::PainterPath& path);

    //! Nothing if the text is damaged or beyond what a symbol can sensibly be
    static std::optional<muse::draw::PainterPath> fromString(const muse::String& text);

    static muse::String numberToString(double value);

    //! The numbers of a list separated by spaces or commas. Nothing if there is anything else in it
    static std::optional<std::vector<double> > numbersFromString(const muse::String& text);

    //! Points as "x y x y"
    static muse::String pointsToString(const std::vector<muse::PointF>& points);
    static std::optional<std::vector<muse::PointF> > pointsFromString(const muse::String& text);

    static constexpr double MAX_COORDINATE = 1000.0; // spatium
    static constexpr size_t MAX_ELEMENTS = 50000;
};
}
