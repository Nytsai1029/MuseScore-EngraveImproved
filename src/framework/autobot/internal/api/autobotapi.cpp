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
#include "autobotapi.h"

#include <QTimer>
#include <QEventLoop>
#include <QFileInfo>
#include <QDir>
#include <QDateTime>
#include <QGuiApplication>
#include <QImage>
#include <QMouseEvent>
#include <QQuickWindow>
#include <QWheelEvent>
#include <QWidget>

#include "async/async.h"
#include "io/fileinfo.h"

#include "log.h"

using namespace muse::actions;
using namespace muse::autobot::api;
using namespace muse::autobot;

AutobotApi::AutobotApi(muse::api::IApiEngine* e)
    : ApiObject(e)
{
}

void AutobotApi::setInterval(int msec)
{
    autobot()->setDefaultIntervalMsec(msec);
}

void AutobotApi::runTestCase(const QJSValue& testCase)
{
    TestCase ts(testCase);
    autobot()->runTestCase(ts);
}

bool AutobotApi::pause(bool immediately)
{
    if (immediately) {
        IInteractive::Result res = interactive()->questionSync("Pause", "Continue?",
                                                               { IInteractive::Button::Continue, IInteractive::Button::Abort });

        if (res.standardButton() == IInteractive::Button::Abort) {
            abort();
            return false;
        }

        return true;
    }

    autobot()->pause();
    return true;
}

bool AutobotApi::confirm(const QString& msg)
{
    int pauseBtn = int(IInteractive::Button::CustomButton) + 1;
    IInteractive::Result res = interactive()->questionSync("Confirm", msg.toStdString(), {
        interactive()->buttonData(IInteractive::Button::Continue),
        IInteractive::ButtonData(pauseBtn, "Pause"),
        interactive()->buttonData(IInteractive::Button::Abort)
    });

    if (res.standardButton() == IInteractive::Button::Abort) {
        abort();
        return false;
    }

    if (res.button() == pauseBtn) {
        pause();
        return false;
    }

    return true;
}

void AutobotApi::abort()
{
    autobot()->abort();
}

void AutobotApi::error(const QString& msg)
{
    autobot()->fatal(msg);
}

void AutobotApi::fatal(const QString& msg)
{
    autobot()->fatal(msg);
}

bool AutobotApi::openProject(const QString& name)
{
    TRACEFUNC;
    io::paths_t dirs = autobotConfiguration()->testingFilesDirPaths();

    io::path_t filePath;
    bool found = false;
    for (const io::path_t& dir : dirs) {
        filePath = dir + "/" + name;
        if (io::FileInfo::exists(filePath)) {
            found = true;
            break;
        }
    }

    if (!found) {
        LOGE() << "not found file: " << name;
        return false;
    }

    dispatcher()->dispatch("file-open", ActionData::make_arg1<QUrl>(QUrl::fromLocalFile(filePath.toQString())));

    return true;
}

void AutobotApi::saveProject(const QString& name)
{
    TRACEFUNC;
    io::path_t dir = autobotConfiguration()->savingFilesPath();
    if (!QFileInfo::exists(dir.toQString())) {
        QDir().mkpath(dir.toQString());
    }

    io::path_t filePath = dir + "/" + QDateTime::currentDateTime().toString("yyMMddhhmmss") + "_" + name;

    dispatcher()->dispatch("file-save-at", ActionData::make_arg1<io::path_t>(filePath));
}

void AutobotApi::sleep(int msec)
{
    if (msec < 0) {
        msec = autobot()->intervalMsec();
    }

    autobot()->sleep(msec);
}

void AutobotApi::waitPopup()
{
    //! NOTE We could do it smartly, check a current popup actually opened,
    //! but or just sleep some time
    sleep(2000);
}

void AutobotApi::seeChanges(int msec)
{
    if (msec < 0) {
        msec = autobot()->intervalMsec() / 2;
    }
    sleep(msec);
}

void AutobotApi::async(const QJSValue& func, const QJSValueList& args)
{
    async::Async::call(this, [func, args]() {
        QJSValue mut_func = func;
        mut_func.call(args);
    });
}

int AutobotApi::randomInt(int min, int max) const
{
    srand(time(nullptr)); // Seed the time
    int val = rand() % (max - min + 1) + min;
    return val;
}

int AutobotApi::fileSize(const QString& pathStr) const
{
    RetVal<uint64_t> size = fileSystem()->fileSize(io::path_t(pathStr));
    if (!size.ret) {
        LOGD() << "filed get file size, err: " << size.ret.toString();
    }
    return size.val;
}

QString AutobotApi::selectedFilePath() const
{
    return autobot()->autobotInteractive()->selectedFilePath().toQString();
}

void AutobotApi::showMainWindowOnFront()
{
    mainWindow()->requestShowOnFront();
}

//! NOTE The name of the picture of a window: the place of the window in the list of the windows,
//! then its title (or the name of its object) without the characters which a file name can not have
static QString screenshotFileName(const QWindow* window, int index)
{
    QString name = window->title().isEmpty() ? window->objectName() : window->title();

    for (QChar& c : name) {
        if (!c.isLetterOrNumber() && c != u'-' && c != u'_') {
            c = u'_';
        }
    }

    return QString("%1_%2.png").arg(index, 2, 10, QChar(u'0')).arg(name.isEmpty() ? QString("window") : name);
}

QStringList AutobotApi::saveScreenshots(const QString& dirPath) const
{
    const QDir dir(dirPath);
    if (!dir.mkpath(".")) {
        LOGE() << "failed to make the folder: " << dirPath;
        return {};
    }

    QStringList paths;
    int index = 0;

    for (QWindow* window : QGuiApplication::topLevelWindows()) {
        if (!window->isVisible()) {
            continue;
        }

        QImage image;
        if (QQuickWindow* quickWindow = qobject_cast<QQuickWindow*>(window)) {
            image = quickWindow->grabWindow();
        } else if (QWidget* widget = QWidget::find(window->winId())) {
            image = widget->grab().toImage();
        }

        if (image.isNull()) {
            LOGW() << "no picture of the window: " << window->title();
            continue;
        }

        const QString path = dir.absoluteFilePath(screenshotFileName(window, index));
        if (!image.save(path)) {
            LOGE() << "failed to save the picture: " << path;
            continue;
        }

        paths << path;
        ++index;
    }

    return paths;
}

void AutobotApi::mousePress(double x, double y)
{
    m_isMousePressed = true;
    sendMouseEvent(QEvent::MouseButtonPress, x, y);
}

void AutobotApi::mouseMove(double x, double y)
{
    sendMouseEvent(QEvent::MouseMove, x, y);
}

void AutobotApi::mouseRelease(double x, double y)
{
    m_isMousePressed = false;
    sendMouseEvent(QEvent::MouseButtonRelease, x, y);
}

void AutobotApi::scroll(double x, double y, double dx, double dy)
{
    QWindow* window = mainWindow()->qWindow();
    if (!window) {
        LOGE() << "no main window";
        return;
    }

    const QPointF pos(x, y);
    const QPointF delta(dx, dy);
    QWheelEvent event(pos, window->mapToGlobal(pos), delta.toPoint(), (delta * 8.0).toPoint(), Qt::NoButton, Qt::NoModifier,
                      Qt::NoScrollPhase, false);
    QCoreApplication::sendEvent(window, &event);
}

void AutobotApi::sendMouseEvent(int type, double x, double y)
{
    QWindow* window = mainWindow()->qWindow();
    if (!window) {
        LOGE() << "no main window";
        return;
    }

    const QPointF pos(x, y);
    const Qt::MouseButton button = type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton;
    const Qt::MouseButtons buttons = m_isMousePressed ? Qt::LeftButton : Qt::NoButton;

    QMouseEvent event(static_cast<QEvent::Type>(type), pos, window->mapToGlobal(pos), button, buttons, Qt::NoModifier);
    QCoreApplication::sendEvent(window, &event);
}

void AutobotApi::startFrameTiming()
{
    m_frameTiming.start(qobject_cast<QQuickWindow*>(mainWindow()->qWindow()));
}

bool AutobotApi::stopFrameTiming(const QString& name, const QString& csvPath)
{
    return m_frameTiming.stop(name, csvPath);
}
