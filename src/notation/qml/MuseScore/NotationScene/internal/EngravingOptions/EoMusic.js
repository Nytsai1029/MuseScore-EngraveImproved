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

//! NOTE: Which music an option shows, and which option a page begins with

//! NOTE: the music of an option and the width its systems are laid out with, both of the object which gives the
//! music — the option itself, else its grid, its section, its page —, and whether it is shown on pages: as the
//! nearest of them which has a `previewScope` says
function musicInfoOf(option, section, page) {
    const grid = Boolean(option) ? option.grid : null
    const objects = [option, grid, section, page]

    const scopeOwner = objects.find(function(object) { return Boolean(object) && Boolean(object.previewScope) })
    const showsPage = Boolean(scopeOwner) && scopeOwner.previewScope === "page"

    for (const object of objects) {
        if (Boolean(object) && Boolean(object.music)) {
            const rawMusic = String(object.music)
            const contextsByName = {}
            if (Boolean(section) && Boolean(section.options)) {
                for (var i = 0; i < section.options.length; ++i) {
                    var candidate = section.options[i]
                    if (candidate.kind === "context" && Boolean(candidate.variable)) {
                        contextsByName[String(candidate.variable)] = candidate
                    }
                }
            }

            const variables = []
            const music = rawMusic.replace(/\$[A-Za-z][A-Za-z0-9_]*/g, function(token) {
                if (variables.indexOf(token) < 0) {
                    variables.push(token)
                }
                const context = contextsByName[token.slice(1)]
                if (!Boolean(context) || !Boolean(context.choices)) {
                    return ""
                }
                for (var j = 0; j < context.choices.length; ++j) {
                    if (context.choices[j].value === context.value) {
                        return Boolean(context.choices[j].music) ? String(context.choices[j].music) : ""
                    }
                }
                return ""
            })

            return {
                music: music,
                variables: variables,
                systemWidth: object.systemWidth || 0,
                showsPage: showsPage,
                fromSection: object === section
            }
        }
    }

    return { music: "", variables: [], systemWidth: 0, showsPage: false, fromSection: false }
}



//! NOTE: the style values which the picture of an option sets: those of the page, then of the section,
//! then of the grid (if the option is a cell of one), then of the option
function musicStyleOf(option, section, page) {
    var result = {}
    var grid = Boolean(option) ? option.grid : null

    var sources = [page, section, grid, option]
    for (var i = 0; i < sources.length; ++i) {
        var style = Boolean(sources[i]) ? sources[i].musicStyle : null
        for (var name in style) {
            result[name] = style[name]
        }
    }

    return result
}

//! NOTE: the units in which the value of a number option is shown, as a multiple of the stored units:
//! 100 for a percentage, `unitScale` for a value which is stored in finer units than it is shown in
function shownScale(option) {
    return Boolean(option) && option.percent ? 100 : (Boolean(option) ? (option.unitScale || 1.0) : 1.0)
}

//! NOTE: the stored value of a number option in the units in which it is shown
function toShown(option, stored) {
    return Number(stored) * shownScale(option)
}

//! NOTE: a value in the shown units of a number option in its stored units
function toStored(option, shown) {
    return Number(shown) / shownScale(option)
}

//! NOTE: the stored units of one shown unit of a number option; the handle of the preview uses it
//! to turn the shown min / max / step into the units of the style
function unitsPerShownUnit(option) {
    return 1.0 / shownScale(option)
}

//! NOTE: estimated pixel width of a segment title, counting CJK / fullwidth characters wider than Latin
function estimatedTitleWidth(text) {
    var s = String(text)
    var px = 0
    for (var i = 0; i < s.length; ++i) {
        var code = s.charCodeAt(i)
        px += (code >= 0x2E80 && code <= 0x9FFF) || (code >= 0xF900 && code <= 0xFAFF)
              || (code >= 0xFF00 && code <= 0xFFEF) ? 14 : 7.5
    }
    return px
}

//! NOTE: the width of a segment of an AtSegmented so that the longest title fits:
//! between the width of a short word and of a phrase
function segmentWidthFor(choices) {
    var widest = 0
    for (var i = 0; i < choices.length; ++i) {
        widest = Math.max(widest, estimatedTitleWidth(choices[i].title))
    }
    return Math.max(60, Math.min(180, Math.ceil(widest) + 22))
}

//! NOTE: what is added to the text of an option of kind "text" to see where it stands (the change marks it, also
//! when the text is empty); it is never shown itself. The tests add the same (engravingpreview_tests.cpp)
var TEXT_PROBE_SAMPLE = "Text"

//! NOTE: the value an option is shown with, when it is not a number (which takes an automatic step): of a
//! "choice", the choice after the current one, wrapping around (none when there is only one); of a "text", the
//! text with a sample added
function probeValueOf(option, styleItem) {
    if (Boolean(option) && option.kind === "text") {
        return (Boolean(styleItem) && styleItem.value !== undefined ? String(styleItem.value) : "") + TEXT_PROBE_SAMPLE
    }

    if (!Boolean(option) || option.kind !== "choice" || !Boolean(option.choices) || option.choices.length < 2) {
        return undefined
    }

    var current = Boolean(styleItem) ? styleItem.value : undefined
    var index = 0
    for (var i = 0; i < option.choices.length; ++i) {
        if (option.choices[i].value === current) {
            index = i
            break
        }
    }

    return option.choices[(index + 1) % option.choices.length].value
}

//! NOTE: the first option of a page which is a style value (including cells inside a leading EoGrid):
//! prefers an enabled option, falling back to the first visible one
function firstOption(page) {
    var fallback = null

    for (var i = 0; i < page.sections.length; ++i) {
        var section = page.sections[i]
        if (!section.visible) {
            continue
        }

        for (var k = 0; k < section.options.length; ++k) {
            var option = section.options[k]
            if (!option.visible) {
                continue
            }

            if (option.kind === "grid") {
                for (var c = 0; c < option.cells.length; ++c) {
                    var cell = option.cells[c]
                    if (cell.kind === "gap" || !cell.visible || !Boolean(cell.sid)) {
                        continue
                    }
                    if (cell.enabled) {
                        return { option: cell, section: section }
                    }
                    if (!fallback) {
                        fallback = { option: cell, section: section }
                    }
                }
            } else if (Boolean(option.sid)) {
                if (option.enabled) {
                    return { option: option, section: section }
                }
                if (!fallback) {
                    fallback = { option: option, section: section }
                }
            }
        }
    }

    return fallback
}
