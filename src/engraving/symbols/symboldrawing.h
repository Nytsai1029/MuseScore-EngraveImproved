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

#include <memory>

#include "draw/painter.h"

#include "../infrastructure/shape.h"

#include "symboldefinition.h"

namespace mu::engraving {
class EngravingItem;
class IEngravingFont;
class MStyle;
class Symbol;

//! Where a line of the user runs: a part of it in one system, or all of it
struct SymbolLineGeometry {
    PointF start;
    PointF end;
    double from = 0.0; // which part of the whole line this is
    double to = 1.0;
    bool hasStartCap = true;
    bool hasEndCap = true;
    bool isContinued = false; // from another system: the start can be repeated
    bool isBelow = false; // hooks point to the staff
    String text; // in its middle, instead of the one that the definition has there

    double length() const;
};

//! Where a shape runs in one system
struct SymbolShapeGeometry {
    // Box
    RectF box;
    bool hasBox = false; // otherwise only its continuation is here
    bool hasLeft = true; // no edge where it goes on in another system
    bool hasRight = true;
    SymbolLineGeometry continuation;
    bool hasContinuation = false;
    double heightToLastStaff = 0.0; // which the box has already, of the distance between its staves

    // Contour
    std::vector<PointF> points; // the ones it is made by, all of them
    std::vector<std::vector<PointF> > strokes;
    std::vector<PointF> fill;
};

//! Draws the layers of a symbol, and tells what space they take. For the score as well as for
//! previews, where there is no item of the score
class SymbolDrawing
{
public:
    struct Params {
        std::shared_ptr<IEngravingFont> font; // the music font of the score
        String textFont;
        double spatium = 0.0;
        //! What an item is drawn with that is not selected and has no color of its own. Only then the colors of the
        //! symbol are shown. Nothing: always
        std::optional<Color> plainColor;
        bool isInverted = false;
    };

    static Params params(const EngravingItem* item);
    static Params params(const MStyle& style, double spatium);

    //! \p color: what the item is drawn with
    static Color colorOf(const std::optional<Color>& own, const Params& params, const Color& color);

    static RectF layerBBox(const SymbolLayer& layer, const Params& params);
    static Shape shape(const SymbolLayers& layers, const Params& params, const EngravingItem* item = nullptr);
    static void draw(const SymbolLayers& layers, const Params& params, muse::draw::Painter* painter, const Color& color);
    static Shape shapeShape(const SymbolDefinition& definition, const SymbolShapeGeometry& geometry, const SymbolDefinition& continuation,
                            const Params& params, const EngravingItem* item = nullptr);
    //! What is filled of it, in narrow columns
    static Shape filledArea(const SymbolDefinition& definition, const SymbolShapeGeometry& geometry, double columnWidth,
                            const EngravingItem* item = nullptr);
    static void drawShape(const SymbolDefinition& definition, const SymbolShapeGeometry& geometry, const SymbolDefinition& continuation,
                          const Params& params, muse::draw::Painter* painter, const Color& color);
    //! What follows a box if it has no line of its own for that: an arrow
    static const SymbolDefinitionPtr& plainContinuation();
    //! For a picture of the shape without any music. A contour starts at the upper left corner of the area
    static SymbolShapeGeometry sampleGeometry(const SymbolShapeStyle& style, const RectF& area, double continuationLength, double spatium);

    //! The outline of a contour in short straight pieces: through all of its points, smoothly or not
    static std::vector<PointF> contourCurve(const std::vector<PointF>& points, bool isClosed, bool isCurved);
    //! The pieces of a line, and of the area within one, that are between two values of x
    static std::vector<std::vector<PointF> > cutToRange(const std::vector<PointF>& line, double from, double to);
    static std::vector<PointF> cutAreaToRange(const std::vector<PointF>& outline, double from, double to);

    //! A notehead lies with its left edge at x = 0, and with its middle at y = 0
    static RectF headBBox(const SymbolHead& head, const Params& params);
    //! \p height: how far the lowest note of a cluster is below the one that shows it. What is drawn below the
    //! middle of the head goes down there, so its ends keep their form
    static void drawHead(const SymbolHead& head, double height, const Params& params, muse::draw::Painter* painter, const Color& color);

    //! A definition of any kind by itself: a piece of a line, a small shape, the head of a quarter note
    static Shape definitionShape(const SymbolDefinition& definition, const Params& params, const EngravingItem* item = nullptr);
    static void drawDefinition(const SymbolDefinition& definition, const Params& params, muse::draw::Painter* painter, const Color& color);

    //! A symbol of the score, with its own size and rotation. A placeholder if its definition is missing
    static Shape symbolShape(const Symbol* symbol);
    static void drawSymbol(const Symbol* symbol, muse::draw::Painter* painter);

    //! A text for the middle of a line, level with it
    static SymbolLayer middleText(const String& text, const Params& params);

    //! What a line beside the symbol should be level with: the middle of small letters, or of the drawing
    static double opticalCenterY(const SymbolLayers& layers, const Params& params);

    //! The profile is the one of the definition unless there is another one
    static Shape lineShape(const SymbolDefinition& definition, const SymbolLineGeometry& line, const Params& params,
                           const std::vector<PointF>& profile = {}, const EngravingItem* item = nullptr);
    static void drawLine(const SymbolDefinition& definition, const SymbolLineGeometry& line, const Params& params,
                         muse::draw::Painter* painter, const Color& color, const std::vector<PointF>& profile = {});

    //! Where the parts of a line are that runs along the x axis. What is not there has no size
    struct LineParts {
        RectF start;
        RectF body;
        RectF middle;
        RectF end;
        // From where the layers are in the definition to where they are on the line
        PointF startOffset;
        PointF middleOffset;
        PointF endOffset;
    };
    static LineParts lineParts(const SymbolDefinition& definition, const SymbolLineGeometry& line, const Params& params);

    //! A path of a layer in the units of the canvas
    static muse::draw::PainterPath scaledPath(const muse::draw::PainterPath& path, double scale);

private:
    //! What is in the middle of a line, where it is drawn, and the parts of the body beside it
    struct Middle {
        SymbolLayers layers;
        std::vector<std::pair<double, double> > pieces;
    };
    static Middle middleOf(const SymbolLineBody& body, const SymbolLineGeometry& line, double x1, double x2, const Params& params);

    //! Stands for a symbol whose definition is missing: on the screen only
    static RectF placeholder(double spatium);
    static void drawPlaceholder(double spatium, muse::draw::Painter* painter, const Color& color);

    //! The box without the position and the rotation of the layer
    static RectF contentBBox(const SymbolLayer& layer, const Params& params);
    //! What is at an end of the line, where it is drawn on a line along the x axis
    struct End {
        SymbolLayers layers;
        double length = 0.0; // of the line, which it takes from the body
    };
    static End startOf(const SymbolDefinition& definition, const SymbolLineGeometry& line, const Params& params);
    static End endOf(const SymbolDefinition& definition, const SymbolLineGeometry& line, const Params& params);
    static End endOf(const SymbolLineCap& cap, const SymbolLineBody& body, bool isStart, bool isBelow, double x, const Params& params);
    static SymbolLineGeometry sampleLine(const SymbolDefinition& definition, const Params& params);
    //! From the middle of the line
    static double bodyHalfHeight(const SymbolLineBody& body, double thickness, const Params& params);
    static void drawBody(const SymbolLineBody& body, const std::vector<PointF>& profile, const SymbolLineGeometry& line, double x1,
                         double x2, const Params& params, muse::draw::Painter* painter, const Color& color);
    static void drawContent(const SymbolLayer& layer, const Params& params, muse::draw::Painter* painter,
                            const Color& color);
};
}
