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

#include <memory>

#include "dom/box.h"
#include "dom/excerpt.h"
#include "dom/masterscore.h"
#include "dom/measure.h"
#include "dom/mscore.h"
#include "dom/page.h"
#include "dom/symbol.h"
#include "dom/system.h"
#include "dom/text.h"
#include "dom/undo.h"
#include "infrastructure/mscwriter.h"
#include "officialexport/officiallayoutbaker.h"
#include "rw/mscsaver.h"
#include "symbols/symbolinsertion.h"
#include "symbols/symbollegend.h"
#include "symbols/symbollibrary.h"

#include "utils/scorerw.h"
#include "utils/testutils.h"

using namespace muse;
using namespace mu::engraving;

static const String SCORE(u"symbols_data/twoParts.mscx");

class Engraving_SymbolLegendTests : public ::testing::Test
{
protected:
    void SetUp() override
    {
        m_useRead302 = MScore::useRead302InTestMode;
        MScore::useRead302InTestMode = false;
        m_score.reset(ScoreRW::readScore(SCORE));
        ASSERT_TRUE(m_score);
        m_place.beats = { Fraction(0, 4), Fraction(2, 4) };
        m_place.end = Fraction(4, 4);
    }

    void TearDown() override
    {
        MScore::useRead302InTestMode = m_useRead302;
    }

    template<typename Func>
    void change(Func func)
    {
        m_score->startCmd(TranslatableString::untranslatable("Symbol legend tests"));
        func();
        m_score->endCmd();
    }

    SymbolDefinitionPtr define(const String& id, SymbolKind kind, double size = 1.0)
    {
        SymbolDefinition definition;
        definition.id = id;
        definition.name = id;
        definition.kind = kind;
        SymbolLayer layer;
        layer.type = SymbolLayer::Type::Path;
        layer.path.addRect(RectF(0.0, 0.0, size, size));
        definition.layers = { layer };
        definition.heads[size_t(NoteHeadType::HEAD_QUARTER)].layers = { layer };
        m_score->symbolLibrary()->setDefinition(std::make_shared<const SymbolDefinition>(definition));
        return m_score->symbolLibrary()->definition(id);
    }

    size_t update()
    {
        std::vector<SymbolLegend::Entry> entries;
        for (const SymbolDefinitionPtr& definition : SymbolLegend::missing(m_score.get())) {
            entries.push_back({ definition, definition->name, u"How to play " + definition->name });
        }
        change([&]() { SymbolLegend::add(m_score.get(), u"Performance notes", entries); });
        return entries.size();
    }

    //! The ids of the symbols beside the texts, before the music
    static std::vector<String> legendOf(const Score* score)
    {
        std::vector<String> ids;
        for (const MeasureBase* frame = score->first(); frame && !frame->isMeasure(); frame = frame->next()) {
            for (const EngravingItem* item : frame->el()) {
                if (item->isSymbol()) {
                    ids.push_back(toSymbol(item)->definitionId());
                }
            }
        }
        return ids;
    }

    std::unique_ptr<MasterScore> m_score;
    SymbolInsertion::Place m_place;

private:
    bool m_useRead302 = false;
};

using Strings = std::vector<String>;

static RectF boundsOf(const EngravingItem* item)
{
    return item->ldata()->bbox().translated(item->pagePos());
}

TEST_F(Engraving_SymbolLegendTests, everythingUsedIsThereOnce)
{
    const SymbolDefinitionPtr b = define(u"b", SymbolKind::Symbol);
    const SymbolDefinitionPtr a = define(u"a", SymbolKind::Symbol);
    const SymbolDefinitionPtr box = define(u"box", SymbolKind::Shape);
    const SymbolDefinitionPtr line = define(u"line", SymbolKind::Line);
    const SymbolDefinitionPtr head = define(u"head", SymbolKind::Notehead);
    define(u"unused", SymbolKind::Symbol);
    EXPECT_TRUE(SymbolLegend::missing(m_score.get()).empty());

    change([&]() {
        SymbolInsertion::addSymbols(m_score.get(), m_place, { b, a }); // with a plain line between them
        SymbolInsertion::addSymbols(m_score.get(), m_place, { b });
        SymbolInsertion::addLine(m_score.get(), m_place, line);
        SymbolInsertion::addShape(m_score.get(), m_place, box);
        m_score->select(m_score->firstMeasure());
        SymbolInsertion::setNoteheads(m_score.get(), SymbolInsertion::placeOfSelection(m_score.get()).value(), head);
    });

    EXPECT_EQ(update(), 5u);
    EXPECT_EQ(legendOf(m_score.get()), Strings({ u"a", u"b", u"line", u"head", u"box" }));
    EXPECT_EQ(update(), 0u); // nothing is missing any more
    EXPECT_EQ(legendOf(m_score.get()).size(), 5u);

    m_score->undoRedo(true, nullptr);
    m_score->undoRedo(true, nullptr);
    EXPECT_TRUE(legendOf(m_score.get()).empty());
}

TEST_F(Engraving_SymbolLegendTests, legendIsOnAPageOfItsOwn)
{
    const SymbolDefinitionPtr a = define(u"a", SymbolKind::Symbol, 1.0);
    const SymbolDefinitionPtr tall = define(u"tall", SymbolKind::Symbol, 12.0);
    const SymbolDefinitionPtr later = define(u"later", SymbolKind::Symbol);
    change([&]() { SymbolInsertion::addSymbols(m_score.get(), m_place, { a, tall }); });
    update();
    EXPECT_EQ(m_score->firstMeasure()->system()->page()->no(), 1u);

    // The symbols are beside their texts, and within their frames
    double left = -1.0;
    for (const MeasureBase* frame = m_score->first(); frame && !frame->isMeasure(); frame = frame->next()) {
        ASSERT_TRUE(frame->isTBox());
        for (const EngravingItem* item : frame->el()) {
            if (!item->isSymbol()) {
                continue;
            }
            const RectF symbol = boundsOf(item);
            const RectF text = boundsOf(toTBox(frame)->text());
            EXPECT_LT(symbol.right(), text.left());
            EXPECT_NEAR(symbol.center().y(), text.center().y(), 0.1 * m_score->style().spatium());
            EXPECT_TRUE(boundsOf(frame).adjusted(-1.0, -1.0, 1.0, 1.0).contains(symbol)) << item->typeName();
            EXPECT_TRUE(left < 0.0 || std::abs(left - text.left()) < 1.0); // all texts begin at one place
            left = text.left();
        }
    }

    // One below the other, close together
    const double height = 12.0 * m_score->style().spatium() + 2.0 * 14.0 * DPMM;
    EXPECT_LT(boundsOf(m_score->firstMeasure()->prev()).bottom() - boundsOf(m_score->firstMeasure()->prev()->prev()->prev()).top(), height);

    // One more goes to the end, before the new page
    change([&]() { SymbolInsertion::addSymbols(m_score.get(), m_place, { later }); });
    EXPECT_EQ(update(), 1u);
    EXPECT_EQ(legendOf(m_score.get()), Strings({ u"a", u"tall", u"later" }));
    EXPECT_EQ(m_score->firstMeasure()->system()->page()->no(), 1u);
    EXPECT_FALSE(m_score->firstMeasure()->prev()->prev()->pageBreak());
}

TEST_F(Engraving_SymbolLegendTests, titleKeepsItsFormat)
{
    const SymbolDefinitionPtr a = define(u"a", SymbolKind::Symbol);
    change([&]() { SymbolInsertion::addSymbols(m_score.get(), m_place, { a }); });
    update();
    const Text* title = toTBox(m_score->firstMeasure()->prev()->prev())->text();
    const String before = title->xmlText();
    ASSERT_TRUE(before.contains(u"<b>")) << before.toStdString();
    change([&]() { m_score->undoChangeStyleVal(Sid::spatium, 30.0); });
    EXPECT_EQ(title->xmlText(), before);
    m_score->undoRedo(true, nullptr);
    EXPECT_EQ(title->xmlText(), before);
}

TEST_F(Engraving_SymbolLegendTests, partsHaveItToo)
{
    TestUtils::createParts(m_score.get(), 2);
    const SymbolDefinitionPtr a = define(u"a", SymbolKind::Symbol);
    const SymbolDefinitionPtr b = define(u"b", SymbolKind::Symbol);
    change([&]() { SymbolInsertion::addSymbols(m_score.get(), m_place, { a }); });
    update();
    change([&]() { SymbolInsertion::addSymbols(m_score.get(), m_place, { b }); });
    update();

    ASSERT_FALSE(m_score->excerpts().empty());
    for (const Excerpt* excerpt : m_score->excerpts()) {
        Score* part = excerpt->excerptScore();
        part->doLayout();
        EXPECT_EQ(legendOf(part), Strings({ u"a", u"b" }));
        EXPECT_TRUE(part->firstMeasure()->prev()->pageBreak());
        EXPECT_FALSE(part->firstMeasure()->prev()->prev()->pageBreak());
        EXPECT_EQ(part->firstMeasure()->system()->page()->no(), 1u);
        EXPECT_GT(toTBox(part->firstMeasure()->prev())->leftMargin(), 10.0);
    }
    m_score->undoRedo(true, nullptr);
    m_score->undoRedo(true, nullptr);
    m_score->undoRedo(true, nullptr);
    for (const Excerpt* excerpt : m_score->excerpts()) {
        EXPECT_TRUE(legendOf(excerpt->excerptScore()).empty());
    }
}

TEST_F(Engraving_SymbolLegendTests, legendSurvivesSaving)
{
    const SymbolDefinitionPtr box = define(u"box", SymbolKind::Shape);
    change([&]() { SymbolInsertion::addShape(m_score.get(), m_place, box); });
    update();
    auto heightOf = [](const Score* score) {
        return boundsOf(score->firstMeasure()->prev()).bottom() - boundsOf(score->first()).top();
    };
    const double height = heightOf(m_score.get());

    MscWriter::Params params;
    params.filePath = u"legend.mscz";
    params.mode = MscIoMode::Zip;
    MscWriter writer(params);
    ASSERT_TRUE(writer.open());
    ASSERT_TRUE(MscSaver(m_score->iocContext()).writeMscz(m_score.get(), writer, false));
    writer.close();
    const std::unique_ptr<MasterScore> reopened(ScoreRW::readScore(u"legend.mscz", true));
    ASSERT_TRUE(reopened);
    EXPECT_EQ(legendOf(reopened.get()), Strings({ u"box" }));
    EXPECT_NEAR(heightOf(reopened.get()), height, 0.1);
    EXPECT_TRUE(SymbolLegend::missing(reopened.get()).empty());
    const TBox* frame = toTBox(reopened->firstMeasure()->prev());
    EXPECT_TRUE(frame->text()->plainText().contains(u"How to play box"));
    EXPECT_GT(boundsOf(frame->el().front()->isSymbol() ? frame->el().front() : frame->el().back()).width(),
              3.0 * reopened->style().spatium()); // a small box is drawn
}

TEST_F(Engraving_SymbolLegendTests, officialGetsPicturesInTheFrames)
{
    const SymbolDefinitionPtr box = define(u"box", SymbolKind::Shape);
    change([&]() { SymbolInsertion::addShape(m_score.get(), m_place, box); });
    update();
    const TBox* row = toTBox(m_score->firstMeasure()->prev());
    const double text = boundsOf(row->text()).center().y() - boundsOf(row).top();
    const double height = boundsOf(row).height();
    OfficialLayoutBaker::bake(m_score.get());
    const MeasureBase* frame = m_score->firstMeasure()->prev();
    // Official gives the frame the height of its text and the margins
    const Text* officialText = toTBox(frame)->text();
    const double textHeight = officialText->ldata()->bbox().height();
    EXPECT_NEAR(toTBox(frame)->topMargin() * DPMM + textHeight * 0.5, text, 0.5);
    EXPECT_NEAR((toTBox(frame)->topMargin() + toTBox(frame)->bottomMargin()) * DPMM + textHeight, height, 0.5);
    int images = 0;
    for (const EngravingItem* item : frame->el()) {
        EXPECT_FALSE(item->isSymbol());
        images += item->isImage() ? 1 : 0;
    }
    EXPECT_EQ(images, 1);
}
