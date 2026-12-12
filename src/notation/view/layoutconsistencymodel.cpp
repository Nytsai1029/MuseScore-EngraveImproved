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
#include "layoutconsistencymodel.h"

#include <cmath>

#include <QVariantMap>

#include "translation.h"

#include "engraving/dom/excerpt.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/measurebase.h"
#include "engraving/dom/mscore.h"
#include "engraving/dom/page.h"
#include "engraving/dom/score.h"
#include "engraving/dom/system.h"

using namespace mu::notation;
using namespace mu::engraving;

namespace {
QString formatTwoDecimals(double value)
{
    return QString::number(value, 'f', 2);
}

QString formatSavedProgram(const LayoutFingerprintReport& report)
{
    const QString version = report.savedProgramVersion.toQString();
    const QString revision = report.savedProgramRevision.toQString();
    if (!version.isEmpty() && !revision.isEmpty()) {
        return QString("%1 (%2)").arg(version, revision);
    }
    if (!version.isEmpty()) {
        return version;
    }
    return revision;
}

bool isWholeScoreKind(LayoutDifference::Kind kind)
{
    using Kind = LayoutDifference::Kind;
    return kind == Kind::Spatium || kind == Kind::PageCount || kind == Kind::MeasureCount;
}
}

LayoutConsistencyModel::LayoutConsistencyModel(QObject* parent)
    : QObject(parent), muse::Injectable(muse::iocCtxForQmlObject(this))
{
}

bool LayoutConsistencyModel::hasDifferences() const
{
    return m_differenceCount > 0;
}

int LayoutConsistencyModel::differenceCount() const
{
    return m_differenceCount;
}

bool LayoutConsistencyModel::isSameProgram() const
{
    return m_isSameProgram;
}

QString LayoutConsistencyModel::savedProgram() const
{
    return m_savedProgram;
}

bool LayoutConsistencyModel::isDismissed() const
{
    return m_currentScore && m_dismissedScores.count(m_currentScore) > 0;
}

QVariantList LayoutConsistencyModel::differences() const
{
    return m_differences;
}

void LayoutConsistencyModel::load()
{
    if (globalContext()) {
        globalContext()->currentNotationChanged().onNotify(this, [this]() {
            onCurrentNotationChanged();
        });
    }

    onCurrentNotationChanged();
}

void LayoutConsistencyModel::onCurrentNotationChanged()
{
    m_reportReceiver.disconnectAll();

    INotationPtr notation = globalContext() ? globalContext()->currentNotation() : nullptr;
    Score* score = notation && notation->elements() ? notation->elements()->msScore() : nullptr;
    MasterScore* masterScore = score ? score->masterScore() : nullptr;

    if (masterScore) {
        masterScore->layoutFingerprintReportChanged().onNotify(&m_reportReceiver, [this]() {
            onReportChanged();
        });
    }

    refreshFromCurrentNotation();
}

void LayoutConsistencyModel::onReportChanged()
{
    INotationPtr notation = globalContext() ? globalContext()->currentNotation() : nullptr;
    Score* score = notation && notation->elements() ? notation->elements()->msScore() : nullptr;
    MasterScore* masterScore = score ? score->masterScore() : nullptr;

    //! NOTE A fresh fingerprint report (e.g. score reloaded) supersedes any earlier session dismissal
    if (masterScore) {
        m_dismissedScores.erase(masterScore);
        for (Excerpt* excerpt : masterScore->excerpts()) {
            if (excerpt && excerpt->excerptScore()) {
                m_dismissedScores.erase(excerpt->excerptScore());
            }
        }
    } else if (score) {
        m_dismissedScores.erase(score);
    }

    refreshFromCurrentNotation();
}

void LayoutConsistencyModel::refreshFromCurrentNotation()
{
    INotationPtr notation = globalContext() ? globalContext()->currentNotation() : nullptr;
    Score* score = notation && notation->elements() ? notation->elements()->msScore() : nullptr;
    MasterScore* masterScore = score ? score->masterScore() : nullptr;

    if (!score || !masterScore) {
        clearState();
        emit stateChanged();
        return;
    }

    updateFromReport(masterScore->layoutFingerprintReport(), score);
}

void LayoutConsistencyModel::clearState()
{
    m_currentScore = nullptr;
    m_differenceCount = 0;
    m_isSameProgram = false;
    m_savedProgram.clear();
    m_differences.clear();
    m_entries.clear();
}

void LayoutConsistencyModel::updateFromReport(const LayoutFingerprintReport& report, Score* score)
{
    clearState();
    m_currentScore = score;
    m_isSameProgram = report.sameProgram;
    m_savedProgram = formatSavedProgram(report);

    muse::String shownPart;
    if (score && !score->isMaster()) {
        Excerpt* excerpt = score->excerpt();
        if (!excerpt || !excerpt->hasFileName()) {
            emit stateChanged();
            return;
        }
        shownPart = excerpt->fileName();
    }

    for (const LayoutDifference& diff : report.differences) {
        if (diff.part != shownPart) {
            continue;
        }

        ++m_differenceCount;
        if (m_entries.size() >= MAX_DISPLAYED_DIFFERENCES) {
            continue;
        }

        const bool canLocate = !isWholeScoreKind(diff.kind)
                               && (score ? findLocateTarget(score, diff) != nullptr
                                         : (diff.measure >= 0 || diff.system >= 0));

        QVariantMap item;
        item.insert(QStringLiteral("title"), formatPlace(score, diff));
        item.insert(QStringLiteral("detail"), formatDetail(diff));
        item.insert(QStringLiteral("canLocate"), canLocate);

        m_differences.append(item);
        m_entries.push_back({ diff, canLocate });
    }

    emit stateChanged();
}

void LayoutConsistencyModel::locate(int index)
{
    if (index < 0 || static_cast<size_t>(index) >= m_entries.size()) {
        return;
    }

    const Entry& entry = m_entries[static_cast<size_t>(index)];
    if (!entry.canLocate || !m_currentScore) {
        return;
    }

    INotationPtr notation = globalContext() ? globalContext()->currentNotation() : nullptr;
    INotationInteractionPtr interaction = notation ? notation->interaction() : nullptr;
    if (!interaction) {
        return;
    }

    MeasureBase* target = findLocateTarget(m_currentScore, entry.difference);
    if (!target) {
        return;
    }

    staff_idx_t staffIdx = 0;
    if (entry.difference.staff >= 0 && static_cast<size_t>(entry.difference.staff) < m_currentScore->nstaves()) {
        staffIdx = static_cast<staff_idx_t>(entry.difference.staff);
    }

    interaction->select({ target }, SelectType::SINGLE, staffIdx);
    interaction->showItem(target, static_cast<int>(staffIdx));
}

void LayoutConsistencyModel::dismiss()
{
    if (!m_currentScore || m_dismissedScores.count(m_currentScore) > 0) {
        return;
    }

    m_dismissedScores.insert(m_currentScore);
    emit stateChanged();
}

MeasureBase* LayoutConsistencyModel::findLocateTarget(Score* score, const LayoutDifference& difference)
{
    if (!score || isWholeScoreKind(difference.kind)) {
        return nullptr;
    }

    if (difference.measure >= 0) {
        int measureIndex = 0;
        for (const Page* page : score->pages()) {
            for (const System* system : page->systems()) {
                for (MeasureBase* measure : system->measures()) {
                    if (measureIndex == difference.measure) {
                        return measure;
                    }
                    ++measureIndex;
                }
            }
        }
    }

    if (difference.system >= 0) {
        int systemIndex = 0;
        for (const Page* page : score->pages()) {
            for (const System* system : page->systems()) {
                if (systemIndex == difference.system) {
                    for (MeasureBase* measure : system->measures()) {
                        if (measure->isMeasure()) {
                            return measure;
                        }
                    }
                    return system->measures().empty() ? nullptr : system->measures().front();
                }
                ++systemIndex;
            }
        }
    }

    return nullptr;
}

int LayoutConsistencyModel::systemNumberOnPage(const Score* score, int pageIndex, int scoreSystemIndex)
{
    if (score && pageIndex >= 0 && static_cast<size_t>(pageIndex) < score->pages().size() && scoreSystemIndex >= 0) {
        int beforePage = 0;
        for (int p = 0; p < pageIndex; ++p) {
            beforePage += static_cast<int>(score->pages().at(static_cast<size_t>(p))->systems().size());
        }
        const int onPage = scoreSystemIndex - beforePage;
        const int onThisPage = static_cast<int>(score->pages().at(static_cast<size_t>(pageIndex))->systems().size());
        if (onPage >= 0 && onPage < onThisPage) {
            return onPage + 1;
        }
    }

    return scoreSystemIndex + 1;
}

QString LayoutConsistencyModel::formatSystemPlace(const Score* score, const LayoutDifference& difference)
{
    if (difference.page >= 0 && difference.system >= 0) {
        return muse::qtrc("notation/layoutconsistency", "Page %1, system %2")
               .arg(difference.page + 1)
               .arg(systemNumberOnPage(score, difference.page, difference.system));
    }
    if (difference.page >= 0) {
        return muse::qtrc("notation/layoutconsistency", "Page %1").arg(difference.page + 1);
    }
    if (difference.system >= 0) {
        return muse::qtrc("notation/layoutconsistency", "System %1").arg(difference.system + 1);
    }
    return QString();
}

QString LayoutConsistencyModel::formatPlace(const Score* score, const LayoutDifference& difference)
{
    using Kind = LayoutDifference::Kind;

    if (isWholeScoreKind(difference.kind)) {
        return QString();
    }

    switch (difference.kind) {
    case Kind::SystemBreak:
    case Kind::MeasurePosition:
    case Kind::MeasureWidth:
    case Kind::MeasureContent:
        if (difference.page >= 0 && difference.measureNumber > 0) {
            return muse::qtrc("notation/layoutconsistency", "Page %1, measure %2")
                   .arg(difference.page + 1)
                   .arg(difference.measureNumber);
        }
        if (difference.measureNumber > 0) {
            return muse::qtrc("notation/layoutconsistency", "Measure %1").arg(difference.measureNumber);
        }
        return formatSystemPlace(score, difference);
    default:
        return formatSystemPlace(score, difference);
    }
}

QString LayoutConsistencyModel::formatDetail(const LayoutDifference& difference)
{
    using Kind = LayoutDifference::Kind;

    switch (difference.kind) {
    case Kind::Spatium:
        return muse::qtrc("notation/layoutconsistency", "Staff space was %1 mm, is %2 mm")
               .arg(formatTwoDecimals(difference.saved / DPMM), formatTwoDecimals(difference.current / DPMM));
    case Kind::PageCount:
        return muse::qtrc("notation/layoutconsistency", "Page count was %1, is %2")
               .arg(qRound(difference.saved))
               .arg(qRound(difference.current));
    case Kind::MeasureCount:
        return muse::qtrc("notation/layoutconsistency", "Measure count was %1, is %2")
               .arg(qRound(difference.saved))
               .arg(qRound(difference.current));
    case Kind::SystemBreak:
        return difference.current > 0.5
               ? muse::qtrc("notation/layoutconsistency", "A system begins here now")
               : muse::qtrc("notation/layoutconsistency", "A system no longer begins here");
    case Kind::PageBreak:
        return muse::qtrc("notation/layoutconsistency", "This system was on page %1, is on page %2")
               .arg(qRound(difference.saved) + 1)
               .arg(qRound(difference.current) + 1);
    case Kind::SystemPosition:
        return muse::qtrc("notation/layoutconsistency", "System position was %1 sp, is %2 sp")
               .arg(formatTwoDecimals(difference.saved), formatTwoDecimals(difference.current));
    case Kind::SystemHeight:
        return muse::qtrc("notation/layoutconsistency", "System height was %1 sp, is %2 sp")
               .arg(formatTwoDecimals(difference.saved), formatTwoDecimals(difference.current));
    case Kind::StaffPosition: {
        const int staffNumber = difference.staff >= 0 ? difference.staff + 1 : 1;
        if (std::isnan(difference.saved) && !std::isnan(difference.current)) {
            return muse::qtrc("notation/layoutconsistency", "Staff %1 is shown now").arg(staffNumber);
        }
        if (!std::isnan(difference.saved) && std::isnan(difference.current)) {
            return muse::qtrc("notation/layoutconsistency", "Staff %1 is hidden now").arg(staffNumber);
        }
        return muse::qtrc("notation/layoutconsistency", "Staff %1 moved by %2 sp")
               .arg(staffNumber)
               .arg(formatTwoDecimals(std::abs(difference.current - difference.saved)));
    }
    case Kind::MeasurePosition:
        return muse::qtrc("notation/layoutconsistency", "Measure position was %1 sp, is %2 sp")
               .arg(formatTwoDecimals(difference.saved), formatTwoDecimals(difference.current));
    case Kind::MeasureWidth:
        return muse::qtrc("notation/layoutconsistency", "Measure width was %1 sp, is %2 sp")
               .arg(formatTwoDecimals(difference.saved), formatTwoDecimals(difference.current));
    case Kind::MeasureContent:
        return muse::qtrc("notation/layoutconsistency", "Something in this measure stands or is shaped differently");
    case Kind::SystemContent:
        return muse::qtrc("notation/layoutconsistency",
                          "A slur, tie, line or bracket of this system stands or is shaped differently");
    }

    return QString();
}
