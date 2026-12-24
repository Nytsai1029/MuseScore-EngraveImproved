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

#include <array>
#include <memory>
#include <vector>

#include "global/types/string.h"

#include "draw/types/geometry.h"
#include "draw/types/painterpath.h"
#include "global/types/translatablestring.h"

#include "../types/types.h"

namespace mu::engraving {
//! What a definition is for, and so which item of the score can carry it
enum class SymbolKind : unsigned char {
    Symbol,     // Symbol: at a beat or on a note
    Line,       // TextLine, NoteLine: lasts from one beat to another
    Notehead,   // Note
    Shape       // MusicShape: lasts, and has a height (boxes, contours)
};

//! One drawn part of a symbol. All lengths are in spatium, y points down, and (0, 0) is the point
//! by which the symbol is attached
struct SymbolLayer {
    enum class Type : unsigned char {
        Glyph,
        Text,
        Path
    };

    Type type = Type::Glyph;
    PointF pos;
    double scale = 1.0;
    double angle = 0.0; // degrees, clockwise

    // Glyph
    String glyph; // SMuFL name
    String font;  // empty: the music font of the score. Of a text: empty is the font of staff text

    // Text
    String text;
    double fontSize = 10.0; // points, on a staff of the default size
    FontStyle fontStyle = FontStyle::Normal;

    // Path
    muse::draw::PainterPath path;
    double strokeWidth = 0.13; // 0: no outline
    bool filled = false;
};

using SymbolLayers = std::vector<SymbolLayer>;

//! How the line of a technique is drawn
struct SymbolLineBody {
    enum class Type : unsigned char {
        None,
        Single,
        Double,
        Glyphs, // a glyph repeated
        Profile // a filled band whose thickness follows a curve: a wedge, bow pressure
    };

    Type type = Type::Single;
    LineType dash = LineType::SOLID;
    double width = 0.15;
    double gap = 0.5; // between the lines of a double line
    String glyph;
    //! x: from 0 (the start) to 1 (the end), y: the thickness there
    std::vector<PointF> profile;
    //! Drawn in the middle of the line, which makes room for it: 2″. Where it stands along the line does not matter
    SymbolLayers middle;

    //! The first text of it
    String middleText() const;
    //! Another text in the place of this one, which looks as before; otherwise the layer itself. Without a text, there is none
    void setMiddleText(const SymbolLayer& layer);
    //! As it is typed: 2'' is two seconds, 2″
    static String withPrimes(const String& text);

    //! In order, and within the line
    static void normalizeProfile(std::vector<PointF>& profile);
    static double thicknessAt(const std::vector<PointF>& profile, double x);
};

struct SymbolLineCap {
    enum class Type : unsigned char {
        None,
        Arrow,
        OpenArrow,
        Hook,
        Layers // drawn like a symbol: glyphs, text
    };

    Type type = Type::None;
    double size = 1.0; // the length of an arrow head, or the height of a hook (negative: upwards)
    SymbolLayers layers;
};

//! The notehead of one note value, with the points where a stem is attached to it
struct SymbolHead {
    SymbolLayers layers;
    PointF stemUp;
    PointF stemDown;
};

struct SymbolShapeStyle {
    enum class Type : unsigned char {
        Box,
        Contour
    };

    Type type = Type::Box;
    double strokeWidth = 0.13;
    LineType dash = LineType::SOLID;
    double cornerRadius = 0.0;
    double padding = 0.75; // between a box and what it encloses
    double fillOpacity = 0.0; // 0: not filled

    //! What follows a box to tell how long it goes on is drawn with the body and the caps of the definition itself.
    //! Otherwise it is a plain arrow, or the line with this id: so it was in version 3 of the format
    bool hasOwnLine = false;
    String continuationLine;

    //! The contour a new shape starts with. x: from 0 to 1 over its length, y: in spatium from the top line of the staff
    std::vector<PointF> points;
    bool closed = false;
    bool curved = true;
};

//! A named symbol of the user: what it looks like, and how it behaves in the score.
//! Items of the score refer to it by its id, so all of them follow when it is changed.
//! A definition in a library is never modified: a changed one takes its place
struct SymbolDefinition {
    enum class Anchor : unsigned char {
        Beat,
        Note
    };

    static constexpr size_t HEAD_COUNT = 4; // by NoteHeadType: whole, half, quarter, breve

    String id;
    String copyOf; // the id of the different definition in another score which this one came from
    String name;
    String category;
    String description; // for the legend
    std::vector<String> words; // to type it in: "pont", "sul ponticello"

    SymbolKind kind = SymbolKind::Symbol;

    // How it behaves
    Anchor anchor = Anchor::Beat;
    PlacementV placement = PlacementV::ABOVE;
    AlignH align = AlignH::HCENTER;
    bool avoidsCollisions = true;
    double distance = 0.5; // from the staff and from what it avoids

    // The lines a technique uses when it lasts, and when it turns into another one. Empty: a plain one
    String durationLine;
    String transitionLine;

    // Symbol
    SymbolLayers layers;

    // Line
    SymbolLineBody body;
    SymbolLineCap startCap;
    SymbolLineCap endCap;

    // Notehead
    std::array<SymbolHead, HEAD_COUNT> heads;
    //! One head from the lowest to the highest note of the chord
    bool isCluster = false;

    // Shape
    SymbolShapeStyle shape;

    const SymbolHead& head(NoteHeadType type) const;

    //! Those that come with the app have English names in the file, and are shown in the language of the interface
    static constexpr char16_t BUILT_IN_PREFIX[] = u"builtin.";
    static constexpr char16_t PLAIN_PREFIX[] = u"plain."; // the lines that are used when a technique has none of its own
    muse::TranslatableString displayName() const;

    static String newId();
};

using SymbolDefinitionPtr = std::shared_ptr<const SymbolDefinition>;
}
