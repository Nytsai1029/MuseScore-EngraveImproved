/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited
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

#include <unordered_set>
#include <vector>

#include <QObject>
#include <QString>
#include <QVariantList>

#include "async/asyncable.h"
#include "modularity/ioc.h"

#include "context/iglobalcontext.h"
#include "engraving/infrastructure/layoutfingerprint.h"

namespace mu::engraving {
class MeasureBase;
class Score;
}

namespace mu::notation {
//! NOTE Exposes the post-load layout fingerprint report of the currently shown score (master or part)
//! to the Atelier status bar, formatting each difference and locating it in the current layout.
class LayoutConsistencyModel : public QObject, public muse::Injectable, public muse::async::Asyncable
{
    Q_OBJECT

    Q_PROPERTY(bool hasDifferences READ hasDifferences NOTIFY stateChanged)
    Q_PROPERTY(int differenceCount READ differenceCount NOTIFY stateChanged)
    Q_PROPERTY(bool isSameProgram READ isSameProgram NOTIFY stateChanged)
    Q_PROPERTY(QString savedProgram READ savedProgram NOTIFY stateChanged)
    Q_PROPERTY(bool isDismissed READ isDismissed NOTIFY stateChanged)
    Q_PROPERTY(QVariantList differences READ differences NOTIFY stateChanged)

    muse::Inject<context::IGlobalContext> globalContext = { this };

public:
    static constexpr size_t MAX_DISPLAYED_DIFFERENCES = 200;

    explicit LayoutConsistencyModel(QObject* parent = nullptr);

    bool hasDifferences() const;
    int differenceCount() const;
    bool isSameProgram() const;
    QString savedProgram() const;
    bool isDismissed() const;
    QVariantList differences() const;

    Q_INVOKABLE void load();
    Q_INVOKABLE void locate(int index);
    Q_INVOKABLE void dismiss();

    void updateFromReport(const engraving::LayoutFingerprintReport& report, engraving::Score* score);

signals:
    void stateChanged();

private:
    struct Entry
    {
        engraving::LayoutDifference difference;
        bool canLocate = false;
    };

    void onCurrentNotationChanged();
    void onReportChanged();
    void refreshFromCurrentNotation();
    void clearState();

    static engraving::MeasureBase* findLocateTarget(engraving::Score* score,
                                                    const engraving::LayoutDifference& difference);
    static int systemNumberOnPage(const engraving::Score* score, int pageIndex, int scoreSystemIndex);
    static QString formatPlace(const engraving::Score* score, const engraving::LayoutDifference& difference);
    static QString formatSystemPlace(const engraving::Score* score, const engraving::LayoutDifference& difference);
    static QString formatDetail(const engraving::LayoutDifference& difference);

    muse::async::Asyncable m_reportReceiver;
    engraving::Score* m_currentScore = nullptr;

    int m_differenceCount = 0;
    bool m_isSameProgram = false;
    QString m_savedProgram;
    QVariantList m_differences;
    std::vector<Entry> m_entries;
    std::unordered_set<const engraving::Score*> m_dismissedScores;
};
}
