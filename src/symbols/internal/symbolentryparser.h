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

#include <vector>

#include <QString>

namespace mu::symbols {
//! What was typed into the entry box, taken apart but not looked up yet
struct SymbolEntryText {
    struct Step {
        QString text;           // normalized, see SymbolEntryParser::normalized
        bool isHead = false;    // "head x": a notehead is asked for
        QString head;           // and this is which one
    };

    std::vector<Step> steps;    // the text of a step is empty for a bracket without a name: "[free]"
    QString bracket;            // what is in the brackets, as it was typed but for its primes
    bool isOpenEnd = false;     // ends with an arrow
    int measures = 0;           // "-> 3", 0: not said

    bool isEmpty() const { return steps.empty(); }
};

//! Knows how things are written in the entry box, and nothing of the symbols or the score:
//!
//!     pont                    a symbol
//!     pont -> tasto -> ord    one turning into the next
//!     pont ->                 one that lasts
//!     box -> 3                and for how many measures
//!     head x                  a notehead
//!     2''                     a bracket over so many seconds, also 1'30", ca. 5'', 5-10''
//!     [free]                  a bracket with any text
//!     dashed [accel.]         a line with a text in its middle
//!
//! An arrow is "->", "→" or what a Chinese keyboard gives for it; wide characters are as good as narrow ones
class SymbolEntryParser
{
public:
    static SymbolEntryText parse(const QString& text);

    //! A word as it is compared: without case, accents, dots, wide characters and needless spaces.
    //! "S. P." and "s.p." are "sp", "Sul-Ponticello" is "sul ponticello", "近 码" is "近码"
    static QString normalized(const QString& word);

    static bool isIdeograph(QChar ch);
};
}
