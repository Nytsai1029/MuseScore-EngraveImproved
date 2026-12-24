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
#include "symbolpath.h"

#include <cmath>
#include <cstdint>
#include <string>

using namespace muse;
using namespace muse::draw;
using namespace mu::engraving;

//! Not by the functions of the C library: they follow the locale, and would write a decimal comma in some
static std::string numberText(double value)
{
    // Five digits of a spatium are far below what any output shows, and stay the same when saved again
    static constexpr int DIGITS = 5;
    static constexpr int64_t UNIT = 100000;

    if (!std::isfinite(value) || std::abs(value) > 1e12) {
        return "0";
    }

    const int64_t rounded = std::llround(std::abs(value) * UNIT);
    std::string text = std::to_string(rounded / UNIT);
    if (const int64_t rest = rounded % UNIT) {
        std::string fraction = std::to_string(rest);
        fraction.insert(0, DIGITS - fraction.size(), '0');
        fraction.erase(fraction.find_last_not_of('0') + 1);
        text += '.' + fraction;
    }
    if (value < 0.0 && rounded != 0) {
        text.insert(0, 1, '-');
    }
    return text;
}

String SymbolPath::numberToString(double value)
{
    return String::fromStdString(numberText(value));
}

static std::optional<double> readNumber(const char*& pos)
{
    const char* p = pos;
    const bool isNegative = *p == '-';
    if (*p == '-' || *p == '+') {
        ++p;
    }

    double value = 0.0;
    bool hasDigits = false;
    for (; *p >= '0' && *p <= '9'; ++p) {
        value = value * 10.0 + (*p - '0');
        hasDigits = true;
    }
    if (*p == '.') {
        ++p;
        for (double unit = 0.1; *p >= '0' && *p <= '9'; ++p, unit *= 0.1) {
            value += (*p - '0') * unit;
            hasDigits = true;
        }
    }
    if (!hasDigits || !std::isfinite(value)) {
        return std::nullopt;
    }
    pos = p;
    return isNegative ? -value : value;
}

static void skipSeparators(const char*& pos)
{
    while (*pos == ' ' || *pos == ',' || *pos == '\n' || *pos == '\t' || *pos == '\r') {
        ++pos;
    }
}

std::optional<std::vector<double> > SymbolPath::numbersFromString(const String& text)
{
    const std::string source = text.toStdString();
    const char* pos = source.c_str();

    std::vector<double> numbers;
    while (true) {
        skipSeparators(pos);
        if (*pos == '\0') {
            return numbers;
        }
        const std::optional<double> number = readNumber(pos);
        if (!number || std::abs(*number) > MAX_COORDINATE || numbers.size() >= MAX_ELEMENTS) {
            return std::nullopt;
        }
        numbers.push_back(*number);
    }
}

String SymbolPath::pointsToString(const std::vector<PointF>& points)
{
    std::string text;
    for (const PointF& point : points) {
        text += (text.empty() ? "" : " ") + numberText(point.x()) + " " + numberText(point.y());
    }
    return String::fromStdString(text);
}

std::optional<std::vector<PointF> > SymbolPath::pointsFromString(const String& text)
{
    const std::optional<std::vector<double> > numbers = numbersFromString(text);
    if (!numbers || numbers->size() % 2 != 0) {
        return std::nullopt;
    }
    std::vector<PointF> points;
    points.reserve(numbers->size() / 2);
    for (size_t i = 0; i < numbers->size(); i += 2) {
        points.emplace_back((*numbers)[i], (*numbers)[i + 1]);
    }
    return points;
}

String SymbolPath::toString(const PainterPath& path)
{
    std::string result; // not a String: with a long path, that takes a long time in debug builds
    auto addPoint = [&result](const PainterPath::Element& element) {
        result += numberText(element.x) + ' ' + numberText(element.y);
    };

    for (size_t i = 0; i < path.elementCount(); ++i) {
        const PainterPath::Element element = path.elementAt(i);
        switch (element.type) {
        case PainterPath::ElementType::MoveToElement:
            result += 'M';
            break;
        case PainterPath::ElementType::LineToElement:
            result += 'L';
            break;
        case PainterPath::ElementType::CurveToElement:
            result += 'C';
            break;
        case PainterPath::ElementType::CurveToDataElement:
            result += ' ';
            break;
        }
        addPoint(element);
    }
    return String::fromStdString(result);
}

std::optional<PainterPath> SymbolPath::fromString(const String& text)
{
    const std::string source = text.toStdString();
    const char* pos = source.c_str();

    bool ok = true;
    auto readPoint = [&]() {
        double values[2] = { 0.0, 0.0 };
        for (double& value : values) {
            skipSeparators(pos);
            const std::optional<double> number = readNumber(pos);
            if (!number || std::abs(*number) > MAX_COORDINATE) {
                ok = false;
                return PointF();
            }
            value = *number;
        }
        return PointF(values[0], values[1]);
    };

    PainterPath path;
    bool isStarted = false;
    while (true) {
        skipSeparators(pos);
        if (*pos == '\0') {
            break;
        }

        const char command = *pos++;
        if (command == 'M') {
            path.moveTo(readPoint());
            isStarted = true;
        } else if (!isStarted) {
            return std::nullopt;
        } else if (command == 'L') {
            path.lineTo(readPoint());
        } else if (command == 'C') {
            const PointF control1 = readPoint();
            const PointF control2 = readPoint();
            path.cubicTo(control1, control2, readPoint());
        } else if (command == 'Z') {
            path.closeSubpath();
        } else {
            return std::nullopt;
        }

        if (!ok || path.elementCount() > MAX_ELEMENTS) {
            return std::nullopt;
        }
    }
    return path;
}
