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
#ifndef MUSE_UPDATE_APPUPDATESERVICEMOCK_H
#define MUSE_UPDATE_APPUPDATESERVICEMOCK_H

#include <gmock/gmock.h>

#include "update/iappupdateservice.h"

namespace muse::update {
class AppUpdateServiceMock : public IAppUpdateService
{
public:
    MOCK_METHOD(RetVal<ReleaseInfo>, checkForUpdate, (), (override));
    MOCK_METHOD(RetVal<ReleaseInfo>, lastCheckResult, (), (const, override));

    MOCK_METHOD(RetVal<io::path_t>, downloadRelease, (), (override));
    MOCK_METHOD(void, cancelUpdate, (), (override));
    MOCK_METHOD(Progress, updateProgress, (), (override));
};
}

#endif // MUSE_UPDATE_APPUPDATESERVICEMOCK_H
