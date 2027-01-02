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
#include <optional>
#include <vector>

#include "global/types/string.h"

#include "draw/types/color.h"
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

    enum class Frame : unsigned char {
        None,
        Box,
        RoundedBox,
        Circle
    };

    Type type = Type::Glyph;
    PointF pos;
    double scale = 1.0;
    double angle = 0.0; // degrees, clockwise
    bool isMirrored = false; // left becomes right, before it is turned
    std::optional<Color> color; // otherwise the one of the symbol

    // Glyph
    String glyph; // SMuFL name
    String font;  // empty: the music font of the score. Of a text: empty is the font of staff text

    // Text
    String text;
    double fontSize = 10.0; // points, on a staff of the default size
    FontStyle fontStyle = FontStyle::Normal;
    double letterSpacing = 0.0; // percent of the width of a letter
    Frame frame = Frame::None;
    double framePadding = 0.35;
    double frameWidth = 0.1;

    // Path
    muse::draw::PainterPath path;
    double strokeWidth = 0.13; // 0: no outline
    bool filled = false;
    LineType dash = LineType::SOLID;
    bool hasRoundEnds = true;
    bool hasRoundCorners = true;
};

using SymbolLayers = std::vector<SymbolLayer>;

//! How the line of a technique is drawn
struct SymbolLineBody {
    enum class Type : unsigned char {
        None,
        Single,
        Double, // or more of them
        Glyphs, // a glyph repeated
        Profile, // a filled band whose thickness follows a curve: a wedge, bow pressure
        Wave    // its height follows the same curve
    };

    enum class WaveForm : unsigned char {
        Round,
        Pointed,
        Square
    };

    enum class MiddlePlace : unsigned char {
        InLine,
        Above,
        Below
    };

    static constexpr int MAX_LINES = 5;

    Type type = Type::Single;
    LineType dash = LineType::SOLID;
    double width = 0.15;
    double dashLength = 0.0; // 0: by the width of the line
    double dashGap = 0.0;
    bool hasRoundEnds = false; // its dashes too
    double gap = 0.5; // between the lines of a double line
    int lineCount = 2; // of a double line
    String glyph;
    double glyphScale = 1.0;
    double glyphGap = 0.0;
    WaveForm waveForm = WaveForm::Round;
    double waveLength = 1.0;
    //! x: from 0 (the start) to 1 (the end), y: the thickness there, or the height of the wave
    std::vector<PointF> profile;
    //! Drawn in the middle of the line, which makes room for it: 2″. Where it stands along the line does not matter
    SymbolLayers middle;
    MiddlePlace middlePlace = MiddlePlace::InLine;
    double middleAt = 0.5; // from 0 (the start) to 1 (the end)
    double middleGap = 0.4;

    bool hasProfile() const { return type == Type::Profile || type == Type::Wave; }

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
        Layers, // drawn like a symbol: glyphs, text
        HalfArrow,
        Circle,
        Square,
        Diamond,
        Bar
    };

    static constexpr double ARROW_WIDTH = 0.8;
    static constexpr double LAYERS_GAP = 0.3; // in addition to the gap, between what is drawn and the line

    Type type = Type::None;
    double size = 1.0; // along the line. Of a hook or a bar the height (a hook can be negative: upwards)
    double width = ARROW_WIDTH; // across the line, as a part of the size
    bool isFilled = true;
    double notch = 0.0; // how far the back of an arrow goes in, as a part of its size
    double strokeWidth = 0.0; // of its lines. 0: as the line itself
    double gap = 0.0; // between the line and its end. Negative: the line goes into a drawing
    double slant = 0.0; // of a hook: degrees, outwards
    bool isLower = false; // the side of a half arrow
    SymbolLayers layers;

    //! For the start: also where the line goes on in another system
    bool isRepeated = false;
    bool isRepeatedInBrackets = true;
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
    double dashLength = 0.0; // 0: by the width of the line
    double dashGap = 0.0;
    double padding = 0.75; // between a box and what it encloses
    std::optional<double> verticalPadding; // otherwise the same
    double fillOpacity = 0.0; // 0: not filled
    std::optional<Color> fillColor; // otherwise the one of the line

    // The sides of a box
    bool hasLeft = true;
    bool hasTop = true;
    bool hasRight = true;
    bool hasBottom = true;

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
    //! Unless the item in the score has a color of its own. Otherwise that of the other music
    std::optional<Color> color;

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
