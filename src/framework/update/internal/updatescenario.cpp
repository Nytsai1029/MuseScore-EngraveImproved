/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore BVBA and others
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

#include "updatescenario.h"

#include "updateerrors.h"

#include "async/async.h"
#include "network/networkerrors.h"
#include "types/val.h"

#include "defer.h"
#include "translation.h"

using namespace muse;
using namespace muse::update;
using namespace muse::actions;

static bool isCanceled(const Ret& ret)
{
    return ret.code() == static_cast<int>(Ret::Code::Cancel)
           || ret.code() == static_cast<int>(network::Err::Abort);
}

void UpdateScenario::checkForUpdate()
{
    //! NOTE The dialogs run event loops of their own, where the action can be called again
    if (m_isInProgress) {
        return;
    }

    m_isInProgress = true;
    DEFER {
        m_isInProgress = false;
    };

    m_isCheckedByUser = true;
    m_reminder.reset();

    doCheckForUpdate();
}

void UpdateScenario::checkForUpdateOnStartup()
{
    // The first window of the app has done it already
    if (multiInstancesProvider()->instances().size() != 1) {
        return;
    }

    //! NOTE The service waits in an event loop, so the app can be used meanwhile, also to check for updates
    const RetVal<ReleaseInfo> update = service()->checkForUpdate();
    if (!update.ret || m_isCheckedByUser || update.val.version == configuration()->skippedReleaseVersion()) {
        return;
    }

    m_reminder = update.val;

    // If a dialog is open, the reminder waits until it is closed
    interactive()->currentUri().ch.onReceive(this, [this](const Uri&) {
        async::Async::call(this, [this]() {
            showReminder();
        });
    });

    showReminder();
}

void UpdateScenario::showReminder()
{
    if (!m_reminder || m_isInProgress || interactive()->isCurrentUriDialog().val) {
        return;
    }

    m_isInProgress = true;
    DEFER {
        m_isInProgress = false;
    };

    const ReleaseInfo info = m_reminder.value();
    m_reminder.reset();

    showReleaseInfo(info);
}

void UpdateScenario::doCheckForUpdate()
{
    const Ret ret = interactive()->openSync("muse://update?mode=check").ret;

    if (ret) {
        showReleaseInfo(service()->lastCheckResult().val);
    } else if (ret.code() == static_cast<int>(Err::NoUpdate)) {
        showNoUpdateMsg();
    } else if (!isCanceled(ret)) {
        showErrorMsg(muse::trc("update", "Cannot connect to server"));
    }
}

void UpdateScenario::showNoUpdateMsg()
{
    //: %1 will be replaced by the version number of the app.
    const std::string text = muse::qtrc("update", "MuseScore Engrave Improved %1 is the latest version.")
                             .arg(configuration()->currentReleaseVersion().toString().toQString()).toStdString();

    interactive()->info(muse::trc("update", "You’re up to date!"), text,
                        { interactive()->buttonData(IInteractive::Button::Ok) }, int(IInteractive::Button::Ok),
                        IInteractive::Option::WithIcon);
}

void UpdateScenario::showReleaseInfo(const ReleaseInfo& info)
{
    UriQuery query("muse://update/appreleaseinfo");
    query.addParam("version", Val(info.version));
    query.addParam("notes", Val(info.notes));
    query.addParam("previousReleasesNotes", Val(releasesNotesToValList(info.previousReleasesNotes)));
    query.addParam("canInstall", Val(!info.fileUrl.empty()));

    const RetVal<Val> rv = interactive()->openSync(query);
    if (!rv.ret) {
        return;
    }

    if (rv.val.toString() == "skip") {
        configuration()->setSkippedReleaseVersion(info.version);
        return;
    }

    if (info.fileUrl.empty()) {
        interactive()->openUrl(info.pageUrl);
    } else {
        downloadRelease();
    }
}

void UpdateScenario::showErrorMsg(const std::string& title)
{
    interactive()->error(title, muse::trc("update", "Sorry - please try again later"));
}

void UpdateScenario::downloadRelease()
{
    const RetVal<Val> rv = interactive()->openSync("muse://update?mode=download");

    if (rv.ret) {
        askToCloseAndCompleteInstall(rv.val.toString());
    } else if (!isCanceled(rv.ret)) {
        showErrorMsg(muse::trc("update", "Cannot download the update"));
    }
}

void UpdateScenario::askToCloseAndCompleteInstall(const muse::io::path_t& installerPath)
{
    const std::string info = muse::trc("update", "MuseScore Engrave Improved needs to close to complete the installation. "
                                                 "If you have any unsaved changes, you will be prompted to save them before it closes.");
    const int closeBtn = int(IInteractive::Button::CustomButton) + 1;
    const IInteractive::Result res = interactive()->infoSync("", info,
                                                             { interactive()->buttonData(IInteractive::Button::Cancel),
                                                               IInteractive::ButtonData(closeBtn, muse::trc("update", "Close"), true) },
                                                             closeBtn);
    if (!res.isButton(closeBtn)) {
        return;
    }

    if (multiInstancesProvider()->instances().size() != 1) {
        multiInstancesProvider()->quitAllAndRunInstallation(installerPath);
    }

    dispatcher()->dispatch("quit", ActionData::make_arg2<bool, std::string>(false, installerPath.toStdString()));
}
