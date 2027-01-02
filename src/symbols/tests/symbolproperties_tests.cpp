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
#include <gtest/gtest.h>

#include "engraving/dom/mscore.h"
#include "engraving/style/defaultstyle.h"
#include "engraving/symbols/symboldrawing.h"

#include "symbols/internal/editor/symbollooks.h"
#include "symbols/internal/editor/symbolproperties.h"

using namespace mu::symbols;
using namespace mu::engraving;

class Symbols_PropertiesTests : public ::testing::Test
{
protected:
    void SetUp() override
    {
        SymbolDefinition definition;
        definition.id = u"id";
        SymbolLayer glyph;
        glyph.glyph = u"stringsDownBow";
        SymbolLayer text;
        text.type = SymbolLayer::Type::Text;
        text.text = u"abc";
        text.pos = muse::PointF(2.0, 1.0);
        SymbolLayer outline;
        outline.type = SymbolLayer::Type::Path;
        outline.path.moveTo(0.0, 0.0);
        outline.path.lineTo(1.0, 1.0);
        definition.layers = { glyph, text, outline };
        m_document.open(definition);
    }

    //! Of the kind that has the setting
    void openFor(const QString& name)
    {
        SymbolDefinition definition = m_document.definition();
        definition.kind = name.startsWith("line.") || name.startsWith("middle.") || name.contains("Cap.") ? SymbolKind::Line
                          : name.startsWith("shape.") ? SymbolKind::Shape
                          : name == "isCluster" ? SymbolKind::Notehead : SymbolKind::Symbol;
        definition.startCap.type = SymbolLineCap::Type::Hook;
        definition.endCap.type = SymbolLineCap::Type::Hook;
        definition.body.profile = { muse::PointF(0.0, 1.0), muse::PointF(1.0, 2.0) };
        m_document.open(definition);
        if (definition.kind == SymbolKind::Symbol) {
            static const QStringList OF_OUTLINES { "layer.width", "layer.filled", "layer.dash", "layer.roundEnds", "layer.roundCorners" };
            m_document.select({ OF_OUTLINES.contains(name) ? size_t(2) : size_t(1) });
        }
    }

    QVariant value(const char* name) const { return SymbolProperties::read(m_document)[name]; }

    SymbolDrawing::LineParts lineParts() const
    {
        SymbolLineGeometry line;
        line.end = muse::PointF(10.0 * SPATIUM20, 0.0);
        return SymbolDrawing::lineParts(m_document.definition(), line, SymbolDrawing::params(DefaultStyle::defaultStyle(), SPATIUM20));
    }

    muse::RectF bodyBox() const { return lineParts().body; }

    SymbolEditorDocument m_document;
};

//! Every setting takes another value, shows it, and one step takes it back
TEST_F(Symbols_PropertiesTests, everySettingIsReadWrittenAndUndone)
{
    for (const QString& name : SymbolProperties::names()) {
        if (name == "layer.type" || name == "kind") {
            continue; // the one is only read, the other one changes what is selected
        }
        openFor(name);
        const QVariant before = SymbolProperties::read(m_document)[name];
        ASSERT_TRUE(before.isValid()) << name.toStdString();

        QVariant other;
        switch (before.typeId()) {
        case QMetaType::Bool: other = !before.toBool();
            break;
        case QMetaType::Int: other = name == "line.count" ? 4 : before.toInt() == 0 ? 1 : 0;
            break;
        case QMetaType::Double: other = before.toDouble() == 0.5 ? 0.25 : name == "layer.scale" || name == "layer.fontSize" || name == "line.glyphScale"
                                        ? 50.0 : 0.5;
            break;
        default: other = name.toLower().endsWith("color") ? QString("#80102030") : QString("other");
            break;
        }
        EXPECT_TRUE(SymbolProperties::write(m_document, name, other)) << name.toStdString();
        const QVariant after = SymbolProperties::read(m_document)[name];
        if (before.typeId() == QMetaType::Double) {
            EXPECT_NEAR(after.toDouble(), other.toDouble(), 1e-9) << name.toStdString();
        } else {
            EXPECT_EQ(after, other) << name.toStdString();
        }
        ASSERT_TRUE(m_document.canUndo()) << name.toStdString();
        m_document.undo();
        EXPECT_EQ(SymbolProperties::read(m_document)[name], before) << name.toStdString();
        EXPECT_FALSE(m_document.canUndo()) << name.toStdString();
    }
}

TEST_F(Symbols_PropertiesTests, valuesOutOfRangeAreBroughtBack)
{
    openFor("shape.fill");
    SymbolProperties::write(m_document, "shape.fill", 7.0);
    EXPECT_NEAR(value("shape.fill").toDouble(), 7.0, 1e-9);
    SymbolProperties::write(m_document, "shape.fill", 700.0);
    EXPECT_EQ(value("shape.fill").toDouble(), 100.0);
    openFor("line.width");
    SymbolProperties::write(m_document, "line.width", -3.0);
    EXPECT_EQ(value("line.width").toDouble(), 0.01);
    openFor("placement");
    SymbolProperties::write(m_document, "placement", 99);
    EXPECT_EQ(value("placement").toInt(), 1);
    SymbolProperties::write(m_document, "distance", "nonsense");
    EXPECT_EQ(value("distance").toDouble(), 0.0);
    EXPECT_FALSE(SymbolProperties::write(m_document, "nonsense", 1));
}

TEST_F(Symbols_PropertiesTests, settingsOfOtherKindsAreIgnored)
{
    SymbolProperties::write(m_document, "shape.width", 3.0);
    EXPECT_FALSE(m_document.canUndo());
    EXPECT_NE(value("shape.width").toDouble(), 3.0);
}

TEST_F(Symbols_PropertiesTests, wordsAreSeparated)
{
    SymbolProperties::write(m_document, "words", QString::fromUtf8("pont, sul pont ，近码、;; "));
    const std::vector<String> expected { u"pont", u"sul pont", u"近码" };
    EXPECT_EQ(m_document.definition().words, expected);
}

TEST_F(Symbols_PropertiesTests, layersStayTogether)
{
    m_document.selectAll();
    SymbolProperties::write(m_document, "layer.x", 5.0);
    EXPECT_EQ(m_document.layers().at(0).pos, muse::PointF(5.0, 0.0));
    EXPECT_EQ(m_document.layers().at(1).pos, muse::PointF(7.0, 1.0));
    SymbolProperties::write(m_document, "layer.y", 2.0); // upwards
    EXPECT_EQ(m_document.layers().at(0).pos, muse::PointF(5.0, -2.0));
    EXPECT_EQ(value("layer.y").toDouble(), 2.0);
}

TEST_F(Symbols_PropertiesTests, thereIsSomethingToSeeAfterAChoice)
{
    for (int look = 1; look < SymbolLooks::LINE_COUNT; ++look) {
        openFor("line.look");
        SymbolProperties::write(m_document, "line.look", look);
        EXPECT_EQ(value("line.look").toInt(), look);
        EXPECT_FALSE(bodyBox().isNull()) << look;
    }
    for (int look = 1; look < SymbolLooks::END_COUNT; ++look) {
        for (const char* end : { "startCap.look", "endCap.look" }) {
            openFor(end);
            SymbolProperties::write(m_document, end, look);
            EXPECT_EQ(value(end).toInt(), look);
            const SymbolDrawing::LineParts parts = lineParts();
            EXPECT_FALSE((QString(end) == "endCap.look" ? parts.end : parts.start).isNull()) << end << look;
        }
    }
    openFor("shape.type");
    SymbolProperties::write(m_document, "shape.type", static_cast<int>(SymbolShapeStyle::Type::Contour));
    EXPECT_GE(m_document.definition().shape.points.size(), size_t(2));
}

TEST_F(Symbols_PropertiesTests, endsKeepWhatTheyShare)
{
    openFor("endCap.look");
    SymbolProperties::write(m_document, "endCap.look", static_cast<int>(SymbolLooks::End::Arrow));
    SymbolProperties::write(m_document, "endCap.size", 2.0);
    EXPECT_NEAR(value("endCap.width").toDouble(), 1.6, 1e-9); // it grows as a whole
    SymbolProperties::write(m_document, "endCap.width", 1.0);
    EXPECT_NEAR(value("endCap.size").toDouble(), 2.0, 1e-9);
    SymbolProperties::write(m_document, "endCap.look", static_cast<int>(SymbolLooks::End::OpenArrow));
    EXPECT_NEAR(value("endCap.size").toDouble(), 2.0, 1e-9);
    EXPECT_NEAR(value("endCap.width").toDouble(), 1.0, 1e-9);

    // The text is there again after another look
    SymbolProperties::write(m_document, "endCap.look", static_cast<int>(SymbolLooks::End::Text));
    m_document.change([](SymbolDefinition& definition) { definition.endCap.layers.front().text = u"tasto"; });
    SymbolProperties::write(m_document, "endCap.look", static_cast<int>(SymbolLooks::End::Circle));
    SymbolProperties::write(m_document, "endCap.look", static_cast<int>(SymbolLooks::End::Text));
    EXPECT_EQ(m_document.definition().endCap.layers.front().text, String(u"tasto"));

    // A hook goes up or down, and keeps its height
    SymbolProperties::write(m_document, "endCap.look", static_cast<int>(SymbolLooks::End::Hook));
    SymbolProperties::write(m_document, "endCap.isUp", true);
    SymbolProperties::write(m_document, "endCap.size", 1.5);
    EXPECT_NEAR(m_document.definition().endCap.size, -1.5, 1e-9);
}

TEST_F(Symbols_PropertiesTests, drawingStartsWithWhatIsThere)
{
    openFor("endCap.look");
    SymbolProperties::write(m_document, "endCap.look", static_cast<int>(SymbolLooks::End::Arrow));
    SymbolProperties::write(m_document, "endCap.notch", 40.0);
    const muse::RectF arrow = lineParts().end;
    SymbolProperties::write(m_document, "endCap.look", static_cast<int>(SymbolLooks::End::Drawing));
    EXPECT_EQ(m_document.definition().endCap.layers.size(), size_t(1));
    EXPECT_NEAR(lineParts().end.width(), arrow.width(), 0.01);
    EXPECT_NEAR(lineParts().end.height(), arrow.height(), 0.01);
}

TEST_F(Symbols_PropertiesTests, heightScalesTheWholeWave)
{
    openFor("line.height");
    SymbolProperties::write(m_document, "line.height", 4.0);
    EXPECT_NEAR(m_document.definition().body.profile.at(0).y(), 2.0, 1e-9);
    EXPECT_NEAR(m_document.definition().body.profile.at(1).y(), 4.0, 1e-9);
}

TEST_F(Symbols_PropertiesTests, somethingNewIsUsual)
{
    for (const QString& name : SymbolProperties::names()) {
        static const QStringList ALWAYS_OWN { "name", "line.height", "endCap.look", "startCap.look", "layer.type", "layer.text", "layer.x",
                                              "layer.y", "layer.width" };
        if (ALWAYS_OWN.contains(name)) {
            continue;
        }
        openFor(name);
        EXPECT_TRUE(SymbolProperties::isUsual(m_document, name)) << name.toStdString();
    }
    openFor("line.dashGap");
    SymbolProperties::write(m_document, "line.width", 0.4); // the usual gap goes with it
    EXPECT_TRUE(SymbolProperties::isUsual(m_document, "line.dashGap"));
    SymbolProperties::write(m_document, "line.dashGap", 0.1);
    EXPECT_FALSE(SymbolProperties::isUsual(m_document, "line.dashGap"));
}
