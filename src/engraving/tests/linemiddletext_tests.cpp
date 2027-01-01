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

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>

#include "draw/utils/pathrecorder.h"
#include "global/io/buffer.h"

#include "dom/chord.h"
#include "dom/factory.h"
#include "dom/gradualtempochange.h"
#include "dom/hairpin.h"
#include "dom/linemiddletextdrag.h"
#include "dom/masterscore.h"
#include "dom/measure.h"
#include "dom/mscore.h"
#include "dom/mscoreview.h"
#include "dom/note.h"
#include "dom/ottava.h"
#include "dom/pedal.h"
#include "dom/segment.h"
#include "dom/system.h"
#include "dom/tempotext.h"
#include "dom/text.h"
#include "dom/textline.h"
#include "dom/volta.h"
#include "infrastructure/mscwriter.h"
#include "officialexport/officiallayoutbaker.h"
#include "rendering/score/tdraw.h"
#include "rendering/single/singledraw.h"
#include "rendering/single/singlelayout.h"
#include "rw/mscsaver.h"
#include "rw/rwregister.h"
#include "rw/xmlreader.h"

#include "utils/scorerw.h"
#include "utils/testutils.h"

using namespace muse;
using namespace muse::draw;
using namespace mu::engraving;

static const String SCORE(u"symbols_data/twoParts.mscx"); // four measures of four quarters in each of two systems

//! The texts between the ends of a line: "accel. - - - molto - - - veloce"
class Engraving_LineMiddleTextTests : public ::testing::Test
{
protected:
    void SetUp() override
    {
        m_useRead302 = MScore::useRead302InTestMode;
        MScore::useRead302InTestMode = false;
        m_score.reset(ScoreRW::readScore(SCORE));
        ASSERT_TRUE(m_score);
        m_spatium = m_score->style().spatium();
    }

    void TearDown() override
    {
        MScore::useRead302InTestMode = m_useRead302;
    }

    //! From beat to beat. A text is at a beat of the score, or -1: without a place of its own
    using Texts = std::vector<std::pair<String, int> >;

    template<typename Line>
    Line* add(Line* line, int from, int to, const Texts& texts, const String& endText = u"veloce")
    {
        line->setTrack(0);
        line->setTrack2(0);
        line->setTick(Fraction(from, 4));
        line->setTick2(Fraction(to, 4));
        line->setBeginText(u"accel.");
        line->setEndText(endText);
        LineMiddleTexts middleTexts;
        for (const auto& [text, beat] : texts) {
            LineMiddleText middle;
            middle.text = text;
            if (beat >= 0) {
                middle.position = Fraction(beat - from, 4);
            }
            middleTexts.push_back(middle);
        }
        line->setMiddleTexts(middleTexts);
        change([&]() { m_score->undoAddElement(line); });
        return line;
    }

    GradualTempoChange* addTempoLine(int from, int to, const Texts& texts, const String& endText = u"veloce")
    {
        GradualTempoChange* line = Factory::createGradualTempoChange(m_score->dummy());
        line->setTempoChangeType(GradualTempoChangeType::Accelerando);
        return add(line, from, to, texts, endText);
    }

    void change(const std::function<void()>& func)
    {
        m_score->startCmd(TranslatableString::untranslatable("Line middle text tests"));
        func();
        m_score->endCmd();
    }

    void undo() { m_score->undoRedo(true, nullptr); }
    void redo() { m_score->undoRedo(false, nullptr); }

    Segment* segmentAt(int beat) const { return m_score->tick2segment(Fraction(beat, 4), false, SegmentType::ChordRest); }
    //! On the page
    double xOfBeat(int beat) const { return segmentAt(beat)->pagePos().x(); }

    std::unique_ptr<MasterScore> m_score;
    double m_spatium = 0.0;

private:
    bool m_useRead302 = false;
};

//---------------------------------------------------------
//   Helpers
//---------------------------------------------------------

static TextLineBaseSegment* segmentOf(const SLine* line, size_t index = 0)
{
    return static_cast<TextLineBaseSegment*>(line->spannerSegments().at(index));
}

//! From left to right, on the page
static std::vector<RectF> textBoxes(const TextLineBaseSegment* segment)
{
    std::vector<RectF> boxes;
    auto addBox = [&](const Text* text) {
        if (!text->empty()) {
            boxes.push_back(text->ldata()->bbox().translated(text->pos() + segment->pagePos()));
        }
    };
    addBox(segment->text());
    for (const TextLineBaseSegment::MiddleText& middle : segment->middleTexts()) {
        addBox(middle.text);
    }
    addBox(segment->endText());
    return boxes;
}

static std::vector<RectF> pieceBoxes(const TextLineBaseSegment* segment)
{
    std::vector<RectF> boxes;
    for (const PolygonF& piece : segment->linePieces()) {
        boxes.push_back(piece.boundingRect().translated(segment->pagePos()));
    }
    return boxes;
}

static std::vector<int> beatsOf(const TextLineBase* line)
{
    std::vector<int> beats;
    for (const Fraction& tick : line->middleTextTicks()) {
        beats.push_back(int(std::lround(tick.toDouble() * 4.0)));
    }
    return beats;
}

static std::vector<TextLineBase*> linesOf(const Score* score)
{
    std::vector<TextLineBase*> lines;
    for (const auto& pair : score->spanner()) {
        if (pair.second->isTextLineBase()) {
            lines.push_back(toTextLineBase(pair.second));
        }
    }
    return lines;
}

static std::unique_ptr<MasterScore> saveAndReopen(MasterScore* score, const String& fileName)
{
    MscWriter::Params params;
    params.filePath = fileName;
    params.mode = MscIoMode::Zip;
    MscWriter writer(params);
    EXPECT_TRUE(writer.open());
    MscSaver saver(score->iocContext());
    EXPECT_TRUE(saver.writeMscz(score, writer, false));
    writer.close();
    return std::unique_ptr<MasterScore>(ScoreRW::readScore(fileName, true));
}

//! Drags as the mouse does in the app: in several steps, with a layout after each of them
class MiddleTextMouse : public MuseScoreView
{
public:
    void drag(EngravingItem* item, Grip grip, const PointF& delta, int steps = 5)
    {
        run(item, grip, [&](EditData& data) {
            for (int i = 0; i < steps; ++i) {
                data.curGrip = m_grip;
                data.evtDelta = delta * (1.0 / steps);
                m_item->editDrag(data);
                item->score()->update();
            }
        });
    }

    bool press(EngravingItem* item, Grip grip, int key, KeyboardModifier modifier)
    {
        m_item = item;
        m_grip = grip;
        EditData data(this);
        data.curGrip = grip;
        data.key = key;
        data.modifiers = modifier;
        item->score()->startCmd(TranslatableString::untranslatable("Line middle text tests"));
        const bool isDone = item->edit(data);
        item->score()->endCmd();
        return isDone;
    }

    EngravingItem* item() const { return m_item; }
    Grip grip() const { return m_grip; }

    void changeEditElement(EngravingItem* item) override { m_item = item; }
    void changeEditGrip(EngravingItem* item, Grip grip) override { m_item = item; m_grip = grip; }
    void dataChanged(const RectF&) override {}
    void updateAll() override {}
    void drawBackground(Painter*, const RectF&) const override {}

private:
    template<typename Func>
    void run(EngravingItem* item, Grip grip, Func func)
    {
        m_item = item;
        m_grip = grip;
        Score* score = item->score();
        score->startCmd(TranslatableString::untranslatable("Line middle text tests"));
        EditData data(this);
        data.curGrip = grip;
        item->startEdit(data);
        item->startEditDrag(data);
        func(data);
        m_item->endEditDrag(data);
        m_item->endEdit(data);
        score->endCmd();
    }

    EngravingItem* m_item = nullptr;
    Grip m_grip = Grip::NO_GRIP;
};

//---------------------------------------------------------
//   Layout
//---------------------------------------------------------

TEST_F(Engraving_LineMiddleTextTests, textsStandOnTheirBeats)
{
    const GradualTempoChange* line = addTempoLine(0, 9, { { u"molto", 5 } });
    const TextLineBaseSegment* segment = segmentOf(line);
    const std::vector<RectF> texts = textBoxes(segment);
    ASSERT_EQ(texts.size(), 3u);
    EXPECT_NEAR(segment->middleTexts().front().text->pagePos().x(), xOfBeat(5), 0.001 * m_spatium);
    // The end too, and the line does not go on after it
    EXPECT_NEAR(segment->endText()->pagePos().x(), xOfBeat(9), 0.001 * m_spatium);
    const std::vector<RectF> pieces = pieceBoxes(segment);
    ASSERT_EQ(pieces.size(), 2u);
    EXPECT_GT(pieces[0].left(), texts[0].right());
    EXPECT_LT(pieces[0].right(), texts[1].left());
    EXPECT_GT(pieces[1].left(), texts[1].right());
    EXPECT_LT(pieces[1].right(), texts[2].left());
    // On one baseline
    EXPECT_NEAR(segment->middleTexts().front().text->pagePos().y(), segment->text()->pagePos().y(), 0.001);
}

//! How many there are can change at any time. Those without a place share the time between the ones that have one
TEST_F(Engraving_LineMiddleTextTests, textsWithoutAPlaceAreSpreadEvenly)
{
    EXPECT_EQ(beatsOf(addTempoLine(0, 12, { { u"a", -1 } })), (std::vector<int> { 6 }));
    EXPECT_EQ(beatsOf(addTempoLine(0, 12, { { u"a", -1 }, { u"b", -1 }, { u"c", -1 } })), (std::vector<int> { 3, 6, 9 }));
    EXPECT_EQ(beatsOf(addTempoLine(0, 12, { { u"a", -1 }, { u"b", 4 }, { u"c", -1 } })), (std::vector<int> { 2, 4, 8 }));

    GradualTempoChange* line = addTempoLine(4, 12, { { u"a", -1 } });
    EXPECT_EQ(beatsOf(line), (std::vector<int> { 8 }));
    change([&]() { line->undoAddMiddleText(u"b"); });
    EXPECT_EQ(beatsOf(line).size(), 2u);
    change([&]() { EXPECT_EQ(line->undoAddMiddleText(u"first", Fraction(5, 4)), 0u); });
    EXPECT_EQ(line->middleTexts().front().text, String(u"first"));
    EXPECT_EQ(beatsOf(line).front(), 5);
    ASSERT_EQ(segmentOf(line)->middleTexts().size(), 3u);
    change([&]() { line->undoRemoveMiddleText(1); });
    EXPECT_EQ(line->middleTexts().back().text, String(u"b"));
    undo();
    undo();
    undo();
    EXPECT_EQ(line->middleTexts().size(), 1u);
    EXPECT_EQ(segmentOf(line)->middleTexts().size(), 1u);
}

//! The dashes are the same everywhere, and as near to the texts on both sides as they can be
TEST_F(Engraving_LineMiddleTextTests, dashesAreTheSameBetweenAllTexts)
{
    for (const Texts& texts : { Texts { { u"molto", 5 } }, Texts { { u"poco", 2 }, { u"a", 5 }, { u"poco", 9 } }, Texts { { u"molto", 11 } } }) {
        const GradualTempoChange* line = addTempoLine(0, 13, texts);
        const TextLineBaseSegment* segment = segmentOf(line);
        const double lineWidth = line->absoluteFromSpatium(line->lineWidth());
        const double dash = line->dashLineLen() * lineWidth;
        const double period = dash + segment->pieceDashGap() * lineWidth;
        const double wanted = dash + line->dashGapLen() * lineWidth;
        EXPECT_NEAR(period / wanted, 1.0, 0.1001);

        const double gap = line->gapBetweenTextAndLine().val() * line->spatium();
        const std::vector<RectF> boxes = textBoxes(segment);
        const std::vector<RectF> pieces = pieceBoxes(segment);
        ASSERT_EQ(pieces.size() + 1, boxes.size());
        for (size_t i = 0; i < pieces.size(); ++i) {
            // Whole dashes only
            const double periods = (pieces[i].width() - dash) / period;
            EXPECT_NEAR(periods, std::round(periods), 1e-3) << i;
            // As far from one text as from the other
            const double left = pieces[i].left() - boxes[i].right();
            const double right = boxes[i + 1].left() - pieces[i].right();
            EXPECT_GE(left, gap - 0.001) << i;
            EXPECT_LT(left, gap + 0.5 * period) << i;
            EXPECT_NEAR(left, right, 0.05 * m_spatium) << i;
        }
    }
}

TEST_F(Engraving_LineMiddleTextTests, textsKeepClearOfEachOther)
{
    // Without room between the beats: they push each other on, and stay before the text at the end
    for (const Texts& texts : { Texts { { u"molto", 1 }, { u"più mosso", 2 }, { u"stringendo", 3 } }, Texts { { u"stringendo molto", 11 } } }) {
        const std::vector<RectF> boxes = textBoxes(segmentOf(addTempoLine(0, 12, texts)));
        ASSERT_EQ(boxes.size(), texts.size() + 2);
        for (size_t i = 1; i < boxes.size(); ++i) {
            EXPECT_GT(boxes[i].left(), boxes[i - 1].right()) << i;
        }
    }
}

//! The text at the end neither hangs out of the system nor over the tempo that begins there
TEST_F(Engraving_LineMiddleTextTests, endTextHasRoom)
{
    const GradualTempoChange* line = addTempoLine(8, 16, { { u"molto", 12 } });
    for (int i = 0; i < 2; ++i) {
        const System* system = segmentOf(line)->system();
        const RectF endText = textBoxes(segmentOf(line)).back();
        EXPECT_NEAR(endText.right(), system->pagePos().x() + system->endingXForOpenEndedLines(), 0.001);
        EXPECT_LT(pieceBoxes(segmentOf(line)).back().right(), endText.left());
        m_score->doLayout();
    }
    undo();

    line = addTempoLine(0, 8, { { u"molto", 4 } });
    EXPECT_NEAR(segmentOf(line)->endText()->pagePos().x(), xOfBeat(8), 0.001 * m_spatium);
    TempoText* tempo = Factory::createTempoText(segmentAt(8));
    tempo->setTrack(0);
    tempo->setParent(segmentAt(8));
    tempo->setXmlText(u"Presto");
    change([&]() { m_score->undoAddElement(tempo); });
    ASSERT_EQ(segmentOf(line)->ldata()->itemSnappedAfter(), tempo);
    EXPECT_LT(textBoxes(segmentOf(line)).back().right(), tempo->pagePos().x() + tempo->ldata()->bbox().left());
    EXPECT_GT(textBoxes(segmentOf(line)).back().left(), xOfBeat(6));
}

TEST_F(Engraving_LineMiddleTextTests, eachTextIsInItsOwnSystem)
{
    // The second system begins at beat 16
    const GradualTempoChange* line = addTempoLine(8, 28, { { u"a", 12 }, { u"b", 16 }, { u"c", 20 } });
    ASSERT_EQ(line->spannerSegments().size(), 2u);
    auto indices = [&](size_t segment) {
        std::vector<size_t> found;
        for (const TextLineBaseSegment::MiddleText& middle : segmentOf(line, segment)->middleTexts()) {
            found.push_back(middle.index);
        }
        return found;
    };
    EXPECT_EQ(indices(0), (std::vector<size_t> { 0 }));
    EXPECT_EQ(indices(1), (std::vector<size_t> { 1, 2 }));
    EXPECT_NEAR(segmentOf(line, 1)->middleTexts()[1].text->pagePos().x(), xOfBeat(20), 0.001 * m_spatium);
    // It is open at the end of the first system: the dashes reach it
    const TextLineBaseSegment* first = segmentOf(line, 0);
    EXPECT_NEAR(pieceBoxes(first).back().right(), first->pagePos().x() + first->pos2().x(), 0.001 * m_spatium);
}

//! A line as a whole takes its texts along. One of its ends does not
TEST_F(Engraving_LineMiddleTextTests, offsetsMoveTheTextsWithTheWhole)
{
    GradualTempoChange* line = addTempoLine(0, 12, { { u"molto", 5 } });
    auto textX = [&]() { return segmentOf(line)->middleTexts().front().text->pagePos().x(); };
    const double before = textX();
    const PointF shift(1.5 * m_spatium, 0.0);
    change([&]() {
        segmentOf(line)->undoChangeProperty(Pid::OFFSET, segmentOf(line)->offset() + shift, PropertyFlags::UNSTYLED);
    });
    EXPECT_NEAR(textX(), before + shift.x(), 0.001 * m_spatium);
    change([&]() { segmentOf(line)->undoChangeProperty(Pid::OFFSET2, -shift); });
    EXPECT_NEAR(textX(), before, 0.001 * m_spatium); // only the start is moved now
}

//! All kinds of lines, on the paper
TEST_F(Engraving_LineMiddleTextTests, nothingIsDrawnBehindTheTexts)
{
    for (const LineType style : { LineType::SOLID, LineType::DASHED, LineType::DOTTED }) {
        for (const HookType hook : { HookType::NONE, HookType::HOOK_90, HookType::HOOK_45, HookType::HOOK_90T }) {
            TextLine* line = add(Factory::createTextLine(m_score->dummy()), 0, 12, { { u"molto", 5 } }, String());
            change([&]() {
                line->undoChangeProperty(Pid::LINE_STYLE, style, PropertyFlags::UNSTYLED);
                line->undoChangeProperty(Pid::BEGIN_HOOK_TYPE, hook, PropertyFlags::UNSTYLED);
                line->undoChangeProperty(Pid::END_HOOK_TYPE, hook, PropertyFlags::UNSTYLED);
            });
            const TextLineBaseSegment* segment = segmentOf(line);
            const Text* text = segment->middleTexts().front().text;
            const RectF box = text->ldata()->bbox().translated(text->pos());
            size_t strokes = 0;
            bool isDrawnAtEnd = false;
            const PathRecorder::Items drawn = PathRecorder::record([&](Painter* painter) {
                rendering::score::TDraw::drawItem(segment, painter);
            }, DPI);
            for (const PathRecorder::Item& item : drawn) {
                const RectF bounds = item.path.boundingRect();
                if (bounds.height() > 0.6 * box.height() && bounds.width() < 0.2 * m_spatium) {
                    continue; // a hook, or a letter
                }
                ++strokes;
                isDrawnAtEnd |= std::abs(bounds.right() - segment->pos2().x()) < m_spatium;
            }
            EXPECT_GT(strokes, 0u);
            for (const PolygonF& piece : segment->linePieces()) {
                EXPECT_FALSE(piece.boundingRect().adjusted(0.0, -1.0, 0.0, 1.0).intersects(box)) << int(style) << " " << int(hook);
            }
            ASSERT_EQ(segment->linePieces().size(), 2u) << int(style) << " " << int(hook);
            // The line itself still ends where it did, at its hook if there is one
            EXPECT_TRUE(isDrawnAtEnd) << int(style) << " " << int(hook);
            undo();
            undo();
        }
    }
}

//! A line without such texts is drawn as it always was
TEST_F(Engraving_LineMiddleTextTests, otherLinesAreAsBefore)
{
    GradualTempoChange* line = addTempoLine(0, 12, {});
    const double end = segmentOf(line)->pos2().x();
    EXPECT_TRUE(segmentOf(line)->linePieces().empty());
    EXPECT_EQ(segmentOf(line)->gripsCount(), 3);
    change([&]() { line->undoAddMiddleText(u"molto"); });
    EXPECT_EQ(segmentOf(line)->gripsCount(), 4);
    undo();
    EXPECT_TRUE(segmentOf(line)->linePieces().empty());
    EXPECT_TRUE(segmentOf(line)->middleTexts().empty());
    EXPECT_DOUBLE_EQ(segmentOf(line)->pos2().x(), end);
}

//! "cresc. - - - poco - a - poco - - -". A hairpin has no place for them
TEST_F(Engraving_LineMiddleTextTests, crescendoLinesHaveThemToo)
{
    Hairpin* line = Factory::createHairpin(m_score->dummy());
    line->setHairpinType(HairpinType::CRESC_LINE);
    add(line, 0, 12, { { u"poco", 3 }, { u"a", 6 }, { u"poco", 9 } }, String());
    ASSERT_EQ(segmentOf(line)->middleTexts().size(), 3u);
    EXPECT_EQ(segmentOf(line)->gripsCount(), 6);
    EXPECT_EQ(segmentOf(line)->linePieces().size(), 4u);
    const RectF bounds = segmentOf(line)->ldata()->bbox();
    EXPECT_TRUE(bounds.contains(segmentOf(line)->middleTexts()[1].text->pos() + PointF(0.1, -0.1)));

    change([&]() { line->undoChangeProperty(Pid::HAIRPIN_TYPE, int(HairpinType::CRESC_HAIRPIN)); });
    EXPECT_TRUE(segmentOf(line)->middleTexts().empty());
    EXPECT_EQ(segmentOf(line)->gripsCount(), 4);
    undo();
    EXPECT_EQ(segmentOf(line)->middleTexts().size(), 3u);
}

//! "poco - - - a - - - poco" of the text palette: a line that is neither a tempo nor a dynamic, and looks as they do
TEST_F(Engraving_LineMiddleTextTests, plainTextLinesHaveThemToo)
{
    TextLine* line = Factory::createTextLine(m_score->dummy());
    line->setLineAtTextMiddle(true);
    for (const Pid pid : { Pid::BEGIN_TEXT_ALIGN, Pid::CONTINUE_TEXT_ALIGN, Pid::END_TEXT_ALIGN }) {
        line->setProperty(pid, Align(AlignH::LEFT, AlignV::BASELINE));
        line->setPropertyFlags(pid, PropertyFlags::UNSTYLED);
    }
    line->setProperty(Pid::LINE_STYLE, LineType::DASHED);
    line->setPropertyFlags(Pid::LINE_STYLE, PropertyFlags::UNSTYLED);
    add(line, 0, 12, { { u"poco", 4 }, { u"a", 8 } });

    const std::unique_ptr<MasterScore> reopened = saveAndReopen(m_score.get(), u"line-middle-texts-plain.mscz");
    ASSERT_TRUE(reopened);
    ASSERT_EQ(linesOf(reopened.get()).size(), 1u);
    for (const TextLineBase* each : { static_cast<const TextLineBase*>(line), static_cast<const TextLineBase*>(linesOf(reopened.get()).front()) }) {
        const TextLineBaseSegment* segment = segmentOf(each);
        ASSERT_EQ(segment->middleTexts().size(), 2u);
        const double baseline = segment->text()->pos().y();
        EXPECT_NEAR(segment->endText()->pos().y(), baseline, 0.001 * m_spatium);
        for (const TextLineBaseSegment::MiddleText& middle : segment->middleTexts()) {
            EXPECT_NEAR(middle.text->pos().y(), baseline, 0.001 * m_spatium); // whatever its letters
        }
        ASSERT_EQ(segment->linePieces().size(), 3u);
        for (const RectF& piece : pieceBoxes(segment)) {
            EXPECT_LT(piece.center().y(), segment->pagePos().y() + baseline);
            EXPECT_GT(piece.center().y(), textBoxes(segment).front().top());
        }
        EXPECT_EQ(each->getProperty(Pid::LINE_STYLE).value<LineType>(), LineType::DASHED);
    }
}

//---------------------------------------------------------
//   Editing
//---------------------------------------------------------

TEST_F(Engraving_LineMiddleTextTests, textsCanBeDragged)
{
    GradualTempoChange* line = addTempoLine(0, 12, { { u"molto", 4 }, { u"più", 8 } });
    MiddleTextMouse mouse;
    auto x = [&](size_t i) { return segmentOf(line)->middleTexts()[i].text->pagePos().x(); };
    const Grip grip = segmentOf(line)->gripOfMiddleText(0);
    const PointF handle = segmentOf(line)->gripsPositions()[int(grip)];
    EXPECT_NEAR(handle.x(), xOfBeat(4), 0.2 * m_spatium);

    // It stays under the mouse, wherever that is
    const double before = x(0);
    const double other = x(1);
    const double away = 0.5 * (xOfBeat(5) + xOfBeat(6)) - before;
    mouse.drag(segmentOf(line), grip, PointF(away, 0.0));
    EXPECT_NEAR(x(0), before + away, 0.05 * m_spatium);
    EXPECT_DOUBLE_EQ(x(1), other);
    undo();
    EXPECT_EQ(line->middleTexts()[0].position, Fraction(4, 4));
    EXPECT_NEAR(x(0), before, 1e-6);
    redo();
    EXPECT_NEAR(x(0), before + away, 0.05 * m_spatium);

    // Near to a beat it stands on it
    mouse.drag(segmentOf(line), grip, PointF(xOfBeat(6) - x(0) + 0.2 * m_spatium, 0.0));
    EXPECT_EQ(line->middleTexts()[0].position, Fraction(6, 4));
    // But a small movement is meant as it is
    const double onBeat = x(0);
    mouse.drag(segmentOf(line), grip, PointF(0.2 * m_spatium, 0.0));
    EXPECT_NEAR(x(0), onBeat + 0.2 * m_spatium, 0.05 * m_spatium);

    // Not past its neighbours, and not out of the line
    mouse.drag(segmentOf(line), grip, PointF(100.0 * m_spatium, 0.0));
    EXPECT_LE(*line->middleTexts()[0].position, *line->middleTexts()[1].position);
    mouse.drag(segmentOf(line), grip, PointF(-200.0 * m_spatium, 0.0));
    EXPECT_EQ(line->middleTexts()[0].position, Fraction(0, 1));
    const std::vector<RectF> boxes = textBoxes(segmentOf(line));
    EXPECT_GT(boxes[1].left(), boxes[0].right());
}

//! A text can be held anywhere
TEST_F(Engraving_LineMiddleTextTests, aTextIsFoundWhereItIs)
{
    const GradualTempoChange* line = addTempoLine(0, 12, { { u"molto", 4 }, { u"più", 8 } });
    const TextLineBaseSegment* segment = segmentOf(line);
    for (size_t i = 0; i < 2; ++i) {
        const Text* text = segment->middleTexts()[i].text;
        const PointF center = segment->canvasPos() + text->pos() + text->ldata()->bbox().center();
        EXPECT_EQ(segment->gripOfMiddleTextAt(center), segment->gripOfMiddleText(i));
        EXPECT_EQ(segment->gripOfMiddleTextAt(center + PointF(text->ldata()->bbox().width(), 0.0)), Grip::NO_GRIP);
    }
    const Text* begin = segment->text();
    EXPECT_EQ(segment->gripOfMiddleTextAt(segment->canvasPos() + begin->pos() + begin->ldata()->bbox().center()), Grip::NO_GRIP);
}

//! Also not those that were spread evenly until then
TEST_F(Engraving_LineMiddleTextTests, onlyTheOneThatIsMovedMoves)
{
    GradualTempoChange* line = addTempoLine(0, 12, { { u"a", -1 }, { u"b", -1 }, { u"c", -1 } });
    MiddleTextMouse mouse;
    const Grip grip = segmentOf(line)->gripOfMiddleText(1);
    mouse.drag(segmentOf(line), grip, PointF(xOfBeat(8) - xOfBeat(6), 0.0));
    EXPECT_EQ(beatsOf(line), (std::vector<int> { 3, 8, 9 }));
    undo();
    EXPECT_FALSE(line->middleTexts()[0].position);
    mouse.press(segmentOf(line), grip, Key_Left, ShiftModifier);
    EXPECT_EQ(beatsOf(line), (std::vector<int> { 3, 5, 9 }));
    undo();
    change([&]() { line->undoAddMiddleText(u"d", Fraction(4, 4)); });
    EXPECT_EQ(beatsOf(line), (std::vector<int> { 3, 4, 6, 9 }));
}

TEST_F(Engraving_LineMiddleTextTests, textsCanBeDraggedToAnotherSystem)
{
    GradualTempoChange* line = addTempoLine(8, 28, { { u"a", 12 }, { u"b", 20 } });
    MiddleTextMouse mouse;
    const PointF from = segmentOf(line, 0)->middleTexts()[0].text->canvasPos();
    const PointF to(segmentAt(18)->canvasPos().x(), segmentOf(line, 1)->canvasPos().y());
    mouse.drag(segmentOf(line, 0), Grip(3), to - from);
    EXPECT_EQ(beatsOf(line), (std::vector<int> { 18, 20 }));
    EXPECT_TRUE(segmentOf(line, 0)->middleTexts().empty());
    EXPECT_EQ(mouse.item(), segmentOf(line, 1));
    EXPECT_EQ(mouse.grip(), segmentOf(line, 1)->gripOfMiddleText(0));
    undo();
    EXPECT_EQ(beatsOf(line), (std::vector<int> { 12, 20 }));
    EXPECT_EQ(segmentOf(line, 0)->middleTexts().size(), 1u);
}

TEST_F(Engraving_LineMiddleTextTests, keysMoveThemFromBeatToBeat)
{
    GradualTempoChange* line = addTempoLine(8, 28, { { u"a", 14 }, { u"b", 17 } });
    MiddleTextMouse mouse;
    EXPECT_FALSE(mouse.press(segmentOf(line, 0), Grip(3), Key_Right, NoModifier)); // that is for small steps
    EXPECT_TRUE(mouse.press(segmentOf(line, 0), Grip(3), Key_Right, ShiftModifier));
    EXPECT_EQ(beatsOf(line), (std::vector<int> { 15, 17 }));
    EXPECT_TRUE(mouse.press(segmentOf(line, 0), Grip(3), Key_Right, ShiftModifier));
    EXPECT_EQ(beatsOf(line), (std::vector<int> { 16, 17 }));
    EXPECT_EQ(mouse.item(), segmentOf(line, 1)); // the next system begins there
    EXPECT_TRUE(mouse.press(mouse.item(), mouse.grip(), Key_Right, ShiftModifier));
    EXPECT_EQ(beatsOf(line), (std::vector<int> { 16, 17 })); // the other one is in the way
    EXPECT_TRUE(mouse.press(mouse.item(), mouse.grip(), Key_Left, ShiftModifier));
    EXPECT_EQ(beatsOf(line), (std::vector<int> { 15, 17 }));
}

TEST_F(Engraving_LineMiddleTextTests, textsStayWhenAnEndIsMoved)
{
    GradualTempoChange* line = addTempoLine(4, 12, { { u"molto", 8 } });
    MiddleTextMouse mouse;
    EXPECT_TRUE(mouse.press(segmentOf(line), Grip::START, Key_Left, ShiftModifier));
    EXPECT_LT(line->tick(), Fraction(4, 4));
    EXPECT_EQ(beatsOf(line), (std::vector<int> { 8 }));
    EXPECT_TRUE(mouse.press(segmentOf(line), Grip::END, Key_Right, ShiftModifier));
    EXPECT_GT(line->tick2(), Fraction(12, 4));
    EXPECT_EQ(beatsOf(line), (std::vector<int> { 8 }));
    undo();
    undo();
    EXPECT_EQ(beatsOf(line), (std::vector<int> { 8 }));

    // Past the text, and back
    while (line->tick() < Fraction(9, 4)) {
        ASSERT_TRUE(mouse.press(segmentOf(line), Grip::START, Key_Right, ShiftModifier));
    }
    while (line->tick() > Fraction(4, 4)) {
        ASSERT_TRUE(mouse.press(segmentOf(line), Grip::START, Key_Left, ShiftModifier));
    }
    EXPECT_EQ(line->tick(), Fraction(4, 4));
    EXPECT_EQ(beatsOf(line), (std::vector<int> { 8 }));
}

TEST_F(Engraving_LineMiddleTextTests, aClickTellsTheBeat)
{
    const GradualTempoChange* line = addTempoLine(4, 12, {});
    const TextLineBaseSegment* segment = segmentOf(line);
    auto beatAt = [&](double x) { return LineMiddleTextDrag::beatAt(segment, PointF(x, segment->canvasPos().y())); };
    EXPECT_EQ(beatAt(segmentAt(7)->canvasPos().x() + 0.8 * m_spatium), Fraction(7, 4));
    EXPECT_EQ(beatAt(segmentAt(4)->canvasPos().x()), Fraction(5, 4)); // the first text is there already
    EXPECT_EQ(beatAt(segmentAt(14)->canvasPos().x()), Fraction(11, 4));
}

//---------------------------------------------------------
//   The music around it
//---------------------------------------------------------

TEST_F(Engraving_LineMiddleTextTests, textsStayWithTheirMusic)
{
    GradualTempoChange* line = addTempoLine(4, 20, { { u"a", 6 }, { u"b", 13 } });
    auto measureAt = [&](int number) { return m_score->tick2measure(Fraction(number, 1)); };
    auto insertBefore = [&](int number) { static_cast<Score*>(m_score.get())->insertMeasure(ElementType::MEASURE, measureAt(number)); };
    struct Case {
        std::function<void()> edit;
        std::vector<int> beats;
    };
    const std::vector<Case> cases {
        { [&]() { insertBefore(0); }, { 10, 17 } },
        { [&]() { insertBefore(1); }, { 10, 17 } },
        { [&]() { insertBefore(2); }, { 6, 17 } },
        { [&]() { insertBefore(4); }, { 6, 13 } },
        { [&]() { m_score->deleteMeasures(measureAt(0), measureAt(0)); }, { 2, 9 } },
        { [&]() { m_score->deleteMeasures(measureAt(2), measureAt(2)); }, { 6, 9 } },
        { [&]() { m_score->cmdSplitMeasure(toChordRest(segmentAt(10)->element(0))); }, { 6, 13 } },
        { [&]() { m_score->cmdSplitMeasure(toChordRest(segmentAt(14)->element(0))); }, { 6, 13 } },
        { [&]() { m_score->cmdJoinMeasure(measureAt(2), measureAt(3)); }, { 6, 13 } },
        { [&]() { m_score->cmdJoinMeasure(measureAt(1), measureAt(2)); }, { 6, 13 } },
    };
    for (size_t i = 0; i < cases.size(); ++i) {
        change(cases[i].edit);
        ASSERT_EQ(linesOf(m_score.get()).size(), 1u) << i;
        EXPECT_EQ(beatsOf(linesOf(m_score.get()).front()), cases[i].beats) << i;
        undo();
        ASSERT_EQ(linesOf(m_score.get()).size(), 1u) << i;
        EXPECT_EQ(beatsOf(linesOf(m_score.get()).front()), (std::vector<int> { 6, 13 })) << i;
    }
    UNUSED(line);
}

TEST_F(Engraving_LineMiddleTextTests, partsAndCopiesHaveThem)
{
    GradualTempoChange* line = addTempoLine(0, 8, { { u"molto", 6 }, { u"assai", -1 } });
    Score* part = TestUtils::createPart(m_score.get());
    ASSERT_TRUE(part);
    part->doLayout();
    ASSERT_EQ(linesOf(part).size(), 1u);
    EXPECT_EQ(linesOf(part).front()->middleTexts(), line->middleTexts());
    change([&]() { line->undoRemoveMiddleText(1); });
    EXPECT_EQ(linesOf(part).front()->middleTexts().size(), 1u);
    undo();
    EXPECT_EQ(linesOf(part).front()->middleTexts().size(), 2u);

    // The music with a line of its own, also at half the speed. A tempo line belongs to the system, and is not copied with it
    Hairpin* cresc = Factory::createHairpin(m_score->dummy());
    cresc->setHairpinType(HairpinType::CRESC_LINE);
    add(cresc, 0, 8, { { u"molto", 6 }, { u"assai", -1 } }, String());
    m_score->select(m_score->tick2measure(Fraction(0, 1)), SelectType::SINGLE, 0);
    m_score->select(m_score->tick2measure(Fraction(1, 1)), SelectType::RANGE, 0);
    const ByteArray data = m_score->selection().mimeData();
    for (const Fraction& scale : { Fraction(1, 1), Fraction(2, 1) }) {
        const std::unique_ptr<MasterScore> other(ScoreRW::readScore(SCORE));
        XmlReader reader(data);
        other->startCmd(TranslatableString::untranslatable("Line middle text tests"));
        EXPECT_TRUE(rw::RWRegister::reader()->pasteStaff(reader, other->tick2segment(Fraction(2, 1), false, SegmentType::ChordRest), 0, scale));
        other->endCmd();
        ASSERT_EQ(linesOf(other.get()).size(), 1u);
        const TextLineBase* pasted = linesOf(other.get()).front();
        EXPECT_EQ(pasted->tick(), Fraction(2, 1));
        EXPECT_EQ(pasted->ticks(), Fraction(2, 1) * scale);
        ASSERT_EQ(pasted->middleTexts().size(), 2u);
        EXPECT_EQ(pasted->middleTexts()[0].position, Fraction(6, 4) * scale);
        EXPECT_FALSE(pasted->middleTexts()[1].position);
    }
}

TEST_F(Engraving_LineMiddleTextTests, textsSurviveSaving)
{
    const GradualTempoChange* line = addTempoLine(8, 28, { { u"<b>molto</b> & più", 12 }, { u"b", -1 }, { u"c", 8 } });
    const std::unique_ptr<MasterScore> reopened = saveAndReopen(m_score.get(), u"line-middle-texts.mscz");
    ASSERT_TRUE(reopened);
    ASSERT_EQ(linesOf(reopened.get()).size(), 1u);
    const TextLineBase* found = linesOf(reopened.get()).front();
    EXPECT_EQ(found->middleTexts(), line->middleTexts()); // a place at the very start is one too
    ASSERT_EQ(found->spannerSegments().size(), line->spannerSegments().size());
    for (size_t i = 0; i < line->spannerSegments().size(); ++i) {
        const std::vector<RectF> before = textBoxes(segmentOf(line, i));
        const std::vector<RectF> after = textBoxes(segmentOf(found, i));
        ASSERT_EQ(before.size(), after.size());
        for (size_t k = 0; k < before.size(); ++k) {
            EXPECT_NEAR(before[k].x(), after[k].x(), 0.01);
            EXPECT_NEAR(before[k].y(), after[k].y(), 0.01);
        }
    }
}

TEST_F(Engraving_LineMiddleTextTests, paletteShowsThem)
{
    using namespace mu::engraving::rendering::single;
    const std::unique_ptr<GradualTempoChange> line(addTempoLine(0, 12, { { u"molto", -1 } })->clone());
    line->eraseSpannerSegments();
    line->setLen(25.0 * m_spatium);
    segmentOf(line.get())->setParent(nullptr);
    SingleLayout::layoutItem(line.get()); // no music around it

    const TextLineBaseSegment* segment = segmentOf(line.get());
    const std::vector<RectF> boxes = textBoxes(segment);
    const std::vector<RectF> pieces = pieceBoxes(segment);
    ASSERT_EQ(boxes.size(), 3u);
    ASSERT_EQ(pieces.size(), 2u);
    EXPECT_NEAR(boxes[1].left() - boxes[0].right(), boxes[2].left() - boxes[1].right(), 0.6 * m_spatium);
    EXPECT_GT(PathRecorder::record([&](Painter* painter) { SingleDraw::drawItem(segment, painter); }, DPI).size(), 4u);
}

//---------------------------------------------------------
//   Export for official MuseScore Studio
//---------------------------------------------------------

TEST_F(Engraving_LineMiddleTextTests, officialGetsLinesInARow)
{
    const GradualTempoChange* line = addTempoLine(8, 28, { { u"molto", 12 }, { u"assai", 16 }, { u"più", 20 } });
    const double factor = line->tempoChangeFactor();
    std::vector<std::pair<std::string, double> > wanted;
    for (const SpannerSegment* spannerSegment : line->spannerSegments()) {
        for (const TextLineBaseSegment::MiddleText& middle : static_cast<const TextLineBaseSegment*>(spannerSegment)->middleTexts()) {
            wanted.emplace_back(middle.text->plainText().toStdString(), middle.text->pagePos().x());
        }
    }
    ASSERT_EQ(wanted.size(), 3u);

    const OfficialExportReport report = OfficialLayoutBaker::bake(m_score.get());
    EXPECT_EQ(report.unpinnedItems, 0);
    const std::unique_ptr<MasterScore> reopened = saveAndReopen(m_score.get(), u"line-middle-texts-official.mscz");
    ASSERT_TRUE(reopened);
    reopened->setOfficialCompat(true);
    reopened->setLayoutAll();
    reopened->doLayout();

    const std::vector<TextLineBase*> lines = linesOf(reopened.get());
    ASSERT_EQ(lines.size(), 4u);
    double product = 1.0;
    for (size_t i = 0; i < lines.size(); ++i) {
        EXPECT_TRUE(lines[i]->middleTexts().empty());
        EXPECT_EQ(lines[i]->endText(), i == 3 ? String(u"veloce") : String());
        product *= toGradualTempoChange(lines[i])->tempoChangeFactor();
        if (i > 0) {
            EXPECT_EQ(lines[i]->tick(), lines[i - 1]->tick2());
            EXPECT_EQ(segmentOf(lines[i])->text()->plainText().toStdString(), wanted[i - 1].first);
            EXPECT_NEAR(segmentOf(lines[i])->text()->pagePos().x(), wanted[i - 1].second, 0.05 * m_spatium);
        }
    }
    EXPECT_NEAR(product, factor, 1e-3); // as fast in the end
}

//---------------------------------------------------------
//   Letter spacing: lines have the one of the text style with their name
//---------------------------------------------------------

TEST_F(Engraving_LineMiddleTextTests, letterSpacingOfTheTextStyle)
{
    Hairpin* hairpin = Factory::createHairpin(m_score->dummy()->segment());
    hairpin->setHairpinType(HairpinType::CRESC_LINE);

    const std::vector<std::pair<SLine*, Sid> > lines {
        { addTempoLine(0, 8, { { u"molto", 4 } }), Sid::tempoChangeLetterSpacing },
        { add(hairpin, 0, 8, { { u"molto", 4 } }), Sid::hairpinLetterSpacing },
        { add(Factory::createTextLine(m_score->dummy()), 0, 8, { { u"molto", 4 } }), Sid::textLineLetterSpacing },
        { add(Factory::createOttava(m_score->dummy()), 0, 8, {}), Sid::ottavaLetterSpacing },
        { add(Factory::createPedal(m_score->dummy()), 0, 8, {}), Sid::pedalLetterSpacing },
        { add(Factory::createVolta(m_score->dummy()), 0, 8, {}), Sid::voltaLetterSpacing },
    };

    auto widthsOf = [](const SLine* line) {
        const TextLineBaseSegment* segment = segmentOf(line);
        std::vector<double> widths { segment->text()->width(), segment->endText()->width() };
        for (const TextLineBaseSegment::MiddleText& middle : segment->middleTexts()) {
            widths.push_back(middle.text->width());
        }
        return widths;
    };

    for (const auto& [line, sid] : lines) {
        SCOPED_TRACE(line->typeName());
        // Ottavas and pedals start as a single symbol, with no letters to space
        change([&, line = line]() {
            line->undoChangeProperty(Pid::BEGIN_TEXT, String(u"accel."), PropertyFlags::UNSTYLED);
            line->undoChangeProperty(Pid::END_TEXT, String(u"veloce"), PropertyFlags::UNSTYLED);
        });
        const std::vector<double> before = widthsOf(line);
        change([&, sid = sid]() { m_score->undoChangeStyleVal(sid, 50.0); });
        const std::vector<double> after = widthsOf(line);

        ASSERT_EQ(after.size(), before.size());
        for (size_t i = 0; i < after.size(); ++i) {
            SCOPED_TRACE(i);
            ASSERT_GT(before[i], 0.0);
            EXPECT_GT(after[i], before[i] * 1.2);
        }

        undo();
        EXPECT_EQ(widthsOf(line), before);
    }
}
