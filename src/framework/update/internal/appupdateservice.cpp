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

#include "appupdateservice.h"

#include <QBuffer>
#include <QCryptographicHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>

#include "../updateerrors.h"
#include "network/networkerrors.h"
#include "types/version.h"

#include "translation.h"
#include "log.h"

using namespace muse;
using namespace muse::update;

static std::string versionFromTag(const QString& tag)
{
    return (tag.startsWith('v') ? tag.mid(1) : tag).toStdString();
}

//! NOTE The dialogs name the version themselves, so a heading like "# MuseScore Engrave Improved v0.1.0" is left out
static QString notesWithoutTitle(const QString& notes, const QString& tag)
{
    const qsizetype lineEnd = notes.indexOf('\n');
    const QString firstLine = notes.left(lineEnd);
    if (!firstLine.startsWith('#') || !firstLine.contains(tag)) {
        return notes;
    }

    return lineEnd < 0 ? QString() : notes.mid(lineEnd + 1).trimmed();
}

RetVal<ReleaseInfo> AppUpdateService::checkForUpdate()
{
    clear();

    QBuffer buff;
    const QUrl url(QString::fromStdString(configuration()->releasesUrl()));

    //! NOTE While this check waits, the user can start another one, which replaces the member
    const network::INetworkManagerPtr networkManager = networkManagerCreator()->makeNetworkManager();
    m_networkManager = networkManager;
    const Ret ret = networkManager->get(url, &buff, configuration()->updateHeaders());

    RetVal<ReleaseInfo> result(ret);
    if (ret) {
        result = findUpdate(buff.data());
    } else if (ret.code() == static_cast<int>(network::Err::NetworkError) && ret.data<int>("status", 0) >= 400) {
        //! NOTE GitHub allows only 60 of these requests per hour and IP address, which many users can share
        LOGW() << "the list of releases was refused: " << ret.toString();
        result = findUpdateOnWebPage();
    }

    m_lastCheckResult = result;

    return result;
}

RetVal<ReleaseInfo> AppUpdateService::lastCheckResult() const
{
    return m_lastCheckResult;
}

RetVal<io::path_t> AppUpdateService::downloadRelease()
{
    const ReleaseInfo info = m_lastCheckResult.val;

    QBuffer buff;
    const QUrl fileUrl(QString::fromStdString(info.fileUrl));

    m_updateProgress.start();

    m_networkManager = networkManagerCreator()->makeNetworkManager();
    m_networkManager->progress().progressChanged().onReceive(this, [this](int64_t current, int64_t total, const std::string&) {
        m_updateProgress.progress(current, total);
    });

    Ret ret = m_networkManager->get(fileUrl, &buff, configuration()->updateHeaders());
    if (!ret) {
        return ret;
    }

    const QByteArray sha256 = QCryptographicHash::hash(buff.data(), QCryptographicHash::Sha256).toHex();
    if (!info.fileSha256.empty() && sha256 != QByteArray::fromStdString(info.fileSha256)) {
        LOGE() << "wrong checksum of " << info.fileName << ", expected: " << info.fileSha256 << ", actual: " << sha256;
        return make_ret(Err::WrongChecksum);
    }

    const io::path_t installerPath = configuration()->updateDataPath() + "/" + info.fileName;
    fileSystem()->makePath(io::absoluteDirpath(installerPath));

    ret = fileSystem()->writeFile(installerPath, ByteArray::fromQByteArrayNoCopy(buff.data()));
    if (!ret) {
        return ret;
    }

    return RetVal<io::path_t>::make_ok(installerPath);
}

void AppUpdateService::cancelUpdate()
{
    if (m_networkManager) {
        m_networkManager->abort();
    }
}

Progress AppUpdateService::updateProgress()
{
    return m_updateProgress;
}

RetVal<ReleaseInfo> AppUpdateService::findUpdate(const QByteArray& json) const
{
    QJsonParseError err;
    const QJsonDocument jsonDoc = QJsonDocument::fromJson(json, &err);
    if (err.error != QJsonParseError::NoError || !jsonDoc.isArray()) {
        LOGE() << "failed parse, err: " << err.errorString();
        return make_ret(Ret::Code::InternalError);
    }

    const Version current = configuration()->currentReleaseVersion();

    // GitHub lists the newest release first
    std::vector<ReleaseInfo> newerReleases;
    size_t latestIdx = 0;

    const QJsonArray releases = jsonDoc.array();
    for (const QJsonValue& value : releases) {
        const QJsonObject release = value.toObject();
        if (release.value("draft").toBool() || release.value("prerelease").toBool()) {
            continue;
        }

        const ReleaseInfo info = parseRelease(release);
        const Version version(info.version);
        if (version <= current) {
            continue;
        }

        newerReleases.push_back(info);
        if (Version(newerReleases.at(latestIdx).version) < version) {
            latestIdx = newerReleases.size() - 1;
        }
    }

    if (newerReleases.empty()) {
        return make_ret(Err::NoUpdate);
    }

    ReleaseInfo latest = newerReleases.at(latestIdx);
    for (size_t i = 0; i < newerReleases.size(); ++i) {
        if (i != latestIdx) {
            latest.previousReleasesNotes.emplace_back(newerReleases.at(i).version, newerReleases.at(i).notes);
        }
    }

    return RetVal<ReleaseInfo>::make_ok(latest);
}

RetVal<ReleaseInfo> AppUpdateService::findUpdateOnWebPage()
{
    static const std::string TAG_PATH("/releases/tag/");

    const QUrl url(QString::fromStdString(configuration()->latestReleasePageUrl()));

    const network::INetworkManagerPtr networkManager = networkManagerCreator()->makeNetworkManager();
    m_networkManager = networkManager;
    const Ret ret = networkManager->head(url, configuration()->updateHeaders());
    if (!ret) {
        return ret;
    }

    // The address leads to the page of the latest release, whose own address ends with the tag
    ReleaseInfo info;
    info.pageUrl = ret.data<std::string>("url", std::string());

    const size_t tagPos = info.pageUrl.find(TAG_PATH);
    if (tagPos != std::string::npos) {
        info.version = versionFromTag(QString::fromStdString(info.pageUrl.substr(tagPos + TAG_PATH.size())));
    }

    if (Version(info.version) <= configuration()->currentReleaseVersion()) {
        return make_ret(Err::NoUpdate);
    }

    return RetVal<ReleaseInfo>::make_ok(info);
}

ReleaseInfo AppUpdateService::parseRelease(const QJsonObject& release) const
{
    static const QString SHA256_PREFIX("sha256:");

    const QString tag = release.value("tag_name").toString();

    ReleaseInfo info;
    info.version = versionFromTag(tag);
    info.notes = notesWithoutTitle(release.value("body").toString(), tag).toStdString();
    info.pageUrl = release.value("html_url").toString().toStdString();

    //! NOTE A release without an installer for this system has no file; its page is offered instead
    const QJsonObject asset = resolveReleaseAsset(release);
    info.fileName = asset.value("name").toString().toStdString();
    info.fileUrl = asset.value("browser_download_url").toString().toStdString();

    const QString digest = asset.value("digest").toString();
    if (digest.startsWith(SHA256_PREFIX)) {
        info.fileSha256 = digest.mid(SHA256_PREFIX.size()).toStdString();
    }

    return info;
}

std::string AppUpdateService::platformFileSuffix() const
{
    switch (systemInfo()->productType()) {
    case ISystemInfo::ProductType::Windows: return "msi";
    case ISystemInfo::ProductType::MacOS: return "dmg";
    case ISystemInfo::ProductType::Linux: return "appimage";
    case ISystemInfo::ProductType::Unknown: break;
    }

    return "";
}

ISystemInfo::CpuArchitecture AppUpdateService::assetArch(const QString& asset) const
{
    if (asset.contains("aarch64")) {
        return ISystemInfo::CpuArchitecture::Arm64;
    } else if (asset.contains("arm")) {
        return ISystemInfo::CpuArchitecture::Arm;
    }

    return ISystemInfo::CpuArchitecture::x86_64;
}

QJsonObject AppUpdateService::resolveReleaseAsset(const QJsonObject& release) const
{
    std::string fileSuffix = platformFileSuffix();
    ISystemInfo::ProductType productType = systemInfo()->productType();
    ISystemInfo::CpuArchitecture arch = systemInfo()->cpuArchitecture();

    const QJsonArray assets = release.value("assets").toArray();
    for (const QJsonValue& asset : assets) {
        QJsonObject assetObj = asset.toObject();

        QString name = assetObj.value("name").toString();
        if (io::suffix(name) != fileSuffix) {
            continue;
        }

        if (productType == ISystemInfo::ProductType::Linux) {
            if (arch != ISystemInfo::CpuArchitecture::Unknown && arch != assetArch(name)) {
                continue;
            }
        }

        return assetObj;
    }

    return QJsonObject();
}

void AppUpdateService::clear()
{
    m_lastCheckResult = RetVal<ReleaseInfo>();

#if !defined(Q_OS_LINUX)
    fileSystem()->remove(configuration()->updateDataPath());
#endif
}
