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
#include "newscorepaintview.h"

#include "engraving/dom/page.h"
#include "notation/imasternotation.h"
#include "notation/inotationelements.h"

#include "log.h"

using namespace mu::project;
using namespace mu::notation;
using namespace muse;

NewScorePaintView::NewScorePaintView(QQuickItem* parent)
    : AbstractNotationPaintView(parent)
{
    setReadonly(true);
}

NewScorePaintView::~NewScorePaintView()
{
    setNotation(nullptr);
}

NewScoreModel* NewScorePaintView::model() const
{
    return m_model;
}

void NewScorePaintView::setModel(NewScoreModel* model)
{
    if (m_model == model) {
        return;
    }

    m_model = model;
    emit modelChanged();
}

void NewScorePaintView::showScore(const QVariant& info)
{
    TRACEFUNC;

    if (!m_model) {
        return;
    }

    INotationProjectPtr project = projectCreator()->newProject(iocContext());
    const Ret ret = project->createNew(m_model->parseOptions(info.toMap()));
    if (!ret) {
        LOGE() << ret.toString();
        return;
    }

    if (!m_isLoaded) {
        m_isLoaded = true;
        load();
    }

    setNotation(project->masterNotation()->notation());
    m_project = project; // the notation of the previous one is not shown any more
    invalidateScoreCache();

    //! NOTE What the user has zoomed to stays, as long as the page has the same size
    if (firstPageRect().size() != m_fittedPageSize) {
        fitFirstPage();
    }

    scheduleRedraw();
}

void NewScorePaintView::onViewSizeChanged()
{
    fitFirstPage();
}

void NewScorePaintView::onNotationSetup()
{
    //! NOTE The current notation of the app is not shown here, see `showScore`
}

RectF NewScorePaintView::firstPageRect() const
{
    if (!notation() || notation()->elements()->pages().empty()) {
        return RectF();
    }

    const Page* page = notation()->elements()->pages().front();
    return page->ldata()->bbox().translated(page->pos());
}

void NewScorePaintView::fitFirstPage()
{
    constexpr qreal MARGIN = 28.0;

    const RectF page = firstPageRect();
    const qreal availableWidth = width() - 2 * MARGIN;
    const qreal availableHeight = height() - 2 * MARGIN;

    if (page.isEmpty() || availableWidth <= 0 || availableHeight <= 0) {
        return;
    }

    const qreal scaling = std::min(availableWidth / page.width(), availableHeight / page.height());

    setScaling(scaling, PointF());
    moveCanvasToPosition(PointF(page.center().x() - width() / scaling / 2, page.center().y() - height() / scaling / 2));

    m_fittedPageSize = page.size();
}
