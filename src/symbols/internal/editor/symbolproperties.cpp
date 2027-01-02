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
#include "symbolproperties.h"

#include <algorithm>
#include <map>

#include <QRegularExpression>

#include "engraving/dom/mscore.h"
#include "engraving/style/defaultstyle.h"
#include "engraving/symbols/symboldrawing.h"
#include "engraving/symbols/symbollineends.h"

#include "layergeometry.h"
#include "symbollooks.h"

using namespace mu::symbols;
using namespace mu::engraving;
using namespace muse;

namespace {
struct Property {
    std::function<QVariant(const SymbolDefinition&)> read;
    std::function<void(SymbolDefinition&, const QVariant&)> write;
};

struct LayerProperty {
    std::function<QVariant(const SymbolLayer&)> read;
    std::function<void(SymbolLayer&, const QVariant&)> write;
};

double number(const QVariant& value, double min, double max)
{
    return std::clamp(value.toDouble(), min, max);
}

template<typename Enum>
Enum choice(const QVariant& value, Enum last)
{
    return static_cast<Enum>(std::clamp(value.toInt(), 0, static_cast<int>(last)));
}
}

//! Nothing: the color of the music
static QVariant colorName(const std::optional<Color>& color)
{
    return color ? color->toQColor().name(color->alpha() < 255 ? QColor::HexArgb : QColor::HexRgb) : QString();
}

static std::optional<Color> colorOf(const QVariant& name)
{
    const QColor color = QColor::fromString(name.toString());
    return color.isValid() ? std::make_optional(Color::fromQColor(color)) : std::nullopt;
}

//! How high a wave is, or how thick a band is, at its highest point. The others follow it
static double profileHeight(const SymbolDefinition& definition)
{
    double height = 0.0;
    for (const PointF& point : definition.body.profile) {
        height = std::max(height, point.y());
    }
    return height;
}

static void setProfileHeight(SymbolDefinition& definition, double height)
{
    const double before = profileHeight(definition);
    for (PointF& point : definition.body.profile) {
        point.setY(before > 0.0 ? point.y() * height / before : height);
    }
}

//! Settings that are simply a field of the definition
#define NUMBER(FIELD, MIN, MAX) \
    Property { \
        [](const SymbolDefinition& d) { return QVariant(d.FIELD); }, \
        [](SymbolDefinition& d, const QVariant& v) { d.FIELD = number(v, MIN, MAX); } \
    }
#define FLAG(FIELD) \
    Property { \
        [](const SymbolDefinition& d) { return QVariant(d.FIELD); }, \
        [](SymbolDefinition& d, const QVariant& v) { d.FIELD = v.toBool(); } \
    }
#define TEXT(FIELD) \
    Property { \
        [](const SymbolDefinition& d) { return QVariant(d.FIELD.toQString()); }, \
        [](SymbolDefinition& d, const QVariant& v) { d.FIELD = v.toString(); } \
    }
#define PERCENT(FIELD, MIN, MAX) \
    Property { \
        [](const SymbolDefinition& d) { return QVariant(d.FIELD * 100.0); }, \
        [](SymbolDefinition& d, const QVariant& v) { d.FIELD = number(v, MIN, MAX) / 100.0; } \
    }
#define COLOR(FIELD) \
    Property { \
        [](const SymbolDefinition& d) { return colorName(d.FIELD); }, \
        [](SymbolDefinition& d, const QVariant& v) { d.FIELD = colorOf(v); } \
    }
//! A width or a length that goes by another one until it is set
#define OWN_OR(FIELD, USUAL, MIN, MAX) \
    Property { \
        [](const SymbolDefinition& d) { return QVariant(d.FIELD > 0.0 ? d.FIELD : (USUAL)); }, \
        [](SymbolDefinition& d, const QVariant& v) { d.FIELD = number(v, MIN, MAX); } \
    }
#define CHOICE(FIELD, LAST) \
    Property { \
        [](const SymbolDefinition& d) { return QVariant(static_cast<int>(d.FIELD)); }, \
        [](SymbolDefinition& d, const QVariant& v) { d.FIELD = choice(v, LAST); } \
    }

static double dashLength(LineType type, double width) { return type == LineType::DASHED ? 5.0 * width : width; }
static double dashGap(LineType type, double width) { return type == LineType::DASHED ? 5.0 * width : 1.5 * width; }

static void addEndProperties(std::map<QString, Property>& properties, const QString& name, SymbolLineCap SymbolDefinition::* cap)
{
    using Get = std::function<QVariant (const SymbolLineCap&, const SymbolDefinition&)>;
    using Set = std::function<void (SymbolLineCap&, const QVariant&)>;
    auto add = [&](const QString& field, const Get& get, const Set& set) {
        properties[name + "." + field] = { [cap, get](const SymbolDefinition& d) { return get(d.*cap, d); },
                                           [cap, set](SymbolDefinition& d, const QVariant& v) { set(d.*cap, v); } };
    };

    const bool isStart = cap == &SymbolDefinition::startCap;
    properties[name + ".look"] = {
        [cap](const SymbolDefinition& d) { return QVariant(static_cast<int>(SymbolLooks::endLook(d.*cap))); },
        [cap, isStart](SymbolDefinition& d, const QVariant& v) {
            SymbolLooks::setEndLook(d.*cap, choice(v, SymbolLooks::End::Drawing), d.body, isStart);
        }
    };
    add("size", [](const SymbolLineCap& c, const SymbolDefinition&) { return std::abs(c.size); },
        [](SymbolLineCap& c, const QVariant& v) { c.size = std::copysign(number(v, 0.05, 10.0), c.size); });
    add("isUp", [](const SymbolLineCap& c, const SymbolDefinition&) { return c.size < 0.0; },
        [](SymbolLineCap& c, const QVariant& v) { c.size = v.toBool() ? -std::abs(c.size) : std::abs(c.size); });
    // Across the line, in spatium. In the file it goes with the size
    add("width", [](const SymbolLineCap& c, const SymbolDefinition&) { return c.width * std::abs(c.size); },
        [](SymbolLineCap& c, const QVariant& v) { c.width = std::clamp(number(v, 0.05, 20.0) / std::abs(c.size), 0.05, 20.0); });
    add("filled", [](const SymbolLineCap& c, const SymbolDefinition&) { return c.isFilled; },
        [](SymbolLineCap& c, const QVariant& v) { c.isFilled = v.toBool(); });
    add("notch", [](const SymbolLineCap& c, const SymbolDefinition&) { return c.notch * 100.0; },
        [](SymbolLineCap& c, const QVariant& v) { c.notch = number(v, 0.0, 95.0) / 100.0; });
    add("lineWidth", [](const SymbolLineCap& c, const SymbolDefinition& d) { return c.strokeWidth > 0.0 ? c.strokeWidth : d.body.width; },
        [](SymbolLineCap& c, const QVariant& v) { c.strokeWidth = number(v, 0.01, 10.0); });
    auto least = [](const SymbolLineCap& c) { return c.type == SymbolLineCap::Type::Layers ? SymbolLineCap::LAYERS_GAP : 0.0; };
    add("gap", [least](const SymbolLineCap& c, const SymbolDefinition&) { return c.gap + least(c); },
        [least](SymbolLineCap& c, const QVariant& v) { c.gap = number(v, least(c) > 0.0 ? -10.0 : 0.0, 10.0) - least(c); });
    add("slant", [](const SymbolLineCap& c, const SymbolDefinition&) { return c.slant; },
        [](SymbolLineCap& c, const QVariant& v) { c.slant = number(v, -80.0, 80.0); });
    add("isLower", [](const SymbolLineCap& c, const SymbolDefinition&) { return c.isLower; },
        [](SymbolLineCap& c, const QVariant& v) { c.isLower = v.toBool(); });
    add("isRepeated", [](const SymbolLineCap& c, const SymbolDefinition&) { return c.isRepeated; },
        [](SymbolLineCap& c, const QVariant& v) { c.isRepeated = v.toBool(); });
    add("isRepeatedInBrackets", [](const SymbolLineCap& c, const SymbolDefinition&) { return c.isRepeatedInBrackets; },
        [](SymbolLineCap& c, const QVariant& v) { c.isRepeatedInBrackets = v.toBool(); });
}

static std::map<QString, Property> allProperties()
{
    std::map<QString, Property> all {
        { "name", TEXT(name) },
        { "category", TEXT(category) },
        { "description", TEXT(description) },
        { "words", {
              [](const SymbolDefinition& d) {
            QStringList words;
            for (const String& word : d.words) {
                words << word;
            }
            return QVariant(words.join(", "));
        },
              [](SymbolDefinition& d, const QVariant& v) {
            static const QRegularExpression SEPARATOR(QString::fromUtf8("[,;，、；]"));
            d.words.clear();
            for (const QString& word : v.toString().split(SEPARATOR, Qt::SkipEmptyParts)) {
                if (!word.trimmed().isEmpty()) {
                    d.words.push_back(word.trimmed());
                }
            }
        } } },
        { "kind", CHOICE(kind, SymbolKind::Shape) },
        { "color", COLOR(color) },

        { "anchor", CHOICE(anchor, SymbolDefinition::Anchor::Note) },
        { "placement", CHOICE(placement, PlacementV::BELOW) },
        { "align", CHOICE(align, AlignH::HCENTER) },
        { "avoidsCollisions", FLAG(avoidsCollisions) },
        { "distance", NUMBER(distance, -20.0, 20.0) },
        { "durationLine", TEXT(durationLine) },
        { "transitionLine", TEXT(transitionLine) },

        { "line.look", {
              [](const SymbolDefinition& d) { return QVariant(static_cast<int>(SymbolLooks::lineLook(d.body))); },
              [](SymbolDefinition& d, const QVariant& v) { SymbolLooks::setLineLook(d.body, choice(v, SymbolLooks::Line::Glyphs)); }
          } },
        { "line.dash", CHOICE(body.dash, LineType::DOTTED) },
        { "line.dashLength", OWN_OR(body.dashLength, dashLength(d.body.dash, d.body.width), 0.05, 100.0) },
        { "line.dashGap", OWN_OR(body.dashGap, dashGap(d.body.dash, d.body.width), 0.05, 100.0) },
        { "line.roundEnds", FLAG(body.hasRoundEnds) },
        { "line.width", NUMBER(body.width, 0.01, 10.0) },
        { "line.gap", NUMBER(body.gap, 0.0, 10.0) },
        { "line.count", {
              [](const SymbolDefinition& d) { return QVariant(d.body.lineCount); },
              [](SymbolDefinition& d, const QVariant& v) { d.body.lineCount = std::clamp(v.toInt(), 2, SymbolLineBody::MAX_LINES); }
          } },
        { "line.glyph", TEXT(body.glyph) },
        { "line.glyphScale", PERCENT(body.glyphScale, 5.0, 1000.0) },
        { "line.glyphGap", NUMBER(body.glyphGap, -10.0, 10.0) },
        { "line.height", {
              [](const SymbolDefinition& d) { return QVariant(profileHeight(d)); },
              [](SymbolDefinition& d, const QVariant& v) { setProfileHeight(d, number(v, 0.05, 30.0)); }
          } },
        { "line.waveLength", NUMBER(body.waveLength, 0.1, 50.0) },
        { "line.text", {
              [](const SymbolDefinition& d) { return QVariant(d.body.middleText().toQString()); },
              [](SymbolDefinition& d, const QVariant& v) {
            const SymbolDrawing::Params params = SymbolDrawing::params(DefaultStyle::defaultStyle(), SPATIUM20);
            d.body.setMiddleText(SymbolDrawing::middleText(SymbolLineBody::withPrimes(v.toString()), params));
        } } },
        { "middle.place", CHOICE(body.middlePlace, SymbolLineBody::MiddlePlace::Below) },
        { "middle.at", PERCENT(body.middleAt, 0.0, 100.0) },
        { "middle.gap", NUMBER(body.middleGap, 0.0, 10.0) },

        { "isCluster", FLAG(isCluster) },

        { "shape.type", {
              [](const SymbolDefinition& d) { return QVariant(static_cast<int>(d.shape.type)); },
              [](SymbolDefinition& d, const QVariant& v) {
            d.shape.type = choice(v, SymbolShapeStyle::Type::Contour);
            if (d.shape.type == SymbolShapeStyle::Type::Contour && d.shape.points.size() < 2) {
                d.shape.points = { PointF(0.0, 3.0), PointF(0.35, 0.5), PointF(0.65, 2.5), PointF(1.0, 1.0) };
            }
        } } },
        { "shape.width", NUMBER(shape.strokeWidth, 0.0, 10.0) },
        { "shape.dash", CHOICE(shape.dash, LineType::DOTTED) },
        { "shape.dashLength", OWN_OR(shape.dashLength, dashLength(d.shape.dash, d.shape.strokeWidth), 0.05, 100.0) },
        { "shape.dashGap", OWN_OR(shape.dashGap, dashGap(d.shape.dash, d.shape.strokeWidth), 0.05, 100.0) },
        { "shape.radius", NUMBER(shape.cornerRadius, 0.0, 10.0) },
        { "shape.padding", NUMBER(shape.padding, 0.0, 10.0) },
        { "shape.verticalPadding", {
              [](const SymbolDefinition& d) { return QVariant(d.shape.verticalPadding.value_or(d.shape.padding)); },
              [](SymbolDefinition& d, const QVariant& v) { d.shape.verticalPadding = number(v, 0.0, 10.0); }
          } },
        { "shape.fill", PERCENT(shape.fillOpacity, 0.0, 100.0) },
        { "shape.fillColor", COLOR(shape.fillColor) },
        { "shape.left", FLAG(shape.hasLeft) },
        { "shape.top", FLAG(shape.hasTop) },
        { "shape.right", FLAG(shape.hasRight) },
        { "shape.bottom", FLAG(shape.hasBottom) },
        { "shape.closed", FLAG(shape.closed) },
        { "shape.curved", FLAG(shape.curved) },
    };
    addEndProperties(all, "startCap", &SymbolDefinition::startCap);
    addEndProperties(all, "endCap", &SymbolDefinition::endCap);
    return all;
}

static const std::map<QString, Property>& properties()
{
    static const std::map<QString, Property> PROPERTIES = allProperties();
    return PROPERTIES;
}

static bool hasStyle(const SymbolLayer& layer, FontStyle style)
{
    return static_cast<int>(layer.fontStyle) & static_cast<int>(style);
}

static void setStyle(SymbolLayer& layer, FontStyle style, bool isOn)
{
    const int others = static_cast<int>(layer.fontStyle) & ~static_cast<int>(style);
    layer.fontStyle = static_cast<FontStyle>(others | (isOn ? static_cast<int>(style) : 0));
}

static const std::map<QString, LayerProperty>& layerProperties()
{
    static const std::map<QString, LayerProperty> PROPERTIES {
        { "layer.type", { [](const SymbolLayer& l) { return QVariant(static_cast<int>(l.type)); }, nullptr } },
        { "layer.x", { [](const SymbolLayer& l) { return QVariant(l.pos.x()); },
                       [](SymbolLayer& l, const QVariant& v) { l.pos.setX(number(v, -100.0, 100.0)); } } },
        // Upwards, as everywhere in the interface where the user moves something
        { "layer.y", { [](const SymbolLayer& l) { return QVariant(l.pos.y() == 0.0 ? 0.0 : -l.pos.y()); },
                       [](SymbolLayer& l, const QVariant& v) { l.pos.setY(-number(v, -100.0, 100.0)); } } },
        { "layer.scale", { [](const SymbolLayer& l) { return QVariant(l.scale * 100.0); },
                           [](SymbolLayer& l, const QVariant& v) { l.scale = number(v, 1.0, 10000.0) / 100.0; } } },
        { "layer.angle", { [](const SymbolLayer& l) { return QVariant(l.angle); },
                           [](SymbolLayer& l, const QVariant& v) { l.angle = number(v, -360.0, 360.0); } } },
        { "layer.text", { [](const SymbolLayer& l) { return QVariant(l.text.toQString()); },
                          [](SymbolLayer& l, const QVariant& v) { l.text = v.toString(); } } },
        { "layer.font", { [](const SymbolLayer& l) { return QVariant(l.font.toQString()); },
                          [](SymbolLayer& l, const QVariant& v) { l.font = v.toString(); } } },
        { "layer.fontSize", { [](const SymbolLayer& l) { return QVariant(l.fontSize); },
                              [](SymbolLayer& l, const QVariant& v) { l.fontSize = number(v, 1.0, 200.0); } } },
        { "layer.bold", { [](const SymbolLayer& l) { return QVariant(hasStyle(l, FontStyle::Bold)); },
                          [](SymbolLayer& l, const QVariant& v) { setStyle(l, FontStyle::Bold, v.toBool()); } } },
        { "layer.italic", { [](const SymbolLayer& l) { return QVariant(hasStyle(l, FontStyle::Italic)); },
                            [](SymbolLayer& l, const QVariant& v) { setStyle(l, FontStyle::Italic, v.toBool()); } } },
        { "layer.underline", { [](const SymbolLayer& l) { return QVariant(hasStyle(l, FontStyle::Underline)); },
                               [](SymbolLayer& l, const QVariant& v) { setStyle(l, FontStyle::Underline, v.toBool()); } } },
        { "layer.letterSpacing", { [](const SymbolLayer& l) { return QVariant(l.letterSpacing); },
                                   [](SymbolLayer& l, const QVariant& v) { l.letterSpacing = number(v, -50.0, 500.0); } } },
        { "layer.frame", { [](const SymbolLayer& l) { return QVariant(static_cast<int>(l.frame)); },
                           [](SymbolLayer& l, const QVariant& v) { l.frame = choice(v, SymbolLayer::Frame::Circle); } } },
        { "layer.framePadding", { [](const SymbolLayer& l) { return QVariant(l.framePadding); },
                                  [](SymbolLayer& l, const QVariant& v) { l.framePadding = number(v, 0.0, 10.0); } } },
        { "layer.frameWidth", { [](const SymbolLayer& l) { return QVariant(l.frameWidth); },
                                [](SymbolLayer& l, const QVariant& v) { l.frameWidth = number(v, 0.01, 10.0); } } },
        { "layer.color", { [](const SymbolLayer& l) { return colorName(l.color); },
                           [](SymbolLayer& l, const QVariant& v) { l.color = colorOf(v); } } },
        { "layer.dash", { [](const SymbolLayer& l) { return QVariant(static_cast<int>(l.dash)); },
                          [](SymbolLayer& l, const QVariant& v) { l.dash = choice(v, LineType::DOTTED); } } },
        { "layer.roundEnds", { [](const SymbolLayer& l) { return QVariant(l.hasRoundEnds); },
                               [](SymbolLayer& l, const QVariant& v) { l.hasRoundEnds = v.toBool(); } } },
        { "layer.roundCorners", { [](const SymbolLayer& l) { return QVariant(l.hasRoundCorners); },
                                  [](SymbolLayer& l, const QVariant& v) { l.hasRoundCorners = v.toBool(); } } },
        { "layer.width", { [](const SymbolLayer& l) { return QVariant(l.strokeWidth); },
                           [](SymbolLayer& l, const QVariant& v) { l.strokeWidth = number(v, 0.0, 10.0); } } },
        { "layer.filled", { [](const SymbolLayer& l) { return QVariant(l.filled); },
                            [](SymbolLayer& l, const QVariant& v) { l.filled = v.toBool(); } } },
    };
    return PROPERTIES;
}

QVariantMap SymbolProperties::read(const SymbolEditorDocument& document)
{
    QVariantMap values;
    for (const auto& [name, property] : properties()) {
        values[name] = property.read(document.definition());
    }
    if (!document.selection().empty()) {
        const SymbolLayer& layer = document.layers().at(*document.selection().cbegin());
        for (const auto& [name, property] : layerProperties()) {
            values[name] = property.read(layer);
        }
    }
    return values;
}

bool SymbolProperties::isUsual(const SymbolEditorDocument& document, const QString& name)
{
    const SymbolDefinition& definition = document.definition();
    SymbolDefinition usual;
    usual.kind = definition.kind;
    usual.body.dash = definition.body.dash;
    usual.body.width = definition.body.width;
    usual.startCap = SymbolLineEnds::ofType(definition.startCap.type);
    usual.startCap.size = definition.startCap.size;
    usual.endCap = SymbolLineEnds::ofType(definition.endCap.type);
    usual.endCap.size = definition.endCap.size;
    usual.shape.dash = definition.shape.dash;
    usual.shape.strokeWidth = definition.shape.strokeWidth;
    usual.shape.padding = definition.shape.padding;

    const auto property = properties().find(name);
    if (property != properties().cend()) {
        return property->second.read(definition) == property->second.read(usual);
    }
    const auto layerProperty = layerProperties().find(name);
    if (layerProperty == layerProperties().cend() || document.selection().empty()) {
        return true;
    }
    return layerProperty->second.read(document.layers().at(*document.selection().cbegin())) == layerProperty->second.read(SymbolLayer());
}

bool SymbolProperties::write(SymbolEditorDocument& document, const QString& name, const QVariant& value)
{
    const auto property = properties().find(name);
    if (property != properties().cend()) {
        document.change([&](SymbolDefinition& definition) { property->second.write(definition, value); }, name.toStdString());
        return true;
    }

    const auto layerProperty = layerProperties().find(name);
    if (layerProperty == layerProperties().cend() || !layerProperty->second.write) {
        return false;
    }
    if (document.selection().empty()) {
        return true;
    }

    // Several layers stay together when their place is typed in
    if (name == "layer.x" || name == "layer.y") {
        SymbolLayer first = document.layers().at(*document.selection().cbegin());
        const PointF before = first.pos;
        layerProperty->second.write(first, value);
        const PointF delta = first.pos - before;
        document.changeSelected([&delta](SymbolLayer& layer) { LayerGeometry::translate(layer, delta); }, name.toStdString());
        return true;
    }
    document.changeSelected([&](SymbolLayer& layer) { layerProperty->second.write(layer, value); }, name.toStdString());
    return true;
}

QStringList SymbolProperties::names()
{
    QStringList names;
    for (const auto& pair : properties()) {
        names << pair.first;
    }
    for (const auto& pair : layerProperties()) {
        names << pair.first;
    }
    return names;
}
