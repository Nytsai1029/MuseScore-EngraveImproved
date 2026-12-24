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

#include <clocale>
#include <cmath>
#include <functional>
#include <memory>

#include "global/io/buffer.h"

#include "dom/chord.h"
#include "dom/excerpt.h"
#include "dom/factory.h"
#include "dom/masterscore.h"
#include "dom/measure.h"
#include "dom/mscore.h"
#include "dom/note.h"
#include "dom/page.h"
#include "dom/segment.h"
#include "dom/staff.h"
#include "dom/stafftype.h"
#include "dom/symbol.h"
#include "dom/system.h"
#include "dom/undo.h"
#include "engraving/compat/scoreaccess.h"
#include "infrastructure/mscwriter.h"
#include "rw/mscsaver.h"
#include "rw/rwregister.h"
#include "rw/xmlreader.h"
#include "rw/xmlwriter.h"
#include "symbols/symboldefinitionrw.h"
#include "symbols/symbollibrary.h"
#include "symbols/symbolpath.h"

#include "utils/scorerw.h"
#include "utils/testutils.h"

using namespace muse;
using namespace muse::draw;
using namespace mu::engraving;

static const String SCORE(u"symbols_data/twoParts.mscx");

class Engraving_SymbolDefinitionTests : public ::testing::Test
{
protected:
    void SetUp() override
    {
        m_useRead302 = MScore::useRead302InTestMode;
        MScore::useRead302InTestMode = false;
    }

    void TearDown() override
    {
        MScore::useRead302InTestMode = m_useRead302;
    }

private:
    bool m_useRead302 = false;
};

//---------------------------------------------------------
//   Helpers
//---------------------------------------------------------

static SymbolLayer glyphLayer(const String& glyph, const PointF& pos = PointF())
{
    SymbolLayer layer;
    layer.type = SymbolLayer::Type::Glyph;
    layer.glyph = glyph;
    layer.pos = pos;
    return layer;
}

static SymbolLayer pathLayer(const String& path)
{
    SymbolLayer layer;
    layer.type = SymbolLayer::Type::Path;
    layer.path = SymbolPath::fromString(path).value();
    return layer;
}

static SymbolDefinition boxDefinition(const String& id, double height = 2.0)
{
    SymbolDefinition definition;
    definition.id = id;
    definition.name = u"Box " + id;
    definition.layers = { pathLayer(String(u"M0 0L2 0L2 -%1L0 -%1L0 0").arg(SymbolPath::numberToString(height))) };
    return definition;
}

static SymbolDefinitionPtr ptr(const SymbolDefinition& definition)
{
    return std::make_shared<const SymbolDefinition>(definition);
}

//! One of each kind, with values that are not the default ones wherever there are any
static std::vector<SymbolDefinitionPtr> oneOfEachKind()
{
    SymbolDefinition line;
    line.id = u"line";
    line.name = u"Bow pressure";
    line.kind = SymbolKind::Line;
    line.body.type = SymbolLineBody::Type::Profile;
    line.body.dash = LineType::DASHED;
    line.body.width = 0.2;
    line.body.gap = 0.75;
    line.body.glyph = u"wiggleTrill";
    line.body.profile = { PointF(0.0, 0.1), PointF(0.333, 1.25), PointF(1.0, 0.0) };
    line.startCap.type = SymbolLineCap::Type::Layers;
    line.startCap.layers = { glyphLayer(u"stringsDownBow", PointF(-1.0, 0.5)) };
    line.endCap.type = SymbolLineCap::Type::Hook;
    line.endCap.size = -1.5;

    SymbolDefinition symbol;
    symbol.id = u"symbol";
    symbol.name = u"靠近琴码 <&\"";
    symbol.category = u"strings";
    symbol.description = u"Bow close to the bridge";
    symbol.words = { u"pont", u"近码" };
    symbol.anchor = SymbolDefinition::Anchor::Note;
    symbol.placement = PlacementV::BELOW;
    symbol.align = AlignH::LEFT;
    symbol.avoidsCollisions = false;
    symbol.distance = -1.25;
    symbol.durationLine = u"line";
    symbol.transitionLine = u"line";
    SymbolLayer text;
    text.type = SymbolLayer::Type::Text;
    text.text = u"s.p. <1>";
    text.font = u"Edwin";
    text.fontSize = 9.5;
    text.fontStyle = FontStyle::Italic;
    SymbolLayer path = pathLayer(u"M0 0C1 1.33333 2 1 2 0L-0.5 3");
    path.filled = true;
    path.strokeWidth = 0.0;
    path.angle = -30.0;
    path.scale = 1.5;
    symbol.layers = { glyphLayer(u"noteheadXBlack", PointF(0.12345, -2.0)), text, path };

    SymbolDefinition head;
    head.id = u"head";
    head.name = u"Breath tone";
    head.kind = SymbolKind::Notehead;
    head.isCluster = true;
    head.heads[size_t(NoteHeadType::HEAD_QUARTER)].layers = { glyphLayer(u"noteheadTriangleUpBlack") };
    head.heads[size_t(NoteHeadType::HEAD_QUARTER)].stemUp = PointF(1.18, -0.168);
    head.heads[size_t(NoteHeadType::HEAD_HALF)].layers = { glyphLayer(u"noteheadTriangleUpHalf") };
    head.heads[size_t(NoteHeadType::HEAD_HALF)].stemDown = PointF(0.0, 0.5);

    SymbolDefinition shape;
    shape.id = u"shape";
    shape.name = u"Contour";
    shape.kind = SymbolKind::Shape;
    shape.shape.type = SymbolShapeStyle::Type::Contour;
    shape.shape.strokeWidth = 0.25;
    shape.shape.dash = LineType::DOTTED;
    shape.shape.cornerRadius = 0.5;
    shape.shape.padding = 1.0;
    shape.shape.fillOpacity = 0.2;
    shape.shape.continuationLine = u"line";
    shape.shape.points = { PointF(0.0, 2.0), PointF(0.5, -1.0), PointF(1.0, 4.0) };
    shape.shape.closed = true;
    shape.shape.curved = false;

    SymbolDefinition box;
    box.id = u"box";
    box.name = u"Box";
    box.kind = SymbolKind::Shape;
    box.shape.hasOwnLine = true;
    box.body.dash = LineType::DASHED;
    box.body.width = 0.4;
    box.endCap.type = SymbolLineCap::Type::Layers;
    box.endCap.layers = { glyphLayer(u"fermataAbove") };

    return { ptr(line), ptr(symbol), ptr(head), ptr(shape), ptr(box) };
}

static Segment* segmentAt(Score* score, int beat)
{
    return score->tick2segment(Fraction(beat, 4), false, SegmentType::ChordRest);
}

static Note* noteAt(Score* score, int beat, track_idx_t track = 0)
{
    EngravingItem* element = segmentAt(score, beat)->element(track);
    return element && element->isChord() ? toChord(element)->upNote() : nullptr;
}

//! Puts the symbol there the way the palette, the library and the clipboard do
static Symbol* addSymbol(MasterScore* score, const SymbolDefinition& definition, EngravingItem* target)
{
    const String id = score->symbolLibrary()->merge({ ptr(definition) }).at(definition.id);
    Symbol* symbol = Factory::createSymbol(score->dummy());
    symbol->setDefinitionId(id);

    EditData data;
    data.dropElement = symbol;
    score->startCmd(TranslatableString::untranslatable("Symbol tests"));
    EngravingItem* added = target->drop(data);
    score->endCmd();
    return toSymbol(added);
}

static std::vector<Symbol*> symbolsOf(Score* score)
{
    std::vector<Symbol*> symbols;
    for (Segment* segment = score->firstSegment(SegmentType::ChordRest); segment; segment = segment->next1(SegmentType::ChordRest)) {
        for (EngravingItem* item : segment->annotations()) {
            if (item->isSymbol()) {
                symbols.push_back(toSymbol(item));
            }
        }
        for (EngravingItem* item : segment->elist()) {
            if (item && item->isChord()) {
                for (const Note* note : toChord(item)->notes()) {
                    for (EngravingItem* child : note->el()) {
                        if (child->isSymbol()) {
                            symbols.push_back(toSymbol(child));
                        }
                    }
                }
            }
        }
    }
    return symbols;
}

static RectF boxOf(const EngravingItem* item)
{
    return item->ldata()->bbox().translated(item->pagePos());
}

static double headCenter(const Note* note)
{
    return note->pagePos().x() + note->bboxXShift() + note->headBodyWidth() * 0.5;
}

static std::string xmlOf(Score* score)
{
    io::Buffer buffer;
    buffer.open(io::IODevice::WriteOnly);
    rw::RWRegister::writer(score->iocContext())->writeScore(score, &buffer);
    const ByteArray data = buffer.data();
    return std::string(data.constChar(), data.size());
}

static std::unique_ptr<MasterScore> saveAndReopen(MasterScore* score, const String& fileName)
{
    MscWriter::Params params;
    params.filePath = fileName;
    params.mode = MscIoMode::Zip;
    MscWriter writer(params);
    EXPECT_TRUE(writer.open());
    EXPECT_TRUE(MscSaver(score->iocContext()).writeMscz(score, writer, false));
    writer.close();
    return std::unique_ptr<MasterScore>(ScoreRW::readScore(fileName, true));
}

static std::unique_ptr<MasterScore> readScore()
{
    std::unique_ptr<MasterScore> score(ScoreRW::readScore(SCORE));
    EXPECT_TRUE(score);
    return score;
}

static size_t count(const std::string& text, const std::string& part)
{
    size_t found = 0;
    for (size_t pos = text.find(part); pos != std::string::npos; pos = text.find(part, pos + part.size())) {
        ++found;
    }
    return found;
}

//---------------------------------------------------------
//   Text of paths and numbers
//---------------------------------------------------------

TEST_F(Engraving_SymbolDefinitionTests, pathKeepsItsText)
{
    for (const char16_t* text : { u"M0 0L1.5 -2.25", u"M0 0C1 1 2 1 2 0M5 5L6 6L5 7L5 5", u"M-0.00001 12.34567L3 4" }) {
        const std::optional<PainterPath> path = SymbolPath::fromString(text);
        ASSERT_TRUE(path);
        EXPECT_EQ(SymbolPath::toString(*path), String(text));
    }
    // As other programs write it
    const std::optional<PainterPath> path = SymbolPath::fromString(u" M 0,0 L 1,0\n L 1,1 Z ");
    ASSERT_TRUE(path);
    EXPECT_EQ(SymbolPath::toString(*path), String(u"M0 0L1 0L1 1L0 0"));
}

TEST_F(Engraving_SymbolDefinitionTests, damagedPathIsRefused)
{
    for (const char16_t* text : { u"L1 1", u"M0", u"M0 0L1", u"M0 0Q1 1 2 2", u"M0 0L1e9 0", u"M0 0L99999 0", u"M0 0Lnan 1", u"M0 0L1 x",
                                  u"M0 0C1 1 2 2", u"garbage" }) {
        EXPECT_FALSE(SymbolPath::fromString(text)) << String(text).toStdString();
    }
}

TEST_F(Engraving_SymbolDefinitionTests, numbersDoNotFollowTheLocale)
{
    const std::string before = std::setlocale(LC_NUMERIC, nullptr);
    if (!std::setlocale(LC_NUMERIC, "de_DE.UTF-8")) {
        GTEST_SKIP() << "no German locale here";
    }
    const String text = SymbolPath::numberToString(-1234.5);
    const std::optional<std::vector<double> > numbers = SymbolPath::numbersFromString(u"0.25 -3.5");
    std::setlocale(LC_NUMERIC, before.c_str());

    EXPECT_EQ(text, String(u"-1234.5"));
    ASSERT_TRUE(numbers);
    EXPECT_EQ(*numbers, (std::vector<double> { 0.25, -3.5 }));
    EXPECT_EQ(SymbolPath::numberToString(0.1 + 0.2), String(u"0.3"));
    EXPECT_EQ(SymbolPath::numberToString(-0.000001), String(u"0"));
}

//---------------------------------------------------------
//   Definitions as data
//---------------------------------------------------------

TEST_F(Engraving_SymbolDefinitionTests, everyKindSurvivesSaving)
{
    const std::vector<SymbolDefinitionPtr> definitions = oneOfEachKind();
    const ByteArray data = SymbolDefinitionRW::toData(definitions);
    const std::optional<std::vector<SymbolDefinitionPtr> > found = SymbolDefinitionRW::fromData(data);
    ASSERT_TRUE(found);
    ASSERT_EQ(found->size(), definitions.size());
    EXPECT_EQ(SymbolDefinitionRW::toData(*found), data);

    const SymbolDefinition& line = *found->at(0);
    EXPECT_EQ(line.kind, SymbolKind::Line);
    EXPECT_EQ(line.body.type, SymbolLineBody::Type::Profile);
    EXPECT_EQ(line.body.dash, LineType::DASHED);
    ASSERT_EQ(line.body.profile.size(), size_t(3));
    EXPECT_DOUBLE_EQ(line.body.profile[1].y(), 1.25);
    ASSERT_EQ(line.startCap.layers.size(), size_t(1));
    EXPECT_EQ(line.startCap.layers[0].glyph, String(u"stringsDownBow"));
    EXPECT_DOUBLE_EQ(line.endCap.size, -1.5);

    const SymbolDefinition& symbol = *found->at(1);
    EXPECT_EQ(symbol.name, String(u"靠近琴码 <&\""));
    EXPECT_EQ(symbol.words, (std::vector<String> { u"pont", u"近码" }));
    EXPECT_EQ(symbol.anchor, SymbolDefinition::Anchor::Note);
    EXPECT_EQ(symbol.placement, PlacementV::BELOW);
    EXPECT_EQ(symbol.align, AlignH::LEFT);
    EXPECT_FALSE(symbol.avoidsCollisions);
    EXPECT_DOUBLE_EQ(symbol.distance, -1.25);
    EXPECT_EQ(symbol.transitionLine, String(u"line"));
    ASSERT_EQ(symbol.layers.size(), size_t(3));
    EXPECT_NEAR(symbol.layers[0].pos.x(), 0.12345, 1e-9);
    EXPECT_EQ(symbol.layers[1].text, String(u"s.p. <1>"));
    EXPECT_EQ(symbol.layers[1].fontStyle, FontStyle::Italic);
    EXPECT_TRUE(symbol.layers[2].filled);
    EXPECT_DOUBLE_EQ(symbol.layers[2].strokeWidth, 0.0);
    EXPECT_DOUBLE_EQ(symbol.layers[2].angle, -30.0);

    const SymbolDefinition& head = *found->at(2);
    EXPECT_TRUE(head.isCluster);
    EXPECT_NEAR(head.head(NoteHeadType::HEAD_QUARTER).stemUp.y(), -0.168, 1e-9);
    // There is none of its own for a whole note
    EXPECT_EQ(head.head(NoteHeadType::HEAD_WHOLE).layers[0].glyph, String(u"noteheadTriangleUpBlack"));

    const SymbolDefinition& shape = *found->at(3);
    EXPECT_EQ(shape.shape.type, SymbolShapeStyle::Type::Contour);
    EXPECT_EQ(shape.shape.points.size(), size_t(3));
    EXPECT_TRUE(shape.shape.closed);
    EXPECT_FALSE(shape.shape.curved);
}

TEST_F(Engraving_SymbolDefinitionTests, damagedDefinitionsAreLeftOut)
{
    const std::string list = R"(<SymbolLibrary version="1"><SymbolDefinitions>
        <Definition kind="symbol"><name>no id</name></Definition>
        <Definition id="a" kind="something"><name>A</name>
            <Hologram x="1"/>
            <Path>M0 0L</Path>
            <Path width="1e999" filled="1">M0 0L1 0L1 1</Path>
            <Glyph/>
            <Glyph name="noteheadBlack" x="99999999" y="nan" scale="-5" angle="abc"/>
            <Behaviour distance="1000000" placement="sideways"/>
        </Definition>
        <Definition id="a" kind="symbol"><name>the same id again</name></Definition>
        <Definition id="b" kind="line"><Body type="wobbly" profile="0 1 2"/><StartCap type="arrow" size="-9999"/></Definition>
        <Definition id="c" kind="shape"><Shape type="box" points="1 1 x" padding="-4" fill="77"/></Definition>
        <Nonsense/>
        </SymbolDefinitions></SymbolLibrary>)";
    const std::optional<std::vector<SymbolDefinitionPtr> > found
        = SymbolDefinitionRW::fromData(ByteArray(list.c_str(), list.size()));
    ASSERT_TRUE(found);
    ASSERT_EQ(found->size(), size_t(3));

    const SymbolDefinition& a = *found->at(0);
    EXPECT_EQ(a.name, String(u"A"));
    EXPECT_EQ(a.kind, SymbolKind::Symbol);
    ASSERT_EQ(a.layers.size(), size_t(2)); // the sound path, and the glyph
    for (const SymbolLayer& layer : a.layers) {
        EXPECT_TRUE(std::isfinite(layer.pos.x()) && std::isfinite(layer.pos.y()));
        EXPECT_LE(std::abs(layer.pos.x()), 100.0);
        EXPECT_GT(layer.scale, 0.0);
        EXPECT_LE(layer.strokeWidth, 20.0);
    }
    EXPECT_LE(a.distance, 100.0);
    EXPECT_TRUE(found->at(1)->body.profile.empty());
    EXPECT_GE(found->at(1)->startCap.size, -20.0);
    EXPECT_GE(found->at(2)->shape.padding, 0.0);
    EXPECT_LE(found->at(2)->shape.fillOpacity, 1.0);

    for (const char* data : { "", "not xml at all", "<Other/>", "<SymbolLibrary version=\"99\"/>", "<SymbolLibrary version=\"1\"><Symbol" }) {
        EXPECT_FALSE(SymbolDefinitionRW::fromData(ByteArray(data))) << data;
    }
}

TEST_F(Engraving_SymbolDefinitionTests, mergingNeverChangesWhatIsThere)
{
    SymbolLibrary library;
    const SymbolDefinition here = boxDefinition(u"id", 2.0);
    EXPECT_EQ(library.merge({ ptr(here) }).at(u"id"), String(u"id"));

    // The same look under another name: the one here is used
    SymbolDefinition renamed = here;
    renamed.name = u"Another name";
    EXPECT_EQ(library.merge({ ptr(renamed) }).at(u"id"), String(u"id"));
    EXPECT_EQ(library.definitions().size(), size_t(1));

    // Another look: added beside it, once
    const SymbolDefinition other = boxDefinition(u"id", 3.0);
    const String otherId = library.merge({ ptr(other) }).at(u"id");
    EXPECT_NE(otherId, String(u"id"));
    EXPECT_EQ(library.merge({ ptr(other) }).at(u"id"), otherId);
    EXPECT_EQ(library.definitions().size(), size_t(2));
    EXPECT_EQ(library.definition(otherId)->name, String(u"Box id 2"));
    EXPECT_TRUE(SymbolDefinitionRW::isSame(*library.definition(u"id"), here));
}

TEST_F(Engraving_SymbolDefinitionTests, mergedSymbolsKeepTheirLines)
{
    SymbolLibrary library;
    SymbolDefinition line;
    line.id = u"line";
    line.kind = SymbolKind::Line;
    library.setDefinition(ptr(line));

    line.body.width = 1.0; // another line with the same id
    SymbolDefinition symbol = boxDefinition(u"symbol");
    symbol.transitionLine = u"line";
    const std::map<String, String> ids = library.merge({ ptr(symbol), ptr(line) });

    EXPECT_NE(ids.at(u"line"), String(u"line"));
    EXPECT_EQ(library.definition(ids.at(u"symbol"))->transitionLine, ids.at(u"line"));
    EXPECT_EQ(library.withReferences({ ids.at(u"symbol") }).size(), size_t(2));
}

//---------------------------------------------------------
//   In the score
//---------------------------------------------------------

TEST_F(Engraving_SymbolDefinitionTests, symbolStandsAtItsBeatOutsideTheStaff)
{
    const std::unique_ptr<MasterScore> score = readScore();
    const double spatium = score->style().spatium();

    SymbolDefinition above = boxDefinition(u"above");
    SymbolDefinition below = boxDefinition(u"below");
    below.placement = PlacementV::BELOW;
    below.distance = 1.5;

    const Note* note = noteAt(score.get(), 1); // within the staff, so the staff is what counts
    const Symbol* symbolAbove = addSymbol(score.get(), above, noteAt(score.get(), 1));
    const Symbol* symbolBelow = addSymbol(score.get(), below, noteAt(score.get(), 1));

    ASSERT_TRUE(symbolAbove->explicitParent()->isSegment());
    const double staffTop = note->chord()->segment()->measure()->system()->staffYpage(0);
    const double staffBottom = staffTop + score->staff(0)->staffHeight(Fraction(0, 1));

    EXPECT_NEAR(boxOf(symbolAbove).center().x(), headCenter(note), 0.01 * spatium);
    EXPECT_NEAR(boxOf(symbolBelow).center().x(), headCenter(note), 0.01 * spatium);
    // Half of the thickness of the staff line comes on top
    EXPECT_NEAR(boxOf(symbolBelow).top(), staffBottom + 1.5 * spatium, 0.06 * spatium);
    EXPECT_LE(boxOf(symbolAbove).bottom(), staffTop - 0.5 * spatium + 0.01 * spatium);
}

//! And without it, they would collide: the test would pass for nothing
TEST_F(Engraving_SymbolDefinitionTests, symbolKeepsClearOfHighNotes)
{
    for (const bool avoids : { true, false }) {
        const std::unique_ptr<MasterScore> score = readScore();
        const double spatium = score->style().spatium();
        SymbolDefinition definition = boxDefinition(u"box");
        definition.avoidsCollisions = avoids;

        const Note* note = noteAt(score.get(), 4); // on the third ledger line
        const Symbol* symbol = addSymbol(score.get(), definition, noteAt(score.get(), 4));
        const double gap = boxOf(note).top() - boxOf(symbol).bottom();
        if (avoids) {
            EXPECT_GE(gap, 0.5 * spatium - 0.01 * spatium);
        } else {
            EXPECT_LT(gap, 0.0);
        }
    }
}

TEST_F(Engraving_SymbolDefinitionTests, twoSymbolsAtOneBeatDoNotOverlap)
{
    const std::unique_ptr<MasterScore> score = readScore();
    const Symbol* first = addSymbol(score.get(), boxDefinition(u"a"), noteAt(score.get(), 1));
    const Symbol* second = addSymbol(score.get(), boxDefinition(u"b"), noteAt(score.get(), 1));
    EXPECT_FALSE(boxOf(first).intersects(boxOf(second)));
}

TEST_F(Engraving_SymbolDefinitionTests, symbolStaysAtItsBeatWhenTheMusicMoves)
{
    const std::unique_ptr<MasterScore> score = readScore();
    const double spatium = score->style().spatium();
    const Symbol* symbol = addSymbol(score.get(), boxDefinition(u"box"), noteAt(score.get(), 13));
    const Note* note = noteAt(score.get(), 13);
    const double before = headCenter(note);

    score->startCmd(TranslatableString::untranslatable("Symbol tests"));
    note->chord()->measure()->undoChangeProperty(Pid::USER_STRETCH, 2.0);
    score->endCmd();
    EXPECT_GT(std::abs(headCenter(note) - before), spatium);
    EXPECT_NEAR(boxOf(symbol).center().x(), headCenter(note), 0.01 * spatium);

    score->startCmd(TranslatableString::untranslatable("Symbol tests"));
    score->insertMeasure(score->firstMeasure());
    score->endCmd();
    EXPECT_EQ(symbol->tick(), note->tick());
    EXPECT_NEAR(boxOf(symbol).center().x(), headCenter(note), 0.01 * spatium);
}

TEST_F(Engraving_SymbolDefinitionTests, symbolOnANoteSitsOnItsHead)
{
    const std::unique_ptr<MasterScore> score = readScore();
    const double spatium = score->style().spatium();
    SymbolDefinition definition = boxDefinition(u"box");
    definition.anchor = SymbolDefinition::Anchor::Note;

    Note* note = noteAt(score.get(), 2);
    const Symbol* symbol = addSymbol(score.get(), definition, note);
    ASSERT_EQ(symbol->explicitParent(), note);
    // The point it is attached by is the lower left corner of the box
    EXPECT_NEAR(symbol->pagePos().x(), headCenter(note), 0.01 * spatium);
    EXPECT_NEAR(symbol->pagePos().y(), note->pagePos().y(), 0.01 * spatium);
}

TEST_F(Engraving_SymbolDefinitionTests, changedDefinitionReachesScoreAndParts)
{
    const std::unique_ptr<MasterScore> score = readScore();
    addSymbol(score.get(), boxDefinition(u"box"), noteAt(score.get(), 1));
    addSymbol(score.get(), boxDefinition(u"box"), noteAt(score.get(), 9));
    addSymbol(score.get(), boxDefinition(u"other"), noteAt(score.get(), 5));
    Score* part = TestUtils::createPart(score.get());
    ASSERT_TRUE(part);
    part->setIsOpen(true);
    for (Score* s : score->scoreList()) { // the part comes with a title frame for the score
        s->setLayoutAll();
        s->doLayout();
    }

    auto boxes = [&]() {
        std::vector<RectF> result;
        for (Score* s : { static_cast<Score*>(score.get()), part }) {
            for (const Symbol* symbol : symbolsOf(s)) {
                result.push_back(boxOf(symbol));
            }
        }
        return result;
    };
    auto isSame = [](const std::vector<RectF>& a, const std::vector<RectF>& b) {
        for (size_t i = 0; i < a.size(); ++i) {
            if (std::abs(a[i].x() - b[i].x()) + std::abs(a[i].y() - b[i].y())
                + std::abs(a[i].width() - b[i].width()) + std::abs(a[i].height() - b[i].height()) > 1e-6) {
                return false;
            }
        }
        return a.size() == b.size();
    };

    const std::vector<RectF> before = boxes();
    ASSERT_EQ(before.size(), size_t(6));

    SymbolDefinition changed = boxDefinition(u"box", 5.0);
    changed.placement = PlacementV::BELOW;
    score->startCmd(TranslatableString::untranslatable("Symbol tests"));
    score->undo(new ChangeSymbolDefinition(score.get(), u"box", ptr(changed)));
    score->endCmd();
    const std::vector<RectF> after = boxes();
    for (Score* s : { static_cast<Score*>(score.get()), part }) {
        for (const Symbol* symbol : symbolsOf(s)) {
            const bool isBox = symbol->definitionId() == u"box";
            const double height = symbol->ldata()->bbox().height() / s->style().spatium();
            EXPECT_NEAR(height, isBox ? 5.13 : 2.13, 0.01);
            EXPECT_EQ(symbol->placement(), isBox ? PlacementV::BELOW : PlacementV::ABOVE);
        }
    }

    score->undoRedo(true, nullptr);
    EXPECT_TRUE(isSame(boxes(), before));
    score->undoRedo(false, nullptr);
    EXPECT_TRUE(isSame(boxes(), after));
}

//! Also when the definition comes to be what the user had set, and back again
TEST_F(Engraving_SymbolDefinitionTests, ownSettingsOfAnItemStay)
{
    const std::unique_ptr<MasterScore> score = readScore();
    Symbol* symbol = addSymbol(score.get(), boxDefinition(u"box"), noteAt(score.get(), 1));
    score->startCmd(TranslatableString::untranslatable("Symbol tests"));
    symbol->undoChangeProperty(Pid::PLACEMENT, PlacementV::BELOW, PropertyFlags::UNSTYLED);
    symbol->undoChangeProperty(Pid::MIN_DISTANCE, Spatium(3.0), PropertyFlags::UNSTYLED);
    score->endCmd();
    const Symbol* other = addSymbol(score.get(), boxDefinition(u"box"), noteAt(score.get(), 5));

    SymbolDefinition changed = boxDefinition(u"box");
    changed.distance = 3.0;
    changed.placement = PlacementV::BELOW;
    for (const SymbolDefinitionPtr& definition : { ptr(changed), SymbolDefinitionPtr() }) {
        score->startCmd(TranslatableString::untranslatable("Symbol tests"));
        score->undo(new ChangeSymbolDefinition(score.get(), u"box", definition));
        score->endCmd();
        score->undoRedo(true, nullptr);
        EXPECT_EQ(symbol->minDistance(), Spatium(3.0));
        EXPECT_EQ(symbol->placement(), PlacementV::BELOW);
        EXPECT_EQ(other->minDistance(), Spatium(0.5));
        EXPECT_EQ(other->placement(), PlacementV::ABOVE);
    }
}

TEST_F(Engraving_SymbolDefinitionTests, movedSymbolStaysWhereItIsPut)
{
    struct Move {
        int beat;
        PointF by; // spatium
    };
    for (const Move& move : { Move { 1, PointF(0.0, 2.0) }, Move { 1, PointF(0.5, -3.0) }, Move { 4, PointF(0.1, 0.0) },
                              Move { 4, PointF(0.0, 1.5) } }) {
        const std::unique_ptr<MasterScore> score = readScore();
        const double spatium = score->style().spatium();
        Symbol* symbol = addSymbol(score.get(), boxDefinition(u"box"), noteAt(score.get(), move.beat));
        const PointF before = symbol->pagePos();

        score->startCmd(TranslatableString::untranslatable("Symbol tests"));
        symbol->undoChangeProperty(Pid::OFFSET, PropertyValue::fromValue(symbol->offset() + move.by * spatium));
        score->endCmd();
        const PointF wanted = before + move.by * spatium;
        EXPECT_NEAR(symbol->pagePos().x(), wanted.x(), 0.01 * spatium);
        EXPECT_NEAR(symbol->pagePos().y(), wanted.y(), 0.01 * spatium);

        for (int i = 0; i < 2; ++i) {
            score->setLayoutAll();
            score->doLayout();
            EXPECT_NEAR(symbol->pagePos().x(), wanted.x(), 0.01 * spatium) << move.beat << " layout " << i;
            EXPECT_NEAR(symbol->pagePos().y(), wanted.y(), 0.01 * spatium) << move.beat << " layout " << i;
        }

        const std::unique_ptr<MasterScore> reopened = saveAndReopen(score.get(), u"symbols-moved.mscz");
        EXPECT_NEAR(symbolsOf(reopened.get()).at(0)->pagePos().y(), wanted.y(), 0.01 * spatium);

        score->undoRedo(true, nullptr);
        score->setLayoutAll();
        score->doLayout();
        EXPECT_NEAR(symbol->pagePos().y(), before.y(), 0.01 * spatium);
    }
}

TEST_F(Engraving_SymbolDefinitionTests, draggedSymbolFollowsTheMouse)
{
    const std::unique_ptr<MasterScore> score = readScore();
    const double spatium = score->style().spatium();
    Symbol* symbol = addSymbol(score.get(), boxDefinition(u"box"), noteAt(score.get(), 4)); // lifted over a high note
    const PointF before = symbol->pagePos();

    EditData data;
    score->startCmd(TranslatableString::untranslatable("Symbol tests"));
    symbol->startDrag(data);
    PointF total;
    for (const PointF& step : { PointF(0.3, -1.0), PointF(0.0, -1.0), PointF(0.2, 2.5) }) {
        total += step * spatium;
        data.delta = total;
        data.evtDelta = step * spatium;
        symbol->drag(data);
        symbol->triggerLayout();
        score->doLayoutRange(symbol->tick(), symbol->tick());
    }
    symbol->endDrag(data);
    score->endCmd();
    EXPECT_NEAR(symbol->pagePos().x(), before.x() + total.x(), 0.01 * spatium);
    EXPECT_NEAR(symbol->pagePos().y(), before.y() + total.y(), 0.01 * spatium);
}

TEST_F(Engraving_SymbolDefinitionTests, sizeAndRotationOfAnItemCount)
{
    const std::unique_ptr<MasterScore> score = readScore();
    const double spatium = score->style().spatium();
    Symbol* symbol = addSymbol(score.get(), boxDefinition(u"box", 4.0), noteAt(score.get(), 1)); // 2 by 4
    score->startCmd(TranslatableString::untranslatable("Symbol tests"));
    symbol->undoChangeProperty(Pid::SYMBOLS_SIZE, 0.5);
    symbol->undoChangeProperty(Pid::SYMBOL_ANGLE, 90.0);
    score->endCmd();
    EXPECT_NEAR(boxOf(symbol).width(), 2.065 * spatium, 0.01 * spatium);
    EXPECT_NEAR(boxOf(symbol).height(), 1.065 * spatium, 0.01 * spatium);
}

TEST_F(Engraving_SymbolDefinitionTests, smallStaffHasSmallSymbols)
{
    const std::unique_ptr<MasterScore> score = readScore();
    const Symbol* symbol = addSymbol(score.get(), boxDefinition(u"box"), noteAt(score.get(), 1));
    const double before = boxOf(symbol).height();
    score->staff(0)->staffType(Fraction(0, 1))->setUserMag(0.7);
    score->setLayoutAll();
    score->doLayout();
    EXPECT_NEAR(boxOf(symbol).height(), before * 0.7, 0.01 * before);
    EXPECT_NEAR(boxOf(symbol).center().x(), headCenter(noteAt(score.get(), 1)), 0.1);
}

TEST_F(Engraving_SymbolDefinitionTests, whatIsAttachedToASymbolIsShown)
{
    const std::unique_ptr<MasterScore> score = readScore();
    Symbol* symbol = addSymbol(score.get(), boxDefinition(u"box"), noteAt(score.get(), 1));
    Symbol* attached = Factory::createSymbol(symbol);
    attached->setDefinitionId(u"box");
    attached->setTrack(0);
    symbol->add(attached);
    score->setLayoutAll();
    score->doLayout();
    EXPECT_FALSE(attached->ldata()->bbox().isEmpty());
}

//---------------------------------------------------------
//   Files
//---------------------------------------------------------

TEST_F(Engraving_SymbolDefinitionTests, scoreKeepsTheSymbolsItUses)
{
    const std::unique_ptr<MasterScore> score = readScore();
    EXPECT_EQ(xmlOf(score.get()).find("SymbolDefinitions"), std::string::npos);

    SymbolDefinition line;
    line.id = u"line";
    line.kind = SymbolKind::Line;
    score->symbolLibrary()->setDefinition(ptr(line));
    SymbolDefinition used = boxDefinition(u"used");
    used.durationLine = u"line";
    addSymbol(score.get(), used, noteAt(score.get(), 1));
    SymbolDefinition onNote = boxDefinition(u"onNote");
    onNote.anchor = SymbolDefinition::Anchor::Note;
    addSymbol(score.get(), onNote, noteAt(score.get(), 6))->undoChangeProperty(Pid::PLACEMENT, PlacementV::BELOW,
                                                                             PropertyFlags::UNSTYLED);
    score->symbolLibrary()->setDefinition(ptr(boxDefinition(u"unused")));

    const std::unique_ptr<MasterScore> reopened = saveAndReopen(score.get(), u"symbols-saved.mscz");
    ASSERT_TRUE(reopened);
    const SymbolLibrary* library = reopened->symbolLibrary();
    EXPECT_EQ(library->definitions().size(), size_t(3));
    EXPECT_TRUE(library->definition(u"line"));
    EXPECT_FALSE(library->definition(u"unused"));
    EXPECT_TRUE(SymbolDefinitionRW::isSame(*library->definition(u"used"), used));

    const std::vector<Symbol*> symbols = symbolsOf(score.get());
    const std::vector<Symbol*> found = symbolsOf(reopened.get());
    ASSERT_EQ(found.size(), symbols.size());
    for (size_t i = 0; i < found.size(); ++i) {
        EXPECT_EQ(found[i]->definitionId(), symbols[i]->definitionId());
        EXPECT_EQ(found[i]->placement(), symbols[i]->placement());
        EXPECT_EQ(found[i]->minDistance(), symbols[i]->minDistance());
        EXPECT_NEAR(boxOf(found[i]).x(), boxOf(symbols[i]).x(), 0.01);
        EXPECT_NEAR(boxOf(found[i]).y(), boxOf(symbols[i]).y(), 0.01);
    }

    const std::string once = xmlOf(reopened.get());
    const std::unique_ptr<MasterScore> again = saveAndReopen(reopened.get(), u"symbols-saved-again.mscz");
    ASSERT_TRUE(again);
    EXPECT_EQ(xmlOf(again.get()), once);
}

//! A part can also be saved as a score of its own
TEST_F(Engraving_SymbolDefinitionTests, partOnItsOwnHasItsSymbols)
{
    const std::unique_ptr<MasterScore> score = readScore();
    addSymbol(score.get(), boxDefinition(u"violin"), noteAt(score.get(), 1));
    addSymbol(score.get(), boxDefinition(u"cello"), noteAt(score.get(), 1, VOICES));
    Score* part = TestUtils::createPart(score.get());
    ASSERT_TRUE(part);

    xmlOf(score.get()); // the items of a part refer to the ones of the score, which get their ids when it is saved
    const std::string xml = xmlOf(part);
    EXPECT_EQ(count(xml, "<Definition "), size_t(1));
    EXPECT_NE(xml.find("id=\"violin\""), std::string::npos);
}

TEST_F(Engraving_SymbolDefinitionTests, missingDefinitionIsKeptAndShown)
{
    const std::unique_ptr<MasterScore> score = readScore();
    addSymbol(score.get(), boxDefinition(u"box"), noteAt(score.get(), 1));
    score->symbolLibrary()->removeDefinition(u"box");
    score->setLayoutAll();
    score->doLayout();

    const std::unique_ptr<MasterScore> reopened = saveAndReopen(score.get(), u"symbols-missing.mscz");
    ASSERT_TRUE(reopened);
    const std::vector<Symbol*> symbols = symbolsOf(reopened.get());
    ASSERT_EQ(symbols.size(), size_t(1));
    EXPECT_EQ(symbols[0]->definitionId(), String(u"box"));
    EXPECT_FALSE(symbols[0]->definition());
    EXPECT_FALSE(boxOf(symbols[0]).isEmpty());
}

//---------------------------------------------------------
//   Clipboard
//---------------------------------------------------------

//! Copies the first measure and pastes it into the fifth measure of the other score
static Symbol* copyInto(MasterScore* from, MasterScore* to)
{
    from->deselectAll();
    from->select(from->firstMeasure(), SelectType::SINGLE, 0);
    const ByteArray data = from->selection().mimeData();
    EXPECT_EQ(from->selection().mimeType(), String::fromAscii(mimeStaffListFormat));

    XmlReader reader(data);
    to->startCmd(TranslatableString::untranslatable("Symbol tests"));
    EXPECT_TRUE(rw::RWRegister::reader()->pasteStaff(reader, segmentAt(to, 16), 0, Fraction(1, 1)));
    to->endCmd();

    for (Symbol* symbol : symbolsOf(to)) {
        if (symbol->tick() == Fraction(17, 4)) {
            return symbol;
        }
    }
    return nullptr;
}

TEST_F(Engraving_SymbolDefinitionTests, copiedSymbolsBringTheirDefinition)
{
    const std::unique_ptr<MasterScore> from = readScore();
    addSymbol(from.get(), boxDefinition(u"box", 2.0), noteAt(from.get(), 1));

    // The other score has: nothing
    std::unique_ptr<MasterScore> to = readScore();
    const Symbol* pasted = copyInto(from.get(), to.get());
    ASSERT_TRUE(pasted);
    EXPECT_EQ(pasted->definitionId(), String(u"box"));
    ASSERT_TRUE(pasted->definition());
    EXPECT_EQ(pasted->placement(), PlacementV::ABOVE);

    // …the same one
    to = readScore();
    addSymbol(to.get(), boxDefinition(u"box", 2.0), noteAt(to.get(), 1));
    pasted = copyInto(from.get(), to.get());
    ASSERT_TRUE(pasted);
    EXPECT_EQ(pasted->definitionId(), String(u"box"));
    EXPECT_EQ(to->symbolLibrary()->definitions().size(), size_t(1));

    // …a different one with the same id
    to = readScore();
    const Symbol* own = addSymbol(to.get(), boxDefinition(u"box", 4.0), noteAt(to.get(), 1));
    const RectF ownBox = own->ldata()->bbox();
    pasted = copyInto(from.get(), to.get());
    ASSERT_TRUE(pasted);
    EXPECT_NE(pasted->definitionId(), String(u"box"));
    EXPECT_NEAR(pasted->ldata()->bbox().height() / to->style().spatium(), 2.13, 0.01);
    EXPECT_EQ(own->ldata()->bbox(), ownBox);
}

TEST_F(Engraving_SymbolDefinitionTests, draggedSymbolBringsItsDefinition)
{
    const std::unique_ptr<MasterScore> from = readScore();
    const Symbol* symbol = addSymbol(from.get(), boxDefinition(u"box"), noteAt(from.get(), 1));
    const std::unique_ptr<MasterScore> to = readScore();

    PointF offset;
    Fraction duration;
    const std::unique_ptr<EngravingItem> item(EngravingItem::readMimeData(to.get(), symbol->mimeData(), &offset, &duration));
    ASSERT_TRUE(item && item->isSymbol());
    EXPECT_EQ(toSymbol(item.get())->definitionId(), String(u"box"));
    EXPECT_TRUE(toSymbol(item.get())->definition());
}

TEST_F(Engraving_SymbolDefinitionTests, copiesOfBuiltInOnesKeepTheirName)
{
    SymbolDefinition definition;
    definition.id = u"builtin.downBow";
    definition.name = u"Down bow";
    EXPECT_EQ(definition.displayName().str, String(u"Down bow"));
    EXPECT_TRUE(definition.displayName().isTranslatable());

    // As it was changed in another score
    SymbolLibrary library;
    library.setDefinition(std::make_shared<const SymbolDefinition>(definition));
    SymbolDefinition changed = definition;
    changed.distance += 1.0;
    const String id = library.merge({ std::make_shared<const SymbolDefinition>(changed) }).at(definition.id);
    ASSERT_NE(id, definition.id);
    EXPECT_EQ(library.definition(id)->displayName().translated(), String(u"Down bow 2"));
}
