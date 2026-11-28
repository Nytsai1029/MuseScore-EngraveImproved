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

#include <cmath>
#include <limits>
#include <memory>

#include <QQmlContext>
#include <QQmlEngine>
#include <QVariantMap>

#include "modularity/ioc.h"

#include "engraving/dom/excerpt.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/measure.h"
#include "engraving/dom/mscore.h"
#include "engraving/dom/system.h"
#include "engraving/infrastructure/layoutfingerprint.h"
#include "engraving/tests/utils/scorerw.h"

#include "notation/view/layoutconsistencymodel.h"

#include "mocks/globalcontextmock.h"
#include "mocks/notationelementsmock.h"
#include "mocks/notationinteractionmock.h"
#include "mocks/notationmock.h"

using namespace mu;
using namespace mu::notation;
using namespace mu::engraving;
using namespace muse;

using ::testing::_;
using ::testing::ElementsAre;
using ::testing::NiceMock;
using ::testing::Return;

namespace {
const String LINE_PREVIEW_SCORE_PATH(u"data/line_preview.mscx");

class ConsistencyModelInEngine
{
public:
    ConsistencyModelInEngine()
        : m_context(&m_engine), m_model(new LayoutConsistencyModel())
    {
        QQmlEngine::setContextForObject(m_model, &m_context);
        QQmlEngine::setObjectOwnership(m_model, QQmlEngine::CppOwnership);
    }

    ~ConsistencyModelInEngine() { delete m_model; }

    LayoutConsistencyModel* get() const { return m_model; }

private:
    QQmlEngine m_engine;
    QQmlContext m_context;
    LayoutConsistencyModel* m_model = nullptr;
};

LayoutDifference makeDiff(LayoutDifference::Kind kind, const String& part = String(),
                          int page = -1, int system = -1, int measure = -1, int measureNumber = 0,
                          int staff = -1, double saved = 0.0, double current = 0.0)
{
    LayoutDifference d;
    d.kind = kind;
    d.part = part;
    d.page = page;
    d.system = system;
    d.measure = measure;
    d.measureNumber = measureNumber;
    d.staff = staff;
    d.saved = saved;
    d.current = current;
    return d;
}
}

class Notation_LayoutConsistencyModelTests : public ::testing::Test
{
protected:
    void SetUp() override
    {
        m_globalContext = std::make_shared<NiceMock<context::GlobalContextMock> >();
        m_notation = std::make_shared<NiceMock<NotationMock> >();
        m_elements = std::make_shared<NiceMock<NotationElementsMock> >();
        m_interaction = std::make_shared<NiceMock<NotationInteractionMock> >();

        modularity::globalIoc()->registerExport<context::IGlobalContext>("utests", m_globalContext);

        ON_CALL(*m_globalContext, currentNotation()).WillByDefault(Return(m_notation));
        ON_CALL(*m_globalContext, currentNotationChanged()).WillByDefault(Return(m_notationChanged));
        ON_CALL(*m_notation, elements()).WillByDefault(Return(m_elements));
        ON_CALL(*m_notation, interaction()).WillByDefault(Return(m_interaction));
    }

    void TearDown() override
    {
        modularity::globalIoc()->unregister<context::IGlobalContext>("utests");
    }

    std::shared_ptr<NiceMock<context::GlobalContextMock> > m_globalContext;
    std::shared_ptr<NiceMock<NotationMock> > m_notation;
    std::shared_ptr<NiceMock<NotationElementsMock> > m_elements;
    std::shared_ptr<NiceMock<NotationInteractionMock> > m_interaction;
    async::Notification m_notationChanged;
};

TEST_F(Notation_LayoutConsistencyModelTests, FormatsEveryDifferenceKindAndCapsList)
{
    using Kind = LayoutDifference::Kind;
    const double nan = std::numeric_limits<double>::quiet_NaN();

    LayoutFingerprintReport report;
    report.comparable = true;
    report.sameProgram = true;
    report.savedProgramVersion = u"4.6.5";
    report.savedProgramRevision = u"abc1234";
    report.differences = {
        makeDiff(Kind::Spatium, u"", -1, -1, -1, 0, -1, 1.75 * DPMM, 1.80 * DPMM),
        makeDiff(Kind::PageCount, u"", -1, -1, -1, 0, -1, 2.0, 3.0),
        makeDiff(Kind::MeasureCount, u"", -1, -1, -1, 0, -1, 16.0, 17.0),
        makeDiff(Kind::SystemBreak, u"", 1, 2, 16, 17, -1, 0.0, 1.0),
        makeDiff(Kind::SystemBreak, u"", 1, 2, 16, 17, -1, 1.0, 0.0),
        makeDiff(Kind::PageBreak, u"", 1, 2, -1, 0, -1, 0.0, 1.0),
        makeDiff(Kind::SystemPosition, u"", 1, 2, -1, 0, -1, 10.50, 11.25),
        makeDiff(Kind::SystemHeight, u"", 1, 2, -1, 0, -1, 14.00, 14.60),
        makeDiff(Kind::StaffPosition, u"", 1, 2, -1, 0, 1, 9.00, 9.40),
        makeDiff(Kind::StaffPosition, u"", 1, 2, -1, 0, 1, nan, 9.40),
        makeDiff(Kind::StaffPosition, u"", 1, 2, -1, 0, 1, 9.00, nan),
        makeDiff(Kind::MeasurePosition, u"", 1, 2, 16, 17, -1, 5.10, 5.50),
        makeDiff(Kind::MeasureWidth, u"", 1, 2, 16, 17, -1, 12.30, 12.55),
        makeDiff(Kind::MeasureContent, u"", 1, 2, 16, 17, -1, 0.0, 0.0),
        makeDiff(Kind::SystemContent, u"", 1, 2, -1, 0, -1, 0.0, 0.0),
    };

    ConsistencyModelInEngine holder;
    LayoutConsistencyModel* model = holder.get();
    model->updateFromReport(report, nullptr);

    EXPECT_TRUE(model->hasDifferences());
    EXPECT_EQ(model->differenceCount(), 15);
    EXPECT_TRUE(model->isSameProgram());
    EXPECT_EQ(model->savedProgram(), QString("4.6.5 (abc1234)"));

    const QVariantList items = model->differences();
    ASSERT_EQ(items.size(), 15);

    auto row = [&](int i) { return items.at(i).toMap(); };

    EXPECT_EQ(row(0).value("title").toString(), QString(""));
    EXPECT_EQ(row(0).value("detail").toString(), QString("Staff space was 1.75 mm, is 1.80 mm"));
    EXPECT_FALSE(row(0).value("canLocate").toBool());

    EXPECT_EQ(row(1).value("title").toString(), QString(""));
    EXPECT_EQ(row(1).value("detail").toString(), QString("Page count was 2, is 3"));
    EXPECT_FALSE(row(1).value("canLocate").toBool());

    EXPECT_EQ(row(2).value("title").toString(), QString(""));
    EXPECT_EQ(row(2).value("detail").toString(), QString("Measure count was 16, is 17"));
    EXPECT_FALSE(row(2).value("canLocate").toBool());

    EXPECT_EQ(row(3).value("title").toString(), QString("Page 2, measure 17"));
    EXPECT_EQ(row(3).value("detail").toString(), QString("A system begins here now"));
    EXPECT_TRUE(row(3).value("canLocate").toBool());

    EXPECT_EQ(row(4).value("detail").toString(), QString("A system no longer begins here"));

    EXPECT_EQ(row(5).value("title").toString(), QString("Page 2, system 3"));
    EXPECT_EQ(row(5).value("detail").toString(), QString("This system was on page 1, is on page 2"));
    EXPECT_TRUE(row(5).value("canLocate").toBool());

    EXPECT_EQ(row(6).value("detail").toString(), QString("System position was 10.50 sp, is 11.25 sp"));
    EXPECT_EQ(row(7).value("detail").toString(), QString("System height was 14.00 sp, is 14.60 sp"));
    EXPECT_EQ(row(8).value("detail").toString(), QString("Staff 2 moved by 0.40 sp"));
    EXPECT_EQ(row(9).value("detail").toString(), QString("Staff 2 is shown now"));
    EXPECT_EQ(row(10).value("detail").toString(), QString("Staff 2 is hidden now"));

    EXPECT_EQ(row(11).value("title").toString(), QString("Page 2, measure 17"));
    EXPECT_EQ(row(11).value("detail").toString(), QString("Measure position was 5.10 sp, is 5.50 sp"));

    EXPECT_EQ(row(12).value("title").toString(), QString("Page 2, measure 17"));
    EXPECT_EQ(row(12).value("detail").toString(), QString("Measure width was 12.30 sp, is 12.55 sp"));

    EXPECT_EQ(row(13).value("detail").toString(), QString("Something in this measure stands or is shaped differently"));
    EXPECT_EQ(row(14).value("title").toString(), QString("Page 2, system 3"));
    EXPECT_EQ(row(14).value("detail").toString(),
              QString("A slur, tie, line or bracket of this system stands or is shaped differently"));

    // Cap list at 200 while keeping total differenceCount exact
    LayoutFingerprintReport bigReport;
    for (int i = 0; i < 205; ++i) {
        bigReport.differences.push_back(makeDiff(Kind::MeasureWidth, u"", 0, 0, i, i + 1, -1, 10.0, 11.0));
    }
    model->updateFromReport(bigReport, nullptr);
    EXPECT_EQ(model->differenceCount(), 205);
    EXPECT_EQ(model->differences().size(), static_cast<int>(LayoutConsistencyModel::MAX_DISPLAYED_DIFFERENCES));
}

TEST_F(Notation_LayoutConsistencyModelTests, ShowsOnlyDifferencesOfCurrentScoreAndDismissesPerScore)
{
    MasterScore* master = ScoreRW::readScore(LINE_PREVIEW_SCORE_PATH);
    ASSERT_TRUE(master);

    Excerpt* excerpt = new Excerpt(master);
    excerpt->setFileName(u"Violin");
    Score* partScore = master->createScore();
    excerpt->setExcerptScore(partScore);
    master->addExcerpt(excerpt);

    LayoutFingerprintReport report;
    report.differences = {
        makeDiff(LayoutDifference::Kind::MeasureWidth, u"", 0, 0, 0, 1, -1, 10.0, 11.0),
        makeDiff(LayoutDifference::Kind::MeasureWidth, u"Violin", 0, 0, 0, 1, -1, 12.0, 13.0),
        makeDiff(LayoutDifference::Kind::MeasureContent, u"Violin", 0, 0, 1, 2, -1, 0.0, 0.0),
        makeDiff(LayoutDifference::Kind::MeasureWidth, u"Cello", 0, 0, 0, 1, -1, 8.0, 9.0),
    };

    ConsistencyModelInEngine holder;
    LayoutConsistencyModel* model = holder.get();

    // Master score sees only master differences
    model->updateFromReport(report, master);
    EXPECT_TRUE(model->hasDifferences());
    EXPECT_EQ(model->differenceCount(), 1);
    EXPECT_FALSE(model->isDismissed());

    // Dismissing master does not dismiss the part
    model->dismiss();
    EXPECT_TRUE(model->isDismissed());

    // Part sees only its own excerpt differences and is not dismissed
    model->updateFromReport(report, partScore);
    EXPECT_TRUE(model->hasDifferences());
    EXPECT_EQ(model->differenceCount(), 2);
    EXPECT_FALSE(model->isDismissed());

    // Switching back to master keeps its dismissed state for the session
    model->updateFromReport(report, master);
    EXPECT_TRUE(model->isDismissed());

    // A fresh layout fingerprint report on the master score clears the earlier dismissal
    ON_CALL(*m_elements, msScore()).WillByDefault(Return(master));
    model->load();
    EXPECT_TRUE(model->isDismissed());
    master->layoutFingerprintReportChanged().notify();
    EXPECT_FALSE(model->isDismissed());

    delete master;
}

TEST_F(Notation_LayoutConsistencyModelTests, LocateSelectsAndShowsTargetMeasureOrSystem)
{
    MasterScore* score = ScoreRW::readScore(LINE_PREVIEW_SCORE_PATH);
    ASSERT_TRUE(score);
    ASSERT_EQ(score->systems().size(), 3);

    ON_CALL(*m_elements, msScore()).WillByDefault(Return(score));

    // Six measures across 3 systems of 2: measure index 3 is measure 4; system 2 starts at measure 5
    MeasureBase* measure4 = score->systems().at(1)->measures().at(1);
    MeasureBase* measure5 = score->systems().at(2)->measures().at(0);
    ASSERT_TRUE(measure4 && measure5);

    LayoutFingerprintReport report;
    report.differences = {
        makeDiff(LayoutDifference::Kind::PageCount, u"", -1, -1, -1, 0, -1, 1.0, 2.0),
        makeDiff(LayoutDifference::Kind::MeasureWidth, u"", 0, 1, 3, 4, -1, 10.0, 11.0),
        makeDiff(LayoutDifference::Kind::SystemHeight, u"", 0, 2, -1, 0, -1, 8.0, 9.0),
    };

    ConsistencyModelInEngine holder;
    LayoutConsistencyModel* model = holder.get();
    model->updateFromReport(report, score);

    // Whole-score item is not locatable -> no calls
    EXPECT_CALL(*m_interaction, select(_, _, _)).Times(0);
    EXPECT_CALL(*m_interaction, showItem(_, _)).Times(0);
    model->locate(0);
    ::testing::Mock::VerifyAndClearExpectations(m_interaction.get());

    // Measure difference selects and shows measure 4
    EXPECT_CALL(*m_interaction, select(ElementsAre(measure4), SelectType::SINGLE, 0)).Times(1);
    EXPECT_CALL(*m_interaction, showItem(measure4, 0)).Times(1);
    model->locate(1);
    ::testing::Mock::VerifyAndClearExpectations(m_interaction.get());

    // System difference selects and shows the first measure of system 3 (measure 5)
    EXPECT_CALL(*m_interaction, select(ElementsAre(measure5), SelectType::SINGLE, 0)).Times(1);
    EXPECT_CALL(*m_interaction, showItem(measure5, 0)).Times(1);
    model->locate(2);
    ::testing::Mock::VerifyAndClearExpectations(m_interaction.get());

    delete score;
}
