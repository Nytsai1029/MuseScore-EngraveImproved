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
#include "engraving/dom/masterscore.h"
#include "engraving/dom/measure.h"
#include "engraving/dom/mscore.h"
#include "engraving/dom/note.h"
#include "engraving/dom/ottava.h"
#include "engraving/dom/parenthesis.h"
#include "engraving/dom/segment.h"
#include "engraving/dom/undo.h"

#include "notation/internal/notation.h"
#include "notation/view/engravingoptions/engravingpreviewrenderer.h"

#include "internal/services/elementrepositoryservice.h"
#include "models/notation/lines/ottavasettingsmodel.h"
#include "models/notation/parentheses/parenthesissettingsmodel.h"

#include "mocks/globalcontextmock.h"
#include "mocks/notationconfigurationmock.h"

using namespace mu;
using namespace mu::context;
using namespace mu::engraving;
using namespace mu::inspector;
using namespace mu::notation;
using namespace muse;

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

    // Verify model-type discovery maps PARENTHESIS to TYPE_PARENTHESIS
    const ElementKey key = AbstractInspectorModel::makeKey(paren);
    EXPECT_EQ(AbstractInspectorModel::modelTypeByElementKey(key), InspectorModelType::TYPE_PARENTHESIS);

    auto notation = bindScore(score);
    ElementRepositoryService repo(nullptr);
    ParenthesisSettingsModel model(nullptr, &repo);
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
