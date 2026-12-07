/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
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

#include <QFile>
#include <QMap>
#include <QRegularExpression>
#include <QString>
#include <QStringList>

//! NOTE The pages of the Engraving Options dialog are QML descriptions: a page holds sections, a section holds
//! options. The tests read them as text, as a tree of the blocks `EoSomething { … }` with the lines of each block
//! which are its own
namespace mu::notation::tests {
struct SourceBlock {
    QString type;
    QStringList ownLines;
    std::vector<SourceBlock> children;

    //! What follows `name:` in a line of the block itself. A `[ … ]` array, a `({ … })` object or texts joined
    //! with `+` may span several lines; they are joined into the one expression
    std::optional<QString> property(const QString& name) const
    {
        const QRegularExpression line("^\\s*" + name + ":\\s*(.+?)\\s*$");
        for (int i = 0; i < ownLines.size(); ++i) {
            const QRegularExpressionMatch match = line.match(ownLines.at(i));
            if (!match.hasMatch()) {
                continue;
            }

            QString expression = match.captured(1);
            for (int j = i + 1; j < ownLines.size(); ++j) {
                const QString next = ownLines.at(j).trimmed();
                if (balanced(expression) && !expression.endsWith('+') && !next.startsWith('+')
                    && !next.startsWith('?') && !next.startsWith(':')) {
                    break;
                }
                expression += ' ' + next;
            }

            return expression;
        }

        return std::nullopt;
    }

    //! The style values of `musicStyle: ({ name: value, … })` of the block, as text, by name
    std::vector<std::pair<QString, QString> > musicStyle() const
    {
        static const QRegularExpression PAIR("(\\w+)\\s*:\\s*(true|false|-?[0-9.]+|\"(?:[^\"\\\\]|\\\\.)*\")");

        std::vector<std::pair<QString, QString> > result;
        const std::optional<QString> expression = property("musicStyle");
        if (!expression) {
            return result;
        }

        QRegularExpressionMatchIterator it = PAIR.globalMatch(*expression);
        while (it.hasNext()) {
            const QRegularExpressionMatch match = it.next();
            result.emplace_back(match.captured(1), match.captured(2));
        }

        return result;
    }

    QString sid() const
    {
        const std::optional<QString> expression = property("sid");
        return expression ? unquoted(*expression) : QString();
    }

    //! The `value:` of each `{ value: …, title: … }` of a `choices: [ … ]` list of the block, as text
    QStringList choiceValues() const
    {
        static const QRegularExpression OPENING("^\\s*choices:\\s*\\[");
        static const QRegularExpression ENTRY("\\{\\s*value:\\s*([^,}]+)");

        QStringList result;
        bool inside = false;
        for (const QString& line : ownLines) {
            if (!inside) {
                inside = OPENING.match(line).hasMatch();
                continue;
            }
            if (line.contains(']')) {
                break;
            }

            const QRegularExpressionMatch entry = ENTRY.match(line);
            if (entry.hasMatch()) {
                result << entry.captured(1).trimmed();
            }
        }

        return result;
    }

    //! Every opening bracket of the expression is closed outside of a string literal
    static bool balanced(const QString& expression)
    {
        static const QRegularExpression STRINGS("\"(?:[^\"\\\\]|\\\\.)*\"");

        QString bare = expression;
        bare.remove(STRINGS);
        return bare.count('[') == bare.count(']') && bare.count('(') == bare.count(')');
    }

    //! The text of an expression which is nothing but string literals, joined with `+` if there are several
    static QString unquoted(const QString& expression)
    {
        static const QRegularExpression LITERALS(
            "^\"(?:[^\"\\\\]|\\\\.)*\"(?:\\s*\\+\\s*\"(?:[^\"\\\\]|\\\\.)*\")*$");
        static const QRegularExpression LITERAL("\"((?:[^\"\\\\]|\\\\.)*)\"");
        if (!LITERALS.match(expression).hasMatch()) {
            return QString();
        }

        QString result;
        QRegularExpressionMatchIterator it = LITERAL.globalMatch(expression);
        while (it.hasNext()) {
            result += unescaped(it.next().captured(1));
        }

        return result;
    }

    static QString unescaped(const QString& text)
    {
        QString result;
        for (int i = 0; i < text.size(); ++i) {
            if (text.at(i) == '\\' && i + 1 < text.size()) {
                ++i;
            }
            result += text.at(i);
        }

        return result;
    }

    //! Every text which can be the value of the expression: the expression itself, or the branches of a
    //! conditional (including parenthesised nested branches); each is string literals, joined with `+` if there are
    //! several
    static QStringList literalsOf(const QString& expression)
    {
        static const QRegularExpression BRANCH(
            "(?:^|[?:(])\\s*(\"(?:[^\"\\\\]|\\\\.)*\"(?:\\s*\\+\\s*\"(?:[^\"\\\\]|\\\\.)*\")*)");

        QStringList result;
        QRegularExpressionMatchIterator it = BRANCH.globalMatch(expression);
        while (it.hasNext()) {
            result << unquoted(it.next().captured(1));
        }

        return result;
    }
};

//! NOTE A page, its sections and their options, from the text of the file
inline SourceBlock readPageSource(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }

    static const QRegularExpression OPENING("^\\s*(Eo\\w+)\\s*\\{\\s*$");
    static const QRegularExpression STRINGS("\"(?:[^\"\\\\]|\\\\.)*\"");

    SourceBlock root;
    std::vector<SourceBlock*> open { &root };
    std::vector<int> innerDepth { 0 };      // braces of the lines of a block which are not blocks

    const QStringList lines = QString::fromUtf8(file.readAll()).split('\n');
    for (const QString& line : lines) {
        const QRegularExpressionMatch opening = OPENING.match(line);
        if (opening.hasMatch()) {
            open.back()->children.push_back({ opening.captured(1), {}, {} });
            open.push_back(&open.back()->children.back());
            innerDepth.push_back(0);
            continue;
        }

        QString bare = line;
        bare.remove(STRINGS);
        const int depthChange = bare.count('{') - bare.count('}');

        const bool closesBlock = innerDepth.back() == 0 && depthChange < 0 && open.size() > 1;
        if (closesBlock) {
            open.pop_back();
            innerDepth.pop_back();
            continue;
        }

        open.back()->ownLines << line;
        innerDepth.back() += depthChange;
    }

    return root.children.empty() ? SourceBlock() : root.children.front();
}

//! The `id` → shown `value` (the first choice) of the EoContext blocks among the children
inline QMap<QString, QString> contextsOf(const SourceBlock& parent)
{
    QMap<QString, QString> contexts;
    for (const SourceBlock& child : parent.children) {
        if (child.type != "EoContext") {
            continue;
        }

        const std::optional<QString> id = child.property("id");
        const std::optional<QString> value = child.property("value");
        if (id && value) {
            const QString plain = SourceBlock::unquoted(*value);
            contexts.insert(*id, plain.isEmpty() ? *value : plain);
        }
    }

    return contexts;
}

struct PreviewVariableChoice {
    QString value;
    QString music;
};

struct PreviewVariableContext {
    QString variable;
    QString defaultValue;
    std::vector<PreviewVariableChoice> choices;

    QString defaultMusic() const
    {
        for (const PreviewVariableChoice& choice : choices) {
            if (choice.value == defaultValue) {
                return choice.music;
            }
        }
        return QString();
    }
};

//! Parses `{ value: …, music: … }` entries from an EoContext's `choices` array
inline std::vector<PreviewVariableChoice> previewVariableChoicesOf(const SourceBlock& block)
{
    std::vector<PreviewVariableChoice> result;
    const std::optional<QString> expr = block.property("choices");
    if (!expr) {
        return result;
    }

    static const QRegularExpression VALUE_RE(R"re(\bvalue:\s*("(?:[^"\\]|\\.)*"|[^,}\]]+))re");
    static const QRegularExpression MUSIC_RE(
        R"re(\bmusic:\s*("(?:[^"\\]|\\.)*"(?:\s*\+\s*"(?:[^"\\]|\\.)*")*))re");

    const QString& text = *expr;
    int depth = 0;
    int objStart = -1;
    bool inStr = false;
    for (int i = 0; i < text.size(); ++i) {
        const QChar ch = text.at(i);
        if (inStr) {
            if (ch == '\\' && i + 1 < text.size()) {
                ++i;
            } else if (ch == '"') {
                inStr = false;
            }
            continue;
        }
        if (ch == '"') {
            inStr = true;
        } else if (ch == '{') {
            if (depth == 0) {
                objStart = i;
            }
            ++depth;
        } else if (ch == '}') {
            --depth;
            if (depth == 0 && objStart >= 0) {
                const QString obj = text.mid(objStart, i - objStart + 1);
                objStart = -1;

                const QRegularExpressionMatch valueMatch = VALUE_RE.match(obj);
                if (!valueMatch.hasMatch()) {
                    continue;
                }
                const QString rawVal = valueMatch.captured(1).trimmed();
                const QString unqVal = SourceBlock::unquoted(rawVal);

                QString music;
                const QRegularExpressionMatch musicMatch = MUSIC_RE.match(obj);
                if (musicMatch.hasMatch()) {
                    music = SourceBlock::unquoted(musicMatch.captured(1));
                }

                result.push_back({ unqVal.isEmpty() ? rawVal : unqVal, music });
            }
        }
    }

    return result;
}

//! The variable-based EoContext blocks among the children of a section
inline std::vector<PreviewVariableContext> variableContextsOf(const SourceBlock& section)
{
    std::vector<PreviewVariableContext> result;
    for (const SourceBlock& child : section.children) {
        if (child.type != "EoContext") {
            continue;
        }
        const std::optional<QString> varProp = child.property("variable");
        if (!varProp) {
            continue;
        }
        const QString variable = SourceBlock::unquoted(*varProp);
        if (variable.isEmpty()) {
            continue;
        }

        const QString rawDefault = child.property("value").value_or(QString()).trimmed();
        const QString unqDefault = SourceBlock::unquoted(rawDefault);
        result.push_back({ variable, unqDefault.isEmpty() ? rawDefault : unqDefault,
                           previewVariableChoicesOf(child) });
    }

    return result;
}

//! Replaces `$name` tokens in a single pass using exact variable names, stripping unknown variables
inline QString substitutePreviewVariables(const QString& rawMusic, const QMap<QString, QString>& variableValues)
{
    static const QRegularExpression VAR_RE(R"(\$([A-Za-z][A-Za-z0-9_]*))");

    QString out;
    out.reserve(rawMusic.size());
    int last = 0;
    QRegularExpressionMatchIterator it = VAR_RE.globalMatch(rawMusic);
    while (it.hasNext()) {
        const QRegularExpressionMatch match = it.next();
        out += rawMusic.mid(last, match.capturedStart() - last);
        out += variableValues.value(match.captured(1));
        last = match.capturedEnd();
    }
    out += rawMusic.mid(last);
    return out;
}

//! The music an expression gives with the given context values: a plain literal, or recursively resolved
//! nested `name.value === "x" ? a : b` conditionals (with optional outer parentheses)
inline QString musicResolved(const QString& expression, const QMap<QString, QString>& contexts)
{
    QString trimmed = expression.trimmed();
    while (trimmed.startsWith('(') && trimmed.endsWith(')')) {
        int depth = 0;
        bool wrapsAll = true;
        bool inStr = false;
        for (int i = 0; i < trimmed.size(); ++i) {
            const QChar ch = trimmed.at(i);
            if (inStr) {
                if (ch == '\\' && i + 1 < trimmed.size()) {
                    ++i;
                } else if (ch == '"') {
                    inStr = false;
                }
                continue;
            }
            if (ch == '"') {
                inStr = true;
            } else if (ch == '(') {
                ++depth;
            } else if (ch == ')') {
                --depth;
                if (depth == 0 && i + 1 < trimmed.size()) {
                    wrapsAll = false;
                    break;
                }
            }
        }
        if (!wrapsAll) {
            break;
        }
        trimmed = trimmed.mid(1, trimmed.size() - 2).trimmed();
    }

    const QString literal = SourceBlock::unquoted(trimmed);
    if (!literal.isEmpty()) {
        return literal;
    }

    // Split top-level `cond ? thenExpr : elseExpr` respecting quotes, parentheses, and nested ternaries.
    int qPos = -1;
    int colonPos = -1;
    int parenDepth = 0;
    int ternaryDepth = 0;
    bool inStr = false;
    for (int i = 0; i < trimmed.size(); ++i) {
        const QChar ch = trimmed.at(i);
        if (inStr) {
            if (ch == '\\' && i + 1 < trimmed.size()) {
                ++i;
            } else if (ch == '"') {
                inStr = false;
            }
            continue;
        }
        if (ch == '"') {
            inStr = true;
        } else if (ch == '(') {
            ++parenDepth;
        } else if (ch == ')') {
            --parenDepth;
        } else if (parenDepth == 0) {
            if (ch == '?') {
                if (qPos < 0) {
                    qPos = i;
                } else {
                    ++ternaryDepth;
                }
            } else if (ch == ':' && qPos >= 0) {
                if (ternaryDepth == 0) {
                    colonPos = i;
                    break;
                }
                --ternaryDepth;
            }
        }
    }

    if (qPos < 0 || colonPos < 0) {
        return QString();
    }

    static const QRegularExpression COND("^\\s*(\\w+)\\.value\\s*===\\s*\"([^\"]*)\"\\s*$");
    const QRegularExpressionMatch condMatch = COND.match(trimmed.left(qPos));
    if (!condMatch.hasMatch()) {
        return QString();
    }

    const bool condTrue = contexts.value(condMatch.captured(1)) == condMatch.captured(2);
    const QString branch = condTrue
                           ? trimmed.mid(qPos + 1, colonPos - qPos - 1)
                           : trimmed.mid(colonPos + 1);
    return musicResolved(branch, contexts);
}

//! The music of an option, as the preview lays it out
struct MusicInfo {
    QString music;
    double systemWidth = 0.0;   // in staff spaces; 0: each system as wide as its music needs
    bool showsPage = false;     // `previewScope: "page"`: on the whole first page, as the style has the page
};

//! The music of an option and the width its systems are laid out with, both of the block which gives the music
//! (its own, else its grid's, its section's, its page's), resolved with the first value of the contexts which the
//! expression can name; and whether it is shown on pages, as the nearest of the blocks with a `previewScope` says —
//! the same resolution as `EoMusic.musicInfoOf` on the QML side
inline MusicInfo musicInfoOf(const SourceBlock& option, const SourceBlock* grid, const SourceBlock& section,
                             const SourceBlock& page)
{
    const QMap<QString, QString> contexts = [&section, &page] {
        QMap<QString, QString> merged = contextsOf(page);
        merged.insert(contextsOf(section));
        return merged;
    }();

    const std::initializer_list<const SourceBlock*> blocks { &option, grid, &section, &page };

    bool showsPage = false;
    for (const SourceBlock* block : blocks) {
        const QString scope = block ? SourceBlock::unquoted(block->property("previewScope").value_or(QString()))
                                    : QString();
        if (!scope.isEmpty()) {
            showsPage = scope == "page";
            break;
        }
    }

    const QMap<QString, QString> variableDefaults = [&section] {
        QMap<QString, QString> map;
        for (const PreviewVariableContext& ctx : variableContextsOf(section)) {
            map.insert(ctx.variable, ctx.defaultMusic());
        }
        return map;
    }();

    for (const SourceBlock* block : blocks) {
        if (!block) {
            continue;
        }
        const std::optional<QString> expression = block->property("music");
        if (expression) {
            const QString rawMusic = musicResolved(*expression, contexts);
            if (!rawMusic.isEmpty()) {
                const QString music = substitutePreviewVariables(rawMusic, variableDefaults);
                const double systemWidth = block->property("systemWidth").value_or(QStringLiteral("0")).toDouble();
                return { music, systemWidth, showsPage };
            }
        }
    }

    return {};
}

//! The options of a section as the dialog lists them: the cells of a grid in the place of the grid —
//! { option, the grid it is a cell of, else nullptr }
inline std::vector<std::pair<const SourceBlock*, const SourceBlock*> > optionsOf(const SourceBlock& section)
{
    std::vector<std::pair<const SourceBlock*, const SourceBlock*> > result;
    for (const SourceBlock& option : section.children) {
        if (option.type == "EoGrid") {
            for (const SourceBlock& cell : option.children) {
                if (cell.type != "EoGap") {
                    result.emplace_back(&cell, &option);
                }
            }
        } else {
            result.emplace_back(&option, nullptr);
        }
    }

    return result;
}

//! The `max` of a number option, as the renderer's probe uses it to pick the direction with room
inline double dragMaximumOf(const SourceBlock& option)
{
    const std::optional<QString> max = option.property("max");
    if (!max) {
        return 1e9;
    }

    const bool percent = option.property("percent").value_or(QString()) == "true";
    const double unitScale = option.property("unitScale").value_or(QStringLiteral("1")).toDouble();
    return max->toDouble() * (percent ? 0.01 : 1.0 / unitScale);
}

inline double dragMinimumOf(const SourceBlock& option)
{
    const std::optional<QString> min = option.property("min");
    if (!min) {
        return option.type == "EoNumber" ? 0.0 : -1e9;
    }

    bool ok = false;
    const double raw = min->toDouble(&ok);
    if (!ok) {
        return -1e9;
    }

    const bool percent = option.property("percent").value_or(QString()) == "true";
    const double unitScale = option.property("unitScale").value_or(QStringLiteral("1")).toDouble();
    return raw * (percent ? 0.01 : 1.0 / unitScale);
}

inline double dragStepOf(const SourceBlock& option)
{
    const std::optional<QString> step = option.property("step");
    if (!step) {
        return 0.0;
    }

    bool ok = false;
    const double raw = step->toDouble(&ok);
    if (!ok || raw <= 0.0) {
        return 0.0;
    }

    const bool percent = option.property("percent").value_or(QString()) == "true";
    const double unitScale = option.property("unitScale").value_or(QStringLiteral("1")).toDouble();
    return raw * (percent ? 0.01 : 1.0 / unitScale);
}

inline QString axisOf(const SourceBlock& option)
{
    const std::optional<QString> axis = option.property("axis");
    return axis ? SourceBlock::unquoted(*axis) : QString();
}
}
