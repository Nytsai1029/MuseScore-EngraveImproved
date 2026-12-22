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
#pragma once

#include "modularity/ioc.h"
#include "project/iprojectcreator.h"
#include "notation/view/abstractnotationpaintview.h"

#include "newscoremodel.h"

namespace mu::project {
//! NOTE The first page of a score which is not created yet. The score is really made from the options,
//! by the same code as in NewScoreModel::createScore, but it does not become the current project
class NewScorePaintView : public notation::AbstractNotationPaintView
{
    Q_OBJECT

    Q_PROPERTY(mu::project::NewScoreModel * model READ model WRITE setModel NOTIFY modelChanged)

    INJECT(IProjectCreator, projectCreator)

public:
    explicit NewScorePaintView(QQuickItem* parent = nullptr);
    ~NewScorePaintView() override;

    NewScoreModel* model() const;
    void setModel(NewScoreModel* model);

    Q_INVOKABLE void showScore(const QVariant& info);

signals:
    void modelChanged();

private slots:
    void onViewSizeChanged() override;

private:
    void onNotationSetup() override;

    muse::RectF firstPageRect() const;
    void fitFirstPage();

    NewScoreModel* m_model = nullptr;
    INotationProjectPtr m_project = nullptr;
    muse::SizeF m_fittedPageSize;
    bool m_isLoaded = false;
};
}
