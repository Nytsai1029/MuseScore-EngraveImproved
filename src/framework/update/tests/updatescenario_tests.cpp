/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2024 MuseScore BVBA and others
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

using ::testing::_;
using ::testing::NiceMock;
using ::testing::Return;

#include "global/tests/mocks/interactivemock.h"
#include "mocks/updateconfigurationmock.h"
#include "network/networkerrors.h"

#include "update/internal/updatescenario.h"
#include "update/updateerrors.h"

#include "modularity/ioc.h"

using namespace muse;
using namespace muse::update;

namespace muse::update {
class UpdateScenarioTests : public ::testing::Test
{
public:
    void SetUp() override
    {
        m_scenario = new UpdateScenario(muse::modularity::globalCtx());

        m_interactive = std::make_shared<NiceMock<InteractiveMock> >();
        m_scenario->interactive.set(m_interactive);

        ON_CALL(*m_interactive, buttonData(_))
        .WillByDefault(Return(IInteractive::ButtonData(IInteractive::Button::Ok, "OK")));

        m_configuration = std::make_shared<NiceMock<UpdateConfigurationMock> >();
        m_scenario->configuration.set(m_configuration);
    }

    void TearDown() override
    {
        delete m_scenario;
    }

    static async::Promise<IInteractive::Result> messageResult()
    {
        return async::make_promise<IInteractive::Result>([](auto resolve, auto) {
            return resolve(IInteractive::Result());
        });
    }

    void setCheckResult(int code)
    {
        ON_CALL(*m_interactive, openSync(_))
        .WillByDefault(Return(RetVal<Val>(Ret(code))));
    }

    UpdateScenario* m_scenario = nullptr;
    std::shared_ptr<InteractiveMock> m_interactive;
    std::shared_ptr<UpdateConfigurationMock> m_configuration;
};

TEST_F(UpdateScenarioTests, SecondCheckDuringTheFirst)
{
    //! [THEN] Only one dialog is opened
    EXPECT_CALL(*m_interactive, openSync(_))
    .WillOnce([this](const UriQuery&) {
        //! [WHEN] The action is called again while the dialog is open
        m_scenario->checkForUpdate();
        return RetVal<Val>(muse::make_ret(Ret::Code::Cancel));
    });

    m_scenario->checkForUpdate();
    testing::Mock::VerifyAndClearExpectations(m_interactive.get());

    //! [THEN] Afterwards, a new check is possible
    EXPECT_CALL(*m_interactive, openSync(_))
    .WillOnce(Return(RetVal<Val>(muse::make_ret(Ret::Code::Cancel))));

    m_scenario->checkForUpdate();
}

TEST_F(UpdateScenarioTests, CanceledCheck)
{
    //! [THEN] No message if the user canceled, or if the app quits during the check
    EXPECT_CALL(*m_interactive, error(_, _, _, _, _, _)).Times(0);
    EXPECT_CALL(*m_interactive, info(_, _, _, _, _, _)).Times(0);

    for (int code : { static_cast<int>(Ret::Code::Cancel), static_cast<int>(network::Err::Abort) }) {
        setCheckResult(code);
        m_scenario->checkForUpdate();
    }
}

TEST_F(UpdateScenarioTests, FailedCheck)
{
    EXPECT_CALL(*m_interactive, error(_, _, _, _, _, _))
    .Times(2)
    .WillRepeatedly([](auto&&...) { return messageResult(); });
    EXPECT_CALL(*m_interactive, info(_, _, _, _, _, _)).Times(0);

    for (int code : { static_cast<int>(network::Err::NetworkError), static_cast<int>(network::Err::Timeout) }) {
        setCheckResult(code);
        m_scenario->checkForUpdate();
    }
}

TEST_F(UpdateScenarioTests, NoUpdate)
{
    EXPECT_CALL(*m_interactive, error(_, _, _, _, _, _)).Times(0);
    EXPECT_CALL(*m_interactive, info(_, _, _, _, _, _))
    .WillOnce([](auto&&...) { return messageResult(); });

    setCheckResult(static_cast<int>(Err::NoUpdate));
    m_scenario->checkForUpdate();
}
}
