/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited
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
#include "smufl.h"

#include "io/file.h"
#include "serialization/json.h"

#include "types/symnames.h"

#include "dom/mscore.h"

#include "log.h"

using namespace mu;
using namespace muse;
using namespace muse::io;
using namespace mu::engraving;

std::array<Smufl::Code, size_t(SymId::lastSym) + 1> Smufl::s_symIdCodes { {  } };

const Smufl::Code Smufl::code(SymId id)
{
    return s_symIdCodes.at(static_cast<size_t>(id));
}

char32_t Smufl::smuflCode(SymId id)
{
    return s_symIdCodes.at(static_cast<size_t>(id)).smuflCode;
}

namespace {
constexpr char16_t DYN_PIANO = 0xE520;
constexpr char16_t DYN_MEZZO = 0xE521;
constexpr char16_t DYN_FORTE = 0xE522;
constexpr char16_t DYN_RINFORZANDO = 0xE523;
constexpr char16_t DYN_SFORZANDO = 0xE524;
constexpr char16_t DYN_Z = 0xE525;
constexpr char16_t DYN_NIENTE = 0xE526;

constexpr bool isSingleDynamicLetter(char16_t c)
{
    return c >= DYN_PIANO && c <= DYN_NIENTE;
}

struct DynamicLigatureEntry {
    char16_t components[6];
    size_t length;
    SymId symId;
    char32_t code;
};

constexpr DynamicLigatureEntry SMUFL_DYNAMIC_LIGATURES[] = {
    { { DYN_PIANO, DYN_PIANO, DYN_PIANO, DYN_PIANO, DYN_PIANO, DYN_PIANO }, 6, SymId::dynamicPPPPPP, 0xE527 },
    { { DYN_PIANO, DYN_PIANO, DYN_PIANO, DYN_PIANO, DYN_PIANO, 0 },         5, SymId::dynamicPPPPP,  0xE528 },
    { { DYN_PIANO, DYN_PIANO, DYN_PIANO, DYN_PIANO, 0, 0 },                 4, SymId::dynamicPPPP,   0xE529 },
    { { DYN_PIANO, DYN_PIANO, DYN_PIANO, 0, 0, 0 },                         3, SymId::dynamicPPP,    0xE52A },
    { { DYN_PIANO, DYN_PIANO, 0, 0, 0, 0 },                                 2, SymId::dynamicPP,     0xE52B },
    { { DYN_MEZZO, DYN_PIANO, 0, 0, 0, 0 },                                 2, SymId::dynamicMP,     0xE52C },
    { { DYN_MEZZO, DYN_FORTE, 0, 0, 0, 0 },                                 2, SymId::dynamicMF,     0xE52D },
    { { DYN_PIANO, DYN_FORTE, 0, 0, 0, 0 },                                 2, SymId::dynamicPF,     0xE52E },
    { { DYN_FORTE, DYN_FORTE, 0, 0, 0, 0 },                                 2, SymId::dynamicFF,     0xE52F },
    { { DYN_FORTE, DYN_FORTE, DYN_FORTE, 0, 0, 0 },                         3, SymId::dynamicFFF,    0xE530 },
    { { DYN_FORTE, DYN_FORTE, DYN_FORTE, DYN_FORTE, 0, 0 },                 4, SymId::dynamicFFFF,   0xE531 },
    { { DYN_FORTE, DYN_FORTE, DYN_FORTE, DYN_FORTE, DYN_FORTE, 0 },         5, SymId::dynamicFFFFF,  0xE532 },
    { { DYN_FORTE, DYN_FORTE, DYN_FORTE, DYN_FORTE, DYN_FORTE, DYN_FORTE }, 6, SymId::dynamicFFFFFF, 0xE533 },
    { { DYN_FORTE, DYN_PIANO, 0, 0, 0, 0 },                                 2, SymId::dynamicFortePiano,          0xE534 },
    { { DYN_FORTE, DYN_Z, 0, 0, 0, 0 },                                     2, SymId::dynamicForzando,            0xE535 },
    { { DYN_SFORZANDO, DYN_FORTE, 0, 0, 0, 0 },                             2, SymId::dynamicSforzando1,          0xE536 },
    { { DYN_SFORZANDO, DYN_FORTE, DYN_PIANO, 0, 0, 0 },                     3, SymId::dynamicSforzandoPiano,      0xE537 },
    { { DYN_SFORZANDO, DYN_FORTE, DYN_PIANO, DYN_PIANO, 0, 0 },             4, SymId::dynamicSforzandoPianissimo, 0xE538 },
    { { DYN_SFORZANDO, DYN_FORTE, DYN_Z, 0, 0, 0 },                         3, SymId::dynamicSforzato,            0xE539 },
    { { DYN_SFORZANDO, DYN_FORTE, DYN_Z, DYN_PIANO, 0, 0 },                 4, SymId::dynamicSforzatoPiano,       0xE53A },
    { { DYN_SFORZANDO, DYN_FORTE, DYN_FORTE, DYN_Z, 0, 0 },                 4, SymId::dynamicSforzatoFF,          0xE53B },
    { { DYN_RINFORZANDO, DYN_FORTE, 0, 0, 0, 0 },                           2, SymId::dynamicRinforzando1,        0xE53C },
    { { DYN_RINFORZANDO, DYN_FORTE, DYN_Z, 0, 0, 0 },                       3, SymId::dynamicRinforzando2,        0xE53D },
};

const DynamicLigatureEntry* findDynamicLigature(const String& text, size_t start, size_t length)
{
    if (length < 2 || length > 6) {
        return nullptr;
    }
    for (const DynamicLigatureEntry& entry : SMUFL_DYNAMIC_LIGATURES) {
        if (entry.length != length) {
            continue;
        }
        bool match = true;
        for (size_t k = 0; k < length; ++k) {
            if (text.at(start + k).unicode() != entry.components[k]) {
                match = false;
                break;
            }
        }
        if (match) {
            return &entry;
        }
    }
    return nullptr;
}
}

String Smufl::composeDynamicLigatures(const String& text,
                                      const std::function<bool(SymId, char32_t)>& hasGlyph,
                                      std::vector<DynamicLigatureRun>* foldedRuns)
{
    if (foldedRuns) {
        foldedRuns->clear();
    }
    if (text.size() < 2) {
        return text;
    }

    String result;
    bool changed = false;
    size_t copiedUntil = 0;

    size_t i = 0;
    const size_t n = text.size();
    while (i < n) {
        if (!isSingleDynamicLetter(text.at(i).unicode())) {
            ++i;
            continue;
        }

        const size_t runStart = i;
        while (i < n && isSingleDynamicLetter(text.at(i).unicode())) {
            ++i;
        }
        const size_t runLen = i - runStart;

        const DynamicLigatureEntry* entry = findDynamicLigature(text, runStart, runLen);
        if (!entry) {
            continue;
        }

        char32_t code = smuflCode(entry->symId);
        if (code == 0) {
            code = entry->code;
        }
        if (!hasGlyph || !hasGlyph(entry->symId, code)) {
            continue;
        }

        if (!changed) {
            result.reserve(n);
            if (runStart > 0) {
                result.append(text.left(runStart));
            }
            changed = true;
        } else if (runStart > copiedUntil) {
            result.append(text.mid(copiedUntil, runStart - copiedUntil));
        }

        result.append(Char(static_cast<char16_t>(code)));
        copiedUntil = i;

        if (foldedRuns) {
            foldedRuns->push_back({ runStart, runLen, entry->symId, code });
        }
    }

    if (!changed) {
        return text;
    }

    if (copiedUntil < n) {
        result.append(text.mid(copiedUntil));
    }
    return result;
}

bool Smufl::init()
{
    bool ok = loadGlyphNamesJson();

    return ok;
}

bool Smufl::loadGlyphNamesJson()
{
    File file(":/fonts/smufl/glyphnames.json");
    if (!file.open(IODevice::ReadOnly)) {
        LOGE() << "could not open glyph names JSON file.";
        return false;
    }

    std::string error;
    JsonObject glyphNamesJson = JsonDocument::fromJson(file.readAll(), &error).rootObject();
    file.close();

    if (!error.empty()) {
        LOGE() << "JSON parse error in glyph names file: " << error;
        return false;
    }

    IF_ASSERT_FAILED(!glyphNamesJson.empty()) {
        LOGE() << "Could not read glyph names JSON";
        return false;
    }

    for (size_t i = 0; i < s_symIdCodes.size(); ++i) {
        SymId sym = static_cast<SymId>(i);
        if (sym == SymId::noSym || sym == SymId::lastSym) {
            continue;
        }

        std::string name(SymNames::nameForSymId(sym).ascii());
        JsonObject symObj = glyphNamesJson.value(name).toObject();
        if (!symObj.isValid()) {
            continue;
        }

        bool ok;
        char32_t code = symObj.value("codepoint").toString().mid(2).toUInt(&ok, 16);
        if (ok) {
            s_symIdCodes[i].smuflCode = code;
        } else if (MScore::debugMode) {
            LOGD() << "could not read codepoint for glyph " << name;
        }

        char32_t alernativeCode = symObj.value("alternateCodepoint").toString().mid(2).toUInt(&ok, 16);
        if (ok) {
            s_symIdCodes[i].musicSymBlockCode = alernativeCode;
        } else if (MScore::debugMode) {
            LOGD() << "could not read alternate codepoint for glyph " << name;
        }
    }
    return true;
}

const std::map<String, std::vector<SymId> >& Smufl::smuflRanges()
{
    static std::map<String, std::vector<SymId> > ranges = readSmuflRangesJson();
    return ranges;
}

std::map<String, std::vector<SymId> > Smufl::readSmuflRangesJson()
{
    std::map<String, std::vector<SymId> > ranges;
    std::vector<SymId> allSymbols;

    File fi(":/fonts/smufl/ranges.json");
    if (!fi.open(IODevice::ReadOnly)) {
        LOGE() << "failed open: " << fi.filePath();
        return ranges;
    }

    std::string error;
    JsonObject o = JsonDocument::fromJson(fi.readAll(), &error).rootObject();
    if (!error.empty()) {
        LOGE() << "failed parse, err: " << error << ", file: " << fi.filePath();
        return ranges;
    }

    for (const std::string& s : o.keys()) {
        const JsonObject range = o.value(s).toObject();
        const String desc      = range.value("description").toString();
        const JsonArray glyphs = range.value("glyphs").toArray();

        if (glyphs.empty()) {
            continue;
        }
        std::vector<SymId> rangeSymbols;
        for (size_t i = 0; i < glyphs.size(); ++i) {
            String symName = glyphs.at(i).toString();
            SymId symId = SymNames::symIdByName(symName);
            if (symId != SymId::noSym) {
                rangeSymbols.push_back(symId);
                allSymbols.push_back(symId);
            }
        }
        ranges.insert({ desc, rangeSymbols });
    }

    ranges.insert({ String::fromAscii(SMUFL_ALL_SYMBOLS), allSymbols }); // TODO: make translatable as well as ranges.json

    return ranges;
}
