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

#include <QPixmap>

#include "engraving/engravingerrors.h"
#include "project/internal/opensaveprojectscenario.h"
#include "project/internal/projectactionscontroller.h"

#include "mocks/projectconfigurationmock.h"
#include "global/tests/mocks/filesystemmock.h"
#include "global/tests/mocks/interactivemock.h"
#include "notation/tests/mocks/globalcontextmock.h"

using ::testing::_;
using ::testing::An;
using ::testing::InSequence;
using ::testing::NiceMock;
using ::testing::Return;

using namespace mu;
using namespace mu::project;
using namespace muse;

namespace {
class NotationProjectMock : public INotationProject
{
public:
    MOCK_METHOD(muse::io::path_t, path, (), (const, override));
    MOCK_METHOD(void, setPath, (const muse::io::path_t&), (override));
    MOCK_METHOD(muse::async::Notification, pathChanged, (), (const, override));

    MOCK_METHOD(QString, displayName, (), (const, override));
    MOCK_METHOD(muse::async::Notification, displayNameChanged, (), (const, override));

    MOCK_METHOD(muse::Ret, load,
                (const muse::io::path_t&, const muse::io::path_t&, bool, const std::string&), (override));
    MOCK_METHOD(muse::Ret, createNew, (const ProjectCreateOptions&), (override));

    MOCK_METHOD(bool, isCloudProject, (), (const, override));
    MOCK_METHOD(const CloudProjectInfo&, cloudInfo, (), (const, override));
    MOCK_METHOD(void, setCloudInfo, (const CloudProjectInfo&), (override));

    MOCK_METHOD(const CloudAudioInfo&, cloudAudioInfo, (), (const, override));
    MOCK_METHOD(void, setCloudAudioInfo, (const CloudAudioInfo&), (override));

    MOCK_METHOD(bool, isNewlyCreated, (), (const, override));
    MOCK_METHOD(void, markAsNewlyCreated, (), (override));

    MOCK_METHOD(bool, isImported, (), (const, override));

    MOCK_METHOD(void, markAsUnsaved, (), (override));

    MOCK_METHOD(muse::ValNt<bool>, needSave, (), (const, override));
    MOCK_METHOD(muse::Ret, canSave, (), (const, override));

    MOCK_METHOD(bool, needAutoSave, (), (const, override));
    MOCK_METHOD(void, setNeedAutoSave, (bool), (override));

    MOCK_METHOD(muse::Ret, save, (const muse::io::path_t&, SaveMode, bool), (override));
    MOCK_METHOD(muse::Ret, savePage, (const muse::io::path_t&, const size_t), (override));
    MOCK_METHOD((muse::async::Channel<muse::io::path_t, SaveMode>), saveComplited, (), (const, override));

    MOCK_METHOD(muse::Ret, writeToDevice, (QIODevice*), (override));

    MOCK_METHOD(ProjectMeta, metaInfo, (), (const, override));
    MOCK_METHOD(void, setMetaInfo, (const ProjectMeta&, bool), (override));

    MOCK_METHOD(notation::IMasterNotationPtr, masterNotation, (), (const, override));
    MOCK_METHOD(IProjectAudioSettingsPtr, audioSettings, (), (const, override));
};

class ProjectCreatorMock : public IProjectCreator
{
public:
    MOCK_METHOD(INotationProjectPtr, newProject, (const muse::modularity::ContextPtr&), (const, override));
};

class ProjectAutoSaverMock : public IProjectAutoSaver
{
public:
    MOCK_METHOD(bool, projectHasUnsavedChanges, (const muse::io::path_t&), (const, override));
    MOCK_METHOD(void, removeProjectUnsavedChanges, (const muse::io::path_t&), (override));
    MOCK_METHOD(bool, isAutosaveOfNewlyCreatedProject, (const muse::io::path_t&), (const, override));
    MOCK_METHOD(muse::io::path_t, projectOriginalPath, (const muse::io::path_t&), (const, override));
    MOCK_METHOD(muse::io::path_t, projectAutoSavePath, (const muse::io::path_t&), (const, override));
};

class RecentFilesControllerMock : public IRecentFilesController
{
public:
    MOCK_METHOD(const RecentFilesList&, recentFilesList, (), (const, override));
    MOCK_METHOD(muse::async::Notification, recentFilesListChanged, (), (const, override));
    MOCK_METHOD(void, prependRecentFile, (const RecentFile&), (override));
    MOCK_METHOD(void, moveRecentFile, (const muse::io::path_t&, const RecentFile&), (override));
    MOCK_METHOD(void, clearRecentFiles, (), (override));
    MOCK_METHOD(muse::async::Promise<QPixmap>, thumbnail, (const muse::io::path_t&), (const, override));
};

class MultiInstancesProviderMock : public muse::mi::IMultiInstancesProvider
{
public:
    MOCK_METHOD(bool, isProjectAlreadyOpened, (const muse::io::path_t&), (const, override));
    MOCK_METHOD(void, activateWindowWithProject, (const muse::io::path_t&), (override));
    MOCK_METHOD(bool, isHasAppInstanceWithoutProject, (), (const, override));
    MOCK_METHOD(void, activateWindowWithoutProject, (const QStringList&), (override));
    MOCK_METHOD(bool, openNewAppInstance, (const QStringList&), (override));

    MOCK_METHOD(bool, isPreferencesAlreadyOpened, (), (const, override));
    MOCK_METHOD(void, activateWindowWithOpenedPreferences, (), (const, override));
    MOCK_METHOD(void, settingsBeginTransaction, (), (override));
    MOCK_METHOD(void, settingsCommitTransaction, (), (override));
    MOCK_METHOD(void, settingsRollbackTransaction, (), (override));
    MOCK_METHOD(void, settingsReset, (), (override));
    MOCK_METHOD(void, settingsSetValue, (const std::string&, const muse::Val&), (override));

    MOCK_METHOD(bool, lockResource, (const std::string&), (override));
    MOCK_METHOD(bool, unlockResource, (const std::string&), (override));
    MOCK_METHOD(void, notifyAboutResourceChanged, (const std::string&), (override));
    MOCK_METHOD(muse::async::Channel<std::string>, resourceChanged, (), (override));

    MOCK_METHOD(const std::string&, selfID, (), (const, override));
    MOCK_METHOD(bool, isMainInstance, (), (const, override));
    MOCK_METHOD(std::vector<muse::mi::InstanceMeta>, instances, (), (const, override));
    MOCK_METHOD(muse::async::Notification, instancesChanged, (), (const, override));

    MOCK_METHOD(void, notifyAboutInstanceWasQuited, (), (override));

    MOCK_METHOD(void, quitForAll, (), (override));
    MOCK_METHOD(void, quitAllAndRestartLast, (), (override));
    MOCK_METHOD(void, quitAllAndRunInstallation, (const muse::io::path_t&), (override));
};

class ExtensionsProviderMock : public muse::extensions::IExtensionsProvider
{
public:
    MOCK_METHOD(void, reloadExtensions, (), (override));

    MOCK_METHOD(muse::extensions::ManifestList, manifestList, (muse::extensions::Filter), (const, override));
    MOCK_METHOD(muse::async::Notification, manifestListChanged, (), (const, override));

    MOCK_METHOD(bool, exists, (const muse::Uri&), (const, override));
    MOCK_METHOD(const muse::extensions::Manifest&, manifest, (const muse::Uri&), (const, override));
    MOCK_METHOD(muse::async::Channel<muse::extensions::Manifest>, manifestChanged, (), (const, override));
    MOCK_METHOD(muse::extensions::Action, action, (const muse::UriQuery&), (const, override));

    MOCK_METHOD(muse::extensions::KnownCategories, knownCategories, (), (const, override));

    MOCK_METHOD(muse::Ret, perform, (const muse::UriQuery&), (override));
    MOCK_METHOD(muse::Ret, run, (const muse::UriQuery&), (override));

    MOCK_METHOD(muse::Ret, setExecPoint, (const muse::Uri&, const muse::extensions::ExecPointName&), (override));
    MOCK_METHOD(std::vector<muse::extensions::ExecPoint>, execPoints, (const muse::Uri&), (const, override));
    MOCK_METHOD(muse::Ret, performPoint, (const muse::extensions::ExecPointName&), (override));
    MOCK_METHOD(void, performPointAsync, (const muse::extensions::ExecPointName&), (override));
};
}

class Project_ProjectActionsControllerTests : public ::testing::Test
{
protected:
    static constexpr int TEST_IOC_ID = 1001;

    void SetUp() override
    {
        m_iocCtx = std::make_shared<muse::modularity::Context>();
        m_iocCtx->id = TEST_IOC_ID;

        m_configuration = std::make_shared<NiceMock<ProjectConfigurationMock> >();
        m_projectCreator = std::make_shared<NiceMock<ProjectCreatorMock> >();
        m_recentFilesController = std::make_shared<NiceMock<RecentFilesControllerMock> >();
        m_projectAutoSaver = std::make_shared<NiceMock<ProjectAutoSaverMock> >();
        m_interactive = std::make_shared<NiceMock<InteractiveMock> >();
        m_globalContext = std::make_shared<NiceMock<context::GlobalContextMock> >();
        m_multiInstancesProvider = std::make_shared<NiceMock<MultiInstancesProviderMock> >();
        m_fileSystem = std::make_shared<NiceMock<muse::io::FileSystemMock> >();
        m_extensionsProvider = std::make_shared<NiceMock<ExtensionsProviderMock> >();
        m_project = std::make_shared<NiceMock<NotationProjectMock> >();

        auto* ioc = muse::modularity::_ioc(m_iocCtx);
        ioc->registerExport<IProjectConfiguration>("utests", m_configuration);
        ioc->registerExport<IProjectCreator>("utests", m_projectCreator);
        ioc->registerExport<IRecentFilesController>("utests", m_recentFilesController);
        ioc->registerExport<IProjectAutoSaver>("utests", m_projectAutoSaver);
        ioc->registerExport<IInteractive>("utests", m_interactive);
        ioc->registerExport<context::IGlobalContext>("utests", m_globalContext);
        ioc->registerExport<muse::mi::IMultiInstancesProvider>("utests", m_multiInstancesProvider);
        ioc->registerExport<muse::io::IFileSystem>("utests", m_fileSystem);
        ioc->registerExport<muse::extensions::IExtensionsProvider>("utests", m_extensionsProvider);

        ON_CALL(*m_fileSystem, absoluteFilePath(_))
        .WillByDefault([](const muse::io::path_t& path) { return path; });
        ON_CALL(*m_globalContext, currentProject())
        .WillByDefault(Return(nullptr));
        ON_CALL(*m_multiInstancesProvider, isProjectAlreadyOpened(_))
        .WillByDefault(Return(false));
        ON_CALL(*m_projectCreator, newProject(_))
        .WillByDefault(Return(m_project));
        ON_CALL(*m_projectAutoSaver, projectHasUnsavedChanges(_))
        .WillByDefault(Return(false));
        ON_CALL(*m_projectAutoSaver, isAutosaveOfNewlyCreatedProject(_))
        .WillByDefault(Return(false));
        ON_CALL(*m_project, isCloudProject())
        .WillByDefault(Return(false));
        ON_CALL(*m_interactive, buttonData(IInteractive::Button::Cancel))
        .WillByDefault(Return(IInteractive::ButtonData(IInteractive::Button::Cancel, "Cancel")));
        ON_CALL(*m_interactive, isOpened(An<const muse::Uri&>()))
        .WillByDefault(Return(RetVal<bool>::make_ok(true)));

        m_controller = std::make_unique<ProjectActionsController>(m_iocCtx);
    }

    void TearDown() override
    {
        m_controller.reset();

        auto* ioc = muse::modularity::_ioc(m_iocCtx);
        ioc->unregister<muse::extensions::IExtensionsProvider>("utests");
        ioc->unregister<muse::io::IFileSystem>("utests");
        ioc->unregister<muse::mi::IMultiInstancesProvider>("utests");
        ioc->unregister<context::IGlobalContext>("utests");
        ioc->unregister<IInteractive>("utests");
        ioc->unregister<IProjectAutoSaver>("utests");
        ioc->unregister<IRecentFilesController>("utests");
        ioc->unregister<IProjectCreator>("utests");
        ioc->unregister<IProjectConfiguration>("utests");
    }

    muse::modularity::ContextPtr m_iocCtx;
    std::shared_ptr<NiceMock<ProjectConfigurationMock> > m_configuration;
    std::shared_ptr<NiceMock<ProjectCreatorMock> > m_projectCreator;
    std::shared_ptr<NiceMock<RecentFilesControllerMock> > m_recentFilesController;
    std::shared_ptr<NiceMock<ProjectAutoSaverMock> > m_projectAutoSaver;
    std::shared_ptr<NiceMock<InteractiveMock> > m_interactive;
    std::shared_ptr<NiceMock<context::GlobalContextMock> > m_globalContext;
    std::shared_ptr<NiceMock<MultiInstancesProviderMock> > m_multiInstancesProvider;
    std::shared_ptr<NiceMock<muse::io::FileSystemMock> > m_fileSystem;
    std::shared_ptr<NiceMock<ExtensionsProviderMock> > m_extensionsProvider;
    std::shared_ptr<NiceMock<NotationProjectMock> > m_project;

    std::unique_ptr<ProjectActionsController> m_controller;
};

TEST_F(Project_ProjectActionsControllerTests, FileTooNew_CancelDoesNotRetryLoad)
{
    const muse::io::path_t filePath("/tmp/future.mscz");
    ON_CALL(*m_configuration, disableVersionChecking()).WillByDefault(Return(false));

    EXPECT_CALL(*m_project, load(filePath, muse::io::path_t(""), false, std::string("mscz")))
    .WillOnce(Return(engraving::make_ret(engraving::Err::FileTooNew)));
    EXPECT_CALL(*m_project, load(_, _, true, _)).Times(0);
    EXPECT_CALL(*m_globalContext, setCurrentProject(_)).Times(0);

    EXPECT_CALL(*m_interactive, warningSync(_, _, _, int(IInteractive::Button::Cancel), _, _))
    .WillOnce([](const std::string& title, const IInteractive::Text& text,
                 const IInteractive::ButtonDatas& buttons, int defBtn,
                 const IInteractive::Options&, const std::string&) {
        EXPECT_NE(title.find("future.mscz"), std::string::npos);
        EXPECT_EQ(text.format, IInteractive::TextFormat::RichText);
        EXPECT_EQ(defBtn, int(IInteractive::Button::Cancel));
        EXPECT_EQ(buttons.size(), 2u);
        if (buttons.size() == 2u) {
            EXPECT_EQ(buttons[0].btn, int(IInteractive::Button::Cancel));
            EXPECT_TRUE(buttons[0].accent);
            EXPECT_EQ(buttons[1].btn, int(IInteractive::Button::CustomButton));
            EXPECT_FALSE(buttons[1].accent);
            EXPECT_EQ(buttons[1].role, IInteractive::ButtonRole::ContinueRole);
        }
        return IInteractive::Result(int(IInteractive::Button::Cancel));
    });

    Ret ret = m_controller->openProject(ProjectFile(filePath));
    EXPECT_FALSE(ret);
    EXPECT_EQ(ret.code(), static_cast<int>(engraving::Err::FileTooNew));
}

TEST_F(Project_ProjectActionsControllerTests, FileTooNew_OpenAnywayRetriesWithForceMode)
{
    const muse::io::path_t filePath("/tmp/future.mscz");
    ON_CALL(*m_configuration, disableVersionChecking()).WillByDefault(Return(false));
    ON_CALL(*m_project, path()).WillByDefault(Return(filePath));

    {
        InSequence seq;
        EXPECT_CALL(*m_project, load(filePath, muse::io::path_t(""), false, std::string("mscz")))
        .WillOnce(Return(engraving::make_ret(engraving::Err::FileTooNew)));
        EXPECT_CALL(*m_interactive, warningSync(_, _, _, int(IInteractive::Button::Cancel), _, _))
        .WillOnce(Return(IInteractive::Result(int(IInteractive::Button::CustomButton))));
        EXPECT_CALL(*m_project, load(filePath, muse::io::path_t(""), true, std::string("mscz")))
        .WillOnce(Return(muse::make_ok()));
    }

    EXPECT_CALL(*m_recentFilesController, prependRecentFile(RecentFile(filePath))).Times(1);
    EXPECT_CALL(*m_globalContext, setCurrentProject(INotationProjectPtr(m_project))).Times(1);

    Ret ret = m_controller->openProject(ProjectFile(filePath));
    EXPECT_TRUE(ret);
}

TEST_F(Project_ProjectActionsControllerTests, FileTooNew_DisableVersionCheckingRetriesWithoutPrompt)
{
    const muse::io::path_t filePath("/tmp/future.mscz");
    ON_CALL(*m_configuration, disableVersionChecking()).WillByDefault(Return(true));
    ON_CALL(*m_project, path()).WillByDefault(Return(filePath));

    EXPECT_CALL(*m_interactive, warningSync(_, _, _, _, _, _)).Times(0);
    EXPECT_CALL(*m_interactive, error(_, _, _, _, _, _)).Times(0);

    {
        InSequence seq;
        EXPECT_CALL(*m_project, load(filePath, muse::io::path_t(""), false, std::string("mscz")))
        .WillOnce(Return(engraving::make_ret(engraving::Err::FileTooNew)));
        EXPECT_CALL(*m_project, load(filePath, muse::io::path_t(""), true, std::string("mscz")))
        .WillOnce(Return(muse::make_ok()));
    }

    EXPECT_CALL(*m_recentFilesController, prependRecentFile(RecentFile(filePath))).Times(1);
    EXPECT_CALL(*m_globalContext, setCurrentProject(INotationProjectPtr(m_project))).Times(1);

    Ret ret = m_controller->openProject(ProjectFile(filePath));
    EXPECT_TRUE(ret);
}

//! Saving an opened .mscz writes the .msdz of the same name beside it
class Project_SaveOpenedMsczTests : public Project_ProjectActionsControllerTests
{
protected:
    const muse::io::path_t MSCZ_PATH = "/tmp/score.mscz";
    const muse::io::path_t MSDZ_PATH = "/tmp/score.msdz";

    void SetUp() override
    {
        Project_ProjectActionsControllerTests::SetUp();

        //! NOTE The scenario takes its dependencies from the global context, where the global module has its own
        m_globalInteractive = replaceInGlobalIoc<IInteractive>(m_interactive);
        m_globalFileSystem = replaceInGlobalIoc<muse::io::IFileSystem>(m_fileSystem);
        muse::modularity::_ioc(m_iocCtx)->registerExport<IOpenSaveProjectScenario>("utests", new OpenSaveProjectScenario());

        ON_CALL(*m_globalContext, currentProject()).WillByDefault(Return(m_project));
        ON_CALL(*m_project, path()).WillByDefault(Return(MSCZ_PATH));
        ON_CALL(*m_project, save(_, _, _)).WillByDefault(Return(muse::make_ok()));
        ON_CALL(*m_extensionsProvider, performPoint(_)).WillByDefault(Return(muse::make_ok()));
    }

    void TearDown() override
    {
        muse::modularity::_ioc(m_iocCtx)->unregister<IOpenSaveProjectScenario>("utests");
        replaceInGlobalIoc<muse::io::IFileSystem>(m_globalFileSystem);
        replaceInGlobalIoc<IInteractive>(m_globalInteractive);

        Project_ProjectActionsControllerTests::TearDown();
    }

    template<typename I>
    static std::shared_ptr<I> replaceInGlobalIoc(const std::shared_ptr<I>& replacement)
    {
        auto* ioc = muse::modularity::globalIoc();
        std::shared_ptr<I> previous = ioc->resolve<I>("utests");
        if (previous) {
            ioc->unregister<I>("utests");
        }
        if (replacement) {
            ioc->registerExport<I>("utests", replacement);
        }
        return previous;
    }

    void setMsdzExists(bool exists)
    {
        ON_CALL(*m_fileSystem, exists(MSDZ_PATH))
        .WillByDefault(Return(exists ? muse::make_ok() : muse::make_ret(Ret::Code::UnknownError)));
    }

    void expectOneWarning(const std::string& expectedTitle, IInteractive::Button defaultButton, IInteractive::Button answer)
    {
        EXPECT_CALL(*m_interactive, warningSync(_, _, _, _, _, _))
        .WillOnce([=](const std::string& title, const IInteractive::Text& text, const IInteractive::ButtonDatas& buttons, int defBtn,
                      const IInteractive::Options&, const std::string&) {
            EXPECT_EQ(title, expectedTitle);
            EXPECT_NE(text.text.find("/tmp/score.msdz"), std::string::npos);
            EXPECT_EQ(defBtn, int(defaultButton));
            for (const IInteractive::ButtonData& button : buttons) {
                EXPECT_EQ(button.accent, button.btn == int(defaultButton)); // the accented one has the focus
            }
            return IInteractive::Result(int(answer));
        });
    }

private:
    std::shared_ptr<IInteractive> m_globalInteractive;
    std::shared_ptr<muse::io::IFileSystem> m_globalFileSystem;
};

TEST_F(Project_SaveOpenedMsczTests, ExistingMsdzIsKeptOnCancel)
{
    setMsdzExists(true);
    expectOneWarning("A file with this name already exists. Do you want to replace it?",
                     IInteractive::Button::Cancel, IInteractive::Button::Cancel);
    EXPECT_CALL(*m_project, save(_, _, _)).Times(0);

    EXPECT_FALSE(m_controller->saveProjectLocally());
}

TEST_F(Project_SaveOpenedMsczTests, ExistingMsdzIsReplacedWhenTheUserAgrees)
{
    setMsdzExists(true);
    expectOneWarning("A file with this name already exists. Do you want to replace it?",
                     IInteractive::Button::Cancel, IInteractive::Button::Ok);
    EXPECT_CALL(*m_project, save(MSDZ_PATH, SaveMode::Save, true)).WillOnce(Return(muse::make_ok()));

    EXPECT_TRUE(m_controller->saveProjectLocally());
}

TEST_F(Project_SaveOpenedMsczTests, NewMsdzIsOnlyAnnounced)
{
    setMsdzExists(false);
    expectOneWarning("Save this score as an MSDZ file?", IInteractive::Button::Ok, IInteractive::Button::Ok);
    EXPECT_CALL(*m_project, save(MSDZ_PATH, SaveMode::Save, true)).WillOnce(Return(muse::make_ok()));

    EXPECT_TRUE(m_controller->saveProjectLocally());
}
