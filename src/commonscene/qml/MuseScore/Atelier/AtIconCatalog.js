/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited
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

var FRAME = "M 4.25 2.75 h 7.5 a 2.5 2.5 0 0 1 2.5 2.5 v 5.5 a 2.5 2.5 0 0 1 -2.5 2.5 h -7.5 a 2.5 2.5 0 0 1 -2.5 -2.5 v -5.5 a 2.5 2.5 0 0 1 2.5 -2.5 z"

// Shared singleton catalog so AtIcon instances never allocate per-instance dictionaries.
// Identical-style subpaths are merged into a single SVG path string so every icon uses <= 2 ShapePaths.
var ICONS = {
    "sidebar-left": [{ d: FRAME + " M 6 3 v 10" }],
    "sidebar-right": [{ d: FRAME + " M 10 3 v 10" }],
    "home": [{ d: "M 2.5 7.2 L 8 2.6 l 5.5 4.6 V 13 a 0.9 0.9 0 0 1 -0.9 0.9 H 9.8 v -3.6 H 6.2 v 3.6 H 3.4 a 0.9 0.9 0 0 1 -0.9 -0.9 z" }],
    "dots": [{ d: "M 2.1 8 a 1.3 1.3 0 1 0 2.6 0 a 1.3 1.3 0 1 0 -2.6 0 z M 6.7 8 a 1.3 1.3 0 1 0 2.6 0 a 1.3 1.3 0 1 0 -2.6 0 z M 11.3 8 a 1.3 1.3 0 1 0 2.6 0 a 1.3 1.3 0 1 0 -2.6 0 z", fill: true }],
    "mixer": [{ d: "M 4 2.6 v 10.8 M 8 2.6 v 10.8 M 12 2.6 v 10.8" },
              { d: "M 2.7 9.4 h 2.6 M 6.7 5.4 h 2.6 M 10.7 10.8 h 2.6", w: 2.6 }],
    "rewind": [{ d: "M 4 3.6 v 8.8" },
               { d: "M 12.4 3.9 v 8.2 L 6.3 8 z", fill: true, stroke: true }],
    "play": [{ d: "M 5.2 3.4 v 9.2 L 12.6 8 z", fill: true, stroke: true }],
    "pause": [{ d: "M 5.6 3.6 v 8.8 M 10.4 3.6 v 8.8", w: 2.2 }],
    "loop": [{ d: "M 3 7.5 v -0.7 A 2.8 2.8 0 0 1 5.8 4 H 12 M 10.2 2.2 L 12 4 l -1.8 1.8 M 13 8.5 v 0.7 a 2.8 2.8 0 0 1 -2.8 2.8 H 4 M 5.8 13.8 L 4 12 l 1.8 -1.8" }],
    "metronome": [{ d: "M 5.7 2.8 h 4.6 l 2.5 10.4 H 3.2 z M 8 10.2 l 3.2 -6.3 M 4 10.2 h 8" }],
    "undo": [{ d: "M 5.5 3.2 L 2.8 5.9 l 2.7 2.7 M 3 5.9 h 6.2 a 3.6 3.6 0 0 1 0 7.2 H 6.5" }],
    "redo": [{ d: "M 10.5 3.2 l 2.7 2.7 l -2.7 2.7 M 13 5.9 H 6.8 a 3.6 3.6 0 0 0 0 7.2 h 2.7" }],
    "chevron-down": [{ d: "M 5 6.6 L 8 9.6 l 3 -3" }],
    "chevron-up": [{ d: "M 5 9.4 L 8 6.4 l 3 3" }],
    "chevron-right": [{ d: "M 6.6 5 L 9.6 8 l -3 3" }],
    "chevron-left": [{ d: "M 9.4 5 L 6.4 8 l 3 3" }],
    "check": [{ d: "M 3.2 8.3 L 6.4 11.5 L 12.8 4.7" }],
    "search": [{ d: "M 2.8 7 a 4.2 4.2 0 1 0 8.4 0 a 4.2 4.2 0 1 0 -8.4 0 z M 10.2 10.2 L 13.5 13.5" }],
    "plus": [{ d: "M 8 3.2 v 9.6 M 3.2 8 h 9.6" }],
    "minus": [{ d: "M 3.5 8 h 9" }],
    "close": [{ d: "M 4.2 4.2 l 7.6 7.6 M 11.8 4.2 l -7.6 7.6" }],
    "trash": [{ d: "M 3 4.4 H 13 M 6.2 4.2 V 3.1 a 0.8 0.8 0 0 1 0.8 -0.8 H 9 a 0.8 0.8 0 0 1 0.8 0.8 V 4.2 M 4.2 4.6 L 4.8 12.6 a 1.1 1.1 0 0 0 1.1 1 H 10.1 a 1.1 1.1 0 0 0 1.1 -1 L 11.8 4.6 M 6.7 7 V 11 M 9.3 7 V 11" }],
    "pencil": [{ d: "M 10.9 2.6 l 2.5 2.5 l -7.8 7.8 l -3.1 0.6 l 0.6 -3.1 z M 9.6 3.9 l 2.5 2.5" }],
    "eye": [{ d: "M 1.8 8 C 3.3 5.3 5.4 3.8 8 3.8 C 10.6 3.8 12.7 5.3 14.2 8 C 12.7 10.7 10.6 12.2 8 12.2 C 5.4 12.2 3.3 10.7 1.8 8 z M 6 8 a 2 2 0 1 0 4 0 a 2 2 0 1 0 -4 0 z" }],
    "flip": [{ d: "M 5 13 V 3.5 M 2.8 5.7 L 5 3.5 l 2.2 2.2 M 11 3 v 9.5 M 8.8 10.3 L 11 12.5 l 2.2 -2.2" }],
    "flip-vertical": [{ d: "M 5 12.8 V 3.2 M 2.7 5.5 L 5 3.2 L 7.3 5.5 M 11 3.2 V 12.8 M 8.7 10.5 L 11 12.8 L 13.3 10.5" }],
    "arrow-left": [{ d: "M 13 8 H 3.5 M 7 4.2 L 3.2 8 L 7 11.8" }],
    "arrow-up": [{ d: "M 8 13 V 3.5 M 4.2 7 L 8 3.2 L 11.8 7" }],
    "arrow-down": [{ d: "M 8 3 v 9.5 M 4.2 9 L 8 12.8 L 11.8 9" }],
    "arrow-right": [{ d: "M 3 8 h 9.5 M 9 4.2 L 12.8 8 L 9 11.8" }],
    "reset": [{ d: "M 4.3 4.6 A 4.8 4.8 0 1 1 3.2 8 M 4.6 1.9 v 2.9 H 1.7" }],
    "stretch-less": [{ d: "M 1.8 8 h 4.4 M 4.2 6 l 2 2 l -2 2 M 14.2 8 H 9.8 M 11.8 6 l -2 2 l 2 2" }],
    "stretch-more": [{ d: "M 6.6 8 H 2.2 M 4.2 6 l -2 2 l 2 2 M 9.4 8 h 4.4 M 11.8 6 l 2 2 l -2 2" }],
    "tighten": [{ d: "M 1.8 3.2 V 12.8 M 14.2 3.2 V 12.8 M 1.8 8 H 6.7 M 4.7 5.9 L 6.7 8 L 4.7 10.1 M 14.2 8 H 9.3 M 11.3 5.9 L 9.3 8 L 11.3 10.1" }],
    "widen": [{ d: "M 6.6 3.2 V 12.8 M 9.4 3.2 V 12.8 M 6.6 8 H 1.8 M 3.9 5.9 L 1.8 8 L 3.9 10.1 M 9.4 8 H 14.2 M 12.1 5.9 L 14.2 8 L 12.1 10.1" }],
    "space-less": [{ d: "M 3.2 3.5 v 9 M 13.2 8 H 6.5 M 9.1 5.4 L 6.5 8 l 2.6 2.6" }],
    "space-more": [{ d: "M 3.2 3.5 v 9 M 6.5 8 h 6.7 M 10.6 5.4 L 13.2 8 l -2.6 2.6" }],
    "space-evenly": [{ d: "M 2.4 3.2 V 12.8 M 8 3.2 V 12.8 M 13.6 3.2 V 12.8 M 4.3 8 H 6.1 M 9.9 8 H 11.7" }],
    "print": [{ d: "M 4.5 6 V 2.5 h 7 V 6 M 4.5 11.5 H 3 a 1 1 0 0 1 -1 -1 V 7 a 1 1 0 0 1 1 -1 h 10 a 1 1 0 0 1 1 1 v 3.5 a 1 1 0 0 1 -1 1 h -1.5 M 4.5 9.5 h 7 v 4 h -7 z" }],
    "export": [{ d: "M 8 2.5 V 10 M 5 5.5 l 3 -3 l 3 3 M 3 9.5 v 3 a 1 1 0 0 0 1 1 h 8 a 1 1 0 0 0 1 -1 v -3" }],
    "popout": [{ d: "M 7.5 3.2 H 4.2 a 1.5 1.5 0 0 0 -1.5 1.5 v 7.1 a 1.5 1.5 0 0 0 1.5 1.5 h 7.1 a 1.5 1.5 0 0 0 1.5 -1.5 V 8.5 M 7.8 8.2 L 13.3 2.7 M 9.6 2.7 H 13.3 V 6.4" }],
    "cloud-up": [{ d: "M 4.6 12.4 a 3 3 0 0 1 -0.4 -5.9 a 4 4 0 0 1 7.7 1 a 2.5 2.5 0 0 1 -0.4 4.9 M 8 13.6 V 8.4 M 6 10.2 l 2 -2 l 2 2" }],
    "audio": [{ d: "M 3 6.5 v 3 M 5.5 4.5 v 7 M 8 2.8 v 10.4 M 10.5 5 v 6 M 13 6.8 v 2.4" }],
    "window": [{ d: "M 3.8 5 h 5.4 a 1.3 1.3 0 0 1 1.3 1.3 v 5.4 a 1.3 1.3 0 0 1 -1.3 1.3 H 3.8 a 1.3 1.3 0 0 1 -1.3 -1.3 V 6.3 A 1.3 1.3 0 0 1 3.8 5 z M 5.6 5 V 3.8 a 1.3 1.3 0 0 1 1.3 -1.3 h 5.3 a 1.3 1.3 0 0 1 1.3 1.3 v 5.3 a 1.3 1.3 0 0 1 -1.3 1.3 h -1.7" }],
    "concert-pitch": [{ d: "M 5.5 2.2 v 4.3 a 2.5 2.5 0 0 0 5 0 V 2.2 M 8 9 v 4.8" }],
    "restart": [{ d: "M 12.8 8 a 4.8 4.8 0 1 1 -1.4 -3.4 M 11.6 1.9 v 2.9 H 8.7" }],
    "gear": [{ d: "M 8 5.6 a 2.4 2.4 0 1 0 0 4.8 a 2.4 2.4 0 1 0 0 -4.8 z M 8 1.8 v 1.6 M 8 12.6 v 1.6 M 1.8 8 h 1.6 M 12.6 8 h 1.6 M 3.6 3.6 l 1.1 1.1 M 11.3 11.3 l 1.1 1.1 M 3.6 12.4 l 1.1 -1.1 M 11.3 4.7 l 1.1 -1.1" }],
    "warning": [{ d: "M 8 2.2 L 14 13.3 H 2 z M 8 6.1 v 3.0" },
                { d: "M 7.25 11.2 a 0.75 0.75 0 1 0 1.5 0 a 0.75 0.75 0 1 0 -1.5 0 z", fill: true }],
    "grid": [{ d: "M 3.4 2.4 h 2.2 a 1 1 0 0 1 1 1 v 2.2 a 1 1 0 0 1 -1 1 h -2.2 a 1 1 0 0 1 -1 -1 v -2.2 a 1 1 0 0 1 1 -1 z M 10.4 2.4 h 2.2 a 1 1 0 0 1 1 1 v 2.2 a 1 1 0 0 1 -1 1 h -2.2 a 1 1 0 0 1 -1 -1 v -2.2 a 1 1 0 0 1 1 -1 z M 3.4 9.4 h 2.2 a 1 1 0 0 1 1 1 v 2.2 a 1 1 0 0 1 -1 1 h -2.2 a 1 1 0 0 1 -1 -1 v -2.2 a 1 1 0 0 1 1 -1 z M 10.4 9.4 h 2.2 a 1 1 0 0 1 1 1 v 2.2 a 1 1 0 0 1 -1 1 h -2.2 a 1 1 0 0 1 -1 -1 v -2.2 a 1 1 0 0 1 1 -1 z" }],
    "list": [{ d: "M 6 4 H 13.4 M 6 8 H 13.4 M 6 12 H 13.4" },
             { d: "M 2.2 4 a 0.9 0.9 0 1 0 1.8 0 a 0.9 0.9 0 1 0 -1.8 0 z M 2.2 8 a 0.9 0.9 0 1 0 1.8 0 a 0.9 0.9 0 1 0 -1.8 0 z M 2.2 12 a 0.9 0.9 0 1 0 1.8 0 a 0.9 0.9 0 1 0 -1.8 0 z", fill: true }],
    "scores": [{ d: "M 6.0 11.3 V 4.0 L 12.6 2.7 V 10.1" },
               { d: "M 2.72 12.35 a 1.9 1.35 -20 1 0 3.57 -1.30 a 1.9 1.35 -20 1 0 -3.57 1.30 z M 9.22 11.15 a 1.9 1.35 -20 1 0 3.57 -1.30 a 1.9 1.35 -20 1 0 -3.57 1.30 z", fill: true }],
    "font": [{ d: "M 3.8 13 L 8 2.8 L 12.2 13 M 5.25 9.5 H 10.75 M 2.8 13 H 4.8 M 11.2 13 H 13.2" }],
    "plugins": [{ d: "M 4.4 13.0 H 10.4 a 1.2 1.2 0 0 0 1.2 -1.2 V 10.2 a 1.6 1.6 0 1 0 0 -2.8 V 5.8 a 1.2 1.2 0 0 0 -1.2 -1.2 H 8.8 a 1.6 1.6 0 1 0 -2.8 0 H 4.4 a 1.2 1.2 0 0 0 -1.2 1.2 V 11.8 a 1.2 1.2 0 0 0 1.2 1.2 z" }],
    "sliders": [{ d: "M 2.2 4 H 4.0 M 7.0 4 H 13.8 M 4.0 4 a 1.5 1.5 0 1 0 3 0 a 1.5 1.5 0 1 0 -3 0 z M 2.2 8 H 9.0 M 12.0 8 H 13.8 M 9.0 8 a 1.5 1.5 0 1 0 3 0 a 1.5 1.5 0 1 0 -3 0 z M 2.2 12 H 5.0 M 8.0 12 H 13.8 M 5.0 12 a 1.5 1.5 0 1 0 3 0 a 1.5 1.5 0 1 0 -3 0 z" }],
    "code": [{ d: "M 5.2 4.8 L 2.2 8 L 5.2 11.2 M 10.8 4.8 L 13.8 8 L 10.8 11.2 M 9.2 3.2 L 6.8 12.8" }],
    "page-setup": [{ d: "M 4.4 2 H 9.6 L 12.8 5.2 V 12.8 a 1.2 1.2 0 0 1 -1.2 1.2 H 4.4 a 1.2 1.2 0 0 1 -1.2 -1.2 V 3.2 a 1.2 1.2 0 0 1 1.2 -1.2 z M 9.6 2 V 5.2 H 12.8 M 5.6 8.2 H 10.4 M 5.6 10.8 H 8.8" }],
    "staff-spacing": [{ d: "M 2.5 2.8 H 13.5 M 2.5 13.2 H 13.5 M 8 5.2 V 10.8 M 5.8 7.1 L 8 5.0 L 10.2 7.1 M 5.8 8.9 L 8 11.0 L 10.2 8.9" }],
    "barlines": [{ d: "M 3.45 6 a 1.15 1.15 0 1 0 2.3 0 a 1.15 1.15 0 1 0 -2.3 0 z M 3.45 10 a 1.15 1.15 0 1 0 2.3 0 a 1.15 1.15 0 1 0 -2.3 0 z M 11.7 1.9 h 1.2 a 0.6 0.6 0 0 1 0.6 0.6 v 11.0 a 0.6 0.6 0 0 1 -0.6 0.6 h -1.2 a 0.6 0.6 0 0 1 -0.6 -0.6 v -11.0 a 0.6 0.6 0 0 1 0.6 -0.6 z", fill: true },
                 { d: "M 8.4 2.6 V 13.4", w: 1.4 }],
    "breaks": [{ d: "M 12.2 3.4 V 8.6 a 1.6 1.6 0 0 1 -1.6 1.6 H 3.8 M 6.4 7.6 L 3.6 10.2 L 6.4 12.8" }],
    "layout-frame": [{ d: "M 2.6 5.8 V 3.8 a 1.2 1.2 0 0 1 1.2 -1.2 H 5.8 M 10.2 2.6 H 12.2 a 1.2 1.2 0 0 1 1.2 1.2 V 5.8 M 13.4 10.2 V 12.2 a 1.2 1.2 0 0 1 -1.2 1.2 H 10.2 M 5.8 13.4 H 3.8 a 1.2 1.2 0 0 1 -1.2 -1.2 V 10.2 M 5.6 6.8 H 10.4 M 5.6 9.4 H 8.8" }],
    "engraving-lines": [{ d: "M 2.4 5.2 H 12.6 V 8.4 M 2.4 11.4 Q 4.2 9.4 6.0 11.4 T 9.6 11.4 T 13.4 11.4" }],
    "lock": [{ d: "M 4.4 7.2 H 11.6 a 1.2 1.2 0 0 1 1.2 1.2 V 12.4 a 1.2 1.2 0 0 1 -1.2 1.2 H 4.4 a 1.2 1.2 0 0 1 -1.2 -1.2 V 8.4 a 1.2 1.2 0 0 1 1.2 -1.2 z M 5.5 7.2 V 5.3 a 2.5 2.5 0 0 1 5 0 V 7.2" }]
}

function partsFor(name) {
    if (!name) {
        return null
    }
    return ICONS[name] || null
}
