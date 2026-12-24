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

#include <QQmlContext>
#include <QQmlEngine>
#include <QTemporaryDir>

#include "modularity/ioc.h"

#include "engraving/symbols/symboldefinitionrw.h"
#include "engraving/symbols/symboldrawing.h"
#include "engraving/symbols/symbolinsertion.h"

#include "symbols/internal/symbollibraryservice.h"
#include "symbols/view/symboleditormodel.h"

using namespace mu::symbols;
using namespace mu::engraving;
using namespace muse;

static const String BOX(u"builtin.shape.box");

class Symbols_EditorModelTests : public ::testing::Test
{
protected:
    void SetUp() override
    {
        ASSERT_TRUE(m_dir.isValid());
        m_service = std::make_shared<SymbolLibraryService>(modularity::globalCtx());
        m_service->init(io::path_t(m_dir.path()) + "/symbols");
        modularity::globalIoc()->registerExport<ISymbolLibraryService>("symbols_tests", m_service);
        open();
    }

    void TearDown() override
    {
        m_model.reset();
        modularity::globalIoc()->unregister<ISymbolLibraryService>("symbols_tests");
    }

    //! Each time in another editor, as in the app
    void open(const String& id = String(), int kind = 0)
    {
        m_model = std::make_unique<SymbolEditorModel>();
        QQmlEngine::setContextForObject(m_model.get(), m_engine.rootContext());
        QObject::connect(m_model.get(), &SymbolEditorModel::scopeChanged, [this]() { m_shownScope = m_model->scope(); });
        m_model->load(id, false, kind);
    }

    SymbolDefinitionPtr edited() const { return m_model->definition().value<SymbolDefinitionPtr>(); }
    QVariant value(const QString& name) const { return m_model->values().value(name); }

    SymbolDefinitionPtr addOwn(const SymbolDefinition& definition)
    {
        const auto added = std::make_shared<const SymbolDefinition>(definition);
        EXPECT_TRUE(m_service->save(added));
        return added;
    }

    QTemporaryDir m_dir;
    QQmlEngine m_engine;
    std::shared_ptr<SymbolLibraryService> m_service;
    std::unique_ptr<SymbolEditorModel> m_model;
    QString m_shownScope;
};

static SymbolDefinition ownLine(const String& id)
{
    SymbolDefinition line;
    line.id = id;
    line.name = id;
    line.kind = SymbolKind::Line;
    line.body.dash = LineType::DOTTED;
    line.body.width = 0.3;
    line.endCap.type = SymbolLineCap::Type::OpenArrow;
    line.endCap.size = 2.0;
    return line;
}

TEST_F(Symbols_EditorModelTests, lineBehindABoxHasItsOwnStyle)
{
    open(String(), static_cast<int>(SymbolKind::Shape));
    EXPECT_EQ(value("boxLine").toString(), QString()); // the plain arrow
    EXPECT_FALSE(m_model->canUndo());
    EXPECT_EQ(value("line.width").toDouble(), SymbolDrawing::plainContinuation()->body.width);
    EXPECT_EQ(value("endCap.type").toInt(), static_cast<int>(SymbolLineCap::Type::Arrow));

    m_model->setValue("line.width", 0.8);
    m_model->setValue("line.dash", static_cast<int>(LineType::DASHED));
    m_model->setValue("endCap.size", 3.0);
    EXPECT_EQ(value("boxLine").toString(), "own");
    EXPECT_EQ(m_model->boxLines().front().toMap()["value"].toString(), "own");
    EXPECT_TRUE(m_model->save());

    const SymbolDefinitionPtr saved = m_service->definition(edited()->id);
    ASSERT_TRUE(saved);
    EXPECT_TRUE(saved->shape.hasOwnLine);
    EXPECT_EQ(saved->body.width, 0.8);
    EXPECT_EQ(saved->body.dash, LineType::DASHED);
    EXPECT_EQ(saved->endCap.size, 3.0);

    // And it is there when it is opened again
    open(saved->id);
    EXPECT_FALSE(m_model->hasChanges());
    EXPECT_EQ(value("line.width").toDouble(), 0.8);
}

TEST_F(Symbols_EditorModelTests, lineBehindABoxTakesTheLookOfAnother)
{
    addOwn(ownLine(u"mine"));
    open(String(), static_cast<int>(SymbolKind::Shape));
    m_model->setValue("boxLine", "mine");
    EXPECT_EQ(value("boxLine").toString(), "mine");
    EXPECT_EQ(value("line.width").toDouble(), 0.3);
    EXPECT_EQ(value("endCap.type").toInt(), static_cast<int>(SymbolLineCap::Type::OpenArrow));
    m_model->undo();
    EXPECT_EQ(value("boxLine").toString(), QString());
    m_model->redo();

    // The line itself stays as it is, and so does the box when the line is changed or deleted
    m_model->setValue("line.width", 1.0);
    EXPECT_TRUE(m_model->save());
    EXPECT_NEAR(m_service->definition(u"mine")->body.width, 0.3, 1e-9);
    EXPECT_TRUE(m_service->remove(u"mine"));
    EXPECT_EQ(m_service->definition(edited()->id)->endCap.type, SymbolLineCap::Type::OpenArrow);
    EXPECT_TRUE(edited()->shape.continuationLine.empty());

    // Back to the plain one: nothing is kept that it does not need
    m_model->setValue("boxLine", QString());
    EXPECT_TRUE(m_model->save());
    EXPECT_FALSE(m_service->definition(edited()->id)->shape.hasOwnLine);
}

TEST_F(Symbols_EditorModelTests, boxThatNamesALineOpensWithItsLook)
{
    // As it was saved before a box had a line of its own
    addOwn(ownLine(u"mine"));
    SymbolDefinition box;
    box.id = u"old box";
    box.name = u"Old box";
    box.kind = SymbolKind::Shape;
    box.shape.continuationLine = u"mine";
    addOwn(box);

    open(u"old box");
    EXPECT_EQ(value("boxLine").toString(), "mine");
    EXPECT_FALSE(m_model->hasChanges());
    m_model->setValue("line.width", 0.5);
    EXPECT_TRUE(m_model->save());
    const SymbolDefinitionPtr saved = m_service->definition(u"old box");
    EXPECT_TRUE(saved->shape.hasOwnLine);
    EXPECT_TRUE(saved->shape.continuationLine.empty());
    EXPECT_EQ(saved->body.width, 0.5);
    EXPECT_EQ(saved->body.dash, LineType::DOTTED);

    // One whose line is not there has a plain arrow
    box.id = u"lonely box";
    box.shape.continuationLine = u"nowhere";
    addOwn(box);
    open(u"lonely box");
    EXPECT_EQ(value("boxLine").toString(), QString());
}

TEST_F(Symbols_EditorModelTests, drawnEndsOfTheLineBehindABox)
{
    open(String(), static_cast<int>(SymbolKind::Shape));
    EXPECT_TRUE(m_model->parts().isEmpty());
    m_model->setValue("endCap.type", static_cast<int>(SymbolLineCap::Type::Layers));
    ASSERT_EQ(m_model->parts().size(), 2);
    m_model->setPart(m_model->parts().back().toMap()["value"].toInt());
    EXPECT_TRUE(m_model->hasLayers());
    m_model->addGlyph("fermataAbove");
    EXPECT_EQ(edited()->endCap.layers.size(), size_t(1));
    m_model->setValue("endCap.type", static_cast<int>(SymbolLineCap::Type::Arrow));
    EXPECT_FALSE(m_model->hasLayers()); // back at the box
    EXPECT_TRUE(m_model->parts().isEmpty());

    // A contour has none
    m_model->setValue("shape.type", static_cast<int>(SymbolShapeStyle::Type::Contour));
    EXPECT_TRUE(m_model->save());
    EXPECT_FALSE(m_service->definition(edited()->id)->shape.hasOwnLine);
}

TEST_F(Symbols_EditorModelTests, builtInSymbolCanBeChanged)
{
    open(BOX);
    EXPECT_FALSE(m_model->hasChanges());
    EXPECT_FALSE(m_model->canBeDefault()); // it is nothing else
    EXPECT_EQ(m_shownScope, QString("Changes what is added from now on"));
    m_model->setValue("line.width", 0.2);
    m_model->setValue("shape.radius", 0.5);
    EXPECT_TRUE(m_model->save());

    const SymbolDefinitionPtr changed = m_service->definition(BOX);
    EXPECT_EQ(changed->body.width, 0.2);
    EXPECT_EQ(changed->shape.cornerRadius, 0.5);
    EXPECT_EQ(changed->name, SymbolLibraryService::find(m_service->builtIn(), BOX)->name); // it is still shown in the user's language

    // The same one is opened again, and changed again
    open(BOX);
    EXPECT_EQ(value("shape.radius").toDouble(), 0.5);
    EXPECT_EQ(m_shownScope, QString("Changes what is added from now on"));
    m_model->setValue("shape.radius", 1.0);
    EXPECT_TRUE(m_model->save());
    EXPECT_EQ(m_service->own().size(), size_t(1));
}

TEST_F(Symbols_EditorModelTests, changedLineIsOfferedOnce)
{
    const String arrow(u"builtin.line.arrow");
    ASSERT_TRUE(m_service->definition(arrow));
    open(String(), static_cast<int>(SymbolKind::Shape));
    const int count = static_cast<int>(m_model->lines().size());
    open(arrow);
    m_model->setValue("line.width", 0.7);
    EXPECT_TRUE(m_model->save());

    open(String(), static_cast<int>(SymbolKind::Shape));
    EXPECT_EQ(m_model->lines().size(), count);
    m_model->setValue("boxLine", arrow.toQString());
    EXPECT_NEAR(value("line.width").toDouble(), 0.7, 1e-9);
    EXPECT_EQ(value("boxLine").toString(), arrow.toQString());
}

TEST_F(Symbols_EditorModelTests, plainLinesOfTechniquesCanBeChanged)
{
    const String duration(SymbolInsertion::PLAIN_DURATION);
    EXPECT_EQ(m_service->source(duration), SymbolSource::BuiltIn);
    open(duration);
    m_model->setValue("line.dash", static_cast<int>(LineType::DOTTED));
    EXPECT_TRUE(m_model->save());
    EXPECT_TRUE(m_service->isChangedBuiltIn(duration));
    ASSERT_EQ(m_service->plainLines().size(), size_t(2));
    EXPECT_EQ(m_service->plainLines().back()->body.dash, LineType::DOTTED);
    EXPECT_TRUE(m_service->remove(duration));
    EXPECT_EQ(m_service->plainLines().back()->body.dash, LineType::DASHED);
}

TEST_F(Symbols_EditorModelTests, lineGetsATextInItsMiddle)
{
    open(String(), static_cast<int>(SymbolKind::Line));
    EXPECT_TRUE(value("line.text").toString().isEmpty());
    const int parts = static_cast<int>(m_model->parts().size());
    m_model->setValue("line.text", "3''");
    EXPECT_EQ(value("line.text").toString(), QString::fromUtf8("3″"));
    ASSERT_GT(m_model->parts().size(), parts); // it can be drawn too

    // Its size stays when the text is another one
    m_model->setPart(static_cast<int>(SymbolEditorDocument::Part::Middle));
    ASSERT_TRUE(m_model->document()->hasLayers());
    m_model->document()->selectAll();
    m_model->setValue("layer.fontSize", 20.0);
    m_model->setValue("line.text", "free");
    ASSERT_EQ(m_model->document()->definition().body.middle.size(), size_t(1));
    EXPECT_EQ(m_model->document()->definition().body.middle.front().fontSize, 20.0);

    m_model->setValue("line.text", QString());
    EXPECT_EQ(m_model->parts().size(), parts);
    EXPECT_EQ(m_model->document()->part(), SymbolEditorDocument::Part::Main);
    m_model->undo(); // both texts are one step: they were typed one after the other
    EXPECT_EQ(value("line.text").toString(), QString::fromUtf8("3″"));
}
