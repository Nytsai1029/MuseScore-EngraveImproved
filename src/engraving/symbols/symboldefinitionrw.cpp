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
#include "symboldefinitionrw.h"

#include <algorithm>
#include <utility>

#include "global/io/buffer.h"

#include "../rw/xmlreader.h"
#include "../rw/xmlwriter.h"

#include "symbolpath.h"

#include "log.h"

using namespace muse;
using namespace muse::draw;
using namespace mu::engraving;

static constexpr const char* FILE_TAG = "SymbolLibrary";
static constexpr int FILE_VERSION = 3; // 2: a box has a line of its own, and a line can have a text in its middle. 3: free styling

static constexpr size_t MAX_LAYERS = 500;
static constexpr double MAX_POSITION = 100.0; // spatium
static constexpr size_t MAX_POINTS = 256;

//---------------------------------------------------------
//   Names of the enumerations in the file
//---------------------------------------------------------

template<typename T>
using Names = std::vector<std::pair<T, AsciiStringView> >;

static const Names<SymbolKind> KINDS {
    { SymbolKind::Symbol, "symbol" },
    { SymbolKind::Line, "line" },
    { SymbolKind::Notehead, "notehead" },
    { SymbolKind::Shape, "shape" },
};

static const Names<SymbolDefinition::Anchor> ANCHORS {
    { SymbolDefinition::Anchor::Beat, "beat" },
    { SymbolDefinition::Anchor::Note, "note" },
};

static const Names<PlacementV> PLACEMENTS {
    { PlacementV::ABOVE, "above" },
    { PlacementV::BELOW, "below" },
};

static const Names<AlignH> ALIGNS {
    { AlignH::LEFT, "left" },
    { AlignH::HCENTER, "center" },
    { AlignH::RIGHT, "right" },
};

static const Names<LineType> DASHES {
    { LineType::SOLID, "solid" },
    { LineType::DASHED, "dashed" },
    { LineType::DOTTED, "dotted" },
};

static const Names<SymbolLineBody::Type> BODIES {
    { SymbolLineBody::Type::None, "none" },
    { SymbolLineBody::Type::Single, "single" },
    { SymbolLineBody::Type::Double, "double" },
    { SymbolLineBody::Type::Glyphs, "glyphs" },
    { SymbolLineBody::Type::Profile, "profile" },
    { SymbolLineBody::Type::Wave, "wave" },
};

static const Names<SymbolLineBody::WaveForm> WAVE_FORMS {
    { SymbolLineBody::WaveForm::Round, "round" },
    { SymbolLineBody::WaveForm::Pointed, "pointed" },
    { SymbolLineBody::WaveForm::Square, "square" },
};

static const Names<SymbolLineBody::MiddlePlace> MIDDLE_PLACES {
    { SymbolLineBody::MiddlePlace::InLine, "inLine" },
    { SymbolLineBody::MiddlePlace::Above, "above" },
    { SymbolLineBody::MiddlePlace::Below, "below" },
};

static const Names<SymbolLayer::Frame> FRAMES {
    { SymbolLayer::Frame::None, "none" },
    { SymbolLayer::Frame::Box, "box" },
    { SymbolLayer::Frame::RoundedBox, "roundedBox" },
    { SymbolLayer::Frame::Circle, "circle" },
};

static const Names<SymbolLineCap::Type> CAPS {
    { SymbolLineCap::Type::None, "none" },
    { SymbolLineCap::Type::Arrow, "arrow" },
    { SymbolLineCap::Type::OpenArrow, "openArrow" },
    { SymbolLineCap::Type::Hook, "hook" },
    { SymbolLineCap::Type::Layers, "layers" },
    { SymbolLineCap::Type::HalfArrow, "halfArrow" },
    { SymbolLineCap::Type::Circle, "circle" },
    { SymbolLineCap::Type::Square, "square" },
    { SymbolLineCap::Type::Diamond, "diamond" },
    { SymbolLineCap::Type::Bar, "bar" },
};

static const Names<NoteHeadType> HEADS {
    { NoteHeadType::HEAD_WHOLE, "whole" },
    { NoteHeadType::HEAD_HALF, "half" },
    { NoteHeadType::HEAD_QUARTER, "quarter" },
    { NoteHeadType::HEAD_BREVIS, "breve" },
};

static const Names<SymbolShapeStyle::Type> SHAPES {
    { SymbolShapeStyle::Type::Box, "box" },
    { SymbolShapeStyle::Type::Contour, "contour" },
};

template<typename T>
static String nameOf(const Names<T>& names, T value)
{
    for (const auto& pair : names) {
        if (pair.first == value) {
            return String::fromAscii(pair.second.ascii());
        }
    }
    return String();
}

template<typename T>
static T valueOf(const Names<T>& names, const String& name, T def)
{
    for (const auto& pair : names) {
        if (name == String::fromAscii(pair.second.ascii())) {
            return pair.first;
        }
    }
    if (!name.empty()) {
        LOGW() << "unknown value: " << name;
    }
    return def;
}

//---------------------------------------------------------
//   Attributes
//---------------------------------------------------------

namespace {
//! Leaves out what has its default value
class AttributesWriter
{
public:
    void add(const AsciiStringView& name, double value, double def)
    {
        const String text = SymbolPath::numberToString(value);
        if (text != SymbolPath::numberToString(def)) {
            m_attributes.push_back({ name, text });
        }
    }

    void add(const AsciiStringView& name, const String& value, const String& def = String())
    {
        if (value != def) {
            m_attributes.push_back({ name, value });
        }
    }

    void add(const AsciiStringView& name, bool value, bool def)
    {
        if (value != def) {
            m_attributes.push_back({ name, String(value ? u"1" : u"0") });
        }
    }

    void add(const AsciiStringView& name, const std::optional<Color>& color)
    {
        if (color) {
            m_attributes.push_back({ name, String::fromQString(color->toQColor().name(color->alpha() < 255 ? QColor::HexArgb : QColor::HexRgb)) });
        }
    }

    void add(const AsciiStringView& name, const std::vector<PointF>& points)
    {
        add(name, SymbolPath::pointsToString(points));
    }

    const XmlWriter::Attributes& attributes() const { return m_attributes; }

private:
    XmlWriter::Attributes m_attributes;
};
}

static double readNumber(const XmlReader& xml, const char* name, double def, double min, double max)
{
    if (!xml.hasAttribute(name)) {
        return def;
    }
    const std::optional<std::vector<double> > numbers = SymbolPath::numbersFromString(xml.attribute(name));
    if (!numbers || numbers->size() != 1) {
        LOGW() << "not a number: " << name << " = " << xml.attribute(name);
        return def;
    }
    return std::clamp(numbers->front(), min, max);
}

static bool readFlag(const XmlReader& xml, const char* name, bool def)
{
    return xml.hasAttribute(name) ? xml.attribute(name) == u"1" : def;
}

static std::optional<Color> readColor(const XmlReader& xml, const char* name)
{
    if (!xml.hasAttribute(name)) {
        return std::nullopt;
    }
    const Color color = Color::fromString(xml.attribute(name));
    return color.isValid() ? std::make_optional(color) : std::nullopt;
}

static std::vector<PointF> readPoints(const XmlReader& xml, const char* name)
{
    if (!xml.hasAttribute(name)) {
        return {};
    }
    const std::optional<std::vector<PointF> > points = SymbolPath::pointsFromString(xml.attribute(name));
    if (!points || points->size() > MAX_POINTS) {
        LOGW() << "not a list of points: " << name;
        return {};
    }
    return *points;
}

static PointF readPoint(const XmlReader& xml, const char* name)
{
    const std::vector<PointF> points = readPoints(xml, name);
    return points.size() == 1 ? points.front() : PointF();
}

//---------------------------------------------------------
//   Layers
//---------------------------------------------------------

static void writeLayers(XmlWriter& xml, const SymbolLayers& layers)
{
    const SymbolLayer def;
    for (const SymbolLayer& layer : layers) {
        AttributesWriter attributes;
        attributes.add("x", layer.pos.x(), 0.0);
        attributes.add("y", layer.pos.y(), 0.0);
        attributes.add("scale", layer.scale, def.scale);
        attributes.add("angle", layer.angle, def.angle);
        attributes.add("mirrored", layer.isMirrored, def.isMirrored);
        attributes.add("color", layer.color);

        switch (layer.type) {
        case SymbolLayer::Type::Glyph:
            attributes.add("name", layer.glyph);
            attributes.add("font", layer.font);
            xml.tag("Glyph", attributes.attributes());
            break;
        case SymbolLayer::Type::Text:
            attributes.add("font", layer.font);
            attributes.add("size", layer.fontSize, def.fontSize);
            attributes.add("style", static_cast<double>(layer.fontStyle), 0.0);
            attributes.add("letterSpacing", layer.letterSpacing, def.letterSpacing);
            attributes.add("frame", nameOf(FRAMES, layer.frame), nameOf(FRAMES, def.frame));
            attributes.add("framePadding", layer.framePadding, def.framePadding);
            attributes.add("frameWidth", layer.frameWidth, def.frameWidth);
            xml.tag("Text", attributes.attributes(), layer.text);
            break;
        case SymbolLayer::Type::Path:
            attributes.add("width", layer.strokeWidth, def.strokeWidth);
            attributes.add("filled", layer.filled, def.filled);
            attributes.add("dash", nameOf(DASHES, layer.dash), nameOf(DASHES, def.dash));
            attributes.add("roundEnds", layer.hasRoundEnds, def.hasRoundEnds);
            attributes.add("roundCorners", layer.hasRoundCorners, def.hasRoundCorners);
            xml.tag("Path", attributes.attributes(), SymbolPath::toString(layer.path));
            break;
        }
    }
}

//! Whether the element is a layer, or was one that can not be used
static bool readLayer(XmlReader& xml, SymbolLayers& layers)
{
    const AsciiStringView tag(xml.name());
    SymbolLayer layer;
    if (tag == "Glyph") {
        layer.type = SymbolLayer::Type::Glyph;
    } else if (tag == "Text") {
        layer.type = SymbolLayer::Type::Text;
    } else if (tag == "Path") {
        layer.type = SymbolLayer::Type::Path;
    } else {
        return false;
    }

    layer.pos = PointF(readNumber(xml, "x", 0.0, -MAX_POSITION, MAX_POSITION), readNumber(xml, "y", 0.0, -MAX_POSITION, MAX_POSITION));
    layer.scale = readNumber(xml, "scale", layer.scale, 0.01, 100.0);
    layer.angle = readNumber(xml, "angle", layer.angle, -360.0, 360.0);
    layer.isMirrored = readFlag(xml, "mirrored", layer.isMirrored);
    layer.color = readColor(xml, "color");
    layer.font = xml.attribute("font");

    bool isUsable = layers.size() < MAX_LAYERS;
    switch (layer.type) {
    case SymbolLayer::Type::Glyph:
        layer.glyph = xml.attribute("name");
        isUsable = isUsable && !layer.glyph.empty();
        xml.skipCurrentElement();
        break;
    case SymbolLayer::Type::Text:
        layer.fontSize = readNumber(xml, "size", layer.fontSize, 1.0, 500.0);
        layer.fontStyle = static_cast<FontStyle>(readNumber(xml, "style", 0.0, 0.0, 15.0));
        layer.letterSpacing = readNumber(xml, "letterSpacing", layer.letterSpacing, -90.0, 1000.0);
        layer.frame = valueOf(FRAMES, xml.attribute("frame"), layer.frame);
        layer.framePadding = readNumber(xml, "framePadding", layer.framePadding, 0.0, 20.0);
        layer.frameWidth = readNumber(xml, "frameWidth", layer.frameWidth, 0.01, 20.0);
        layer.text = xml.readText();
        isUsable = isUsable && !layer.text.empty();
        break;
    case SymbolLayer::Type::Path: {
        layer.strokeWidth = readNumber(xml, "width", layer.strokeWidth, 0.0, 20.0);
        layer.filled = readFlag(xml, "filled", layer.filled);
        layer.dash = valueOf(DASHES, xml.attribute("dash"), layer.dash);
        layer.hasRoundEnds = readFlag(xml, "roundEnds", layer.hasRoundEnds);
        layer.hasRoundCorners = readFlag(xml, "roundCorners", layer.hasRoundCorners);
        const std::optional<PainterPath> path = SymbolPath::fromString(xml.readText());
        isUsable = isUsable && path && !path->isEmpty();
        if (isUsable) {
            layer.path = *path;
        }
    } break;
    }

    if (isUsable) {
        layers.push_back(std::move(layer));
    } else {
        LOGW() << "a layer of a symbol can not be used";
    }
    return true;
}

static void readLayers(XmlReader& xml, SymbolLayers& layers)
{
    while (xml.readNextStartElement()) {
        if (!readLayer(xml, layers)) {
            xml.unknown();
        }
    }
}

//---------------------------------------------------------
//   Definitions
//---------------------------------------------------------

static void writeText(XmlWriter& xml, const AsciiStringView& tag, const String& text)
{
    if (!text.empty()) {
        xml.tag(tag, text);
    }
}

static void writeCap(XmlWriter& xml, const AsciiStringView& tag, const SymbolLineCap& cap)
{
    if (cap.type == SymbolLineCap::Type::None) {
        return;
    }
    AttributesWriter attributes;
    attributes.add("type", nameOf(CAPS, cap.type));
    const SymbolLineCap def;
    attributes.add("size", cap.size, def.size);
    attributes.add("width", cap.width, def.width);
    attributes.add("filled", cap.isFilled, def.isFilled);
    attributes.add("notch", cap.notch, def.notch);
    attributes.add("stroke", cap.strokeWidth, def.strokeWidth);
    attributes.add("gap", cap.gap, def.gap);
    attributes.add("slant", cap.slant, def.slant);
    attributes.add("lower", cap.isLower, def.isLower);
    attributes.add("repeated", cap.isRepeated, def.isRepeated);
    attributes.add("brackets", cap.isRepeatedInBrackets, def.isRepeatedInBrackets);
    if (cap.type != SymbolLineCap::Type::Layers) {
        xml.tag(tag, attributes.attributes());
        return;
    }
    xml.startElement(tag, attributes.attributes());
    writeLayers(xml, cap.layers);
    xml.endElement();
}

static void readCap(XmlReader& xml, SymbolLineCap& cap)
{
    cap.type = valueOf(CAPS, xml.attribute("type"), SymbolLineCap::Type::None);
    cap.size = readNumber(xml, "size", cap.size, -20.0, 20.0);
    cap.width = readNumber(xml, "width", cap.width, 0.01, 20.0);
    cap.isFilled = readFlag(xml, "filled", cap.isFilled);
    cap.notch = readNumber(xml, "notch", cap.notch, 0.0, 0.95);
    cap.strokeWidth = readNumber(xml, "stroke", cap.strokeWidth, 0.0, 20.0);
    cap.gap = readNumber(xml, "gap", cap.gap, cap.type == SymbolLineCap::Type::Layers ? -20.0 : 0.0, 20.0);
    cap.slant = readNumber(xml, "slant", cap.slant, -80.0, 80.0);
    cap.isLower = readFlag(xml, "lower", cap.isLower);
    cap.isRepeated = readFlag(xml, "repeated", cap.isRepeated);
    cap.isRepeatedInBrackets = readFlag(xml, "brackets", cap.isRepeatedInBrackets);
    readLayers(xml, cap.layers);
}

static void writeLine(XmlWriter& xml, const SymbolDefinition& definition)
{
    const SymbolLineBody def;
    const SymbolLineBody& body = definition.body;

    AttributesWriter attributes;
    attributes.add("type", nameOf(BODIES, body.type));
    attributes.add("dash", nameOf(DASHES, body.dash), nameOf(DASHES, def.dash));
    attributes.add("width", body.width, def.width);
    attributes.add("dashLength", body.dashLength, def.dashLength);
    attributes.add("dashGap", body.dashGap, def.dashGap);
    attributes.add("roundEnds", body.hasRoundEnds, def.hasRoundEnds);
    attributes.add("gap", body.gap, def.gap);
    attributes.add("lines", static_cast<double>(body.lineCount), def.lineCount);
    attributes.add("glyph", body.glyph);
    attributes.add("glyphScale", body.glyphScale, def.glyphScale);
    attributes.add("glyphGap", body.glyphGap, def.glyphGap);
    attributes.add("wave", nameOf(WAVE_FORMS, body.waveForm), nameOf(WAVE_FORMS, def.waveForm));
    attributes.add("waveLength", body.waveLength, def.waveLength);
    attributes.add("profile", body.profile);
    attributes.add("middlePlace", nameOf(MIDDLE_PLACES, body.middlePlace), nameOf(MIDDLE_PLACES, def.middlePlace));
    attributes.add("middleAt", body.middleAt, def.middleAt);
    attributes.add("middleGap", body.middleGap, def.middleGap);
    if (body.middle.empty()) {
        xml.tag("Body", attributes.attributes());
    } else {
        xml.startElement("Body", attributes.attributes());
        writeLayers(xml, body.middle);
        xml.endElement();
    }

    writeCap(xml, "StartCap", definition.startCap);
    writeCap(xml, "EndCap", definition.endCap);
}

static void readBody(XmlReader& xml, SymbolLineBody& body)
{
    body.type = valueOf(BODIES, xml.attribute("type"), body.type);
    body.dash = valueOf(DASHES, xml.attribute("dash"), body.dash);
    body.width = readNumber(xml, "width", body.width, 0.01, 20.0);
    body.dashLength = readNumber(xml, "dashLength", body.dashLength, 0.0, 100.0);
    body.dashGap = readNumber(xml, "dashGap", body.dashGap, 0.0, 100.0);
    body.hasRoundEnds = readFlag(xml, "roundEnds", body.hasRoundEnds);
    body.gap = readNumber(xml, "gap", body.gap, 0.0, 20.0);
    body.lineCount = static_cast<int>(readNumber(xml, "lines", body.lineCount, 2, SymbolLineBody::MAX_LINES));
    body.glyph = xml.attribute("glyph");
    body.glyphScale = readNumber(xml, "glyphScale", body.glyphScale, 0.01, 100.0);
    body.glyphGap = readNumber(xml, "glyphGap", body.glyphGap, -20.0, 20.0);
    body.waveForm = valueOf(WAVE_FORMS, xml.attribute("wave"), body.waveForm);
    body.waveLength = readNumber(xml, "waveLength", body.waveLength, 0.05, 100.0);
    body.middlePlace = valueOf(MIDDLE_PLACES, xml.attribute("middlePlace"), body.middlePlace);
    body.middleAt = readNumber(xml, "middleAt", body.middleAt, 0.0, 1.0);
    body.middleGap = readNumber(xml, "middleGap", body.middleGap, 0.0, 20.0);
    body.profile = readPoints(xml, "profile");
    SymbolLineBody::normalizeProfile(body.profile);
    readLayers(xml, body.middle);
}

static void writeHeads(XmlWriter& xml, const SymbolDefinition& definition)
{
    if (definition.isCluster) {
        xml.tag("cluster", 1);
    }
    for (size_t i = 0; i < definition.heads.size(); ++i) {
        const SymbolHead& head = definition.heads[i];
        if (head.layers.empty()) {
            continue;
        }
        AttributesWriter attributes;
        attributes.add("type", nameOf(HEADS, static_cast<NoteHeadType>(i)));
        attributes.add("stemUp", std::vector<PointF> { head.stemUp });
        attributes.add("stemDown", std::vector<PointF> { head.stemDown });
        xml.startElement("Head", attributes.attributes());
        writeLayers(xml, head.layers);
        xml.endElement();
    }
}

static void readHead(XmlReader& xml, SymbolDefinition& definition)
{
    const NoteHeadType type = valueOf(HEADS, xml.attribute("type"), NoteHeadType::HEAD_QUARTER);
    SymbolHead& head = definition.heads[static_cast<size_t>(type)];
    head = SymbolHead();
    head.stemUp = readPoint(xml, "stemUp");
    head.stemDown = readPoint(xml, "stemDown");
    readLayers(xml, head.layers);
}

static void writeShape(XmlWriter& xml, const SymbolShapeStyle& shape)
{
    const SymbolShapeStyle def;
    AttributesWriter attributes;
    attributes.add("type", nameOf(SHAPES, shape.type));
    attributes.add("width", shape.strokeWidth, def.strokeWidth);
    attributes.add("dash", nameOf(DASHES, shape.dash), nameOf(DASHES, def.dash));
    attributes.add("radius", shape.cornerRadius, def.cornerRadius);
    attributes.add("dashLength", shape.dashLength, def.dashLength);
    attributes.add("dashGap", shape.dashGap, def.dashGap);
    attributes.add("padding", shape.padding, def.padding);
    if (shape.verticalPadding) {
        attributes.add("verticalPadding", *shape.verticalPadding, -1.0);
    }
    attributes.add("fill", shape.fillOpacity, def.fillOpacity);
    attributes.add("fillColor", shape.fillColor);
    attributes.add("left", shape.hasLeft, def.hasLeft);
    attributes.add("top", shape.hasTop, def.hasTop);
    attributes.add("right", shape.hasRight, def.hasRight);
    attributes.add("bottom", shape.hasBottom, def.hasBottom);
    attributes.add("continuation", shape.continuationLine);
    attributes.add("points", shape.points);
    attributes.add("closed", shape.closed, def.closed);
    attributes.add("curved", shape.curved, def.curved);
    xml.tag("Shape", attributes.attributes());
}

static void readShape(XmlReader& xml, SymbolShapeStyle& shape)
{
    shape.type = valueOf(SHAPES, xml.attribute("type"), shape.type);
    shape.strokeWidth = readNumber(xml, "width", shape.strokeWidth, 0.0, 20.0);
    shape.dash = valueOf(DASHES, xml.attribute("dash"), shape.dash);
    shape.cornerRadius = readNumber(xml, "radius", shape.cornerRadius, 0.0, 20.0);
    shape.dashLength = readNumber(xml, "dashLength", shape.dashLength, 0.0, 100.0);
    shape.dashGap = readNumber(xml, "dashGap", shape.dashGap, 0.0, 100.0);
    shape.padding = readNumber(xml, "padding", shape.padding, 0.0, 20.0);
    if (xml.hasAttribute("verticalPadding")) {
        shape.verticalPadding = readNumber(xml, "verticalPadding", shape.padding, 0.0, 20.0);
    }
    shape.fillOpacity = readNumber(xml, "fill", shape.fillOpacity, 0.0, 1.0);
    shape.fillColor = readColor(xml, "fillColor");
    shape.hasLeft = readFlag(xml, "left", shape.hasLeft);
    shape.hasTop = readFlag(xml, "top", shape.hasTop);
    shape.hasRight = readFlag(xml, "right", shape.hasRight);
    shape.hasBottom = readFlag(xml, "bottom", shape.hasBottom);
    shape.continuationLine = xml.attribute("continuation");
    shape.points = readPoints(xml, "points");
    shape.closed = readFlag(xml, "closed", shape.closed);
    shape.curved = readFlag(xml, "curved", shape.curved);
    xml.skipCurrentElement();
}

static void writeDefinition(XmlWriter& xml, const SymbolDefinition& definition)
{
    const SymbolDefinition def;

    AttributesWriter attributes;
    attributes.add("id", definition.id);
    attributes.add("copyOf", definition.copyOf);
    attributes.add("kind", nameOf(KINDS, definition.kind));
    attributes.add("color", definition.color);
    xml.startElement("Definition", attributes.attributes());

    writeText(xml, "name", definition.name);
    writeText(xml, "category", definition.category);
    writeText(xml, "description", definition.description);
    for (const String& word : definition.words) {
        writeText(xml, "word", word);
    }

    AttributesWriter behaviour;
    behaviour.add("anchor", nameOf(ANCHORS, definition.anchor), nameOf(ANCHORS, def.anchor));
    behaviour.add("placement", nameOf(PLACEMENTS, definition.placement), nameOf(PLACEMENTS, def.placement));
    behaviour.add("align", nameOf(ALIGNS, definition.align), nameOf(ALIGNS, def.align));
    behaviour.add("avoidsCollisions", definition.avoidsCollisions, def.avoidsCollisions);
    behaviour.add("distance", definition.distance, def.distance);
    behaviour.add("durationLine", definition.durationLine);
    behaviour.add("transitionLine", definition.transitionLine);
    if (!behaviour.attributes().empty()) {
        xml.tag("Behaviour", behaviour.attributes());
    }

    switch (definition.kind) {
    case SymbolKind::Symbol:
        writeLayers(xml, definition.layers);
        break;
    case SymbolKind::Line:
        writeLine(xml, definition);
        break;
    case SymbolKind::Notehead:
        writeHeads(xml, definition);
        break;
    case SymbolKind::Shape:
        writeShape(xml, definition.shape);
        if (definition.shape.hasOwnLine) {
            writeLine(xml, definition);
        }
        break;
    }

    xml.endElement();
}

static void readBehaviour(XmlReader& xml, SymbolDefinition& definition)
{
    definition.anchor = valueOf(ANCHORS, xml.attribute("anchor"), definition.anchor);
    definition.placement = valueOf(PLACEMENTS, xml.attribute("placement"), definition.placement);
    definition.align = valueOf(ALIGNS, xml.attribute("align"), definition.align);
    definition.avoidsCollisions = readFlag(xml, "avoidsCollisions", definition.avoidsCollisions);
    definition.distance = readNumber(xml, "distance", definition.distance, -100.0, 100.0);
    definition.durationLine = xml.attribute("durationLine");
    definition.transitionLine = xml.attribute("transitionLine");
    xml.skipCurrentElement();
}

static SymbolDefinitionPtr readDefinition(XmlReader& xml)
{
    auto definition = std::make_shared<SymbolDefinition>();
    definition->id = xml.attribute("id");
    definition->copyOf = xml.attribute("copyOf");
    definition->kind = valueOf(KINDS, xml.attribute("kind"), SymbolKind::Symbol);
    definition->color = readColor(xml, "color");

    while (xml.readNextStartElement()) {
        const AsciiStringView tag(xml.name());
        if (tag == "name") {
            definition->name = xml.readText();
        } else if (tag == "category") {
            definition->category = xml.readText();
        } else if (tag == "description") {
            definition->description = xml.readText();
        } else if (tag == "word") {
            definition->words.push_back(xml.readText());
        } else if (tag == "Behaviour") {
            readBehaviour(xml, *definition);
        } else if (tag == "Body") {
            readBody(xml, definition->body);
            definition->shape.hasOwnLine = definition->kind == SymbolKind::Shape;
        } else if (tag == "StartCap") {
            readCap(xml, definition->startCap);
        } else if (tag == "EndCap") {
            readCap(xml, definition->endCap);
        } else if (tag == "cluster") {
            definition->isCluster = xml.readInt() != 0;
        } else if (tag == "Head") {
            readHead(xml, *definition);
        } else if (tag == "Shape") {
            readShape(xml, definition->shape);
        } else if (!readLayer(xml, definition->layers)) {
            xml.unknown();
        }
    }

    if (definition->id.empty()) {
        LOGW() << "a symbol without an id can not be used: " << definition->name;
        return nullptr;
    }
    return definition;
}

//---------------------------------------------------------
//   SymbolDefinitionRW
//---------------------------------------------------------

void SymbolDefinitionRW::write(XmlWriter& xml, const std::vector<SymbolDefinitionPtr>& definitions)
{
    if (definitions.empty()) {
        return;
    }
    xml.startElement(LIST_TAG);
    for (const SymbolDefinitionPtr& definition : definitions) {
        writeDefinition(xml, *definition);
    }
    xml.endElement();
}

std::vector<SymbolDefinitionPtr> SymbolDefinitionRW::read(XmlReader& xml)
{
    std::vector<SymbolDefinitionPtr> definitions;
    while (xml.readNextStartElement()) {
        if (xml.name() != "Definition") {
            xml.unknown();
            continue;
        }
        const SymbolDefinitionPtr definition = readDefinition(xml);
        if (!definition) {
            continue;
        }
        const bool isKnown = std::any_of(definitions.cbegin(), definitions.cend(), [&](const SymbolDefinitionPtr& other) {
            return other->id == definition->id;
        });
        if (isKnown) {
            LOGW() << "two symbols have the same id, the first one is used: " << definition->id;
            continue;
        }
        definitions.push_back(definition);
    }
    return definitions;
}

ByteArray SymbolDefinitionRW::toData(const std::vector<SymbolDefinitionPtr>& definitions)
{
    io::Buffer buffer;
    buffer.open(io::IODevice::WriteOnly);
    XmlWriter xml(&buffer);
    xml.startDocument();
    xml.startElement(FILE_TAG, { { "version", FILE_VERSION } });
    write(xml, definitions);
    xml.endElement();
    xml.flush();
    return buffer.data();
}

std::optional<std::vector<SymbolDefinitionPtr> > SymbolDefinitionRW::fromData(const ByteArray& data)
{
    XmlReader xml(data);
    if (!xml.readNextStartElement() || xml.name() != FILE_TAG) {
        return std::nullopt;
    }
    if (xml.intAttribute("version", 0) > FILE_VERSION) {
        LOGW() << "a library of symbols of a later version";
        return std::nullopt;
    }

    std::vector<SymbolDefinitionPtr> definitions;
    while (xml.readNextStartElement()) {
        if (xml.name() == LIST_TAG) {
            definitions = read(xml);
        } else {
            xml.unknown();
        }
    }
    if (xml.isError()) {
        return std::nullopt;
    }
    return definitions;
}

bool SymbolDefinitionRW::isOfLaterVersion(const ByteArray& data)
{
    XmlReader xml(data);
    return xml.readNextStartElement() && xml.name() == FILE_TAG && xml.intAttribute("version", 0) > FILE_VERSION;
}

bool SymbolDefinitionRW::isWithinLimits(const SymbolDefinition& definition)
{
    auto isWithin = [](const PointF& point, double max) {
        return std::abs(point.x()) <= max && std::abs(point.y()) <= max;
    };
    auto isUsable = [&](const SymbolLayer& layer) {
        bool isPathUsable = layer.path.elementCount() <= SymbolPath::MAX_ELEMENTS;
        for (size_t i = 0; isPathUsable && i < layer.path.elementCount(); ++i) {
            const PainterPath::Element element = layer.path.elementAt(i);
            isPathUsable = isWithin(PointF(element.x, element.y), SymbolPath::MAX_COORDINATE);
        }
        return isPathUsable && isWithin(layer.pos, MAX_POSITION);
    };
    auto areUsable = [&](const SymbolLayers& layers) {
        return layers.size() <= MAX_LAYERS && std::all_of(layers.cbegin(), layers.cend(), isUsable);
    };
    return areUsable(definition.layers) && areUsable(definition.startCap.layers) && areUsable(definition.endCap.layers)
           && areUsable(definition.body.middle)
           && std::all_of(definition.heads.cbegin(), definition.heads.cend(), [&](const auto& head) {
        return areUsable(head.layers);
    });
}

bool SymbolDefinitionRW::isSame(const SymbolDefinition& a, const SymbolDefinition& b)
{
    // As they are written: the numbers in memory have digits that are not kept
    auto written = [](const SymbolDefinition& definition) {
        io::Buffer buffer;
        buffer.open(io::IODevice::WriteOnly);
        XmlWriter xml(&buffer);
        writeDefinition(xml, definition);
        xml.flush();
        return buffer.data();
    };
    return written(a) == written(b);
}

bool SymbolDefinitionRW::isSameLook(const SymbolDefinition& a, const SymbolDefinition& b)
{
    SymbolDefinition other = b;
    other.id = a.id;
    other.copyOf = a.copyOf;
    other.name = a.name;
    other.category = a.category;
    other.description = a.description;
    other.words = a.words;
    return isSame(a, other);
}
