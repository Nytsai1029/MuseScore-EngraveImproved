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

#include "fraction.h"

#ifndef NO_QT_SUPPORT
#include <QVariant>
#endif

namespace mu::engraving {
//! A text between the two ends of a line, which is interrupted there: "molto" in "accel. - - - molto - - - veloce"
struct LineMiddleText {
    muse::String text;
    //! Where it begins, from the start of the line. Nothing: the texts without a place of their own are spread evenly
    std::optional<Fraction> position;

    bool operator==(const LineMiddleText& other) const { return text == other.text && position == other.position; }
    bool operator!=(const LineMiddleText& other) const { return !operator==(other); }
};

using LineMiddleTexts = std::vector<LineMiddleText>;

#ifndef NO_QT_SUPPORT
inline QVariant lineMiddleTextsToQVariant(const LineMiddleTexts& texts)
{
    QVariantList list;
    for (const LineMiddleText& text : texts) {
        QVariantMap map;
        map["text"] = text.text.toQString();
        map["position"] = text.position ? text.position->toString().toQString() : QString();
        list << map;
    }
    return list;
}

inline LineMiddleTexts lineMiddleTextsFromQVariant(const QVariant& variant)
{
    LineMiddleTexts texts;
    for (const QVariant& item : variant.toList()) {
        const QVariantMap map = item.toMap();
        LineMiddleText text;
        text.text = muse::String::fromQString(map["text"].toString());
        const QString position = map["position"].toString();
        if (!position.isEmpty()) {
            text.position = Fraction::fromString(muse::String::fromQString(position));
        }
        texts.push_back(text);
    }
    return texts;
}

#endif
}
