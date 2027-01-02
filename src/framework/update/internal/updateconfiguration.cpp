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
#include "updateconfiguration.h"

#include "global/configreader.h"
#include "settings.h"

#include "muse_framework_config.h"

using namespace muse;
using namespace muse::update;

static const Settings::Key SKIPPED_VERSION_KEY("update", "application/skippedVersion");

static const std::string PRIVACY_POLICY_URL_PATH("/about/desktop-privacy-policy");

void UpdateConfiguration::init()
{
    m_config = ConfigReader::read(":/configs/update.cfg");
}

bool UpdateConfiguration::isAppUpdatable() const
{
    return true;
}

Version UpdateConfiguration::currentReleaseVersion() const
{
    return Version(std::string(MUSE_APP_RELEASE_VERSION));
}

std::string UpdateConfiguration::skippedReleaseVersion() const
{
    return settings()->value(SKIPPED_VERSION_KEY).toString();
}

void UpdateConfiguration::setSkippedReleaseVersion(const std::string& version)
{
    settings()->setSharedValue(SKIPPED_VERSION_KEY, Val(version));
}

std::string UpdateConfiguration::releasesUrl() const
{
    return m_config.value("releases").toString();
}

std::string UpdateConfiguration::latestReleasePageUrl() const
{
    return m_config.value("latestReleasePage").toString();
}

muse::network::RequestHeaders UpdateConfiguration::updateHeaders() const
{
    return networkConfiguration()->defaultHeaders("update");
}

std::string UpdateConfiguration::museScorePrivacyPolicyUrl() const
{
    return globalConfiguration()->museScoreUrl() + PRIVACY_POLICY_URL_PATH;
}

muse::io::path_t UpdateConfiguration::updateDataPath() const
{
#if defined(Q_OS_LINUX)
    return globalConfiguration()->downloadsPath() + "/";
#else
    return globalConfiguration()->userAppDataPath() + "/update";
#endif
}
