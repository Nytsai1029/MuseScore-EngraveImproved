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

#include <map>
#include <memory>

#include <QPageSize>
#include <QQmlContext>
#include <QQmlEngine>

#include "global/tests/mocks/globalconfigurationmock.h"
#include "modularity/ioc.h"
#include "types/translatablestring.h"

#include "engraving/compat/scoreaccess.h"
#include "engraving/dom/excerpt.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/mscore.h"
#include "engraving/style/defaultstyle.h"
#include "engraving/style/pagestyle.h"

#include "notation/view/pagesettingsmodel.h"

#include "mocks/globalcontextmock.h"
#include "mocks/notationelementsmock.h"
#include "mocks/notationmock.h"
#include "mocks/notationstylemock.h"
#include "mocks/notationundostackmock.h"

using namespace mu;
using namespace mu::notation;
using namespace mu::engraving;
using namespace muse;

using ::testing::_;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;

namespace {
class PageSettingsModelInEngine
{
public:
    PageSettingsModelInEngine()
        : m_context(&m_engine), m_model(new PageSettingsModel())
    {
        QQmlEngine::setContextForObject(m_model, &m_context);
        QQmlEngine::setObjectOwnership(m_model, QQmlEngine::CppOwnership);
    }

    ~PageSettingsModelInEngine()
    {
        delete m_model;
    }

    PageSettingsModel* get() const
    {
        return m_model;
    }

    void destroy()
    {
        delete m_model;
        m_model = nullptr;
    }

private:
    QQmlEngine m_engine;
    QQmlContext m_context;
    PageSettingsModel* m_model = nullptr;
};
}

class Notation_PageSettingsModelTests : public ::testing::Test, public async::Asyncable
{
protected:
    void SetUp() override
    {
        m_globalContext = std::make_shared<NiceMock<context::GlobalContextMock> >();
        m_globalConfig = std::make_shared<NiceMock<GlobalConfigurationMock> >();
        m_notation = std::make_shared<NiceMock<NotationMock> >();
        m_style = std::make_shared<NiceMock<NotationStyleMock> >();
        m_undoStack = std::make_shared<NiceMock<NotationUndoStackMock> >();
        m_elements = std::make_shared<NiceMock<NotationElementsMock> >();

        m_prevGlobalConfig = modularity::globalIoc()->resolve<IGlobalConfiguration>("utests");
        if (m_prevGlobalConfig) {
            modularity::globalIoc()->unregister<IGlobalConfiguration>("global");
        }

        modularity::globalIoc()->registerExport<context::IGlobalContext>("utests", m_globalContext);
        modularity::globalIoc()->registerExport<IGlobalConfiguration>("utests", m_globalConfig);

        ON_CALL(*m_globalContext, currentNotation()).WillByDefault(Return(m_notation));
        ON_CALL(*m_globalConfig, metricUnit()).WillByDefault([this]() { return m_metricUnit; });
        ON_CALL(*m_globalConfig, setMetricUnit(_)).WillByDefault([this](bool v) { m_metricUnit = v; });

        ON_CALL(*m_notation, style()).WillByDefault(Return(m_style));
        ON_CALL(*m_notation, undoStack()).WillByDefault(Return(m_undoStack));
        ON_CALL(*m_notation, elements()).WillByDefault(Return(m_elements));
        ON_CALL(*m_notation, notationChanged()).WillByDefault(Return(m_notationChanged));

        ON_CALL(*m_elements, msScore()).WillByDefault(Return(nullptr));
        ON_CALL(*m_elements, pages()).WillByDefault(ReturnRef(m_emptyPages));

        ON_CALL(*m_style, styleChanged()).WillByDefault(Return(m_styleChanged));
        ON_CALL(*m_style, defaultStyleValue(_)).WillByDefault([](const StyleId& id) {
            return DefaultStyle::defaultStyle().styleV(id);
        });
        ON_CALL(*m_style, styleValue(_)).WillByDefault([this](const StyleId& id) {
            auto found = m_values.find(id);
            return found != m_values.end() ? found->second : DefaultStyle::defaultStyle().styleV(id);
        });
        ON_CALL(*m_style, setStyleValue(_, _)).WillByDefault([this](const StyleId& id, const PropertyValue& value) {
            m_values[id] = value;
            ++m_writeCount;
        });
        ON_CALL(*m_style, resetStyleValues(_)).WillByDefault([this](const std::vector<StyleId>& ids) {
            for (StyleId id : ids) {
                m_values.erase(id);
            }
        });
    }

    void TearDown() override
    {
        m_styleChanged.resetOnNotify(this);
        m_notationChanged.resetOnNotify(this);
        modularity::globalIoc()->unregister<context::IGlobalContext>("utests");
        modularity::globalIoc()->unregister<IGlobalConfiguration>("utests");
        if (m_prevGlobalConfig) {
            modularity::globalIoc()->registerExport<IGlobalConfiguration>("global", m_prevGlobalConfig);
            m_prevGlobalConfig.reset();
        }
    }

    std::shared_ptr<IGlobalConfiguration> m_prevGlobalConfig;
    std::shared_ptr<NiceMock<context::GlobalContextMock> > m_globalContext;
    std::shared_ptr<NiceMock<GlobalConfigurationMock> > m_globalConfig;
    std::shared_ptr<NiceMock<NotationMock> > m_notation;
    std::shared_ptr<NiceMock<NotationStyleMock> > m_style;
    std::shared_ptr<NiceMock<NotationUndoStackMock> > m_undoStack;
    std::shared_ptr<NiceMock<NotationElementsMock> > m_elements;

    async::Notification m_styleChanged;
    async::Notification m_notationChanged;
    PageList m_emptyPages;
    std::map<StyleId, PropertyValue> m_values;
    bool m_metricUnit = true;
    int m_writeCount = 0;
};

/**
 * @TEST_CASE sessionUndoLifecycleCommitRollbackAndDestruction
 * @details Session prepares changes once, commits on accept, rolls back on reject or destruction
 */
TEST_F(Notation_PageSettingsModelTests, sessionUndoLifecycleCommitRollbackAndDestruction)
{
    {
        PageSettingsModelInEngine holder;
        PageSettingsModel* model = holder.get();

        EXPECT_CALL(*m_undoStack, prepareChanges(_)).Times(1);
        EXPECT_CALL(*m_undoStack, commitChanges()).Times(1);
        EXPECT_CALL(*m_undoStack, rollbackChanges()).Times(0);

        model->load();
        ASSERT_TRUE(model->isLoaded());

        model->accept();
        EXPECT_FALSE(model->isLoaded());

        // Subsequent accept/reject are safe no-ops
        model->accept();
        model->reject();
    }

    ::testing::Mock::VerifyAndClearExpectations(m_undoStack.get());

    {
        PageSettingsModelInEngine holder;

        EXPECT_CALL(*m_undoStack, prepareChanges(_)).Times(1);
        EXPECT_CALL(*m_undoStack, commitChanges()).Times(0);
        EXPECT_CALL(*m_undoStack, rollbackChanges()).Times(1);

        holder.get()->load();
        ASSERT_TRUE(holder.get()->isLoaded());
        holder.destroy();
    }
}

/**
 * @TEST_CASE twoSidedAndSingleSidedInitialization
 * @details Fixes legacy bug #1: loading single-sided or two-sided scores initializes even margins from
 *          actual pageTwosided style rather than stale unchecked widget state
 */
TEST_F(Notation_PageSettingsModelTests, twoSidedAndSingleSidedInitialization)
{
    // [GIVEN] Single-sided score with asymmetric left/right margins (22 mm left, 12 mm right on 210 mm A4)
    m_values[Sid::pageWidth] = 210.0 / INCH;
    m_values[Sid::pageHeight] = 297.0 / INCH;
    m_values[Sid::pageTwosided] = false;
    m_values[Sid::pageOddLeftMargin] = 22.0 / INCH;
    m_values[Sid::pagePrintableWidth] = 176.0 / INCH;
    m_values[Sid::pageEvenLeftMargin] = 15.0 / INCH; // stale even margin from earlier edits

    {
        PageSettingsModelInEngine holder;
        PageSettingsModel* model = holder.get();
        model->load();

        EXPECT_FALSE(model->twoSided());
        EXPECT_NEAR(model->oddLeftMargin(), 22.0, 1e-3);
        EXPECT_NEAR(model->oddRightMargin(), 12.0, 1e-3);
        EXPECT_NEAR(model->evenLeftMargin(), 22.0, 1e-3);
        EXPECT_NEAR(model->evenRightMargin(), 12.0, 1e-3);
    }

    // [GIVEN] Two-sided score with asymmetric inner (20 mm) and outer (12 mm) margins
    m_values[Sid::pageTwosided] = true;
    m_values[Sid::pageOddLeftMargin] = 20.0 / INCH;
    m_values[Sid::pagePrintableWidth] = 178.0 / INCH;

    {
        PageSettingsModelInEngine holder;
        PageSettingsModel* model = holder.get();
        model->load();

        EXPECT_TRUE(model->twoSided());
        EXPECT_NEAR(model->oddLeftMargin(), 20.0, 1e-3);
        EXPECT_NEAR(model->oddRightMargin(), 12.0, 1e-3);
        EXPECT_NEAR(model->evenLeftMargin(), 12.0, 1e-3);
        EXPECT_NEAR(model->evenRightMargin(), 20.0, 1e-3);
    }
}

/**
 * @TEST_CASE customDimensionsDetectCustomPresetNotLetter
 * @details Fixes legacy bug #2: editing width/height to custom dimensions resolves to QPageSize::Custom,
 *          not index 0 (QPageSize::Letter)
 */
TEST_F(Notation_PageSettingsModelTests, customDimensionsDetectCustomPresetNotLetter)
{
    PageSettingsModelInEngine holder;
    PageSettingsModel* model = holder.get();
    model->load();

    EXPECT_EQ(model->pageSizeId(), static_cast<int>(QPageSize::A4));

    model->setPageWidth(200.0);
    model->setPageHeight(280.0);

    EXPECT_EQ(model->pageSizeId(), static_cast<int>(QPageSize::Custom));
    EXPECT_NE(model->pageSizeId(), static_cast<int>(QPageSize::Letter));

    // Restoring A4 dimensions recognizes QPageSize::A4 again
    model->setPageWidth(210.0);
    model->setPageHeight(297.0);
    EXPECT_EQ(model->pageSizeId(), static_cast<int>(QPageSize::A4));
}

/**
 * @TEST_CASE singleSidedAsymmetricMarginsPreservePrintableWidth
 * @details Fixes legacy bug #3: changing left margin or pageWidth in single-sided mode with asymmetric
 *          left/right margins computes pagePrintableWidth = width - oddLeft - oddRight without using evenLeft
 */
TEST_F(Notation_PageSettingsModelTests, singleSidedAsymmetricMarginsPreservePrintableWidth)
{
    PageSettingsModelInEngine holder;
    PageSettingsModel* model = holder.get();
    model->load();

    model->setPageWidth(210.0);
    model->setTwoSided(false);
    model->setOddLeftMargin(22.0);
    model->setOddRightMargin(10.0);

    EXPECT_NEAR(model->printableWidth(), 178.0, 1e-3);
    EXPECT_NEAR(m_values[Sid::pagePrintableWidth].toDouble() * INCH, 178.0, 1e-3);

    // Increasing pageWidth by 20 mm keeps oddLeft=22, oddRight=10, printableWidth=198
    model->setPageWidth(230.0);
    EXPECT_NEAR(model->oddLeftMargin(), 22.0, 1e-3);
    EXPECT_NEAR(model->oddRightMargin(), 10.0, 1e-3);
    EXPECT_NEAR(model->printableWidth(), 198.0, 1e-3);
    EXPECT_NEAR(m_values[Sid::pagePrintableWidth].toDouble() * INCH, 198.0, 1e-3);

    // Changing oddLeft to 25 mm keeps oddRight=10, printableWidth=195
    model->setOddLeftMargin(25.0);
    EXPECT_NEAR(model->oddRightMargin(), 10.0, 1e-3);
    EXPECT_NEAR(model->printableWidth(), 195.0, 1e-3);
    EXPECT_NEAR(m_values[Sid::pagePrintableWidth].toDouble() * INCH, 195.0, 1e-3);
}

/**
 * @TEST_CASE orientationSwitchIsIdempotent
 * @details Fixes legacy bug #4: setting the already-active orientation does not swap width and height
 */
TEST_F(Notation_PageSettingsModelTests, orientationSwitchIsIdempotent)
{
    PageSettingsModelInEngine holder;
    PageSettingsModel* model = holder.get();
    model->load();

    ASSERT_FALSE(model->landscape());
    const double initialW = model->pageWidth();
    const double initialH = model->pageHeight();
    m_writeCount = 0;

    // Repeated Portrait selection is a strict no-op
    model->setLandscape(false);
    EXPECT_DOUBLE_EQ(model->pageWidth(), initialW);
    EXPECT_DOUBLE_EQ(model->pageHeight(), initialH);
    EXPECT_EQ(m_writeCount, 0);

    // Switching to Landscape swaps W and H once
    model->setLandscape(true);
    EXPECT_TRUE(model->landscape());
    EXPECT_NEAR(model->pageWidth(), initialH, 1e-3);
    EXPECT_NEAR(model->pageHeight(), initialW, 1e-3);
    EXPECT_GT(m_writeCount, 0);

    // Repeated Landscape selection is a strict no-op
    m_writeCount = 0;
    model->setLandscape(true);
    EXPECT_TRUE(model->landscape());
    EXPECT_NEAR(model->pageWidth(), initialH, 1e-3);
    EXPECT_NEAR(model->pageHeight(), initialW, 1e-3);
    EXPECT_EQ(m_writeCount, 0);
}

/**
 * @TEST_CASE applyToAllPartsGuardsZeroPartsAndIsReentrant
 * @details Fixes legacy bug #5: hasParts is false with 0 excerpts, and applyToAllParts can be invoked
 *          repeatedly after further edits without locking out
 */
TEST_F(Notation_PageSettingsModelTests, applyToAllPartsGuardsZeroPartsAndIsReentrant)
{
    std::unique_ptr<MasterScore> master(compat::ScoreAccess::createMasterScoreWithBaseStyle(nullptr));
    ASSERT_TRUE(master);

    ON_CALL(*m_elements, msScore()).WillByDefault(Return(master.get()));
    ON_CALL(*m_undoStack, prepareChanges(_)).WillByDefault([&master](const TranslatableString& name) {
        master->startCmd(name);
    });
    ON_CALL(*m_undoStack, commitChanges()).WillByDefault([&master]() {
        master->endCmd(false);
    });
    ON_CALL(*m_undoStack, rollbackChanges()).WillByDefault([&master]() {
        master->endCmd(true);
    });

    // [GIVEN] Score with zero parts
    {
        PageSettingsModelInEngine holder;
        PageSettingsModel* model = holder.get();
        int appliedSignals = 0;
        QObject::connect(model, &PageSettingsModel::appliedToAllParts, [&](int) { ++appliedSignals; });

        model->load();
        EXPECT_FALSE(model->hasParts());
        EXPECT_EQ(model->partsCount(), 0);

        model->applyToAllParts();
        EXPECT_EQ(appliedSignals, 0);
        model->reject();
    }

    // [GIVEN] Score with 2 excerpts
    Excerpt* violin = new Excerpt(master.get());
    Score* violinScore = master->createScore();
    violin->setExcerptScore(violinScore);
    master->addExcerpt(violin);

    Excerpt* cello = new Excerpt(master.get());
    Score* celloScore = master->createScore();
    cello->setExcerptScore(celloScore);
    master->addExcerpt(cello);

    {
        PageSettingsModelInEngine holder;
        PageSettingsModel* model = holder.get();
        int lastAppliedCount = 0;
        int appliedSignals = 0;
        QObject::connect(model, &PageSettingsModel::appliedToAllParts, [&](int count) {
            ++appliedSignals;
            lastAppliedCount = count;
        });

        model->load();
        EXPECT_TRUE(model->hasParts());
        EXPECT_EQ(model->partsCount(), 2);

        // First apply
        model->setOddLeftMargin(20.0);
        model->setFirstPageNumber(5);
        model->applyToAllParts();

        EXPECT_EQ(appliedSignals, 1);
        EXPECT_EQ(lastAppliedCount, 2);
        EXPECT_NEAR(violinScore->style().styleD(Sid::pageOddLeftMargin) * INCH, 20.0, 1e-3);
        EXPECT_NEAR(celloScore->style().styleD(Sid::pageOddLeftMargin) * INCH, 20.0, 1e-3);
        EXPECT_EQ(violinScore->pageNumberOffset(), 4);
        EXPECT_EQ(celloScore->pageNumberOffset(), 4);

        // Second apply after further edit (re-entrancy!)
        int styleNotifies = 0;
        m_styleChanged.onNotify(this, [&styleNotifies]() { ++styleNotifies; });
        model->setOddLeftMargin(26.0);
        EXPECT_EQ(styleNotifies, 1); // single batched layout & notification instead of 3-11 sequential updates
        model->setFirstPageNumber(8);
        model->applyToAllParts();

        EXPECT_EQ(appliedSignals, 2);
        EXPECT_EQ(lastAppliedCount, 2);
        EXPECT_NEAR(violinScore->style().styleD(Sid::pageOddLeftMargin) * INCH, 26.0, 1e-3);
        EXPECT_NEAR(celloScore->style().styleD(Sid::pageOddLeftMargin) * INCH, 26.0, 1e-3);
        EXPECT_EQ(violinScore->pageNumberOffset(), 7);
        EXPECT_EQ(celloScore->pageNumberOffset(), 7);

        model->accept();
    }
}

/**
 * @TEST_CASE spatiumRastralAndUnitConversion
 * @details Rastral presets map cleanly to 4*spatium and metric/imperial switches preserve exact geometry
 */
TEST_F(Notation_PageSettingsModelTests, spatiumRastralAndUnitConversion)
{
    PageSettingsModelInEngine holder;
    PageSettingsModel* model = holder.get();
    model->load();

    model->setSpatiumMm(1.75);
    EXPECT_EQ(model->activeRastralIndex(), 3);
    EXPECT_NEAR(model->staffHeightMm(), 7.0, 1e-3);

    model->setSpatiumMm(1.375); // Rastral 6: 5.5 mm orchestral score
    EXPECT_EQ(model->activeRastralIndex(), 6);
    EXPECT_NEAR(model->staffHeightMm(), 5.5, 1e-3);

    // Switching to inches preserves underlying physical geometry and persists preference
    const double widthInBefore = model->pageWidthIn();
    model->setMetricUnit(false);
    EXPECT_FALSE(m_metricUnit);
    EXPECT_NEAR(model->pageWidth(), widthInBefore, 1e-4);
    EXPECT_NEAR(model->spatium(), 1.375 / INCH, 1e-4);
}

/**
 * @TEST_CASE liveScoreSyncDeferredFlushAndMarginClamping
 * @details Pausing liveScoreSync buffers edits until accept, and excessive margins clamp to keep printable area valid
 */
TEST_F(Notation_PageSettingsModelTests, liveScoreSyncDeferredFlushAndMarginClamping)
{
    PageSettingsModelInEngine holder;
    PageSettingsModel* model = holder.get();
    model->load();

    model->setLiveScoreSync(false);
    m_writeCount = 0;

    model->setPageWidth(220.0);
    model->setOddLeftMargin(200.0); // exceeds width - min printable width (25.4 mm)

    EXPECT_EQ(m_writeCount, 0);
    EXPECT_GE(model->printableWidth(), 25.3);

    model->accept();
    EXPECT_GT(m_writeCount, 0);
    EXPECT_NEAR(m_values[Sid::pageWidth].toDouble() * INCH, 220.0, 1e-3);
}
