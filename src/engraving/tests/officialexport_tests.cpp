/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited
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

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

#include "global/io/buffer.h"

#include "dom/chord.h"
#include "dom/factory.h"
#include "dom/masterscore.h"
#include "dom/note.h"
#include "dom/segment.h"
#include "dom/slur.h"
#include "dom/stem.h"
#include "dom/symbol.h"
#include "infrastructure/mscreader.h"
#include "infrastructure/mscwriter.h"
#include "officialexport/layoutsnapshot.h"
#include "officialexport/officiallayoutbaker.h"
#include "rw/mscsaver.h"
#include "style/style.h"
#include "symbols/symbollibrary.h"
#include "symbols/symbolpath.h"

#include "utils/scorerw.h"

using namespace mu;
using namespace mu::engraving;

//! Many notes on ledger lines, which the fork leaves out of note spacing and upstream does not
static const String NOTES_SCORE(u"layoutconsistency_data/ledgerLines.mscx");
static const String SLUR_SCORE(u"join_data/join02.mscx");
static const String NOTE_LINE_SCORE(u"layoutconsistency_data/note-line.mscz");

class Engraving_OfficialExportTests : public ::testing::Test
{
};

namespace {
struct NotePlace {
    PointF note;       // on its page, in spatium
    double stem = 0.0; // the length of its chord's stem, in spatium
};
}

static std::vector<NotePlace> notePlaces(Score* score)
{
    std::vector<NotePlace> places;
    const double spatium = score->style().spatium();
    for (Segment* segment = score->firstSegment(SegmentType::ChordRest); segment; segment = segment->next1(SegmentType::ChordRest)) {
        for (EngravingItem* item : segment->elist()) {
            if (!item || !item->isChord()) {
                continue;
            }
            const Chord* chord = toChord(item);
            for (const Note* note : chord->notes()) {
                places.push_back({ note->pagePos() / spatium, chord->stem() ? chord->stem()->length() / spatium : 0.0 });
            }
        }
    }
    return places;
}

//! Settings of the fork that official MuseScore Studio does not have, and that change where things stand
static void useForkLayout(MasterScore* score)
{
    score->style().set(Sid::keepEqualDurationSpacing, true);
    score->style().set(Sid::useDefaultBeamSlantRules, false);
    score->style().set(Sid::useDefaultStemShorteningRules, false);
    score->style().set(Sid::stemCustomLengthFirstLine, 3.0);
    score->style().set(Sid::stemCustomLengthFirstSpace, 3.0);
    score->style().set(Sid::stemCustomLengthSecondLine, 3.25);
    score->style().set(Sid::crossStaffBeamEvenStems, true);

    // Notes the user moved, on their own and with everything after them
    int index = 0;
    for (Segment* segment = score->firstSegment(SegmentType::ChordRest); segment; segment = segment->next1(SegmentType::ChordRest)) {
        if (++index % 5 == 0) {
            segment->setColumnOffset(Spatium(index % 2 == 0 ? 0.4 : -0.3));
        } else if (index % 5 == 2) {
            segment->undoChangeProperty(Pid::LEADING_SPACE, Spatium(index % 2 == 0 ? 0.6 : -0.4));
        }
    }
    score->setLayoutAll();
    score->doLayout();
}

//! Saves the score as official MuseScore Studio would get it and opens the file again, laid out by
//! upstream's rules as that application lays it out
static MasterScore* saveAndReopen(MasterScore* score, const String& fileName, muse::ByteArray* scoreXml = nullptr)
{
    {
        MscWriter::Params params;
        params.filePath = fileName;
        params.mode = MscIoMode::Zip;

        MscWriter writer(params);
        EXPECT_TRUE(writer.open());
        MscSaver saver(score->iocContext());
        EXPECT_TRUE(saver.writeMscz(score, writer, false));
        writer.close();
        EXPECT_FALSE(writer.hasError());
    }

    if (scoreXml) {
        MscReader::Params params;
        params.filePath = fileName;
        params.mode = MscIoMode::Zip;
        MscReader reader(params);
        EXPECT_TRUE(reader.open());
        *scoreXml = reader.readScoreFile();
        scoreXml->push_back(reader.readStyleFile());
    }

    MasterScore* reopened = ScoreRW::readScore(fileName, true);
    if (reopened) {
        reopened->setOfficialCompat(true);
        for (Score* s : reopened->scoreList()) {
            s->setLayoutAll();
            s->doLayout();
        }
    }
    return reopened;
}

//---------------------------------------------------------
//   What the fork laid out comes back when the exported file is laid out by upstream's rules
//---------------------------------------------------------

TEST_F(Engraving_OfficialExportTests, reopenedFileKeepsNotesAndStemsInPlace)
{
    std::unique_ptr<MasterScore> score(ScoreRW::readScore(NOTES_SCORE));
    ASSERT_TRUE(score);
    useForkLayout(score.get());
    const std::vector<NotePlace> wanted = notePlaces(score.get());
    ASSERT_FALSE(wanted.empty());

    const OfficialExportReport report = OfficialLayoutBaker::bake(score.get());
    EXPECT_GT(report.pinnedItems, 0);
    EXPECT_EQ(report.unpinnedItems, 0);

    std::unique_ptr<MasterScore> reopened(saveAndReopen(score.get(), u"officialExport-notes.mscz"));
    ASSERT_TRUE(reopened);
    const std::vector<NotePlace> found = notePlaces(reopened.get());
    ASSERT_EQ(found.size(), wanted.size());

    for (size_t i = 0; i < wanted.size(); ++i) {
        EXPECT_NEAR(found[i].note.x(), wanted[i].note.x(), 0.03) << "note " << i;
        EXPECT_NEAR(found[i].note.y(), wanted[i].note.y(), 0.03) << "note " << i;
        EXPECT_NEAR(found[i].stem, wanted[i].stem, 0.03) << "stem of note " << i;
    }
}

//! Without the explicit values the same file comes out elsewhere: the test above would pass for nothing
TEST_F(Engraving_OfficialExportTests, forkLayoutDiffersFromUpstream)
{
    std::unique_ptr<MasterScore> score(ScoreRW::readScore(NOTES_SCORE));
    ASSERT_TRUE(score);
    useForkLayout(score.get());
    const std::vector<NotePlace> wanted = notePlaces(score.get());

    std::unique_ptr<MasterScore> reopened(saveAndReopen(score.get(), u"officialExport-unpinned.mscz"));
    ASSERT_TRUE(reopened);
    const std::vector<NotePlace> found = notePlaces(reopened.get());
    ASSERT_EQ(found.size(), wanted.size());

    double farthest = 0.0;
    for (size_t i = 0; i < wanted.size(); ++i) {
        farthest = std::max(farthest, std::abs(found[i].note.x() - wanted[i].note.x()));
    }
    EXPECT_GT(farthest, 0.2);
}

//---------------------------------------------------------
//   The file holds nothing official MuseScore Studio does not know
//---------------------------------------------------------

TEST_F(Engraving_OfficialExportTests, savedFileHasNoForkSettings)
{
    std::unique_ptr<MasterScore> score(ScoreRW::readScore(NOTES_SCORE));
    ASSERT_TRUE(score);
    useForkLayout(score.get());
    OfficialLayoutBaker::bake(score.get());

    muse::ByteArray xml;
    std::unique_ptr<MasterScore> reopened(saveAndReopen(score.get(), u"officialExport-settings.mscz", &xml));
    ASSERT_TRUE(reopened);

    const std::string text(xml.constChar(), xml.size());
    for (const char* name : { "columnOffset", "rigidLeadingSpace",
                              "crossStaffBeamEvenStems", "keepEqualDurationSpacing", "useDefaultBeamSlantRules", "useDefaultStemShorteningRules",
                              "stemCustomLengthFirstLine", "showAlignmentGuides", "LedgerLineLength" }) {
        EXPECT_EQ(text.find(name), std::string::npos) << name;
    }
    // What stands in their place
    EXPECT_NE(text.find("<leadingSpace>"), std::string::npos);
    EXPECT_NE(text.find("<systemLock>"), std::string::npos);
}

//! Where a note line ends is written for the fork only: official MuseScore Studio neither writes nor reads it
TEST_F(Engraving_OfficialExportTests, savedFileHasNoNoteLinePlacement)
{
    // A 4.4 file: read by its own reader, not by the 3.02 one which the tests use otherwise
    struct Read302Off {
        const bool was = MScore::useRead302InTestMode;
        Read302Off() { MScore::useRead302InTestMode = false; }
        ~Read302Off() { MScore::useRead302InTestMode = was; }
    } read302Off;

    std::unique_ptr<MasterScore> score(ScoreRW::readScore(NOTE_LINE_SCORE));
    ASSERT_TRUE(score);
    OfficialLayoutBaker::bake(score.get());

    muse::ByteArray xml;
    std::unique_ptr<MasterScore> reopened(saveAndReopen(score.get(), u"officialExport-noteLines.mscz", &xml));
    ASSERT_TRUE(reopened);

    // Inside the note lines (the style has a value of the same name: whether a note line stands above or below)
    const std::string text(xml.constChar(), xml.size());
    size_t noteLines = 0;
    for (size_t start = text.find("<NoteLine>"); start != std::string::npos; start = text.find("<NoteLine>", start + 1)) {
        const size_t end = text.find("</NoteLine>", start);
        ASSERT_NE(end, std::string::npos);
        EXPECT_EQ(text.substr(start, end - start).find("noteLinePlacement"), std::string::npos);
        ++noteLines;
    }
    EXPECT_GT(noteLines, 0u);
}

//---------------------------------------------------------
//   A slur of several curves becomes one plain slur for each curve
//---------------------------------------------------------

TEST_F(Engraving_OfficialExportTests, multiCurveSlurBecomesPlainSlurs)
{
    std::unique_ptr<MasterScore> score(ScoreRW::readScore(SLUR_SCORE));
    ASSERT_TRUE(score);

    Slur* slur = nullptr;
    size_t slurCount = 0;
    for (const auto& pair : score->spanner()) {
        if (pair.second->isSlur()) {
            slur = slur ? slur : toSlur(pair.second);
            ++slurCount;
        }
    }
    ASSERT_TRUE(slur);
    ASSERT_EQ(slur->spannerSegments().size(), size_t(1));

    slur->setMultiBezierEnabled(true); // with two knots: three curves
    score->setLayoutAll();
    score->doLayout();
    const SlurSegment* segment = toSlurSegment(slur->frontSegment());
    ASSERT_TRUE(segment->useMultiBezier());
    const PointF start = segment->pagePos() + segment->ups(Grip::START).pos();
    const PointF end = segment->pagePos() + segment->ups(Grip::END).pos();

    const OfficialExportReport report = OfficialLayoutBaker::bake(score.get());
    EXPECT_EQ(report.dropped.count(DroppedFeature::SlurPiecesNotSplit), size_t(0));

    // Between the same two notes, one after the other from where the slur started to where it ended
    std::vector<const Slur*> pieces;
    for (const auto& pair : score->spanner()) {
        if (!pair.second->isSlur()) {
            continue;
        }
        const Slur* found = toSlur(pair.second);
        EXPECT_FALSE(found->multiBezierEnabled());
        if (found->startElement() == slur->startElement() && found->endElement() == slur->endElement()) {
            pieces.push_back(found);
        }
    }
    EXPECT_EQ(pieces.size(), size_t(3));
    size_t slursNow = 0;
    for (const auto& pair : score->spanner()) {
        slursNow += pair.second->isSlur() ? 1 : 0;
    }
    EXPECT_EQ(slursNow, slurCount + 2);

    const double tolerance = 0.03 * score->style().spatium();
    double leftmost = 1e9;
    double rightmost = -1e9;
    PointF first;
    PointF last;
    for (const Slur* piece : pieces) {
        ASSERT_EQ(piece->spannerSegments().size(), size_t(1));
        EXPECT_NE(piece->slurDirection(), DirectionV::AUTO);
        const SlurTieSegment* pieceSegment = toSlurTieSegment(piece->frontSegment());
        const PointF from = pieceSegment->pagePos() + pieceSegment->ups(Grip::START).pos();
        const PointF to = pieceSegment->pagePos() + pieceSegment->ups(Grip::END).pos();
        if (from.x() < leftmost) {
            leftmost = from.x();
            first = from;
        }
        if (to.x() > rightmost) {
            rightmost = to.x();
            last = to;
        }
    }
    EXPECT_NEAR(first.x(), start.x(), tolerance);
    EXPECT_NEAR(first.y(), start.y(), tolerance);
    EXPECT_NEAR(last.x(), end.x(), tolerance);
    EXPECT_NEAR(last.y(), end.y(), tolerance);
}

//---------------------------------------------------------
//   The user's symbols: official MuseScore Studio has no definitions
//---------------------------------------------------------

static SymbolLayer glyphLayer(const String& glyph, const PointF& pos, double scale = 1.0)
{
    SymbolLayer layer;
    layer.glyph = glyph;
    layer.pos = pos;
    layer.scale = scale;
    return layer;
}

static void addSymbol(MasterScore* score, const SymbolDefinition& definition, int beat)
{
    score->symbolLibrary()->merge({ std::make_shared<const SymbolDefinition>(definition) });
    Segment* segment = score->tick2segment(Fraction(beat, 4), false, SegmentType::ChordRest);
    ASSERT_TRUE(segment);
    EngravingItem* parent = segment;
    if (definition.anchor == SymbolDefinition::Anchor::Note) {
        parent = toChord(segment->element(0))->upNote();
    }
    Symbol* symbol = Factory::createSymbol(parent);
    symbol->setDefinitionId(definition.id);
    symbol->setTrack(0);
    parent->add(symbol);
}

//! What the items of a type take up on their page, from left to right
static std::vector<RectF> boxesOf(Score* score, ElementType type)
{
    std::vector<RectF> boxes;
    for (const EngravingItem* item : LayoutSnapshot::laidOutItems(score)) {
        if (item->type() == type) {
            boxes.push_back(item->ldata()->bbox().translated(item->pagePos()));
        }
    }
    std::sort(boxes.begin(), boxes.end(), [](const RectF& a, const RectF& b) { return a.x() < b.x(); });
    return boxes;
}

TEST_F(Engraving_OfficialExportTests, symbolsOfTheUserBecomeSymbolsAndImages)
{
    struct Read302Off {
        const bool was = MScore::useRead302InTestMode;
        Read302Off() { MScore::useRead302InTestMode = false; }
        ~Read302Off() { MScore::useRead302InTestMode = was; }
    } read302Off;

    std::unique_ptr<MasterScore> score(ScoreRW::readScore(u"symbols_data/twoParts.mscx"));
    ASSERT_TRUE(score);

    SymbolDefinition glyph;
    glyph.id = u"glyph";
    glyph.layers = { glyphLayer(u"stringsDownBow", PointF(0.25, 0.5), 1.5) };
    addSymbol(score.get(), glyph, 1);

    SymbolDefinition drawing;
    drawing.id = u"drawing";
    drawing.layers = { glyphLayer(u"stringsUpBow", PointF()), glyphLayer(u"pluckedSnapPizzicatoAbove", PointF(2.0, 0.0)) };
    SymbolLayer path;
    path.type = SymbolLayer::Type::Path;
    path.path = SymbolPath::fromString(u"M0 1L4 1").value();
    drawing.layers.push_back(path);
    addSymbol(score.get(), drawing, 5);
    drawing.id = u"onNote";
    drawing.anchor = SymbolDefinition::Anchor::Note;
    addSymbol(score.get(), drawing, 14);

    Symbol* missing = Factory::createSymbol(score->firstSegment(SegmentType::ChordRest));
    missing->setDefinitionId(u"missing");
    missing->setTrack(0);
    score->firstSegment(SegmentType::ChordRest)->add(missing);

    score->setLayoutAll();
    score->doLayout();
    const double spatium = score->style().spatium();
    std::vector<RectF> wanted = boxesOf(score.get(), ElementType::SYMBOL);
    ASSERT_EQ(wanted.size(), size_t(4));
    const RectF missingBox = missing->ldata()->bbox().translated(missing->pagePos());

    const OfficialExportReport report = OfficialLayoutBaker::bake(score.get());
    EXPECT_EQ(report.dropped.at(DroppedFeature::SymbolsAsImages), 2);
    EXPECT_EQ(report.dropped.at(DroppedFeature::MissingSymbols), 1);
    EXPECT_EQ(report.unpinnedItems, 0);

    muse::ByteArray xml;
    std::unique_ptr<MasterScore> reopened(saveAndReopen(score.get(), u"officialExport-symbols.mscz", &xml));
    ASSERT_TRUE(reopened);
    const std::string text(xml.constChar(), xml.size());
    EXPECT_EQ(text.find("SymbolDefinitions"), std::string::npos);
    EXPECT_EQ(text.find("<definition>"), std::string::npos);

    std::vector<RectF> found = boxesOf(reopened.get(), ElementType::SYMBOL);
    ASSERT_EQ(found.size(), size_t(1));
    const std::vector<RectF> images = boxesOf(reopened.get(), ElementType::IMAGE);
    ASSERT_EQ(images.size(), size_t(2));
    found.insert(found.end(), images.begin(), images.end());

    // The placeholder of the missing one does not count
    wanted.erase(std::remove_if(wanted.begin(), wanted.end(), [&](const RectF& box) {
        return box == missingBox;
    }), wanted.end());
    ASSERT_EQ(wanted.size(), found.size());
    for (const RectF& box : found) {
        // Where the fork had one of them
        const bool isThere = std::any_of(wanted.cbegin(), wanted.cend(), [&](const RectF& other) {
            return std::abs(box.x() - other.x()) < 0.05 * spatium && std::abs(box.y() - other.y()) < 0.05 * spatium
                   && std::abs(box.right() - other.right()) < 0.05 * spatium
                   && std::abs(box.bottom() - other.bottom()) < 0.05 * spatium;
        });
        EXPECT_TRUE(isThere) << box.x() / spatium << " " << box.y() / spatium << " " << box.width() / spatium
                             << " " << box.height() / spatium;
    }
}

//! What is attached to a symbol that becomes an image, or that is left out, is still there
TEST_F(Engraving_OfficialExportTests, attachedSymbolsAreKept)
{
    struct Read302Off {
        const bool was = MScore::useRead302InTestMode;
        Read302Off() { MScore::useRead302InTestMode = false; }
        ~Read302Off() { MScore::useRead302InTestMode = was; }
    } read302Off;

    std::unique_ptr<MasterScore> score(ScoreRW::readScore(u"symbols_data/twoParts.mscx"));
    ASSERT_TRUE(score);
    SymbolDefinition drawing;
    drawing.id = u"drawing";
    drawing.layers = { glyphLayer(u"stringsUpBow", PointF()), glyphLayer(u"stringsDownBow", PointF(2.0, 0.0)) };
    addSymbol(score.get(), drawing, 1);
    Symbol* outer = toSymbol(score->tick2segment(Fraction(1, 4), false, SegmentType::ChordRest)->annotations().front());
    for (const String& id : { String(u"drawing"), String(u"missing"), String() }) {
        Symbol* inner = Factory::createSymbol(outer);
        inner->setSym(SymId::stringsHarmonic);
        inner->setDefinitionId(id);
        inner->setTrack(0);
        inner->setOffset(PointF(10.0, 20.0));
        outer->add(inner);
    }
    score->setLayoutAll();
    score->doLayout();
    std::vector<RectF> wanted = boxesOf(score.get(), ElementType::SYMBOL);
    ASSERT_EQ(wanted.size(), size_t(4));

    const OfficialExportReport report = OfficialLayoutBaker::bake(score.get());
    EXPECT_EQ(report.dropped.at(DroppedFeature::SymbolsAsImages), 2);
    EXPECT_EQ(report.dropped.at(DroppedFeature::MissingSymbols), 1);
    EXPECT_EQ(report.unpinnedItems, 0);
    EXPECT_EQ(boxesOf(score.get(), ElementType::IMAGE).size(), size_t(2));
    EXPECT_EQ(boxesOf(score.get(), ElementType::SYMBOL).size(), size_t(1));
}

//! A symbol on an empty measure keeps it out of a multimeasure rest, an image does not
TEST_F(Engraving_OfficialExportTests, imagesOnEmptyMeasuresAreNotHidden)
{
    struct Read302Off {
        const bool was = MScore::useRead302InTestMode;
        Read302Off() { MScore::useRead302InTestMode = false; }
        ~Read302Off() { MScore::useRead302InTestMode = was; }
    } read302Off;

    std::unique_ptr<MasterScore> score(ScoreRW::readScore(u"symbols_data/twoParts.mscx"));
    ASSERT_TRUE(score);
    score->startCmd(muse::TranslatableString::untranslatable("Official export tests"));
    for (int i = 0; i < 6; ++i) {
        score->insertMeasure(score->firstMeasure());
    }
    score->endCmd();
    score->style().set(Sid::createMultiMeasureRests, true);

    SymbolDefinition drawing;
    drawing.id = u"drawing";
    drawing.layers = { glyphLayer(u"stringsUpBow", PointF()), glyphLayer(u"stringsDownBow", PointF(2.0, 0.0)) };
    addSymbol(score.get(), drawing, 12); // the fourth of the six empty measures
    score->setLayoutAll();
    score->doLayout();
    ASSERT_EQ(boxesOf(score.get(), ElementType::SYMBOL).size(), size_t(1));

    OfficialLayoutBaker::bake(score.get());
    std::unique_ptr<MasterScore> reopened(saveAndReopen(score.get(), u"officialExport-mmrest.mscz"));
    ASSERT_TRUE(reopened);
    EXPECT_EQ(boxesOf(reopened.get(), ElementType::IMAGE).size(), size_t(1));
}
