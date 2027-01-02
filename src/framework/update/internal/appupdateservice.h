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
#ifndef MUSE_UPDATE_APPUPDATESERVICE_H
#define MUSE_UPDATE_APPUPDATESERVICE_H

#include "async/asyncable.h"

#include "modularity/ioc.h"
#include "network/inetworkmanagercreator.h"
#include "io/ifilesystem.h"
#include "global/isysteminfo.h"

#include "../iupdateconfiguration.h"
#include "../iappupdateservice.h"

class QJsonObject;

namespace muse::update {
class AppUpdateService : public IAppUpdateService, public Injectable, public async::Asyncable
{
    Inject<network::INetworkManagerCreator> networkManagerCreator = { this };
    Inject<io::IFileSystem> fileSystem = { this };
    Inject<ISystemInfo> systemInfo = { this };
    Inject<IUpdateConfiguration> configuration = { this };

public:
    AppUpdateService(const modularity::ContextPtr& iocCtx)
        : Injectable(iocCtx) {}

    RetVal<ReleaseInfo> checkForUpdate() override;
    RetVal<ReleaseInfo> lastCheckResult() const override;

    RetVal<io::path_t> downloadRelease() override;
    void cancelUpdate() override;
    Progress updateProgress() override;

private:
    friend class AppUpdateServiceTests;

    RetVal<ReleaseInfo> findUpdate(const QByteArray& json) const;
    RetVal<ReleaseInfo> findUpdateOnWebPage();
    ReleaseInfo parseRelease(const QJsonObject& release) const;

    std::string platformFileSuffix() const;
    ISystemInfo::CpuArchitecture assetArch(const QString& asset) const;
    QJsonObject resolveReleaseAsset(const QJsonObject& release) const;

    void clear();

    RetVal<ReleaseInfo> m_lastCheckResult;

    network::INetworkManagerPtr m_networkManager;
    Progress m_updateProgress;
};
}

#endif // MUSE_UPDATE_APPUPDATESERVICE_H
