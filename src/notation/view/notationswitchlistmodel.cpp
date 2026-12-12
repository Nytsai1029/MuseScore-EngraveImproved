/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited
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

#include "notationswitchlistmodel.h"

#include "containers.h"
#include "log.h"
#include "translation.h"

using namespace mu::notation;
using namespace mu::project;

NotationSwitchListModel::NotationSwitchListModel(QObject* parent)
    : QAbstractListModel(parent), muse::Injectable(muse::iocCtxForQmlObject(this))
{
    m_notationChangedReceiver = std::make_unique<muse::async::Asyncable>();
}

bool NotationSwitchListModel::includeAllParts() const
{
    return m_includeAllParts;
}

void NotationSwitchListModel::setIncludeAllParts(bool include)
{
    if (m_includeAllParts == include) {
        return;
    }

    m_includeAllParts = include;
    emit includeAllPartsChanged();

    if (m_loaded) {
        onCurrentProjectChanged();
    }
}

void NotationSwitchListModel::load()
{
    TRACEFUNC;

    m_loaded = true;

    onCurrentProjectChanged();
    context()->currentProjectChanged().onNotify(m_notationChangedReceiver.get(), [this]() {
        onCurrentProjectChanged();
    });

    onCurrentNotationChanged();
    context()->currentNotationChanged().onNotify(m_notationChangedReceiver.get(), [this]() {
        onCurrentNotationChanged();
    });
}

void NotationSwitchListModel::onCurrentProjectChanged()
{
    disconnectAll();

    loadNotations();

    INotationProjectPtr project = context()->currentProject();
    if (!project) {
        return;
    }

    project->masterNotation()->excerptsChanged().onNotify(this, [this]() {
        loadNotations();
    });

    if (m_includeAllParts && project->masterNotation()->parts()) {
        project->masterNotation()->parts()->partsChanged().onNotify(this, [this]() {
            loadNotations();
        });
    }

    listenProjectSavingStatusChanged();
}

void NotationSwitchListModel::onCurrentNotationChanged()
{
    INotationPtr notation = context()->currentNotation();
    if (!notation) {
        return;
    }

    int currentNotationIndex = m_notations.indexOf(notation);
    emit currentNotationIndexChanged(currentNotationIndex);
}

void NotationSwitchListModel::loadNotations()
{
    TRACEFUNC;

    beginResetModel();
    m_notations.clear();
    m_excerpts.clear();

    IMasterNotationPtr masterNotation = currentMasterNotation();
    if (!masterNotation) {
        endResetModel();
        return;
    }

    m_notations << masterNotation->notation();
    m_excerpts << nullptr;

    if (m_includeAllParts) {
        ExcerptNotationList excerpts = masterNotation->excerpts();
        const ExcerptNotationList& potentialExcerpts = masterNotation->potentialExcerpts();
        excerpts.insert(excerpts.end(), potentialExcerpts.begin(), potentialExcerpts.end());
        masterNotation->sortExcerpts(excerpts);

        for (const IExcerptNotationPtr& excerpt : excerpts) {
            if (!excerpt || !excerpt->notation()) {
                continue;
            }
            m_notations << excerpt->notation();
            m_excerpts << excerpt;
            listenExcerptNotationTitleChanged(excerpt);
        }
    } else {
        listenNotationOpeningStatus(masterNotation->notation());

        for (const IExcerptNotationPtr& excerpt: masterNotation->excerpts()) {
            if (excerpt->notation()->isOpen()) {
                m_notations << excerpt->notation();
                m_excerpts << excerpt;
            }

            listenNotationOpeningStatus(excerpt->notation());
            listenExcerptNotationTitleChanged(excerpt);
        }
    }

    endResetModel();

    if (!m_notations.contains(context()->currentNotation())) {
        constexpr int MASTER_NOTATION_INDEX = 0;
        setCurrentNotation(MASTER_NOTATION_INDEX);
    } else {
        onCurrentNotationChanged();
    }
}

void NotationSwitchListModel::listenNotationOpeningStatus(INotationPtr notation)
{
    INotationWeakPtr weakNotationPtr = notation;

    notation->openChanged().onNotify(this, [this, weakNotationPtr]() {
        INotationPtr notation = weakNotationPtr.lock();
        if (!notation) {
            return;
        }

        if (notation->isOpen()) {
            if (m_notations.contains(notation)) {
                return;
            }

            beginInsertRows(QModelIndex(), m_notations.size(), m_notations.size());
            m_notations << notation;
            endInsertRows();
        } else {
            int notationIndex = m_notations.indexOf(notation);
            beginRemoveRows(QModelIndex(), notationIndex, notationIndex);
            m_notations.removeAt(notationIndex);
            endRemoveRows();
        }
    });
}

void NotationSwitchListModel::listenExcerptNotationTitleChanged(IExcerptNotationPtr excerptNotation)
{
    INotationWeakPtr weakNotationPtr = excerptNotation->notation();

    excerptNotation->nameChanged().onNotify(this, [this, weakNotationPtr]() {
        INotationPtr notation = weakNotationPtr.lock();
        if (!notation) {
            return;
        }

        int index = m_notations.indexOf(notation);
        QModelIndex modelIndex = this->index(index);
        emit dataChanged(modelIndex, modelIndex, { RoleTitle });
    });
}

void NotationSwitchListModel::listenProjectSavingStatusChanged()
{
    INotationProjectPtr currentProject = context()->currentProject();
    if (!currentProject) {
        return;
    }

    currentProject->needSave().notification.onNotify(this, [this]() {
        INotationProjectPtr project = context()->currentProject();
        if (!project) {
            return;
        }

        int index = m_notations.indexOf(project->masterNotation()->notation());
        QModelIndex modelIndex = this->index(index);
        emit dataChanged(modelIndex, modelIndex, { RoleNeedSave });
    });

    currentProject->displayNameChanged().onNotify(this, [this]() {
        INotationProjectPtr project = context()->currentProject();
        if (!project) {
            return;
        }

        int index = m_notations.indexOf(project->masterNotation()->notation());
        QModelIndex modelIndex = this->index(index);
        emit dataChanged(modelIndex, modelIndex, { RoleTitle });
    });
}

INotationPtr NotationSwitchListModel::currentNotation() const
{
    return context()->currentNotation();
}

IMasterNotationPtr NotationSwitchListModel::currentMasterNotation() const
{
    return context()->currentMasterNotation();
}

QVariant NotationSwitchListModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid()) {
        return QVariant();
    }

    INotationPtr notation = m_notations[index.row()];

    switch (role) {
    case RoleTitle: return QVariant::fromValue(notation->name());
    case RoleNeedSave: {
        bool needSave = context()->currentProject()->needSave().val && isMasterNotation(notation);
        return QVariant::fromValue(needSave);
    }
    }

    return QVariant();
}

int NotationSwitchListModel::rowCount(const QModelIndex&) const
{
    return m_notations.size();
}

QHash<int, QByteArray> NotationSwitchListModel::roleNames() const
{
    static const QHash<int, QByteArray> roles {
        { RoleTitle, "title" },
        { RoleNeedSave, "needSave" }
    };

    return roles;
}

INotationPtr NotationSwitchListModel::ensureNotationOpen(int index)
{
    if (!isIndexValid(index)) {
        return nullptr;
    }

    INotationPtr targetNotation = m_notations[index];
    if (!m_includeAllParts || index == 0) {
        return targetNotation;
    }

    IMasterNotationPtr masterNotation = currentMasterNotation();
    if (!masterNotation) {
        return nullptr;
    }

    IExcerptNotationPtr excerpt = (index < m_excerpts.size()) ? m_excerpts[index] : nullptr;
    if (!excerpt) {
        return targetNotation;
    }

    ExcerptNotationList newExcerpts = masterNotation->excerpts();
    if (!muse::contains(newExcerpts, excerpt)) {
        newExcerpts.push_back(excerpt);
        masterNotation->setExcerpts(newExcerpts);
    }

    if (!targetNotation->isOpen()) {
        masterNotation->setExcerptIsOpen(targetNotation, true);
    }

    return targetNotation;
}

void NotationSwitchListModel::setCurrentNotation(int index)
{
    INotationPtr target = ensureNotationOpen(index);
    if (!target) {
        return;
    }

    context()->setCurrentNotation(target);
}

QVariantMap NotationSwitchListModel::preparePartWindow(int index)
{
    QVariantMap result;
    result.insert(QStringLiteral("valid"), false);

    INotationPtr target = ensureNotationOpen(index);
    if (!target) {
        return result;
    }

    const QString title = isMasterNotation(target)
                          ? muse::qtrc("engraving", "Full score")
                          : target->name();

    result.insert(QStringLiteral("valid"), true);
    result.insert(QStringLiteral("key"), QString::number(reinterpret_cast<quintptr>(target.get()), 16));
    result.insert(QStringLiteral("title"), title);
    result.insert(QStringLiteral("notation"), QVariant::fromValue(INotationWeakPtr(target)));
    return result;
}

void NotationSwitchListModel::closeNotation(int index)
{
    if (!isIndexValid(index)) {
        return;
    }

    INotationPtr notation = m_notations[index];

    if (isMasterNotation(notation)) {
        dispatcher()->dispatch("file-close");
    } else {
        if (notation == currentNotation()) {
            // Set new current notation
            context()->setCurrentNotation(m_notations[std::max(0, index - 1)]);
        }
        currentMasterNotation()->setExcerptIsOpen(notation, false);
    }
}

void NotationSwitchListModel::closeOtherNotations(int index)
{
    if (!isIndexValid(index)) {
        return;
    }

    INotationPtr notationToKeepOpen = m_notations[index];
    context()->setCurrentNotation(notationToKeepOpen);

    // Copy the list to avoid modifying it while iterating
    QList<INotationPtr> notations = m_notations;

    for (const INotationPtr& notation : notations) {
        if (!isMasterNotation(notation) && notation != notationToKeepOpen) {
            currentMasterNotation()->setExcerptIsOpen(notation, false);
        }
    }
}

void NotationSwitchListModel::closeAllNotations()
{
    dispatcher()->dispatch("file-close");
}

QVariantList NotationSwitchListModel::contextMenuItems(int index) const
{
    if (!isIndexValid(index)) {
        return {};
    }

    QVariantList result {
        QVariantMap { { "id", "close-tab" }, { "title", muse::qtrc("notation", "Close tab") } },
    };

    bool canCloseOtherTabs = rowCount() > 2 || (rowCount() == 2 && isMasterNotation(m_notations[index]));
    if (canCloseOtherTabs) {
        result << QVariantMap { { "id", "close-other-tabs" }, { "title", muse::qtrc("notation", "Close other tabs") } };
    }

    bool canCloseAllTabs = rowCount() > 1;
    if (canCloseAllTabs) {
        result << QVariantMap { { "id", "close-all-tabs" }, { "title", muse::qtrc("notation", "Close all tabs") } };
    }

    return result;
}

void NotationSwitchListModel::handleContextMenuItem(int index, const QString& itemId)
{
    if (itemId == "close-tab") {
        closeNotation(index);
    } else if (itemId == "close-other-tabs") {
        closeOtherNotations(index);
    } else if (itemId == "close-all-tabs") {
        closeAllNotations();
    }
}

bool NotationSwitchListModel::isIndexValid(int index) const
{
    return index >= 0 && index < m_notations.size();
}

bool NotationSwitchListModel::isMasterNotation(const INotationPtr notation) const
{
    return currentMasterNotation()->notation() == notation;
}
