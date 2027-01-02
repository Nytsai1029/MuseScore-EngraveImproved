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

#include <QIODevice>

using ::testing::_;
using ::testing::NiceMock;
using ::testing::Return;

#include "framework/network/networktypes.h"

#include "mocks/updateconfigurationmock.h"
#include "network/tests/mocks/networkmanagercreatormock.h"
#include "network/tests/mocks/networkmanagermock.h"
#include "global/tests/mocks/filesystemmock.h"
#include "global/tests/mocks/systeminfomock.h"

#include "update/internal/appupdateservice.h"
#include "update/updateerrors.h"
#include "network/networkerrors.h"

#include "modularity/ioc.h"

using namespace muse;
using namespace muse::update;

static const QString RELEASES_URL("https://api.github.com/repos/owner/app/releases");
static const QString LATEST_PAGE_URL("https://github.com/owner/app/releases/latest");
static const QString FILE_URL("https://github.com/owner/app/releases/download/");

namespace muse::update {
class AppUpdateServiceTests : public ::testing::Test
{
public:
    void SetUp() override
    {
        m_service = new AppUpdateService(muse::modularity::globalCtx());

        m_configuration = std::make_shared<NiceMock<UpdateConfigurationMock> >();
        m_service->configuration.set(m_configuration);

        ON_CALL(*m_configuration, releasesUrl())
        .WillByDefault(Return(RELEASES_URL.toStdString()));

        ON_CALL(*m_configuration, latestReleasePageUrl())
        .WillByDefault(Return(LATEST_PAGE_URL.toStdString()));

        ON_CALL(*m_configuration, updateDataPath())
        .WillByDefault(Return(io::path_t("/update")));

        m_fileSystem = std::make_shared<NiceMock<io::FileSystemMock> >();
        m_service->fileSystem.set(m_fileSystem);

        m_networkManagerCreator = std::make_shared<NiceMock<network::NetworkManagerCreatorMock> >();
        m_service->networkManagerCreator.set(m_networkManagerCreator);

        m_networkManager = std::make_shared<NiceMock<network::NetworkManagerMock> >();
        ON_CALL(*m_networkManagerCreator, makeNetworkManager())
        .WillByDefault(Return(m_networkManager));

        m_systemInfo = std::make_shared<NiceMock<SystemInfoMock> >();
        m_service->systemInfo.set(m_systemInfo);

        setCurrentVersion("0.1.0-beta");
        setSystem(ISystemInfo::ProductType::MacOS, ISystemInfo::CpuArchitecture::Arm64);
    }

    void TearDown() override
    {
        delete m_service;
    }

    void setCurrentVersion(const std::string& version)
    {
        ON_CALL(*m_configuration, currentReleaseVersion())
        .WillByDefault(Return(Version(version)));
    }

    void setSystem(ISystemInfo::ProductType type, ISystemInfo::CpuArchitecture arch)
    {
        ON_CALL(*m_systemInfo, productType())
        .WillByDefault(Return(type));

        ON_CALL(*m_systemInfo, cpuArchitecture())
        .WillByDefault(Return(arch));
    }

    void setResponse(const QString& url, const QByteArray& data)
    {
        ON_CALL(*m_networkManager, get(QUrl(url), _, _))
        .WillByDefault([data](const QUrl&, network::IncomingDevice* device, const network::RequestHeaders&) {
            device->open(network::IncomingDevice::WriteOnly);
            device->write(data);
            device->close();

            return muse::make_ok();
        });
    }

    static Ret networkError(int status)
    {
        Ret ret = network::make_ret(network::Err::NetworkError);
        ret.setData("status", status);
        return ret;
    }

    void setLatestPage(const std::string& url)
    {
        Ret ret = muse::make_ok();
        ret.setData("url", url);

        ON_CALL(*m_networkManager, head(QUrl(LATEST_PAGE_URL), _))
        .WillByDefault(Return(ret));
    }

    void setReleases(const QStringList& releases)
    {
        setResponse(RELEASES_URL, "[" + releases.join(',').toUtf8() + "]");
    }

    static QString asset(const QString& name, const QString& digest = QString())
    {
        return QString(R"({ "name": "%1", "browser_download_url": "%2", "digest": %3 })")
               .arg(name, FILE_URL + name, digest.isNull() ? QString("null") : "\"" + digest + "\"");
    }

    static QString release(const QString& tag, const QStringList& assets = {}, const QString& notes = "notes",
                           const QString& flags = QString())
    {
        return QString(R"({ "tag_name": "%1", "html_url": "https://github.com/owner/app/releases/tag/%1", %2 "body": "%3", "assets": [%4] })")
               .arg(tag, flags, notes, assets.join(','));
    }

    static QStringList allInstallers()
    {
        return {
            asset("SHA256SUMS.txt"),
            asset("App-x86_64.msi"),
            asset("App.dmg"),
            asset("App-aarch64.AppImage"),
            asset("App-armv7l.AppImage"),
            asset("App-x86_64.AppImage")
        };
    }

    AppUpdateService* m_service = nullptr;
    std::shared_ptr<UpdateConfigurationMock> m_configuration;
    std::shared_ptr<io::FileSystemMock> m_fileSystem;

    std::shared_ptr<network::NetworkManagerCreatorMock> m_networkManagerCreator;
    std::shared_ptr<network::NetworkManagerMock> m_networkManager;
    std::shared_ptr<SystemInfoMock> m_systemInfo;
};

TEST_F(AppUpdateServiceTests, InstallerForSystem)
{
    using Type = ISystemInfo::ProductType;
    using Arch = ISystemInfo::CpuArchitecture;

    struct Case {
        Type type;
        Arch arch;
        std::string fileName;
    };

    const std::vector<Case> cases {
        { Type::MacOS, Arch::Arm64, "App.dmg" },
        { Type::MacOS, Arch::x86_64, "App.dmg" },
        { Type::Windows, Arch::x86_64, "App-x86_64.msi" },
        { Type::Linux, Arch::x86_64, "App-x86_64.AppImage" },
        { Type::Linux, Arch::Arm64, "App-aarch64.AppImage" },
        { Type::Linux, Arch::Arm, "App-armv7l.AppImage" },
    };

    //! [GIVEN] A newer release with installers for all systems
    setReleases({ release("v0.2.0-beta", allInstallers()) });

    for (const Case& c : cases) {
        setSystem(c.type, c.arch);

        //! [WHEN] Check for update
        const RetVal<ReleaseInfo> result = m_service->checkForUpdate();

        //! [THEN] The installer of this system is chosen
        EXPECT_TRUE(result.ret);
        EXPECT_EQ(result.val.fileName, c.fileName);
        EXPECT_EQ(result.val.fileUrl, FILE_URL.toStdString() + c.fileName);
    }
}

TEST_F(AppUpdateServiceTests, ReleaseWithoutInstaller)
{
    //! [GIVEN] A newer release which has only archives
    setReleases({ release("v0.2.0-beta", { asset("MU4_Mac_main.zip"), asset("MU4_Win_main.zip") }) });

    //! [WHEN] Check for update
    const RetVal<ReleaseInfo> result = m_service->checkForUpdate();

    //! [THEN] The update is reported with its page, and without a file
    EXPECT_TRUE(result.ret);
    EXPECT_EQ(result.val.version, "0.2.0-beta");
    EXPECT_TRUE(result.val.fileUrl.empty());
    EXPECT_EQ(result.val.pageUrl, "https://github.com/owner/app/releases/tag/v0.2.0-beta");
}

TEST_F(AppUpdateServiceTests, NoUpdate)
{
    const std::vector<QStringList> cases {
        // No release at all
        {},
        // The current release and older ones
        { release("v0.1.0-beta", allInstallers()), release("v0.1.0-alpha", allInstallers()), release("v0.0.5-alpha", allInstallers()) },
        // Newer ones which are not public, or marked as pre-release on GitHub
        { release("v0.3.0", allInstallers(), "notes", "\"draft\": true,"),
          release("v0.2.0", allInstallers(), "notes", "\"prerelease\": true,") },
        // A tag which is not a version
        { release("nightly", allInstallers()) },
    };

    for (const QStringList& releases : cases) {
        setReleases(releases);

        EXPECT_EQ(m_service->checkForUpdate().ret.code(), static_cast<int>(Err::NoUpdate)) << releases.join('\n').toStdString();
    }
}

TEST_F(AppUpdateServiceTests, VersionOrder)
{
    //! [GIVEN] The releases from the newest to the oldest version
    const std::vector<std::string> versions { "0.2.0", "0.2.0-rc", "0.2.0-beta.2", "0.2.0-beta", "0.2.0-alpha", "0.1.1", "0.1.0", "0.1.0-beta" };

    for (size_t i = 1; i < versions.size(); ++i) {
        setCurrentVersion(versions.at(i));
        setReleases({ release("v" + QString::fromStdString(versions.at(i - 1))) });

        //! [THEN] Each one is an update of the one before it
        EXPECT_TRUE(m_service->checkForUpdate().ret) << versions.at(i - 1) << " after " << versions.at(i);
    }
}

TEST_F(AppUpdateServiceTests, LatestVersionAndNotesOfSkippedReleases)
{
    //! [GIVEN] Several newer releases. The one with the highest version is not the one published last
    setReleases({
        release("v0.1.1", {}, "fixes of 0.1"),
        release("v0.2.0", {}, "# App v0.2.0\\r\\n\\r\\n## What's new\\r\\n- symbols"),
        release("v0.2.0-beta", {}, "## App v0.2.0-beta\\n\\nfirst beta"),
        release("v0.1.0-beta", {}, "current"),
        release("v0.0.5-alpha", {}, "old")
    });

    //! [WHEN] Check for update
    const RetVal<ReleaseInfo> result = m_service->checkForUpdate();

    //! [THEN] The highest version is offered, and its notes don't repeat the name of the release
    EXPECT_TRUE(result.ret);
    EXPECT_EQ(result.val.version, "0.2.0");
    EXPECT_EQ(result.val.notes, "## What's new\r\n- symbols");

    //! [THEN] The notes of the releases between the current one and the update are there too
    const PrevReleasesNotesList expectedNotes {
        { "0.1.1", "fixes of 0.1" },
        { "0.2.0-beta", "first beta" },
    };
    EXPECT_EQ(result.val.previousReleasesNotes, expectedNotes);
}

TEST_F(AppUpdateServiceTests, FailedCheck)
{
    //! [GIVEN] GitHub can't be reached
    ON_CALL(*m_networkManager, get(_, _, _))
    .WillByDefault(Return(make_ret(Ret::Code::NetworkFirst)));

    //! [THEN] This is an error, not "no update"
    EXPECT_EQ(m_service->checkForUpdate().ret.code(), static_cast<int>(Ret::Code::NetworkFirst));

    //! [GIVEN] GitHub answers with a message instead of the list
    setResponse(RELEASES_URL, R"({ "message": "API rate limit exceeded" })");

    //! [THEN] This is an error too
    EXPECT_EQ(m_service->checkForUpdate().ret.code(), static_cast<int>(Ret::Code::InternalError));
}

TEST_F(AppUpdateServiceTests, ListRefused)
{
    //! [GIVEN] GitHub refuses the list of releases, because of its limit
    ON_CALL(*m_networkManager, get(_, _, _))
    .WillByDefault(Return(networkError(403)));

    //! [THEN] The web page tells the latest version. The update has no file, so the page is offered
    setLatestPage("https://github.com/owner/app/releases/tag/v0.2.0-beta.2");

    const RetVal<ReleaseInfo> result = m_service->checkForUpdate();
    EXPECT_TRUE(result.ret);
    EXPECT_EQ(result.val.version, "0.2.0-beta.2");
    EXPECT_TRUE(result.val.fileUrl.empty());
    EXPECT_EQ(result.val.pageUrl, "https://github.com/owner/app/releases/tag/v0.2.0-beta.2");

    //! [THEN] No update if it is the current version, an older one, or if there is no release at all
    for (const char* page : { "tag/v0.1.0-beta", "tag/v0.0.5-alpha", "" }) {
        setLatestPage(std::string("https://github.com/owner/app/releases/") + page);
        EXPECT_EQ(m_service->checkForUpdate().ret.code(), static_cast<int>(Err::NoUpdate)) << page;
    }

    //! [THEN] An error if the page can't be reached either
    ON_CALL(*m_networkManager, head(_, _))
    .WillByDefault(Return(networkError(503)));
    EXPECT_EQ(m_service->checkForUpdate().ret.code(), static_cast<int>(network::Err::NetworkError));
}

TEST_F(AppUpdateServiceTests, SecondCheckDuringTheFirst)
{
    //! [GIVEN] Each check has a network manager of its own, which only the service keeps
    auto first = std::make_shared<NiceMock<network::NetworkManagerMock> >();
    std::weak_ptr<network::NetworkManagerMock> firstAlive = first;

    EXPECT_CALL(*m_networkManagerCreator, makeNetworkManager())
    .WillOnce(testing::Invoke([&first]() { return std::move(first); }))
    .WillRepeatedly(Return(m_networkManager));

    setReleases({ release("v0.2.0") });

    //! [WHEN] Another check runs while the first one waits for the answer
    bool isFirstAlive = false;
    ON_CALL(*first, get(_, _, _))
    .WillByDefault([&](const QUrl&, network::IncomingDevice*, const network::RequestHeaders&) {
        EXPECT_TRUE(m_service->checkForUpdate().ret);
        isFirstAlive = !firstAlive.expired();
        return network::make_ret(network::Err::Abort);
    });

    m_service->checkForUpdate();

    //! [THEN] The network manager of the first one is not deleted under its feet
    EXPECT_TRUE(isFirstAlive);
}

TEST_F(AppUpdateServiceTests, NoConnection)
{
    //! [GIVEN] No connection at all
    ON_CALL(*m_networkManager, get(_, _, _))
    .WillByDefault(Return(networkError(0)));

    //! [THEN] The web page is not tried, which could take as long again
    EXPECT_CALL(*m_networkManager, head(_, _)).Times(0);

    EXPECT_EQ(m_service->checkForUpdate().ret.code(), static_cast<int>(network::Err::NetworkError));
}

TEST_F(AppUpdateServiceTests, Download)
{
    //! [GIVEN] An update whose checksum is known
    const QByteArray content("installer");
    const QString sha256("sha256:9c0d294c05fc1d88d698034609bb81c0c69196327594e4c69d2915c80fd9850c");
    setReleases({ release("v0.2.0", { asset("App.dmg", sha256) }) });
    ASSERT_TRUE(m_service->checkForUpdate().ret);

    //! [WHEN] The file arrives undamaged
    setResponse(FILE_URL + "App.dmg", content);

    //! [THEN] It is saved
    EXPECT_CALL(*m_fileSystem, writeFile(io::path_t("/update/App.dmg"), ByteArray::fromQByteArray(content)))
    .WillOnce(Return(muse::make_ok()));

    const RetVal<io::path_t> result = m_service->downloadRelease();
    EXPECT_TRUE(result.ret);
    EXPECT_EQ(result.val, io::path_t("/update/App.dmg"));
}

TEST_F(AppUpdateServiceTests, DownloadOfDamagedFile)
{
    //! [GIVEN] An update whose checksum is known
    setReleases({ release("v0.2.0", { asset("App.dmg", "sha256:" + QString(64, '0')) }) });
    ASSERT_TRUE(m_service->checkForUpdate().ret);

    //! [WHEN] Another file arrives
    setResponse(FILE_URL + "App.dmg", "damaged");

    //! [THEN] It is not saved
    EXPECT_CALL(*m_fileSystem, writeFile(_, testing::A<const ByteArray&>()))
    .Times(0);

    EXPECT_EQ(m_service->downloadRelease().ret.code(), static_cast<int>(Err::WrongChecksum));
}
}
