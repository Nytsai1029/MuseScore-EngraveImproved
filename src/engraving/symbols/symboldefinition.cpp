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

#include "../types/symnames.h"

#include <algorithm>
#include <cmath>

#include "global/uuid.h"

using namespace muse;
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

String SymbolLineBody::middleText() const
{
    for (const SymbolLayer& layer : middle) {
        if (layer.type == SymbolLayer::Type::Text) {
            return layer.text;
        }
    }
    return String();
}

void SymbolLineBody::setMiddleText(const SymbolLayer& layer)
{
    const auto text = std::find_if(middle.begin(), middle.end(), [](const SymbolLayer& other) {
        return other.type == SymbolLayer::Type::Text;
    });
    if (layer.text.empty()) {
        if (text != middle.end()) {
            middle.erase(text);
        }
    } else if (text != middle.end()) {
        text->text = layer.text;
    } else {
        middle = { layer };
    }
}

String SymbolLineBody::withPrimes(const String& text)
{
    // The marks that keyboards have, and what they are turned into while typing
    static const String SINGLE(u"'\u2018\u2019\u2032\uFF07");
    static const String DOUBLE(u"\"\u201C\u201D\u2033\uFF02");
    auto isSingle = [&text](size_t i) { return i < text.size() && SINGLE.contains(text.at(i)); };

    String result;
    for (size_t i = 0; i < text.size(); ++i) {
        const Char ch = text.at(i);
        const bool isAfterDigit = i > 0 && text.at(i - 1).isDigit();
        const size_t length = isSingle(i) && isSingle(i + 1) ? 2 : 1;
        const bool isInWord = i + length < text.size() && text.at(i + length).isLetter(); // the 80's
        if (!isAfterDigit || isInWord || !(isSingle(i) || DOUBLE.contains(ch))) {
            result += ch;
            continue;
        }
        result += Char(isSingle(i) && length == 1 ? u'\u2032' : u'\u2033');
        i += length - 1;
    }
    return result;
}

void SymbolLineBody::normalizeProfile(std::vector<PointF>& profile)
{
    std::stable_sort(profile.begin(), profile.end(), [](const PointF& a, const PointF& b) { return a.x() < b.x(); });
    for (PointF& point : profile) {
        point = PointF(std::clamp(point.x(), 0.0, 1.0), std::max(point.y(), 0.0));
    }
}

//! Between two points a straight wedge, between more of them a smooth curve that never swings beyond the points
double SymbolLineBody::thicknessAt(const std::vector<PointF>& profile, double x)
{
    if (profile.empty()) {
        return 0.0;
    }
    if (x <= profile.front().x()) {
        return profile.front().y();
    }
    if (x >= profile.back().x()) {
        return profile.back().y();
    }

    size_t next = 1;
    while (profile[next].x() < x) {
        ++next;
    }
    const PointF& a = profile[next - 1];
    const PointF& b = profile[next];
    const double width = b.x() - a.x();
    if (width <= 0.0) {
        return b.y();
    }
    const double t = (x - a.x()) / width;
    if (profile.size() == 2) {
        return a.y() + (b.y() - a.y()) * t;
    }

    // Monotone cubic interpolation (Fritsch and Carlson)
    auto slope = [&profile](size_t i) {
        const double dx = profile[i + 1].x() - profile[i].x();
        return dx > 0.0 ? (profile[i + 1].y() - profile[i].y()) / dx : 0.0;
    };
    auto tangent = [&](size_t i) {
        if (i == 0) {
            return slope(0);
        }
        if (i + 1 == profile.size()) {
            return slope(i - 1);
        }
        const double before = slope(i - 1);
        const double after = slope(i);
        if (before * after <= 0.0) {
            return 0.0;
        }
        const double limit = 3.0 * std::min(std::abs(before), std::abs(after));
        return std::clamp((before + after) * 0.5, -limit, limit);
    };
    const double limit = 3.0 * std::abs(slope(next - 1));
    const double tangentA = std::clamp(tangent(next - 1), -limit, limit) * width;
    const double tangentB = std::clamp(tangent(next), -limit, limit) * width;
    const double t2 = t * t;
    const double t3 = t2 * t;
    return std::max(0.0, (2.0 * t3 - 3.0 * t2 + 1.0) * a.y() + (t3 - 2.0 * t2 + t) * tangentA
                    + (-2.0 * t3 + 3.0 * t2) * b.y() + (t3 - t2) * tangentB);
}

muse::TranslatableString SymbolDefinition::displayName() const
{
    if (id.startsWith(BUILT_IN_PREFIX) || id.startsWith(PLAIN_PREFIX)) {
        return muse::TranslatableString("symbols/names", name);
    }
    if (copyOf.startsWith(BUILT_IN_PREFIX)) {
        // "Down bow 2": see SymbolLibrary::merge
        const size_t space = name.lastIndexOf(u' ');
        if (space != muse::nidx) {
            return muse::TranslatableString::untranslatable("%1 %2")
                   .arg(muse::TranslatableString("symbols/names", name.left(space))).arg(name.mid(space + 1));
        }
    }
    if (kind == SymbolKind::Symbol && layers.size() == 1 && layers.front().type == SymbolLayer::Type::Glyph) {
        const muse::TranslatableString& glyphName = SymNames::userNameForSymId(SymNames::symIdByName(layers.front().glyph));
        if (glyphName.str == name) {
            return glyphName; // a glyph as it is in the font
        }
    }
    return muse::TranslatableString::untranslatable(name);
}

String SymbolDefinition::newId()
{
    return String::fromStdString(muse::Uuid::gen());
}
