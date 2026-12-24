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
#include "symbolentryparser.h"

#include <QRegularExpression>
#include <QStringList>

#include "engraving/symbols/symboldefinition.h"

using namespace mu::symbols;

static constexpr int MAX_MEASURES = 999;

bool SymbolEntryParser::isIdeograph(QChar ch)
{
    return ch.script() == QChar::Script_Han;
}

QString SymbolEntryParser::normalized(const QString& word)
{
    // The marks have to be taken apart from their letters to be left out: é is e and an accent
    const QString decomposed = word.normalized(QString::NormalizationForm_KD).toCaseFolded();

    QString result;
    bool isSpacePending = false;
    for (const QChar ch : decomposed) {
        const char16_t code = ch.unicode();
        const bool isMark = code >= 0x0300 && code <= 0x036F;
        const bool isLeftOut = isMark || ch == '.' || ch == '\'' || code == 0x2019 || code == 0x3002; // ’ 。
        if (isLeftOut) {
            continue;
        }
        const bool isSeparator = ch.isSpace() || ch == '-' || ch == '_' || ch == '/' || ch == ',';
        if (isSeparator) {
            isSpacePending = !result.isEmpty();
            continue;
        }
        if (isSpacePending && !(isIdeograph(ch) && isIdeograph(result.back()))) {
            result += ' ';
        }
        isSpacePending = false;
        result += ch;
    }

    // "s. p." is "sp": single letters with a dot each belong together
    static const QRegularExpression INITIALS("^(\\w)(?:\\s(\\w))+$");
    if (word.contains('.') && INITIALS.match(result).hasMatch()) {
        result.remove(' ');
    }
    return result.normalized(QString::NormalizationForm_KC);
}

static SymbolEntryText::Step stepOf(const QString& text)
{
    static const QStringList HEAD_WORDS { "noteheads", "notehead", "heads", "head", QString::fromUtf8("符头"), QString::fromUtf8("符頭") };

    SymbolEntryText::Step step;
    step.text = text;
    for (const QString& word : HEAD_WORDS) {
        if (!text.startsWith(word)) {
            continue;
        }
        const QString rest = text.mid(word.size());
        const bool isWholeWord = rest.isEmpty() || rest.front() == ' ' || SymbolEntryParser::isIdeograph(word.front());
        if (isWholeWord) {
            step.isHead = true;
            step.head = rest.trimmed();
            break;
        }
    }
    return step;
}

//! Takes what is meant to be in the middle of a line out of the text, or a duration in minutes and seconds
static QString takeBracket(QString& text, const QRegularExpression& arrow)
{
    static const QRegularExpression BRACKET(QString::fromUtf8("[\\[［【](.*?)(?:[\\]］】]|$)"));
    static const QRegularExpression DURATION(QString::fromUtf8(
                                                 "^\\s*(?:(?:ca?|circa)\\b\\.?|[~≈约約])?\\s*\\d[\\d\\s.,:+~′″–—-]*[′″]\\s*$"),
                                             QRegularExpression::CaseInsensitiveOption);
    auto withPrimes = [](const QString& typed) { return mu::engraving::SymbolLineBody::withPrimes(typed).toQString(); };

    const QRegularExpressionMatch match = BRACKET.match(text);
    if (match.hasMatch()) {
        text.replace(match.capturedStart(), match.capturedLength(), " ");
        return withPrimes(match.captured(1)).trimmed();
    }
    const qsizetype arrowAt = text.indexOf(arrow);
    const QString duration = withPrimes(text.left(arrowAt)); // all of it without an arrow
    if (DURATION.match(duration).hasMatch()) {
        text = arrowAt < 0 ? QString() : text.mid(arrowAt);
        return duration.trimmed();
    }
    return QString();
}

SymbolEntryText SymbolEntryParser::parse(const QString& text)
{
    // A dash or two and a tip, or an arrow. With a Chinese keyboard the tip is 》 and the dash can be —
    static const QRegularExpression ARROW(QString::fromUtf8("[-=~‐‑‒–—―−─]*\\s*[>》〉›]+|[→⇒⇨⟶⟹➔➙➛➜➝➞➟➡↦]"));
    static const QRegularExpression MEASURES(QString::fromUtf8("^(\\d{1,3})\\s*(m|bars?|measures?|小节|小節)?$"));

    SymbolEntryText result;
    QString names = text;
    result.bracket = takeBracket(names, ARROW);

    // Only the wide characters here: the dashes are still needed
    const QString narrow = names.normalized(QString::NormalizationForm_KC);
    const QStringList parts = narrow.split(ARROW);
    if (!result.bracket.isEmpty() && normalized(parts.front()).isEmpty()) {
        result.steps.push_back(SymbolEntryText::Step());
    }

    for (int i = 0; i < parts.size(); ++i) {
        const QString part = normalized(parts.at(i));
        const bool isLast = i == parts.size() - 1;
        if (part.isEmpty()) {
            result.isOpenEnd = isLast && i > 0 && !result.steps.empty();
            continue;
        }

        const QRegularExpressionMatch measures = MEASURES.match(part);
        if (measures.hasMatch() && !result.steps.empty()) {
            result.measures = qBound(0, measures.captured(1).toInt(), MAX_MEASURES);
            result.isOpenEnd = result.measures == 0;
            break;
        }
        result.steps.push_back(stepOf(part));
    }
    return result;
}
