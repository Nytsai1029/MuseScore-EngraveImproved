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

#include "layergeometry.h"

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
#define CHOICE(FIELD, LAST) \
    Property { \
        [](const SymbolDefinition& d) { return QVariant(static_cast<int>(d.FIELD)); }, \
        [](SymbolDefinition& d, const QVariant& v) { d.FIELD = choice(v, LAST); } \
    }

static const std::map<QString, Property>& properties()
{
    static const std::map<QString, Property> PROPERTIES {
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

        { "anchor", CHOICE(anchor, SymbolDefinition::Anchor::Note) },
        { "placement", CHOICE(placement, PlacementV::BELOW) },
        { "align", CHOICE(align, AlignH::HCENTER) },
        { "avoidsCollisions", FLAG(avoidsCollisions) },
        { "distance", NUMBER(distance, -20.0, 20.0) },
        { "durationLine", TEXT(durationLine) },
        { "transitionLine", TEXT(transitionLine) },

        { "line.type", {
              [](const SymbolDefinition& d) { return QVariant(static_cast<int>(d.body.type)); },
              [](SymbolDefinition& d, const QVariant& v) {
            d.body.type = choice(v, SymbolLineBody::Type::Profile);
            // Something to see and to work with
            if (d.body.type == SymbolLineBody::Type::Profile && d.body.profile.size() < 2) {
                d.body.profile = { PointF(0.0, 0.0), PointF(1.0, 1.0) };
            }
            if (d.body.type == SymbolLineBody::Type::Glyphs && d.body.glyph.empty()) {
                d.body.glyph = u"wiggleTrill";
            }
        } } },
        { "line.dash", CHOICE(body.dash, LineType::DOTTED) },
        { "line.width", NUMBER(body.width, 0.01, 10.0) },
        { "line.gap", NUMBER(body.gap, 0.0, 10.0) },
        { "line.glyph", TEXT(body.glyph) },
        { "line.text", {
              [](const SymbolDefinition& d) { return QVariant(d.body.middleText().toQString()); },
              [](SymbolDefinition& d, const QVariant& v) {
            const SymbolDrawing::Params params = SymbolDrawing::params(DefaultStyle::defaultStyle(), SPATIUM20);
            d.body.setMiddleText(SymbolDrawing::middleText(SymbolLineBody::withPrimes(v.toString()), params));
        } } },
        { "startCap.type", CHOICE(startCap.type, SymbolLineCap::Type::Layers) },
        { "startCap.size", NUMBER(startCap.size, -10.0, 10.0) },
        { "endCap.type", CHOICE(endCap.type, SymbolLineCap::Type::Layers) },
        { "endCap.size", NUMBER(endCap.size, -10.0, 10.0) },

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
        { "shape.radius", NUMBER(shape.cornerRadius, 0.0, 10.0) },
        { "shape.padding", NUMBER(shape.padding, 0.0, 10.0) },
        { "shape.fill", NUMBER(shape.fillOpacity, 0.0, 1.0) },
        { "shape.closed", FLAG(shape.closed) },
        { "shape.curved", FLAG(shape.curved) },
    };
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
