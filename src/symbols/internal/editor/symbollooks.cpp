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
#include "symbollooks.h"

#include <algorithm>

#include "engraving/dom/mscore.h"
#include "engraving/style/defaultstyle.h"
#include "engraving/symbols/symboldrawing.h"
#include "engraving/symbols/symbollineends.h"
#include "engraving/symbols/symbolpath.h"

using namespace mu::symbols;
using namespace mu::engraving;
using namespace muse;

using BodyType = SymbolLineBody::Type;
using CapType = SymbolLineCap::Type;

static constexpr char16_t NEW_TEXT[] = u"abc";

static SymbolLayers newText()
{
    return { SymbolDrawing::middleText(NEW_TEXT, SymbolDrawing::params(DefaultStyle::defaultStyle(), SPATIUM20)) };
}

//---------------------------------------------------------
//   The line
//---------------------------------------------------------

SymbolLooks::Line SymbolLooks::lineLook(const SymbolLineBody& body)
{
    switch (body.type) {
    case BodyType::None: return Line::None;
    case BodyType::Single:
        return body.dash == LineType::DASHED ? Line::Dashed : body.dash == LineType::DOTTED ? Line::Dotted : Line::Solid;
    case BodyType::Double: return Line::Parallel;
    case BodyType::Glyphs: return Line::Glyphs;
    case BodyType::Profile: return Line::Thickness;
    case BodyType::Wave:
        return body.waveForm == SymbolLineBody::WaveForm::Round ? Line::Wavy
               : body.waveForm == SymbolLineBody::WaveForm::Pointed ? Line::Zigzag : Line::SquareWave;
    }
    return Line::None;
}

void SymbolLooks::setLineLook(SymbolLineBody& body, Line look)
{
    static const std::vector<PointF> EVEN_WAVE { PointF(0.0, 0.8), PointF(1.0, 0.8) };
    static const std::vector<PointF> WEDGE { PointF(0.0, 0.0), PointF(1.0, 1.0) };

    auto setWave = [&body](SymbolLineBody::WaveForm form) {
        if (body.type != BodyType::Wave) {
            body.profile = EVEN_WAVE;
        }
        body.type = BodyType::Wave;
        body.waveForm = form;
    };

    switch (look) {
    case Line::None:
        body.type = BodyType::None;
        break;
    case Line::Solid:
    case Line::Dashed:
    case Line::Dotted:
        body.type = BodyType::Single;
        body.dash = look == Line::Dashed ? LineType::DASHED : look == Line::Dotted ? LineType::DOTTED : LineType::SOLID;
        break;
    case Line::Parallel:
        body.type = BodyType::Double;
        break;
    case Line::Wavy:
        setWave(SymbolLineBody::WaveForm::Round);
        break;
    case Line::Zigzag:
        setWave(SymbolLineBody::WaveForm::Pointed);
        break;
    case Line::SquareWave:
        setWave(SymbolLineBody::WaveForm::Square);
        break;
    case Line::Thickness:
        if (body.type != BodyType::Profile || body.profile.size() < 2) {
            body.profile = WEDGE;
        }
        body.type = BodyType::Profile;
        break;
    case Line::Glyphs:
        body.type = BodyType::Glyphs;
        if (body.glyph.empty()) {
            body.glyph = u"wiggleTrill";
        }
        break;
    }
}

//---------------------------------------------------------
//   Its ends
//---------------------------------------------------------

static CapType capTypeOf(SymbolLooks::End look)
{
    switch (look) {
    case SymbolLooks::End::None: return CapType::None;
    case SymbolLooks::End::Arrow: return CapType::Arrow;
    case SymbolLooks::End::OpenArrow: return CapType::OpenArrow;
    case SymbolLooks::End::HalfArrow: return CapType::HalfArrow;
    case SymbolLooks::End::Circle: return CapType::Circle;
    case SymbolLooks::End::Square: return CapType::Square;
    case SymbolLooks::End::Diamond: return CapType::Diamond;
    case SymbolLooks::End::Bar: return CapType::Bar;
    case SymbolLooks::End::Hook: return CapType::Hook;
    case SymbolLooks::End::Text:
    case SymbolLooks::End::Drawing: break;
    }
    return CapType::Layers;
}

static bool isText(const SymbolLayers& layers)
{
    return layers.size() == 1 && layers.front().type == SymbolLayer::Type::Text;
}

SymbolLooks::End SymbolLooks::endLook(const SymbolLineCap& cap)
{
    for (int i = 0; i < END_COUNT; ++i) {
        const End look = static_cast<End>(i);
        if (look != End::Text && look != End::Drawing && capTypeOf(look) == cap.type) {
            return look;
        }
    }
    return isText(cap.layers) ? End::Text : End::Drawing;
}

void SymbolLooks::setEndLook(SymbolLineCap& cap, End look, const SymbolLineBody& body, bool isStart)
{
    if (look == endLook(cap)) {
        return;
    }
    if (look == End::Text) {
        cap.type = CapType::Layers;
        cap.gap = std::max(0.0, cap.gap);
        if (!isText(cap.layers)) {
            cap.layers = newText();
        }
        return;
    }
    if (look == End::Drawing) {
        if (isText(cap.layers)) {
            cap.layers.clear();
        }
        if (cap.layers.empty() && cap.type != CapType::Layers) {
            turnIntoDrawing(cap, body, isStart);
        }
        cap.type = CapType::Layers;
        return;
    }

    cap.gap = std::max(0.0, cap.gap);
    const CapType type = capTypeOf(look);
    if (SymbolLineEnds::isArrow(type) && SymbolLineEnds::isArrow(cap.type)) {
        cap.type = type;
        return;
    }
    const SymbolLineCap usual = SymbolLineEnds::ofType(type);
    cap.type = type;
    cap.size = usual.size;
    cap.width = usual.width;
}

void SymbolLooks::turnIntoDrawing(SymbolLineCap& cap, const SymbolLineBody& body, bool isStart)
{
    if (cap.type == CapType::Layers) {
        return;
    }
    // The line ends where it has ended so far
    const double length = SymbolLineEnds::length(cap, body);
    cap.layers = SymbolLineEnds::layers(cap, body, isStart, false);
    const SymbolDrawing::Params params = SymbolDrawing::params(DefaultStyle::defaultStyle(), SPATIUM20);
    cap.gap = cap.layers.empty() ? 0.0 : length - SymbolDrawing::shape(cap.layers, params).bbox().width() / SPATIUM20
              - SymbolLineCap::LAYERS_GAP;
    cap.type = CapType::Layers;
}

//---------------------------------------------------------
//   Pictures
//---------------------------------------------------------

static constexpr double PICTURE_WIDTH = 0.3; // thick enough to be seen in a small picture

SymbolDefinition SymbolLooks::pictureOf(Line look)
{
    SymbolDefinition picture;
    if (look == Line::None) {
        SymbolLayer crossed;
        crossed.type = SymbolLayer::Type::Path;
        crossed.path.addEllipse(RectF(-1.2, -1.2, 2.4, 2.4));
        crossed.path.moveTo(-0.85, 0.85);
        crossed.path.lineTo(0.85, -0.85);
        crossed.strokeWidth = PICTURE_WIDTH;
        picture.layers = { crossed };
        return picture;
    }
    picture.kind = SymbolKind::Line;
    picture.body.width = PICTURE_WIDTH;
    picture.body.dashLength = 1.0;
    picture.body.dashGap = look == Line::Dotted ? 0.5 : 0.8;
    picture.body.gap = 0.9;
    picture.body.waveLength = 1.7;
    setLineLook(picture.body, look);
    if (picture.body.type == BodyType::Wave) {
        picture.body.profile = { PointF(0.0, 1.4), PointF(1.0, 1.4) };
    } else if (picture.body.type == BodyType::Profile) {
        picture.body.profile = { PointF(0.0, 0.0), PointF(1.0, 1.6) };
    }
    picture.body.glyph = u"wiggleVibratoWide";
    return picture;
}

SymbolDefinition SymbolLooks::pictureOf(End look, bool isStart)
{
    SymbolDefinition picture;
    picture.kind = SymbolKind::Line;
    picture.body.width = PICTURE_WIDTH;
    SymbolLineCap& cap = isStart ? picture.startCap : picture.endCap;
    cap.type = capTypeOf(look);
    cap.size = look == End::Hook || look == End::Circle || look == End::Square ? 1.5 : 2.0;
    cap.width = SymbolLineEnds::ofType(cap.type).width;
    if (look == End::Text) {
        cap.layers = newText();
        cap.layers.front().text = u"ab";
        cap.layers.front().scale = 1.3;
    } else if (look == End::Drawing) {
        SymbolLayer layer;
        layer.type = SymbolLayer::Type::Path;
        layer.path = SymbolPath::fromString(u"M0 0C0.3 -1.6 1 -1.6 1.1 -0.2C1.2 1.2 2 1.2 2.3 -0.4").value();
        layer.strokeWidth = PICTURE_WIDTH;
        cap.layers = { layer };
    }
    return picture;
}

void SymbolLooks::takeLook(SymbolDefinition& definition, const SymbolDefinition& like)
{
    if (definition.kind != like.kind) {
        return;
    }
    definition.color = like.color;
    switch (definition.kind) {
    case SymbolKind::Symbol:
        // The drawing is made for where it stands
        definition.layers = like.layers;
        definition.anchor = like.anchor;
        definition.placement = like.placement;
        definition.align = like.align;
        break;
    case SymbolKind::Line:
        definition.body = like.body;
        definition.startCap = like.startCap;
        definition.endCap = like.endCap;
        break;
    case SymbolKind::Notehead:
        definition.heads = like.heads;
        definition.isCluster = like.isCluster;
        break;
    case SymbolKind::Shape:
        definition.shape = like.shape;
        definition.body = like.body;
        definition.startCap = like.startCap;
        definition.endCap = like.endCap;
        break;
    }
}
