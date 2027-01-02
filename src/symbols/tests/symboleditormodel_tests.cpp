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

#include <random>

#include <QCoreApplication>
#include <QImage>
#include <QMouseEvent>
#include <QPainter>
#include <QQmlContext>
#include <QQmlEngine>
#include <QTemporaryDir>

#include "modularity/ioc.h"

#include "engraving/symbols/symboldefinitionrw.h"
#include "engraving/symbols/symboldrawing.h"
#include "engraving/symbols/symbolinsertion.h"

#include "symbols/internal/editor/symbollooks.h"
#include "symbols/internal/editor/symbolproperties.h"
#include "symbols/internal/symbollibraryservice.h"
#include "symbols/view/symbolcanvas.h"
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
    EXPECT_EQ(value("endCap.look").toInt(), static_cast<int>(SymbolLooks::End::Arrow));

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
    EXPECT_EQ(value("endCap.look").toInt(), static_cast<int>(SymbolLooks::End::OpenArrow));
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
    ASSERT_EQ(m_model->parts().size(), 5); // the box, and the line with its ends and its middle
    m_model->setPart(m_model->parts().back().toMap()["value"].toInt());
    EXPECT_FALSE(m_model->hasLayers()); // an arrow
    m_model->setValue("endCap.look", static_cast<int>(SymbolLooks::End::Drawing));
    EXPECT_TRUE(m_model->hasLayers());
    m_model->addGlyph("fermataAbove");
    EXPECT_EQ(edited()->endCap.layers.size(), size_t(2)); // the arrow is the first one
    m_model->setValue("endCap.look", static_cast<int>(SymbolLooks::End::Arrow));
    EXPECT_FALSE(m_model->hasLayers());
    EXPECT_EQ(m_model->selectedCount(), 0);
    EXPECT_EQ(m_model->document()->part(), SymbolEditorDocument::Part::EndCap);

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
    ASSERT_EQ(m_model->parts().size(), 4);
    m_model->setValue("line.text", "3''");
    EXPECT_EQ(value("line.text").toString(), QString::fromUtf8("3″"));

    // Its size stays when the text is another one
    m_model->setPart(static_cast<int>(SymbolEditorDocument::Part::Middle));
    ASSERT_TRUE(m_model->document()->hasLayers());
    EXPECT_EQ(m_model->selectedCount(), 1); // so that its font can be set at once
    m_model->setValue("layer.fontSize", 20.0);
    m_model->setValue("line.text", "free");
    ASSERT_EQ(m_model->document()->definition().body.middle.size(), size_t(1));
    EXPECT_EQ(m_model->document()->definition().body.middle.front().fontSize, 20.0);

    m_model->setValue("line.text", QString());
    EXPECT_EQ(m_model->selectedCount(), 0);
    m_model->undo(); // both texts are one step: they were typed one after the other
    EXPECT_EQ(value("line.text").toString(), QString::fromUtf8("3″"));
}

TEST_F(Symbols_EditorModelTests, newLineStartsFromALookThatIsThere)
{
    addOwn(ownLine(u"mine"));
    for (const SymbolKind kind : { SymbolKind::Symbol, SymbolKind::Line, SymbolKind::Notehead, SymbolKind::Shape }) {
        open(String(), static_cast<int>(kind));
        const QVariantList looks = m_model->readyLooks();
        ASSERT_GE(looks.size(), 3) << static_cast<int>(kind);
        for (const QVariant& look : looks) {
            const SymbolDefinitionPtr definition = look.toMap()["definition"].value<SymbolDefinitionPtr>();
            ASSERT_TRUE(definition);
            EXPECT_EQ(definition->kind, kind);
            const String id = edited()->id;
            const String name = edited()->name;
            m_model->takeLook(look.toMap()["id"].toString());
            EXPECT_EQ(edited()->id, id);
            EXPECT_EQ(edited()->name, name);
            EXPECT_TRUE(SymbolDrawing::definitionShape(*edited(), SymbolDrawing::params(m_model->style(), SPATIUM20)).bbox()
                        == SymbolDrawing::definitionShape(*definition, SymbolDrawing::params(m_model->style(), SPATIUM20)).bbox())
                << definition->id.toStdString();
        }
    }

    open(String(), static_cast<int>(SymbolKind::Line));
    EXPECT_EQ(m_model->readyLooks().front().toMap()["id"].toString(), "mine"); // the own ones first
    m_model->takeLook("mine");
    EXPECT_EQ(edited()->body.width, 0.3);
    m_model->undo();
    EXPECT_FALSE(m_model->canUndo());
    EXPECT_NE(edited()->body.width, 0.3);
}

TEST_F(Symbols_EditorModelTests, arrowBecomesAnOutlineToDraw)
{
    open(String(), static_cast<int>(SymbolKind::Line));
    for (const auto& [part, look] : { std::pair(SymbolEditorDocument::Part::StartCap, "startCap.look"),
                                      std::pair(SymbolEditorDocument::Part::EndCap, "endCap.look") }) {
        m_model->setPart(static_cast<int>(part));
        m_model->setValue(look, static_cast<int>(SymbolLooks::End::Arrow));
        const SymbolDrawing::Params params = SymbolDrawing::params(m_model->style(), SPATIUM20);
        const RectF before = SymbolDrawing::definitionShape(*edited(), params).bbox();
        const RectF line = m_model->canvas()->partBox(SymbolEditorDocument::Part::Main);
        m_model->turnEndIntoDrawing();
        EXPECT_TRUE(m_model->hasLayers());
        const RectF lineAfter = m_model->canvas()->partBox(SymbolEditorDocument::Part::Main);
        EXPECT_NEAR(line.width(), lineAfter.width(), 0.01); // it still touches the arrow
        EXPECT_EQ(m_model->selectedCount(), 1);
        const RectF after = SymbolDrawing::definitionShape(*edited(), params).bbox();
        EXPECT_NEAR(before.left(), after.left(), 0.01);
        EXPECT_NEAR(before.width(), after.width(), 0.01);
        EXPECT_NEAR(before.height(), after.height(), 0.01);
        m_model->undo();
        EXPECT_FALSE(m_model->hasLayers());
    }
    m_model->setPart(static_cast<int>(SymbolEditorDocument::Part::Middle));
    m_model->turnEndIntoDrawing(); // is no end
    EXPECT_TRUE(edited()->body.middle.empty());
}

TEST_F(Symbols_EditorModelTests, endThatIsATextCanBeTypedAtOnce)
{
    open(String(), static_cast<int>(SymbolKind::Line));
    m_model->setPart(static_cast<int>(SymbolEditorDocument::Part::EndCap));
    m_model->setValue("endCap.look", static_cast<int>(SymbolLooks::End::Text));
    EXPECT_EQ(m_model->selectedCount(), 1);
    EXPECT_EQ(value("layer.type").toInt(), static_cast<int>(SymbolLayer::Type::Text));
    m_model->setValue("layer.text", "tasto");
    m_model->setValue("layer.font", "Times New Roman");
    EXPECT_EQ(edited()->endCap.layers.at(0).text, String(u"tasto"));
    EXPECT_EQ(edited()->endCap.layers.at(0).font, String(u"Times New Roman"));

    // Also when it is opened again
    m_model->setPart(static_cast<int>(SymbolEditorDocument::Part::Main));
    EXPECT_EQ(m_model->selectedCount(), 0);
    m_model->setPart(static_cast<int>(SymbolEditorDocument::Part::EndCap));
    EXPECT_EQ(m_model->selectedCount(), 1);
}

TEST_F(Symbols_EditorModelTests, moreOptionsAreOpenIfOneIsInUse)
{
    open(String(), static_cast<int>(SymbolKind::Line));
    m_model->setValue("endCap.look", static_cast<int>(SymbolLooks::End::Arrow));
    const QStringList names { "endCap.notch", "endCap.lineWidth", "endCap.gap" };
    EXPECT_FALSE(m_model->isAnyAdjusted(names));
    m_model->setValue("endCap.notch", 30.0);
    EXPECT_TRUE(m_model->isAnyAdjusted(names));
}

TEST_F(Symbols_EditorModelTests, picturesShowSomething)
{
    const SymbolDrawing::Params params = SymbolDrawing::params(m_model->style(), SPATIUM20);
    EXPECT_EQ(m_model->lineLooks().size(), SymbolLooks::LINE_COUNT);
    EXPECT_EQ(m_model->endLooks().size(), SymbolLooks::END_COUNT);
    EXPECT_EQ(m_model->startLooks().size(), SymbolLooks::END_COUNT);
    for (const QVariantList& looks : { m_model->lineLooks(), m_model->endLooks(), m_model->startLooks() }) {
        for (const QVariant& look : looks) {
            const SymbolDefinitionPtr picture = look.toMap()["definition"].value<SymbolDefinitionPtr>();
            const bool isNone = look.toMap()["value"].toInt() == 0;
            EXPECT_TRUE(isNone || SymbolDrawing::definitionShape(*picture, params).bbox().width() > 2.0 * SPATIUM20);
            EXPECT_FALSE(look.toMap()["title"].toString().isEmpty());
        }
    }
}

TEST_F(Symbols_EditorModelTests, smallPictureHasRoomForTheText)
{
    open(String(), static_cast<int>(SymbolKind::Line));
    m_model->setValue("endCap.look", static_cast<int>(SymbolLooks::End::Arrow));
    const SymbolDrawing::Params params = SymbolDrawing::params(m_model->style(), SPATIUM20);
    for (const char* text : { "2", "accel.", "as fast as possible" }) {
        m_model->setValue("line.text", text);
        const double height = SymbolDrawing::layerBBox(edited()->body.middle.front(), params).height();
        // In the line, and not above it
        EXPECT_LT(SymbolDrawing::definitionShape(*edited(), params).bbox().height(), height + 0.8 * SPATIUM20) << text;
    }
}

TEST_F(Symbols_EditorModelTests, layersAreFlippedAndAligned)
{
    open();
    m_model->addGlyph("stringsDownBow");
    m_model->addGlyph("gClef");
    m_model->setValue("layer.x", 5.0);
    m_model->setValue("layer.y", 3.0);
    m_model->selectAll();
    const auto boxes = [this]() {
        std::vector<RectF> result;
        const SymbolDefinitionPtr definition = edited();
        for (const SymbolLayer& layer : definition->layers) {
            result.push_back(SymbolDrawing::layerBBox(layer, SymbolDrawing::params(m_model->style(), SPATIUM20)));
        }
        return result;
    };
    const std::vector<RectF> before = boxes();
    const RectF all = before.at(0).united(before.at(1));
    for (const bool isHorizontal : { true, false }) {
        m_model->flipSelected(isHorizontal);
        const std::vector<RectF> flipped = boxes();
        EXPECT_NEAR(flipped.at(0).united(flipped.at(1)).left(), all.left(), 0.01);
        EXPECT_NEAR(flipped.at(0).united(flipped.at(1)).top(), all.top(), 0.01);
        if (isHorizontal) {
            EXPECT_NEAR(flipped.at(0).left() - all.left(), all.right() - before.at(0).right(), 0.01);
        } else {
            EXPECT_NEAR(flipped.at(0).top() - all.top(), all.bottom() - before.at(0).bottom(), 0.01);
        }
        m_model->flipSelected(isHorizontal); // and back
        EXPECT_NEAR(boxes().at(1).left(), before.at(1).left(), 0.01);
        EXPECT_NEAR(boxes().at(1).top(), before.at(1).top(), 0.01);
    }

    const std::map<QString, std::function<double (const RectF&)> > EDGES {
        { "left", [](const RectF& box) { return box.left(); } }, { "center", [](const RectF& box) { return box.center().x(); } },
        { "right", [](const RectF& box) { return box.right(); } }, { "top", [](const RectF& box) { return box.top(); } },
        { "middle", [](const RectF& box) { return box.center().y(); } }, { "bottom", [](const RectF& box) { return box.bottom(); } }
    };
    for (const auto& [edge, valueOf] : EDGES) {
        m_model->alignSelected(edge);
        EXPECT_NEAR(valueOf(boxes().at(0)), valueOf(all), 0.01) << edge.toStdString();
        EXPECT_NEAR(valueOf(boxes().at(1)), valueOf(all), 0.01) << edge.toStdString();
        m_model->undo();
    }
}

TEST_F(Symbols_EditorModelTests, linePartsAreClickedWhereTheyAreSeen)
{
    using Part = SymbolEditorDocument::Part;
    open(String(), static_cast<int>(SymbolKind::Line));
    m_model->setValue("startCap.look", static_cast<int>(SymbolLooks::End::Text));
    m_model->setValue("endCap.look", static_cast<int>(SymbolLooks::End::Arrow));
    m_model->setValue("line.text", "accel.");
    SymbolCanvasController* canvas = m_model->canvas();
    canvas->setPixel(0.02);
    ASSERT_EQ(m_model->document()->part(), Part::Main);

    for (const Part part : { Part::EndCap, Part::StartCap, Part::Middle, Part::Main, Part::Middle, Part::EndCap, Part::Main, Part::StartCap }) {
        const PointF place = part == Part::Main ? PointF(canvas->partBox(part).left() + 1.0, canvas->partBox(part).center().y())
                             : canvas->partBox(part).center();
        const PointF onLine = place - canvas->lineStart();
        canvas->hover({ place });
        EXPECT_EQ(canvas->hoveredPart(), part);
        canvas->press({ place });
        canvas->release({ place });
        ASSERT_EQ(m_model->document()->part(), part);
        EXPECT_FALSE(canvas->hoveredPart());
        EXPECT_EQ(m_model->selectedCount(), part == Part::StartCap || part == Part::Middle ? 1 : 0);
        // The same place of the line is in the same part after that
        EXPECT_TRUE(canvas->partBox(part).adjusted(-0.2, -0.2, 0.2, 0.2).contains(onLine + canvas->lineStart()));
    }
    EXPECT_FALSE(canvas->handles().empty());

    // Beside the line nothing happens, and the text stays selected
    canvas->press({ PointF(0.0, 5.0) });
    canvas->release({ PointF(0.0, 5.0) });
    EXPECT_EQ(m_model->document()->part(), Part::StartCap);
    EXPECT_EQ(m_model->selectedCount(), 1);

    // A text is dragged with the click that has chosen it
    m_model->setPart(static_cast<int>(Part::Main));
    const PointF text = canvas->partBox(Part::Middle).center();
    canvas->press({ text });
    const PointF start = canvas->lineStart() - PointF() + text; // the line starts at 0 before
    canvas->move({ start + PointF(0.0, -2.0) });
    canvas->release({ start + PointF(0.0, -2.0) });
    EXPECT_LT(edited()->body.middle.front().pos.y(), -1.0);
}

TEST_F(Symbols_EditorModelTests, endsAreDraggedByTheirHandles)
{
    using Part = SymbolEditorDocument::Part;
    using Handle = SymbolCanvasController::HandleType;
    open(String(), static_cast<int>(SymbolKind::Line));
    SymbolCanvasController* canvas = m_model->canvas();
    canvas->setPixel(0.02);
    auto handleOf = [canvas](Handle type) {
        for (const SymbolCanvasController::Handle& handle : canvas->handles()) {
            if (handle.type == type) {
                return handle.pos;
            }
        }
        ADD_FAILURE() << "no such handle";
        return PointF();
    };
    auto drag = [&](Handle type, const PointF& delta) {
        const PointF from = handleOf(type);
        canvas->press({ from });
        canvas->move({ from + delta * 0.5 });
        canvas->move({ from + delta });
        canvas->release({ from + delta });
        EXPECT_NEAR(handleOf(type).x(), from.x() + delta.x(), 0.06);
        EXPECT_NEAR(handleOf(type).y(), from.y() + delta.y(), 0.06);
    };

    for (const Part part : { Part::StartCap, Part::EndCap }) {
        const bool isStart = part == Part::StartCap;
        const double inwards = isStart ? 1.0 : -1.0;
        m_model->setPart(static_cast<int>(part));
        const QString look = isStart ? "startCap.look" : "endCap.look";
        auto cap = [&]() { return isStart ? edited()->startCap : edited()->endCap; };

        m_model->setValue(look, static_cast<int>(SymbolLooks::End::Arrow));
        drag(Handle::EndSize, PointF(1.0 * inwards, -0.6));
        EXPECT_NEAR(cap().size, 2.0, 1e-9);
        EXPECT_NEAR(cap().width, 1.0, 1e-9);
        drag(Handle::EndNotch, PointF(-1.0 * inwards, 0.0));
        EXPECT_NEAR(cap().notch, 0.5, 1e-9);
        m_model->undo();
        EXPECT_NEAR(cap().notch, 0.0, 1e-9);

        m_model->setValue(look, static_cast<int>(SymbolLooks::End::HalfArrow));
        const double side = handleOf(Handle::EndSize).y();
        drag(Handle::EndSize, PointF(0.0, -2.5 * side));
        EXPECT_TRUE(cap().isLower);

        m_model->setValue(look, static_cast<int>(SymbolLooks::End::Circle));
        drag(Handle::EndSize, PointF(0.4 * inwards, 0.0));
        EXPECT_NEAR(cap().size, 1.0, 1e-9);
        EXPECT_NEAR(cap().width, 1.0, 1e-9); // still a circle
        drag(Handle::EndWidth, PointF(0.0, -0.5));
        EXPECT_NEAR(cap().width, 2.0, 1e-9);

        m_model->setValue(look, static_cast<int>(SymbolLooks::End::Hook));
        drag(Handle::EndSize, PointF(0.0, 1.0));
        EXPECT_NEAR(cap().size, 2.0, 1e-9);
        drag(Handle::EndSize, PointF(-2.0 * inwards, 0.0));
        EXPECT_NEAR(cap().slant, 45.0, 1e-9);
        drag(Handle::EndSize, PointF(0.0, -4.0));
        EXPECT_NEAR(cap().size, -2.0, 1e-9); // to the other side

        m_model->setValue(look, static_cast<int>(SymbolLooks::End::Bar));
        drag(Handle::EndSize, PointF(0.0, -0.5));
        EXPECT_NEAR(cap().size, 2.0, 1e-9);
    }
}

//---------------------------------------------------------
//   With the mouse
//---------------------------------------------------------

//! As in the dialog: what the canvas gets are events in pixels
class MouseOnCanvas
{
public:
    explicit MouseOnCanvas(SymbolEditorModel* model)
    {
        m_canvas.setSize(QSizeF(WIDTH, HEIGHT));
        m_canvas.setModel(model);
        m_canvas.fit();
    }

    //! \p x: from the start of the line to its end at 10
    QPointF pixelOf(double x, double y = 0.0) const
    {
        const double scale = m_canvas.zoomPercent() * 0.5;
        return QPointF(WIDTH * 0.5 + (x - 5.0) * scale, HEIGHT * 0.5 + y * scale);
    }

    void press(const QPointF& pos) { send(QEvent::MouseButtonPress, pos, Qt::LeftButton); }
    void move(const QPointF& pos) { send(QEvent::MouseMove, pos, Qt::LeftButton); }
    void release(const QPointF& pos) { send(QEvent::MouseButtonRelease, pos, Qt::NoButton); }
    void click(const QPointF& pos) { press(pos); release(pos); }

    void drag(const QPointF& from, const QPointF& to)
    {
        press(from);
        for (int i = 1; i <= 5; ++i) {
            move(from + (to - from) * (i / 5.0));
        }
        release(to);
    }

    //! Where something is drawn in the accent color or in ink, for what the eye sees
    QImage picture()
    {
        QImage image(int(WIDTH), int(HEIGHT), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::white);
        QPainter painter(&image);
        m_canvas.paint(&painter);
        return image;
    }

    static constexpr double WIDTH = 648.0;
    static constexpr double HEIGHT = 500.0;

private:
    void send(QEvent::Type type, const QPointF& pos, Qt::MouseButtons held)
    {
        QMouseEvent event(type, pos, pos, type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton, held, Qt::NoModifier);
        QCoreApplication::sendEvent(&m_canvas, &event);
    }

    SymbolCanvas m_canvas;
};

TEST_F(Symbols_EditorModelTests, lineStaysWhereItIsWhileItsPartsAreClicked)
{
    using Part = SymbolEditorDocument::Part;
    open(String(), static_cast<int>(SymbolKind::Line));
    m_model->setValue("startCap.look", static_cast<int>(SymbolLooks::End::Text));
    m_model->setValue("endCap.look", static_cast<int>(SymbolLooks::End::Arrow));
    m_model->setValue("line.text", "ad");
    MouseOnCanvas mouse(m_model.get());
    auto part = [this]() { return m_model->document()->part(); };

    const auto inkColumns = [&mouse]() {
        const QImage image = mouse.picture();
        std::vector<int> columns;
        for (int x = 0; x < image.width(); ++x) {
            for (int y = 0; y < image.height(); ++y) {
                if (qGray(image.pixel(x, y)) < 30) {
                    columns.push_back(x);
                    break;
                }
            }
        }
        return columns;
    };
    const std::vector<int> before = inkColumns();
    ASSERT_FALSE(before.empty());

    for (const auto& [x, expected] : { std::pair(9.6, Part::EndCap), std::pair(0.8, Part::StartCap), std::pair(8.2, Part::Main),
                                       std::pair(9.6, Part::EndCap), std::pair(0.8, Part::StartCap) }) {
        mouse.click(mouse.pixelOf(x));
        EXPECT_EQ(part(), expected) << x;
        const std::vector<int> now = inkColumns();
        ASSERT_FALSE(now.empty()) << x; // not as many, as the handles are drawn over it
        EXPECT_NEAR(now.front(), before.front(), 1) << x;
        EXPECT_NEAR(now.back(), before.back(), 1) << x;
    }

    // The corner of the arrow, which is 1 long and 0.8 wide
    mouse.click(mouse.pixelOf(9.6));
    mouse.drag(mouse.pixelOf(9.0, -0.4), mouse.pixelOf(8.0, -1.0));
    EXPECT_NEAR(edited()->endCap.size, 2.0, 0.06);
    EXPECT_NEAR(edited()->endCap.width, 1.0, 0.06);

    // A text is taken up and down at once, without choosing its part before
    mouse.drag(mouse.pixelOf(0.8), mouse.pixelOf(0.8, 2.0));
    EXPECT_EQ(part(), Part::StartCap);
    EXPECT_GT(edited()->startCap.layers.front().pos.y(), 1.5);
}

//---------------------------------------------------------
//   Anything in any order
//---------------------------------------------------------

TEST_F(Symbols_EditorModelTests, anyEditsLeaveSomethingThatCanBeDrawnSavedAndUndone)
{
    std::mt19937 random(20270102);
    auto pick = [&random](int count) { return std::uniform_int_distribution<int>(0, count - 1)(random); };
    const QStringList names = SymbolProperties::names();
    const SymbolDrawing::Params params = SymbolDrawing::params(m_model->style(), SPATIUM20);
    auto randomValue = [&](const QVariant& like) -> QVariant {
        static const std::vector<double> NUMBERS { 0.0, -1.0, 0.01, 0.3, 1.0, 2.5, 7.0, 50.0, 99999.0 };
        static const QStringList TEXTS { "", "accel.", "#ff0000", "#80102030", "nonsense", QString::fromUtf8("渐快 <&>"), "wiggleTrill" };
        switch (like.typeId()) {
        case QMetaType::Bool: return pick(2) == 1;
        case QMetaType::Int: return pick(13) - 1;
        case QMetaType::Double: return NUMBERS.at(pick(int(NUMBERS.size())));
        default: return TEXTS.at(pick(TEXTS.size()));
        }
    };

    for (int kind = 0; kind <= static_cast<int>(SymbolKind::Shape); ++kind) {
        for (int round = 0; round < 12; ++round) {
            open(String(), kind);
            m_model->canvas()->setPixel(0.02);
            const std::string opened = SymbolDefinitionRW::toData({ edited() }).constChar();
            QString steps;
            for (int step = 0; step < 60; ++step) {
                const int action = pick(12);
                if (action < 6) {
                    const QString name = names.at(pick(names.size()));
                    if (name == "kind" || name == "name") {
                        continue;
                    }
                    const QVariant value = randomValue(m_model->values().value(name));
                    steps += QString(" %1=%2").arg(name, value.toString());
                    m_model->setValue(name, value);
                } else if (action == 6) {
                    const QVariantList parts = m_model->parts();
                    m_model->setPart(parts.isEmpty() ? pick(9) : parts.at(pick(parts.size())).toMap()["value"].toInt());
                } else if (action == 7) {
                    const QVariantList looks = m_model->readyLooks();
                    m_model->takeLook(looks.at(pick(looks.size())).toMap()["id"].toString());
                } else if (action == 8) {
                    m_model->turnEndIntoDrawing();
                } else if (action == 9) {
                    const PointF from(pick(24) * 0.5 - 1.0, pick(12) * 0.25 - 1.5);
                    m_model->canvas()->press({ from });
                    m_model->canvas()->move({ from + PointF(pick(9) - 4.0, pick(9) - 4.0) });
                    m_model->canvas()->release({ from + PointF(pick(9) - 4.0, pick(9) - 4.0) });
                } else if (action == 10) {
                    m_model->flipSelected(pick(2) == 1);
                    m_model->alignSelected(pick(2) == 1 ? "left" : "bottom");
                } else {
                    pick(2) == 1 ? m_model->undo() : m_model->redo();
                }

                const RectF box = SymbolDrawing::definitionShape(*edited(), params).bbox();
                ASSERT_TRUE(std::isfinite(box.width()) && std::isfinite(box.height())) << kind << steps.toStdString();
                ASSERT_LE(m_model->selectedCount(), m_model->layers().size()) << steps.toStdString();
                ASSERT_TRUE(SymbolDefinitionRW::isWithinLimits(*edited())) << steps.toStdString();
            }

            // As it is saved, it is read again
            const ByteArray data = SymbolDefinitionRW::toData({ edited() });
            const auto read = SymbolDefinitionRW::fromData(data);
            ASSERT_TRUE(read && read->size() == 1) << steps.toStdString();
            EXPECT_EQ(SymbolDefinitionRW::toData(*read), data) << steps.toStdString();

            while (m_model->canUndo()) {
                m_model->undo();
            }
            EXPECT_EQ(std::string(SymbolDefinitionRW::toData({ edited() }).constChar()), opened) << kind << steps.toStdString();
        }
    }
}
