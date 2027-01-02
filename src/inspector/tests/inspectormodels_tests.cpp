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
#include <gmock/gmock.h>

#include <memory>

#include "modularity/ioc.h"

#include "engraving/dom/chord.h"
#include "engraving/dom/factory.h"
#include "engraving/dom/gradualtempochange.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/measure.h"
#include "engraving/dom/musicshape.h"
#include "engraving/dom/mscore.h"
#include "engraving/dom/note.h"
#include "engraving/dom/ottava.h"
#include "engraving/dom/parenthesis.h"
#include "engraving/dom/pedal.h"
#include "engraving/dom/segment.h"
#include "engraving/dom/slur.h"
#include "engraving/dom/symbol.h"
#include "engraving/dom/textline.h"
#include "engraving/dom/undo.h"
#include "engraving/symbols/symbolinsertion.h"
#include "engraving/symbols/symbollibrary.h"

#include "notation/internal/notation.h"
#include "notation/view/engravingoptions/engravingpreviewrenderer.h"

#include "internal/services/elementrepositoryservice.h"
#include "models/inspectormodelcreator.h"
#include "models/notation/lines/gradualtempochangesettingsmodel.h"
#include "models/notation/lines/ottavasettingsmodel.h"
#include "models/notation/lines/pedalsettingsmodel.h"
#include "models/notation/lines/slurandtiesettingsmodel.h"
#include "models/notation/parentheses/parenthesissettingsmodel.h"
#include "models/notation/symbols/usersymbolsettingsmodel.h"

#include "mocks/globalcontextmock.h"
#include "mocks/interactivemock.h"
#include "mocks/notationconfigurationmock.h"

using namespace mu;
using namespace mu::context;
using namespace mu::engraving;
using namespace mu::inspector;
using namespace mu::notation;
using namespace muse;

using ::testing::_;
using ::testing::NiceMock;
using ::testing::Return;

class Inspector_ModelsTests : public ::testing::Test
{
protected:
    void SetUp() override
    {
        m_useRead302 = MScore::useRead302InTestMode;
        MScore::useRead302InTestMode = false;

        m_config = std::make_shared<NiceMock<NotationConfigurationMock> >();
        ON_CALL(*m_config, canvasOrientation()).WillByDefault(Return(ValCh<muse::Orientation>()));
        modularity::globalIoc()->registerExport<INotationConfiguration>("utests", m_config);

        m_globalContext = std::make_shared<NiceMock<GlobalContextMock> >();
        modularity::globalIoc()->registerExport<IGlobalContext>("utests", m_globalContext);

        m_interactive = std::make_shared<NiceMock<InteractiveMock> >();
        ON_CALL(*m_interactive, buttonData(_)).WillByDefault([](IInteractive::Button b) {
            return IInteractive::ButtonData(b, "");
        });
    }

    void TearDown() override
    {
        modularity::globalIoc()->unregister<IGlobalContext>("utests");
        modularity::globalIoc()->unregister<INotationConfiguration>("utests");
        MScore::useRead302InTestMode = m_useRead302;
    }

    std::shared_ptr<Notation> bindScore(MasterScore* score)
    {
        auto notation = std::make_shared<Notation>(nullptr, score);
        ON_CALL(*m_globalContext, currentNotation()).WillByDefault(Return(notation));
        return notation;
    }

    bool m_useRead302 = true;
    std::shared_ptr<NiceMock<NotationConfigurationMock> > m_config;
    std::shared_ptr<NiceMock<GlobalContextMock> > m_globalContext;
    std::shared_ptr<NiceMock<InteractiveMock> > m_interactive;
};

TEST_F(Inspector_ModelsTests, ParenthesisSettingsModelLoadsEditsAndResets)
{
    EngravingPreviewRenderer renderer(nullptr);
    ASSERT_TRUE(renderer.setMusic(QStringLiteral("c''4 d''4 e''4 f''4")));

    MasterScore* score = const_cast<MasterScore*>(renderer.score());
    ASSERT_TRUE(score);
    score->doLayout();

    Measure* m = score->firstMeasure();
    ASSERT_TRUE(m);
    Segment* seg = m->first(SegmentType::ChordRest);
    ASSERT_TRUE(seg);
    Chord* chord = toChord(seg->element(0));
    ASSERT_TRUE(chord && !chord->notes().empty());
    Note* note = chord->notes().front();

    Parenthesis* paren = Factory::createParenthesis(note);
    paren->setDirection(DirectionH::LEFT);
    note->add(paren);
    score->doLayout();

    // Verify model-type discovery and InspectorModelCreator wire PARENTHESIS -> ParenthesisSettingsModel
    const ElementKey key = AbstractInspectorModel::makeKey(paren);
    EXPECT_EQ(AbstractInspectorModel::modelTypeByElementKey(key), InspectorModelType::TYPE_PARENTHESIS);

    auto notation = bindScore(score);
    ElementRepositoryService repo(nullptr);
    InspectorModelCreator creator;
    std::unique_ptr<AbstractInspectorModel> created(
        creator.newInspectorModel(InspectorModelType::TYPE_PARENTHESIS, nullptr, &repo));
    ASSERT_TRUE(created);
    auto* modelPtr = qobject_cast<ParenthesisSettingsModel*>(created.get());
    ASSERT_TRUE(modelPtr);
    ParenthesisSettingsModel& model = *modelPtr;
    model.init();

    repo.updateElementList({ paren }, SelState::LIST);

    ASSERT_FALSE(model.isEmpty());
    ASSERT_TRUE(model.startYOffset());
    ASSERT_TRUE(model.endYOffset());
    EXPECT_DOUBLE_EQ(model.startYOffset()->value().toDouble(), 0.0);
    EXPECT_DOUBLE_EQ(model.endYOffset()->value().toDouble(), 0.0);
    EXPECT_FALSE(model.startYOffset()->isModified());
    EXPECT_FALSE(model.endYOffset()->isModified());

    // Edit through the inspector property items
    model.startYOffset()->setValue(-0.35);
    model.endYOffset()->setValue(0.45);
    EXPECT_NEAR(paren->userStartYOffset(), -0.35, 1e-6);
    EXPECT_NEAR(paren->userEndYOffset(), 0.45, 1e-6);
    EXPECT_TRUE(model.startYOffset()->isModified());
    EXPECT_TRUE(model.endYOffset()->isModified());

    // External drag updates the property; onNotationChanged reloads it
    paren->setProperty(Pid::PAREN_START_Y_OFFSET, Spatium(-0.8));
    model.onNotationChanged(PropertyIdSet { Pid::PAREN_START_Y_OFFSET }, StyleIdSet {});
    EXPECT_NEAR(model.startYOffset()->value().toDouble(), -0.8, 1e-6);

    // Reset through the inspector
    model.startYOffset()->resetToDefault();
    model.endYOffset()->resetToDefault();
    EXPECT_NEAR(paren->userStartYOffset(), 0.0, 1e-6);
    EXPECT_NEAR(paren->userEndYOffset(), 0.0, 1e-6);
    EXPECT_FALSE(model.startYOffset()->isModified());
    EXPECT_FALSE(model.endYOffset()->isModified());
}

TEST_F(Inspector_ModelsTests, OttavaSettingsModelLoadsEditsAndResetsTurningPoints)
{
    EngravingPreviewRenderer renderer(nullptr);
    ASSERT_TRUE(renderer.setMusic(QStringLiteral("c''4 d''4 e''4 f''4")));

    MasterScore* score = const_cast<MasterScore*>(renderer.score());
    ASSERT_TRUE(score);
    score->doLayout();

    Measure* m = score->firstMeasure();
    ASSERT_TRUE(m);

    Ottava* ottava = Factory::createOttava(score->dummy());
    ottava->setTrack(0);
    ottava->setTrack2(0);
    ottava->setTick(m->tick());
    ottava->setTick2(m->endTick());
    ottava->setAllowBrokenLine(true);
    ottava->setBreakPointsCount(2);
    score->addSpanner(ottava);
    score->doLayout();

    ASSERT_FALSE(ottava->spannerSegments().empty());
    OttavaSegment* seg = toOttavaSegment(ottava->spannerSegments().front());
    ASSERT_TRUE(seg);

    auto notation = bindScore(score);
    ElementRepositoryService repo(nullptr);
    OttavaSettingsModel model(nullptr, &repo);
    model.init();

    repo.updateElementList({ seg }, SelState::LIST);

    ASSERT_FALSE(model.isEmpty());
    EXPECT_TRUE(model.allowBrokenLine()->value().toBool());
    EXPECT_EQ(model.turningPointsCount()->value().toInt(), 2);

    PointFPropertyItem* tp1 = model.turningPointOffset(0);
    PointFPropertyItem* tp2 = model.turningPointOffset(1);
    ASSERT_TRUE(tp1 && tp2);
    EXPECT_EQ(model.turningPointOffset(-1), nullptr);
    EXPECT_EQ(model.turningPointOffset(model.maxTurningPointsCount()), nullptr);

    EXPECT_DOUBLE_EQ(tp1->x(), 0.0);
    EXPECT_DOUBLE_EQ(tp1->y(), 0.0);
    EXPECT_FALSE(tp1->isModified());

    const double sp = seg->spatium();
    tp1->setX(1.25);
    tp1->setY(-0.5);
    tp2->setX(-0.75);
    tp2->setY(0.25);

    EXPECT_NEAR(seg->turningPointOffset(0).x(), 1.25 * sp, 1e-6);
    EXPECT_NEAR(seg->turningPointOffset(0).y(), -0.5 * sp, 1e-6);
    EXPECT_NEAR(seg->turningPointOffset(1).x(), -0.75 * sp, 1e-6);
    EXPECT_NEAR(seg->turningPointOffset(1).y(), 0.25 * sp, 1e-6);
    EXPECT_TRUE(tp1->isModified());
    EXPECT_TRUE(tp2->isModified());

    // Canvas drag updates OttavaSegment directly; onNotationChanged syncs the inspector fields
    seg->setProperty(Pid::OTTAVA_BREAK_POINT_1_OFFSET, PointF(0.5 * sp, 1.5 * sp));
    model.onNotationChanged(PropertyIdSet { Pid::OTTAVA_BREAK_POINT_1_OFFSET }, StyleIdSet {});
    EXPECT_NEAR(tp1->x(), 0.5, 1e-6);
    EXPECT_NEAR(tp1->y(), 1.5, 1e-6);

    // Individual reset only resets turning point 1
    tp1->resetToDefault();
    EXPECT_NEAR(seg->turningPointOffset(0).x(), 0.0, 1e-6);
    EXPECT_NEAR(seg->turningPointOffset(0).y(), 0.0, 1e-6);
    EXPECT_FALSE(tp1->isModified());
    EXPECT_NEAR(seg->turningPointOffset(1).x(), -0.75 * sp, 1e-6);
    EXPECT_NEAR(seg->turningPointOffset(1).y(), 0.25 * sp, 1e-6);

    // Full reset clears turning point 2 as well
    model.requestResetToDefaults();
    EXPECT_NEAR(seg->turningPointOffset(1).x(), 0.0, 1e-6);
    EXPECT_NEAR(seg->turningPointOffset(1).y(), 0.0, 1e-6);
    EXPECT_FALSE(tp2->isModified());
}

TEST_F(Inspector_ModelsTests, SlurSettingsModelShowsEditedShapeAndResetsInOneUndoStep)
{
    EngravingPreviewRenderer renderer(nullptr);
    ASSERT_TRUE(renderer.setMusic(QStringLiteral("c''4 d''4 e''4 f''4")));

    MasterScore* score = const_cast<MasterScore*>(renderer.score());
    ASSERT_TRUE(score);
    score->doLayout();

    Measure* m = score->firstMeasure();
    ASSERT_TRUE(m);
    Segment* firstSeg = m->first(SegmentType::ChordRest);
    Segment* lastSeg = m->last(SegmentType::ChordRest);
    ASSERT_TRUE(firstSeg && lastSeg && firstSeg != lastSeg);

    Slur* slur = Factory::createSlur(score->dummy());
    slur->setTrack(0);
    slur->setTrack2(0);
    slur->setTick(firstSeg->tick());
    slur->setTick2(lastSeg->tick());
    score->addSpanner(slur);
    score->doLayout();

    ASSERT_FALSE(slur->spannerSegments().empty());
    SlurSegment* seg = toSlurSegment(slur->spannerSegments().front());
    ASSERT_TRUE(seg);

    auto notation = bindScore(score);
    ElementRepositoryService repo(nullptr);
    SlurAndTieSettingsModel model(nullptr, &repo, SlurAndTieSettingsModel::ElementType::Slur);
    model.init();

    repo.updateElementList({ seg }, SelState::LIST);
    EXPECT_FALSE(model.hasEditedShape());

    // Frozen shape makes hasEditedShape true
    const muse::String frozenVal(u"0.1,0.2;0.3,0.4;0.5,0.6;0.7,0.8;0.05");
    seg->setProperty(Pid::SLUR_FROZEN_SHAPE, frozenVal);
    model.onNotationChanged(PropertyIdSet { Pid::SLUR_FROZEN_SHAPE }, StyleIdSet {});
    EXPECT_TRUE(seg->hasFrozenShape());
    EXPECT_TRUE(model.hasEditedShape());

    // Multi-bezier knot data also makes hasEditedShape true; resetShape clears both in one undo step
    const muse::String knotVal(u"0.1,0.0,0.0,-0.5,0.1,0.0;0.1,0.0,0.0,-0.5,0.1,0.0");
    seg->setProperty(Pid::SLUR_MULTI_BEZIER_DATA, knotVal);
    model.onNotationChanged(PropertyIdSet { Pid::SLUR_MULTI_BEZIER_DATA }, StyleIdSet {});
    ASSERT_FALSE(score->undoStack()->canUndo());

    model.resetShape();
    EXPECT_FALSE(seg->hasFrozenShape());
    EXPECT_TRUE(seg->getProperty(Pid::SLUR_MULTI_BEZIER_DATA).value<muse::String>().empty());
    EXPECT_FALSE(model.hasEditedShape());
    EXPECT_TRUE(score->undoStack()->canUndo());

    // A single undo restores both the frozen shape and the multi-bezier data
    score->undoRedo(true, nullptr);
    model.onNotationChanged(PropertyIdSet { Pid::SLUR_FROZEN_SHAPE, Pid::SLUR_MULTI_BEZIER_DATA }, StyleIdSet {});
    EXPECT_TRUE(seg->hasFrozenShape());
    EXPECT_FALSE(seg->getProperty(Pid::SLUR_MULTI_BEZIER_DATA).value<muse::String>().empty());
    EXPECT_TRUE(model.hasEditedShape());
    EXPECT_FALSE(score->undoStack()->canUndo());

    // Manual grip offset (e.g. with autoplace off and no frozen shape) also triggers hasEditedShape and resets cleanly
    seg->setProperty(Pid::SLUR_FROZEN_SHAPE, muse::String());
    seg->setProperty(Pid::SLUR_MULTI_BEZIER_DATA, muse::String());
    seg->setAutoplace(false);
    seg->setProperty(Pid::SLUR_UOFF2, PointF(0.25 * seg->spatium(), -0.5 * seg->spatium()));
    model.onNotationChanged(PropertyIdSet { Pid::SLUR_UOFF2 }, StyleIdSet {});
    EXPECT_FALSE(seg->hasFrozenShape());
    EXPECT_TRUE(model.hasEditedShape());

    model.resetShape();
    EXPECT_TRUE(seg->ups(Grip::BEZIER1).off.isNull());
    EXPECT_FALSE(model.hasEditedShape());
}

TEST_F(Inspector_ModelsTests, SlurSettingsModelAsksBeforeSwitchingToFlatMiddleWithKnots)
{
    EngravingPreviewRenderer renderer(nullptr);
    ASSERT_TRUE(renderer.setMusic(QStringLiteral("c''4 d''4 e''4 f''4")));

    MasterScore* score = const_cast<MasterScore*>(renderer.score());
    ASSERT_TRUE(score);
    score->doLayout();

    Measure* m = score->firstMeasure();
    ASSERT_TRUE(m);
    Segment* firstSeg = m->first(SegmentType::ChordRest);
    Segment* lastSeg = m->last(SegmentType::ChordRest);
    ASSERT_TRUE(firstSeg && lastSeg && firstSeg != lastSeg);

    Slur* slur = Factory::createSlur(score->dummy());
    slur->setTrack(0);
    slur->setTrack2(0);
    slur->setTick(firstSeg->tick());
    slur->setTick2(lastSeg->tick());
    slur->setMultiBezierEnabled(true);
    slur->setMultiBezierKnotCount(3);
    score->addSpanner(slur);
    score->doLayout();

    ASSERT_FALSE(slur->spannerSegments().empty());
    SlurSegment* seg = toSlurSegment(slur->spannerSegments().front());
    ASSERT_TRUE(seg);

    const muse::String knotVal(u"0.1,0.0,0.0,-0.5,0.1,0.0;0.1,0.0,0.0,-0.4,0.1,0.0;0.1,0.0,0.0,-0.3,0.1,0.0");
    seg->setProperty(Pid::SLUR_MULTI_BEZIER_DATA, knotVal);

    auto notation = bindScore(score);
    ElementRepositoryService repo(nullptr);
    SlurAndTieSettingsModel model(nullptr, &repo, SlurAndTieSettingsModel::ElementType::Slur);
    model.interactive.set(m_interactive);
    model.init();

    repo.updateElementList({ seg }, SelState::LIST);
    ASSERT_EQ(model.slurCurveMode()->value().toInt(), int(Slur::CurveMode::Normal));
    ASSERT_TRUE(model.multiBezierEnabled()->value().toBool());
    ASSERT_TRUE(model.hasEditedShape());

    // 1) Cancel preserves mode, multi-bezier flag, and knot data
    std::function<void(IInteractive::Result)> resolveQuestion;
    EXPECT_CALL(*m_interactive, question(_, _, _, _, _, _))
    .WillOnce([&resolveQuestion](auto, auto, auto, auto, auto, auto) {
        return muse::async::make_promise<IInteractive::Result>([&resolveQuestion](auto resolve, auto) {
            resolveQuestion = [resolve](const IInteractive::Result& r) { (void)resolve(r); };
            return muse::async::Promise<IInteractive::Result>::Result::unchecked();
        }, muse::async::PromiseType::AsyncByBody);
    });

    model.slurCurveMode()->setValue(int(Slur::CurveMode::FlatMiddle));
    ASSERT_TRUE(resolveQuestion);
    // While the confirmation dialog is open, nothing has been mutated yet
    EXPECT_EQ(slur->curveMode(), Slur::CurveMode::Normal);
    EXPECT_EQ(model.slurCurveMode()->value().toInt(), int(Slur::CurveMode::Normal));

    resolveQuestion(IInteractive::Result(int(IInteractive::Button::Cancel)));
    EXPECT_EQ(slur->curveMode(), Slur::CurveMode::Normal);
    EXPECT_TRUE(slur->multiBezierEnabled());
    EXPECT_FALSE(seg->getProperty(Pid::SLUR_MULTI_BEZIER_DATA).value<muse::String>().empty());
    EXPECT_EQ(model.slurCurveMode()->value().toInt(), int(Slur::CurveMode::Normal));
    EXPECT_FALSE(score->undoStack()->canUndo());

    // 2) Continue switches to FlatMiddle, disables multi-bezier, and clears knots in ONE undo step
    resolveQuestion = nullptr;
    EXPECT_CALL(*m_interactive, question(_, _, _, _, _, _))
    .WillOnce([&resolveQuestion](auto, auto, auto, auto, auto, auto) {
        return muse::async::make_promise<IInteractive::Result>([&resolveQuestion](auto resolve, auto) {
            resolveQuestion = [resolve](const IInteractive::Result& r) { (void)resolve(r); };
            return muse::async::Promise<IInteractive::Result>::Result::unchecked();
        }, muse::async::PromiseType::AsyncByBody);
    });

    model.slurCurveMode()->setValue(int(Slur::CurveMode::FlatMiddle));
    ASSERT_TRUE(resolveQuestion);
    resolveQuestion(IInteractive::Result(int(IInteractive::Button::Continue)));
    EXPECT_EQ(slur->curveMode(), Slur::CurveMode::FlatMiddle);
    EXPECT_FALSE(slur->multiBezierEnabled());
    EXPECT_TRUE(seg->getProperty(Pid::SLUR_MULTI_BEZIER_DATA).value<muse::String>().empty());
    EXPECT_EQ(model.slurCurveMode()->value().toInt(), int(Slur::CurveMode::FlatMiddle));
    EXPECT_TRUE(score->undoStack()->canUndo());

    // Single undo restores Normal + multi-bezier enabled + original knot data
    score->undoRedo(true, nullptr);
    model.onNotationChanged(PropertyIdSet {
        Pid::SLUR_CURVE_MODE,
        Pid::SLUR_MULTI_BEZIER_ENABLED,
        Pid::SLUR_MULTI_BEZIER_DATA
    }, StyleIdSet {});
    EXPECT_EQ(slur->curveMode(), Slur::CurveMode::Normal);
    EXPECT_TRUE(slur->multiBezierEnabled());
    EXPECT_FALSE(seg->getProperty(Pid::SLUR_MULTI_BEZIER_DATA).value<muse::String>().empty());
    EXPECT_EQ(model.slurCurveMode()->value().toInt(), int(Slur::CurveMode::Normal));
    EXPECT_FALSE(score->undoStack()->canUndo());

    // 3) Without knot data, switching to FlatMiddle does not prompt
    seg->setProperty(Pid::SLUR_MULTI_BEZIER_DATA, muse::String());
    EXPECT_CALL(*m_interactive, question(_, _, _, _, _, _)).Times(0);

    model.slurCurveMode()->setValue(int(Slur::CurveMode::FlatMiddle));
    EXPECT_EQ(slur->curveMode(), Slur::CurveMode::FlatMiddle);
    EXPECT_FALSE(slur->multiBezierEnabled());
    EXPECT_TRUE(score->undoStack()->canUndo());
}

TEST_F(Inspector_ModelsTests, MiddleTextsOfLines)
{
    EngravingPreviewRenderer renderer(nullptr);
    ASSERT_TRUE(renderer.setMusic(QStringLiteral("c''4 d''4 e''4 f''4 | c''4 d''4 e''4 f''4 | c''4 d''4 e''4 f''4")));
    MasterScore* score = const_cast<MasterScore*>(renderer.score());
    score->doLayout();
    std::shared_ptr<Notation> notation = bindScore(score);
    auto addLine = [score](TextLineBase* line, const String& beginText) {
        line->setTrack(0);
        line->setTrack2(0);
        line->setTick(Fraction(0, 1));
        line->setTick2(Fraction(2, 1));
        line->setBeginText(beginText);
        score->startCmd(TranslatableString::untranslatable("Middle text tests"));
        score->undoAddElement(line);
        score->endCmd();
        return line;
    };
    TextLineBase* accel = addLine(Factory::createGradualTempoChange(score->dummy()), u"accel.");
    TextLineBase* rit = addLine(Factory::createGradualTempoChange(score->dummy()), u"rit.");
    TextLineBase* pedal = addLine(Factory::createPedal(score->dummy()), u"Ped.");

    ElementRepositoryService repository(nullptr);
    GradualTempoChangeSettingsModel model(nullptr, &repository);
    model.init();
    auto select = [&](const QList<EngravingItem*>& items) { repository.updateElementList(items, SelState::LIST); };
    auto textsInPanel = [&]() {
        QStringList texts;
        for (const QVariant& text : model.middleTexts()->value().toList()) {
            texts << text.toMap()["text"].toString();
        }
        return texts;
    };

    select({ accel->frontSegment() });
    ASSERT_TRUE(model.middleTexts()->isVisible());
    EXPECT_TRUE(model.lineAtTextMiddle()->isVisible());
    EXPECT_TRUE(textsInPanel().isEmpty());
    model.addMiddleText();
    model.addMiddleText();
    EXPECT_EQ(textsInPanel(), QStringList({ "molto", "molto" }));
    model.setMiddleText(1, "assai");
    model.setMiddleText(7, "nowhere");
    EXPECT_EQ(textsInPanel(), QStringList({ "molto", "assai" }));
    EXPECT_EQ(accel->middleTexts().back().text, String(u"assai"));

    // Where it stands is only told if the user put it there
    EXPECT_TRUE(model.middleTexts()->value().toList().front().toMap()["position"].toString().isEmpty());
    score->startCmd(TranslatableString::untranslatable("Middle text tests"));
    LineMiddleTexts placed = accel->middleTexts();
    placed.front().position = Fraction(1, 4);
    accel->undoChangeProperty(Pid::MIDDLE_TEXTS, placed, PropertyFlags::NOSTYLE);
    score->endCmd();
    select({});
    select({ accel->frontSegment() });
    EXPECT_FALSE(model.middleTexts()->value().toList().front().toMap()["position"].toString().isEmpty());
    model.resetMiddleTextPosition(0);
    EXPECT_FALSE(accel->middleTexts().front().position);

    // Several lines at once: each keeps what it has
    select({ accel->frontSegment(), rit->frontSegment() });
    EXPECT_TRUE(model.middleTexts()->isUndefined());
    model.addMiddleText();
    EXPECT_EQ(accel->middleTexts().size(), 3u);
    EXPECT_EQ(rit->middleTexts().size(), 1u);

    // Without a text, there is none
    select({ rit->frontSegment() });
    model.setMiddleText(0, " ");
    EXPECT_TRUE(rit->middleTexts().empty());
    score->undoRedo(true, nullptr);
    EXPECT_EQ(rit->middleTexts().size(), 1u);
    model.removeMiddleText(0);
    EXPECT_TRUE(rit->middleTexts().empty());

    PedalSettingsModel pedalModel(nullptr, &repository);
    pedalModel.init();
    select({ pedal->frontSegment() });
    EXPECT_FALSE(pedalModel.middleTexts()->isVisible());
    EXPECT_FALSE(pedalModel.lineAtTextMiddle()->isVisible());
}

class Inspector_UserSymbolTests : public Inspector_ModelsTests
{
protected:
    void SetUp() override
    {
        Inspector_ModelsTests::SetUp();
        ASSERT_TRUE(m_renderer.setMusic(QStringLiteral("c''4 d''4 e''4 f''4 | c''4 d''4 e''4 f''4 | c''4 d''4 e''4 f''4")));
        m_score = const_cast<MasterScore*>(m_renderer.score());
        m_score->doLayout();
        m_notation = bindScore(m_score);
        m_place.beats = { Fraction(0, 4), Fraction(3, 4) };
        m_place.end = Fraction(4, 4);
        m_model = std::make_unique<UserSymbolSettingsModel>(nullptr, &m_repository);
        m_model->init();
    }

    SymbolDefinitionPtr define(const String& id, SymbolKind kind)
    {
        SymbolDefinition definition;
        definition.id = id;
        definition.name = id;
        definition.kind = kind;
        SymbolLayer layer;
        layer.glyph = u"stringsDownBow";
        definition.layers = { layer };
        m_score->symbolLibrary()->setDefinition(std::make_shared<const SymbolDefinition>(definition));
        return m_score->symbolLibrary()->definition(id);
    }

    template<typename Func>
    auto change(Func func)
    {
        m_score->startCmd(TranslatableString::untranslatable("User symbol tests"));
        auto result = func();
        m_score->endCmd();
        return result;
    }

    void select(const QList<EngravingItem*>& items) { m_repository.updateElementList(items, SelState::LIST); }

    static InspectorModelType modelTypeOf(const EngravingItem* item)
    {
        return AbstractInspectorModel::modelTypeByElementKey(AbstractInspectorModel::makeKey(item));
    }

    EngravingPreviewRenderer m_renderer { nullptr };
    MasterScore* m_score = nullptr;
    std::shared_ptr<Notation> m_notation;
    ElementRepositoryService m_repository { nullptr };
    SymbolInsertion::Place m_place;
    std::unique_ptr<UserSymbolSettingsModel> m_model;
};

TEST_F(Inspector_UserSymbolTests, SettingsOfASymbol)
{
    const SymbolDefinitionPtr bow = define(u"bow", SymbolKind::Symbol);
    EngravingItem* symbol = change([&]() { return SymbolInsertion::addSymbols(m_score, m_place, { bow }).front(); });
    Symbol* ordinary = Factory::createSymbol(symbol->parentItem());
    EXPECT_EQ(modelTypeOf(symbol), InspectorModelType::TYPE_USER_SYMBOL);
    EXPECT_EQ(modelTypeOf(ordinary), InspectorModelType::TYPE_SYMBOL);
    delete ordinary;

    select({ symbol });
    EXPECT_TRUE(m_model->canEditSymbol());
    EXPECT_TRUE(m_model->placement()->isVisible());
    EXPECT_FALSE(m_model->placement()->isModified());
    EXPECT_FALSE(m_model->lineAnchor()->isVisible());
    EXPECT_FALSE(m_model->continuation()->isVisible());

    m_model->placement()->setValue(int(PlacementV::BELOW));
    EXPECT_TRUE(symbol->placeBelow());
    EXPECT_TRUE(m_model->placement()->isModified());
    m_model->placement()->resetToDefault();
    EXPECT_TRUE(symbol->placeAbove()); // where the definition says
    EXPECT_FALSE(m_model->placement()->isModified());

    m_model->size()->setValue(150);
    EXPECT_DOUBLE_EQ(toSymbol(symbol)->symbolsSize(), 1.5);

    EXPECT_CALL(*m_interactive, open(_)).WillOnce([](const UriQuery& uri) {
        EXPECT_EQ(uri.param("symbolId").toString(), "bow");
        return async::make_promise<Val>([](auto resolve, auto) { return resolve(Val()); });
    });
    m_model->interactive.set(m_interactive);
    m_model->editSymbol(false);
}

TEST_F(Inspector_UserSymbolTests, SettingsOfALine)
{
    const SymbolDefinitionPtr definition = define(u"line", SymbolKind::Line);
    EngravingItem* line = change([&]() { return SymbolInsertion::addLine(m_score, m_place, definition); });
    EngravingItem* segment = toTextLine(line)->frontSegment();
    EXPECT_EQ(modelTypeOf(segment), InspectorModelType::TYPE_USER_SYMBOL);

    select({ segment });
    ASSERT_FALSE(m_model->isEmpty());
    EXPECT_TRUE(m_model->lineAnchor()->isVisible());
    EXPECT_FALSE(m_model->size()->isVisible());
    EXPECT_FALSE(m_model->hasOwnForm());

    change([&]() { return line->undoChangeProperty(Pid::LINE_PROFILE, String(u"0,0 1,1")), 0; });
    m_model->onNotationChanged({ Pid::LINE_PROFILE }, {});
    EXPECT_TRUE(m_model->hasOwnForm());
    m_model->resetForm();
    EXPECT_FALSE(m_model->hasOwnForm());

    m_model->lineAnchor()->setValue(int(Spanner::Anchor::NOTE));
    EXPECT_TRUE(m_score->spanner().empty());
    EngravingItem* selected = m_score->selection().element();
    ASSERT_TRUE(selected && selected->isNoteLineSegment()); // the new one is selected in place of the old one
    EXPECT_EQ(modelTypeOf(selected), InspectorModelType::TYPE_USER_SYMBOL);

    select({ selected });
    EXPECT_FALSE(m_model->placement()->isVisible()); // it goes from note to note
    m_model->lineAnchor()->setValue(int(Spanner::Anchor::SEGMENT));
    EXPECT_EQ(m_score->spanner().size(), 1u);
}

TEST_F(Inspector_UserSymbolTests, TextOfALine)
{
    SymbolDefinition definition = *define(u"bracket", SymbolKind::Line);
    SymbolLayer layer;
    layer.type = SymbolLayer::Type::Text;
    layer.text = u"2\u2033";
    definition.body.middle = { layer };
    m_score->symbolLibrary()->setDefinition(std::make_shared<const SymbolDefinition>(definition));
    const SymbolDefinitionPtr bracket = m_score->symbolLibrary()->definition(u"bracket");
    TextLine* first = toTextLine(change([&]() { return SymbolInsertion::addLine(m_score, m_place, bracket); }));
    TextLine* second = toTextLine(change([&]() { return SymbolInsertion::addLine(m_score, m_place, bracket); }));

    select({ first->frontSegment() });
    ASSERT_TRUE(m_model->lineText()->isVisible());
    EXPECT_EQ(m_model->lineText()->value().toString(), QString::fromUtf8("2″"));
    EXPECT_FALSE(m_model->lineText()->isModified());
    m_model->lineText()->setValue("5''");
    EXPECT_EQ(first->middleText(), String(u"5\u2033"));
    EXPECT_EQ(m_model->lineText()->value().toString(), QString::fromUtf8("5″"));
    EXPECT_TRUE(m_model->lineText()->isModified());

    select({ first->frontSegment(), second->frontSegment() });
    EXPECT_TRUE(m_model->lineText()->isUndefined()); // not the same
    m_model->lineText()->setValue("free");
    EXPECT_EQ(second->middleText(), String(u"free"));
    m_model->lineText()->resetToDefault();
    EXPECT_EQ(first->middleText(), String(u"2\u2033"));
    EXPECT_TRUE(second->beginText().empty());

    select({ change([&]() { return SymbolInsertion::addSymbols(m_score, m_place, { define(u"bow", SymbolKind::Symbol) }).front(); }) });
    EXPECT_FALSE(m_model->lineText()->isVisible());
}

TEST_F(Inspector_UserSymbolTests, SettingsOfABox)
{
    const SymbolDefinitionPtr definition = define(u"box", SymbolKind::Shape);
    MusicShape* box = change([&]() { return SymbolInsertion::addShape(m_score, m_place, definition); });
    EXPECT_EQ(modelTypeOf(box->frontSegment()), InspectorModelType::TYPE_USER_SYMBOL);

    select({ box->frontSegment() });
    EXPECT_FALSE(m_model->placement()->isVisible());
    EXPECT_TRUE(m_model->isAutoHeight()->isVisible());
    EXPECT_TRUE(m_model->isAutoHeight()->value().toBool());
    EXPECT_EQ(m_model->continuation()->value().toInt(), 0);
    EXPECT_FALSE(m_model->continuation()->isModified());

    m_model->continuation()->setValue(2);
    EXPECT_EQ(box->tick2(), Fraction(3, 1));
    EXPECT_EQ(m_model->continuation()->value().toInt(), 2);
    EXPECT_TRUE(m_model->continuation()->isModified());
    m_model->continuation()->resetToDefault();
    EXPECT_EQ(box->tick2(), Fraction(1, 1));

    // Changed in another way: by typing, or with the mouse
    change([&]() { return box->undoSetContinuationMeasures(1), 0; });
    m_model->onNotationChanged({ Pid::BOX_TICKS, Pid::SPANNER_TICKS }, {});
    EXPECT_EQ(m_model->continuation()->value().toInt(), 1);

    m_model->isAutoHeight()->setValue(false);
    EXPECT_FALSE(box->isAutoHeight());
}
