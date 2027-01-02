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
#ifndef MUSE_UPDATE_UPDATECONFIGURATION_H
#define MUSE_UPDATE_UPDATECONFIGURATION_H

#include "../iupdateconfiguration.h"

#include "modularity/ioc.h"
#include "iglobalconfiguration.h"
#include "network/inetworkconfiguration.h"

#include "global/types/config.h"

namespace muse::update {
class UpdateConfiguration : public IUpdateConfiguration, public Injectable
{
    Inject<IGlobalConfiguration> globalConfiguration = { this };
    Inject<network::INetworkConfiguration> networkConfiguration = { this };

public:
    UpdateConfiguration(const modularity::ContextPtr& iocCtx)
        : Injectable(iocCtx) {}

    void init();

    bool isAppUpdatable() const override;

    Version currentReleaseVersion() const override;

    std::string skippedReleaseVersion() const override;
    void setSkippedReleaseVersion(const std::string& version) override;

    std::string releasesUrl() const override;
    std::string latestReleasePageUrl() const override;
    muse::network::RequestHeaders updateHeaders() const override;

    std::string museScorePrivacyPolicyUrl() const override;

    muse::io::path_t updateDataPath() const override;

private:
    Config m_config;
};
}

#endif // MUSE_UPDATE_UPDATECONFIGURATION_H
