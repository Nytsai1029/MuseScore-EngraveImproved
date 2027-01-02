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
#include "mocks/appupdateservicemock.h"
#include "mocks/multiinstancesprovidermock.h"
#include "mocks/updateconfigurationmock.h"

#include "async/processevents.h"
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

        m_service = std::make_shared<NiceMock<AppUpdateServiceMock> >();
        m_scenario->service.set(m_service);

        m_multiInstances = std::make_shared<NiceMock<mi::MultiInstancesProviderMock> >();
        m_scenario->multiInstancesProvider.set(m_multiInstances);

        ON_CALL(*m_multiInstances, instances())
        .WillByDefault(Return(std::vector<mi::InstanceMeta>(1)));

        ON_CALL(*m_interactive, currentUri())
        .WillByDefault([this]() {
            ValCh<Uri> uri;
            uri.ch = m_currentUriChanged;
            return uri;
        });

        setDialogIsOpen(false);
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

    void setDialogIsOpen(bool open)
    {
        ON_CALL(*m_interactive, isCurrentUriDialog())
        .WillByDefault(Return(RetVal<bool>::make_ok(open)));
    }

    void setUpdate(const std::string& version)
    {
        ReleaseInfo info;
        info.version = version;
        info.pageUrl = "https://github.com/owner/app/releases/tag/v" + version;

        ON_CALL(*m_service, checkForUpdate())
        .WillByDefault(Return(RetVal<ReleaseInfo>::make_ok(info)));
    }

    //! NOTE What the user chooses in the dialog about the new version
    void expectReminder(const std::string& version, const RetVal<Val>& answer)
    {
        EXPECT_CALL(*m_interactive, openSync(_))
        .WillOnce([version, answer](const UriQuery& query) {
            EXPECT_EQ(query.uri(), Uri("muse://update/appreleaseinfo"));
            EXPECT_EQ(query.param("version").toString(), version);
            return answer;
        });
    }

    UpdateScenario* m_scenario = nullptr;
    std::shared_ptr<InteractiveMock> m_interactive;
    std::shared_ptr<UpdateConfigurationMock> m_configuration;
    std::shared_ptr<AppUpdateServiceMock> m_service;
    std::shared_ptr<mi::MultiInstancesProviderMock> m_multiInstances;
    async::Channel<Uri> m_currentUriChanged;
};

static const RetVal<Val> REMIND_LATER(muse::make_ret(Ret::Code::Cancel));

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

TEST_F(UpdateScenarioTests, Startup_Reminder)
{
    //! [GIVEN] A new version
    setUpdate("0.2.0");

    //! [THEN] The user is reminded, and nothing is remembered if they want to be reminded later
    expectReminder("0.2.0", REMIND_LATER);
    EXPECT_CALL(*m_configuration, setSkippedReleaseVersion(_)).Times(0);

    m_scenario->checkForUpdateOnStartup();
}

TEST_F(UpdateScenarioTests, Startup_SkipVersion)
{
    //! [GIVEN] The user is reminded of a new version
    setUpdate("0.2.0");
    expectReminder("0.2.0", RetVal<Val>::make_ok(Val("skip")));

    //! [THEN] It is remembered that this version is skipped, and its page is not opened
    EXPECT_CALL(*m_configuration, setSkippedReleaseVersion("0.2.0")).Times(1);
    EXPECT_CALL(*m_interactive, openUrl(testing::A<const std::string&>())).Times(0);

    m_scenario->checkForUpdateOnStartup();
    testing::Mock::VerifyAndClearExpectations(m_interactive.get());

    //! [THEN] There is no reminder of this version at the next start
    ON_CALL(*m_configuration, skippedReleaseVersion())
    .WillByDefault(Return("0.2.0"));
    setDialogIsOpen(false);

    EXPECT_CALL(*m_interactive, openSync(_)).Times(0);
    m_scenario->checkForUpdateOnStartup();
    testing::Mock::VerifyAndClearExpectations(m_interactive.get());

    //! [THEN] But there is one of the next version
    setUpdate("0.3.0");
    setDialogIsOpen(false);
    ON_CALL(*m_interactive, currentUri())
    .WillByDefault(Return(ValCh<Uri>()));

    expectReminder("0.3.0", REMIND_LATER);
    m_scenario->checkForUpdateOnStartup();
}

TEST_F(UpdateScenarioTests, Startup_StaysQuiet)
{
    EXPECT_CALL(*m_interactive, openSync(_)).Times(0);
    EXPECT_CALL(*m_interactive, error(_, _, _, _, _, _)).Times(0);
    EXPECT_CALL(*m_interactive, info(_, _, _, _, _, _)).Times(0);

    //! [THEN] No message if there is no update, or if the check fails
    for (int code : { static_cast<int>(Err::NoUpdate), static_cast<int>(network::Err::NetworkError), static_cast<int>(network::Err::Abort) }) {
        ON_CALL(*m_service, checkForUpdate())
        .WillByDefault(Return(RetVal<ReleaseInfo>(Ret(code))));

        m_scenario->checkForUpdateOnStartup();
    }

    //! [THEN] No check by other windows of the app
    ON_CALL(*m_multiInstances, instances())
    .WillByDefault(Return(std::vector<mi::InstanceMeta>(2)));
    EXPECT_CALL(*m_service, checkForUpdate()).Times(0);

    m_scenario->checkForUpdateOnStartup();
}

TEST_F(UpdateScenarioTests, Startup_WaitsForOpenDialog)
{
    //! [GIVEN] A new version is found while a dialog is open
    setUpdate("0.2.0");
    setDialogIsOpen(true);

    //! [THEN] The reminder doesn't cover it
    EXPECT_CALL(*m_interactive, openSync(_)).Times(0);
    m_scenario->checkForUpdateOnStartup();

    m_currentUriChanged.send(Uri("musescore://another/dialog"));
    async::processEvents();
    testing::Mock::VerifyAndClearExpectations(m_interactive.get());

    //! [WHEN] The dialog is closed
    setDialogIsOpen(false);

    //! [THEN] The reminder comes, and only once
    expectReminder("0.2.0", REMIND_LATER);
    m_currentUriChanged.send(Uri("musescore://home"));
    m_currentUriChanged.send(Uri("musescore://notation"));
    async::processEvents();
}

TEST_F(UpdateScenarioTests, Startup_UserChecksMeanwhile)
{
    //! [GIVEN] The user checks for updates while the check at startup still waits for GitHub
    ON_CALL(*m_service, checkForUpdate())
    .WillByDefault([this]() {
        setCheckResult(static_cast<int>(Ret::Code::Cancel));
        m_scenario->checkForUpdate();

        ReleaseInfo info;
        info.version = "0.2.0";
        return RetVal<ReleaseInfo>::make_ok(info);
    });

    //! [THEN] Only the dialog of the user's own check is opened
    EXPECT_CALL(*m_interactive, openSync(_)).Times(1);

    m_scenario->checkForUpdateOnStartup();
}
}
