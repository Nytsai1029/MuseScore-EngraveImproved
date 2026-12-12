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
.pragma library

//! NOTE: What the dialog asks of the descriptions of the pages (EoPage, EoSection, EoOption):
//! which style values an option stands for, and whether an option is found by a search.
//! Pure JavaScript (no QML globals) so unit tests can evaluate it directly in QJSEngine.

//! NOTE: Bilingual music-engraving synonym groups (English <-> Simplified Chinese).
//! When any term in a group appears in an option's searchable text (including split Sid tokens),
//! the rest of the group is added so users can search freely in either English or Chinese.
var BILINGUAL_GROUPS = [
    ["ledger", "ledgerline", "加线"],
    ["autocut", "cut", "裁切", "截断", "避让"],
    ["beam", "beamlet", "符杠", "横梁", "短符杠"],
    ["slant", "slope", "斜率", "倾斜", "坡度"],
    ["stem", "符干", "音干"],
    ["flag", "hook", "符尾"],
    ["slur", "连音线", "圆滑线"],
    ["tie", "laissez", "延音线", "同音连线"],
    ["accidental", "sharp", "flat", "natural", "变音记号", "临时记号", "升降号"],
    ["cautionary", "courtesy", "提示性", "警告性"],
    ["clef", "谱号"],
    ["keysig", "key signature", "调号"],
    ["timesig", "time signature", "拍号"],
    ["barline", "bar", "小节线"],
    ["measure", "小节"],
    ["repeat", "反复"],
    ["volta", "房子", "反复跳越"],
    ["note", "notehead", "音符", "符头"],
    ["dot", "augmentation", "附点"],
    ["grace", "acciaccatura", "appoggiatura", "装饰音", "倚音"],
    ["rest", "mmrest", "multimeasure", "休止符", "多小节休止"],
    ["tuplet", "连音", "三连音"],
    ["arpeggio", "琶音"],
    ["tremolo", "震音", "轮音"],
    ["articulation", "ornament", "staccato", "accent", "演奏法", "装饰记号"],
    ["fermata", "延长号"],
    ["dynamic", "hairpin", "力度", "渐强", "渐弱"],
    ["fingering", "指法"],
    ["parenthes", "paren", "括号"],
    ["lyric", "歌词"],
    ["chord", "harmony", "和弦", "和弦标记"],
    ["fret", "fretboard", "指板", "品格"],
    ["figured", "figuredbass", "数字低音"],
    ["tab", "tablature", "六线谱"],
    ["ottava", "octave", "八度线", "八度"],
    ["pedal", "踏板"],
    ["trill", "颤音"],
    ["vibrato", "揉弦"],
    ["glissando", "gliss", "滑音"],
    ["bend", "推弦"],
    ["hammer", "pull", "tapping", "击弦", "勾弦", "点弦"],
    ["spacing", "distance", "padding", "clearance", "margin", "gap", "间距", "距离", "内距", "留白", "边距"],
    ["vertical", "垂直", "纵向"],
    ["horizontal", "水平", "横向"],
    ["staff", "staves", "谱表", "五线谱"],
    ["system", "谱行", "大谱表"],
    ["bracket", "brace", "连谱号", "大括号", "方括号"],
    ["header", "页眉"],
    ["footer", "页脚"],
    ["tempo", "速度"],
    ["rehearsal", "排练记号"],
    ["text", "文本", "文字"],
    ["font", "字体"],
    ["letterspacing", "tracking", "字距", "字间距"],
    ["linespacing", "行距", "行间距"],
    ["autoplace", "skyline", "collision", "自动定位", "自动排版", "碰撞", "避让"],
    ["width", "thickness", "粗细", "线宽", "宽度"],
    ["length", "长度"],
    ["height", "高度"],
    ["offset", "偏移"],
    ["align", "alignment", "对齐"],
    ["placement", "position", "位置", "方向"],
    ["size", "scale", "大小", "缩放", "尺寸"],
    ["color", "颜色"],
    ["frame", "边框", "方框"],
    ["page", "页面"]
]

//! NOTE: the words of a search text, in lower case
function words(text) {
    return String(text).toLowerCase().split(/\s+/).filter(function(word) {
        return word.length > 0
    })
}

//! NOTE: Bounded string-only memoization caches so per-keystroke filtering never re-scans
//! the 67 bilingual synonym groups or re-runs camelCase regexes across ~1,200 options.
//! IMPORTANT: Never store QObject / JS object keys in WeakMap/WeakSet here — in Qt 6.10 QV4,
//! WeakMapCtor::construct skips MemoryManager::registerWeakMap() when setProtoFromNewTarget()
//! succeeds, leaving dangling Heap::Base* pointers in ESTable::m_keys after GC (SIGSEGV on
//! re-opening the dialog), and QV4's ESTable is an O(N) linear scan anyway.
var _splitCache = Object.create(null)
var _splitCacheCount = 0
var _expandCache = Object.create(null)
var _expandCacheCount = 0

//! NOTE: splits camelCase, PascalCase, kebab-case and snake_case tokens while keeping the original token intact
function splitCamelCase(text) {
    if (!Boolean(text)) {
        return ""
    }
    var raw = String(text)
    var cached = _splitCache[raw]
    if (cached !== undefined) {
        return cached
    }

    var split = raw
        .replace(/([a-z0-9])([A-Z])/g, "$1 $2")
        .replace(/([A-Z]+)([A-Z][a-z])/g, "$1 $2")
        .replace(/[_-]+/g, " ")
    var result = split !== raw ? (raw + " " + split) : raw
    if (_splitCacheCount >= 2048) {
        _splitCache = Object.create(null)
        _splitCacheCount = 0
    }
    _splitCache[raw] = result
    ++_splitCacheCount
    return result
}

//! NOTE: expands normalized lowercase text with bilingual engraving synonyms (memoized by input text)
function expandSearchText(rawText) {
    if (!Boolean(rawText)) {
        return ""
    }
    var key = String(rawText)
    var cached = _expandCache[key]
    if (cached !== undefined) {
        return cached
    }

    var base = splitCamelCase(key).toLowerCase()
    if (!Boolean(base)) {
        return ""
    }

    var extras = []
    for (var i = 0; i < BILINGUAL_GROUPS.length; ++i) {
        var group = BILINGUAL_GROUPS[i]
        var matched = false
        for (var k = 0; k < group.length; ++k) {
            if (base.indexOf(group[k]) >= 0) {
                matched = true
                break
            }
        }
        if (matched) {
            for (var m = 0; m < group.length; ++m) {
                extras.push(group[m])
            }
        }
    }

    var expanded = extras.length > 0 ? (base + " " + extras.join(" ")) : base
    if (_expandCacheCount >= 4096) {
        _expandCache = Object.create(null)
        _expandCacheCount = 0
    }
    _expandCache[key] = expanded
    ++_expandCacheCount
    return expanded
}

function collectOptionSids(option, out) {
    if (!Boolean(option)) {
        return
    }

    if (option.kind === "grid") {
        var cells = option.cells
        for (var c = 0; Boolean(cells) && c < cells.length; ++c) {
            if (cells[c].kind !== "gap") {
                collectOptionSids(cells[c], out)
            }
        }
        return
    }

    if (Boolean(option.sid)) {
        out.push(option.sid)
    }

    var extra = option.extraSids
    for (var i = 0; Boolean(extra) && i < extra.length; ++i) {
        out.push(extra[i])
    }
}

//! NOTE: the names of the style values of an option; none for a picture or a paragraph
function optionSids(option) {
    var result = []
    collectOptionSids(option, result)
    return result
}

function sectionSids(section) {
    var result = []

    for (var i = 0; i < section.options.length; ++i) {
        collectOptionSids(section.options[i], result)
    }

    return result
}

function pageSids(page) {
    var result = []

    for (var i = 0; i < page.sections.length; ++i) {
        var options = page.sections[i].options
        for (var j = 0; j < options.length; ++j) {
            collectOptionSids(options[j], result)
        }
    }

    return result
}

function appendList(dst, list) {
    if (!Boolean(list)) {
        return
    }
    if (typeof list === "string") {
        dst.push(list)
        return
    }
    for (var i = 0; i < list.length; ++i) {
        if (Boolean(list[i])) {
            dst.push(list[i])
        }
    }
}

function joined(texts) {
    return texts.filter(function(text) {
        return Boolean(text)
    }).join(" ").toLowerCase()
}

//! NOTE: the text in which an option is searched: its own, split Sid tokens, bilingual synonyms,
//! the titles of its choices, and the titles/code/group of its section and page
function searchedText(option, section, page) {
    var texts = [
        option.fullTitle,
        option.hint,
        splitCamelCase(option.sid),
        section.title,
        page.title,
        splitCamelCase(page.code),
        page.group
    ]
    appendList(texts, option.keywords)
    appendList(texts, page.keywords)

    var extra = option.extraSids
    for (var e = 0; Boolean(extra) && e < extra.length; ++e) {
        texts.push(splitCamelCase(extra[e]))
    }

    if (Boolean(option.grid)) {
        texts.push(option.grid.hint)
        appendList(texts, option.grid.keywords)
    }

    var choices = option.choices
    for (var i = 0; Boolean(choices) && i < choices.length; ++i) {
        texts.push(choices[i].title)
    }

    var curves = option.curves
    for (var j = 0; Boolean(curves) && j < curves.length; ++j) {
        texts.push(curves[j].title)
        texts.push(splitCamelCase(curves[j].spanSid))
        texts.push(splitCamelCase(curves[j].heightSid))
        texts.push(splitCamelCase(curves[j].distanceSid))
    }

    return expandSearchText(joined(texts))
}

function hasAllWords(text, searchWords) {
    for (var i = 0; i < searchWords.length; ++i) {
        if (text.indexOf(searchWords[i]) < 0) {
            return false
        }
    }

    return true
}

//! NOTE: supports both EngravingOptionsModel (with modifiedCount()) and a precomputed { sid: true } lookup map
function hasModifiedSid(sids, model) {
    if (!Boolean(model)) {
        return false
    }
    if (typeof model.modifiedCount === "function") {
        return model.modifiedCount(sids) > 0
    }
    for (var i = 0; i < sids.length; ++i) {
        if (model[sids[i]]) {
            return true
        }
    }
    return false
}

//! NOTE: whether a grid is shown: it is if one of its cells is
function isGridShown(grid, section, page, searchWords, modifiedOnly, model) {
    for (var i = 0; i < grid.cells.length; ++i) {
        var cell = grid.cells[i]
        if (cell.kind !== "gap" && isOptionShown(cell, section, page, searchWords, modifiedOnly, model)) {
            return true
        }
    }
    return false
}

//! NOTE: whether an option with style values is shown: it is found by the search,
//! and, if only the changed values are wanted, one of its values is changed
function isOptionShown(option, section, page, searchWords, modifiedOnly, model) {
    if (!option.visible || !section.visible) {
        return false
    }

    if (option.kind === "grid") {
        return isGridShown(option, section, page, searchWords, modifiedOnly, model)
    }

    var sids = optionSids(option)
    if (sids.length === 0) {
        return false
    }

    if (searchWords.length > 0 && !hasAllWords(searchedText(option, section, page), searchWords)) {
        return false
    }

    return !modifiedOnly || hasModifiedSid(sids, model)
}

function shownOptionCount(section, page, searchWords, modifiedOnly, model) {
    var count = 0

    for (var i = 0; i < section.options.length; ++i) {
        if (isOptionShown(section.options[i], section, page, searchWords, modifiedOnly, model)) {
            ++count
        }
    }

    return count
}

function shownOptionCountOfPage(page, searchWords, modifiedOnly, model) {
    var count = 0

    for (var i = 0; i < page.sections.length; ++i) {
        count += shownOptionCount(page.sections[i], page, searchWords, modifiedOnly, model)
    }

    return count
}
