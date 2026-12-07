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
#include "pagesettingsmodel.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <unordered_map>
#include <utility>

#include <QPageSize>
#include <QVariantMap>

#include "engraving/dom/excerpt.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/mscore.h"
#include "engraving/dom/page.h"
#include "engraving/style/pagestyle.h"
#include "translation.h"
#include "types/translatablestring.h"

#include "notation/inotationelements.h"
#include "notation/inotationstyle.h"
#include "notation/internal/inotationundostack.h"

#include "log.h"

using namespace mu::notation;
using namespace mu::engraving;

namespace {
constexpr double MIN_PAGE_SIZE_IN = 2.0;          // 50.8 mm
constexpr double MAX_PAGE_SIZE_IN = 78.74;        // ~2000 mm
constexpr double MIN_PRINTABLE_WIDTH_IN = 1.0;    // 25.4 mm
constexpr double MIN_PRINTABLE_HEIGHT_IN = 1.0;   // 25.4 mm
constexpr double MIN_SPATIUM_MM = 0.5;            // 2.0 mm staff height
constexpr double MAX_SPATIUM_MM = 4.0;            // 16.0 mm staff height
constexpr double EPSILON = 1e-4;
constexpr double RASTRAL_MATCH_TOLERANCE_MM = 0.015;

struct RastralPreset {
    int number;
    double staffHeightMm;
};

constexpr std::array<RastralPreset, 9> RASTRAL_PRESETS { {
    { 0, 9.2 },
    { 1, 8.2 },
    { 2, 7.4 },
    { 3, 7.0 },
    { 4, 6.5 },
    { 5, 6.0 },
    { 6, 5.5 },
    { 7, 5.0 },
    { 8, 4.8 }
} };

bool nearlyEqual(double a, double b, double tol = EPSILON)
{
    return std::abs(a - b) <= tol;
}

QString formatPaperPresetName(QPageSize::PageSizeId id)
{
    if (id == QPageSize::Custom) {
        return muse::qtrc("notation/pagesettings", "Custom");
    }

    if (id == QPageSize::ArchA) {
        return muse::qtrc("notation/pagesettings", "Concert (9 × 12 in)");
    }

    return QPageSize::name(id);
}
}

PageSettingsModel::PageSettingsModel(QObject* parent)
    : QObject(parent), muse::Injectable(muse::iocCtxForQmlObject(this))
{
    m_widthIn = 210.0 / INCH;
    m_heightIn = 297.0 / INCH;
    m_oddTopIn = 15.0 / INCH;
    m_oddBottomIn = 15.0 / INCH;
    m_oddLeftIn = 15.0 / INCH;
    m_oddRightIn = 15.0 / INCH;
    m_evenTopIn = m_oddTopIn;
    m_evenBottomIn = m_oddBottomIn;
    m_evenLeftIn = m_oddRightIn;
    m_evenRightIn = m_oddLeftIn;
    m_spatiumPx = 1.75 * DPMM;
}

PageSettingsModel::~PageSettingsModel()
{
    if (isLoaded()) {
        endSession(false);
    }
}

bool PageSettingsModel::isLoaded() const
{
    return m_notation != nullptr;
}

INotationStylePtr PageSettingsModel::style() const
{
    return m_notation ? m_notation->style() : nullptr;
}

Score* PageSettingsModel::msScore() const
{
    return (m_notation && m_notation->elements()) ? m_notation->elements()->msScore() : nullptr;
}

void PageSettingsModel::load()
{
    IF_ASSERT_FAILED(!isLoaded()) {
        return;
    }

    m_notation = globalContext()->currentNotation();
    if (!m_notation) {
        return;
    }

    if (globalConfiguration()) {
        m_metricUnit = globalConfiguration()->metricUnit();
    }

    m_notation->undoStack()->prepareChanges(muse::TranslatableString("undoableAction", "Edit page settings"));

    m_notation->notationChanged().onNotify(this, [this]() {
        emit scoreStatsChanged();
    });

    m_hasPendingStyleSync = false;
    m_hasPendingOffsetSync = false;
    readFromNotation();

    emit loadedChanged();
    emit unitChanged();
    emitAllStateSignals();
}

void PageSettingsModel::readFromNotation()
{
    const INotationStylePtr s = style();
    if (!s) {
        return;
    }

    m_widthIn = std::clamp(s->styleValue(Sid::pageWidth).toDouble(), MIN_PAGE_SIZE_IN, MAX_PAGE_SIZE_IN);
    m_heightIn = std::clamp(s->styleValue(Sid::pageHeight).toDouble(), MIN_PAGE_SIZE_IN, MAX_PAGE_SIZE_IN);
    m_twoSided = s->styleValue(Sid::pageTwosided).toBool();

    const double printableWIn = s->styleValue(Sid::pagePrintableWidth).toDouble();

    m_oddTopIn = std::max(0.0, s->styleValue(Sid::pageOddTopMargin).toDouble());
    m_oddBottomIn = std::max(0.0, s->styleValue(Sid::pageOddBottomMargin).toDouble());
    m_oddLeftIn = std::max(0.0, s->styleValue(Sid::pageOddLeftMargin).toDouble());
    m_oddRightIn = std::max(0.0, m_widthIn - printableWIn - m_oddLeftIn);

    m_evenTopIn = std::max(0.0, s->styleValue(Sid::pageEvenTopMargin).toDouble());
    m_evenBottomIn = std::max(0.0, s->styleValue(Sid::pageEvenBottomMargin).toDouble());

    if (m_twoSided) {
        // Mirror symmetry: odd inner (left) == even inner (right), odd outer (right) == even outer (left)
        m_evenLeftIn = m_oddRightIn;
        m_evenRightIn = m_oddLeftIn;
    } else {
        m_evenLeftIn = m_oddLeftIn;
        m_evenRightIn = m_oddRightIn;
    }

    clampMarginsToPage();

    const double styleSpatium = s->styleValue(Sid::spatium).toDouble();
    m_spatiumPx = styleSpatium > 0.0 ? styleSpatium : (1.75 * DPMM);

    const Score* sc = msScore();
    if (sc) {
        m_firstPageNumber = sc->pageNumberOffset() + 1;
        m_partsCount = sc->masterScore() ? static_cast<int>(sc->masterScore()->excerpts().size()) : 0;
    } else {
        m_firstPageNumber = 1;
        m_partsCount = 0;
    }

    m_linkEvenVertical = nearlyEqual(m_evenTopIn, m_oddTopIn) && nearlyEqual(m_evenBottomIn, m_oddBottomIn);
    m_linkAllMargins = false;
}

void PageSettingsModel::accept()
{
    endSession(true);
}

void PageSettingsModel::reject()
{
    endSession(false);
}

void PageSettingsModel::endSession(bool accepted)
{
    if (!isLoaded()) {
        return;
    }

    if (accepted) {
        if (m_hasPendingStyleSync) {
            writeStyleValuesToNotation();
        }
        if (m_hasPendingOffsetSync) {
            writePageOffsetToNotation();
        }
    }

    const INotationPtr notation = m_notation;
    notation->notationChanged().resetOnNotify(this);
    m_notation = nullptr;
    m_hasPendingStyleSync = false;
    m_hasPendingOffsetSync = false;

    if (accepted) {
        notation->undoStack()->commitChanges();
    } else {
        notation->undoStack()->rollbackChanges();
    }

    if (notation->style()) {
        notation->style()->styleChanged().notify();
    }
    notation->notationChanged().notify();

    emit loadedChanged();
}

bool PageSettingsModel::metricUnit() const
{
    return m_metricUnit;
}

void PageSettingsModel::setMetricUnit(bool metric)
{
    if (m_metricUnit == metric) {
        return;
    }

    m_metricUnit = metric;
    if (globalConfiguration()) {
        globalConfiguration()->setMetricUnit(metric);
    }

    emit unitChanged();
    emit geometryChanged();
    emit spatiumChanged();
    emit marginsChanged();
}

QString PageSettingsModel::unitSuffix() const
{
    return m_metricUnit
           ? muse::qtrc("global", "mm")
           : muse::qtrc("global", "in", "abbreviation of inch");
}

double PageSettingsModel::sizeStep() const
{
    return m_metricUnit ? 1.0 : 0.05;
}

double PageSettingsModel::spatiumStep() const
{
    return m_metricUnit ? 0.05 : 0.002;
}

int PageSettingsModel::sizeDecimals() const
{
    return m_metricUnit ? 1 : 2;
}

int PageSettingsModel::spatiumDecimals() const
{
    return m_metricUnit ? 3 : 4;
}

double PageSettingsModel::toDisplay(double inches) const
{
    return m_metricUnit ? inches * INCH : inches;
}

double PageSettingsModel::fromDisplay(double displayVal) const
{
    return m_metricUnit ? displayVal / INCH : displayVal;
}

double PageSettingsModel::spatiumToDisplay(double spatiumPx) const
{
    return m_metricUnit ? (spatiumPx / DPMM) : (spatiumPx / DPI);
}

double PageSettingsModel::spatiumFromDisplay(double displayVal) const
{
    return m_metricUnit ? (displayVal * DPMM) : (displayVal * DPI);
}

int PageSettingsModel::pageSizeId() const
{
    return static_cast<int>(QPageSize::id(QSizeF(m_widthIn, m_heightIn),
                                          QPageSize::Inch,
                                          QPageSize::FuzzyOrientationMatch));
}

void PageSettingsModel::setPageSizeId(int sizeId)
{
    if (!isLoaded()) {
        return;
    }

    const auto id = static_cast<QPageSize::PageSizeId>(sizeId);
    if (id == QPageSize::Custom) {
        return;
    }

    const QSizeF sz = QPageSize::size(id, QPageSize::Inch);
    if (!sz.isValid() || sz.width() <= 0.0 || sz.height() <= 0.0) {
        return;
    }

    const bool isLand = landscape();
    const double newWidthIn = isLand ? std::max(sz.width(), sz.height()) : std::min(sz.width(), sz.height());
    const double newHeightIn = isLand ? std::min(sz.width(), sz.height()) : std::max(sz.width(), sz.height());

    if (nearlyEqual(newWidthIn, m_widthIn) && nearlyEqual(newHeightIn, m_heightIn)) {
        return;
    }

    m_widthIn = std::clamp(newWidthIn, MIN_PAGE_SIZE_IN, MAX_PAGE_SIZE_IN);
    m_heightIn = std::clamp(newHeightIn, MIN_PAGE_SIZE_IN, MAX_PAGE_SIZE_IN);
    clampMarginsToPage();

    if (m_liveScoreSync) {
        writeStyleValuesToNotation();
    } else {
        m_hasPendingStyleSync = true;
    }

    emit geometryChanged();
    emit marginsChanged();
    emit modifiedChanged();
}

QString PageSettingsModel::pageSizeName() const
{
    return formatPaperPresetName(static_cast<QPageSize::PageSizeId>(pageSizeId()));
}

QVariantList PageSettingsModel::commonPageSizes() const
{
    static const std::array<QPageSize::PageSizeId, 6> PRESETS {
        QPageSize::A4,
        QPageSize::Letter,
        QPageSize::B4,
        QPageSize::Tabloid,
        QPageSize::A3,
        QPageSize::ArchA
    };

    QVariantList result;
    for (QPageSize::PageSizeId id : PRESETS) {
        QString shortLabel;
        switch (id) {
        case QPageSize::A4:
            shortLabel = QStringLiteral("A4");
            break;
        case QPageSize::Letter:
            shortLabel = QStringLiteral("Letter");
            break;
        case QPageSize::B4:
            shortLabel = QStringLiteral("B4");
            break;
        case QPageSize::Tabloid:
            shortLabel = QStringLiteral("Tabloid");
            break;
        case QPageSize::A3:
            shortLabel = QStringLiteral("A3");
            break;
        case QPageSize::ArchA:
            shortLabel = muse::qtrc("notation/pagesettings", "Concert");
            break;
        default:
            shortLabel = QPageSize::name(id);
            break;
        }

        const QSizeF szMm = QPageSize::size(id, QPageSize::Millimeter);
        result.append(QVariantMap {
            { "id", static_cast<int>(id) },
            { "title", shortLabel },
            { "fullTitle", formatPaperPresetName(id) },
            { "widthMm", std::round(szMm.width()) },
            { "heightMm", std::round(szMm.height()) }
        });
    }

    return result;
}

QVariantList PageSettingsModel::allPageSizes() const
{
    QVariantList result;
    for (int i = 0; i <= static_cast<int>(QPageSize::LastPageSize); ++i) {
        const auto id = static_cast<QPageSize::PageSizeId>(i);
        const QString title = formatPaperPresetName(id);
        if (title.isEmpty()) {
            continue;
        }

        result.append(QVariantMap {
            { "text", title },
            { "value", i }
        });
    }

    return result;
}

bool PageSettingsModel::landscape() const
{
    return m_widthIn > m_heightIn + EPSILON;
}

void PageSettingsModel::setLandscape(bool isLandscape)
{
    if (!isLoaded() || isLandscape == landscape()) {
        return;
    }

    std::swap(m_widthIn, m_heightIn);
    clampMarginsToPage();

    if (m_liveScoreSync) {
        writeStyleValuesToNotation();
    } else {
        m_hasPendingStyleSync = true;
    }

    emit geometryChanged();
    emit marginsChanged();
    emit modifiedChanged();
}

double PageSettingsModel::pageWidth() const
{
    return toDisplay(m_widthIn);
}

void PageSettingsModel::setPageWidth(double width)
{
    if (!isLoaded()) {
        return;
    }

    const double clampedIn = std::clamp(fromDisplay(width), MIN_PAGE_SIZE_IN, MAX_PAGE_SIZE_IN);
    if (nearlyEqual(clampedIn, m_widthIn)) {
        return;
    }

    m_widthIn = clampedIn;
    clampMarginsToPage();

    if (m_liveScoreSync) {
        writeStyleValuesToNotation();
    } else {
        m_hasPendingStyleSync = true;
    }

    emit geometryChanged();
    emit marginsChanged();
    emit modifiedChanged();
}

double PageSettingsModel::pageHeight() const
{
    return toDisplay(m_heightIn);
}

void PageSettingsModel::setPageHeight(double height)
{
    if (!isLoaded()) {
        return;
    }

    const double clampedIn = std::clamp(fromDisplay(height), MIN_PAGE_SIZE_IN, MAX_PAGE_SIZE_IN);
    if (nearlyEqual(clampedIn, m_heightIn)) {
        return;
    }

    m_heightIn = clampedIn;
    clampMarginsToPage();

    if (m_liveScoreSync) {
        writeStyleValuesToNotation();
    } else {
        m_hasPendingStyleSync = true;
    }

    emit geometryChanged();
    emit marginsChanged();
    emit modifiedChanged();
}

double PageSettingsModel::pageWidthIn() const
{
    return m_widthIn;
}

double PageSettingsModel::pageHeightIn() const
{
    return m_heightIn;
}

double PageSettingsModel::printableWidthIn() const
{
    return std::max(0.0, m_widthIn - m_oddLeftIn - m_oddRightIn);
}

double PageSettingsModel::printableHeightIn() const
{
    return std::max(0.0, m_heightIn - m_oddTopIn - m_oddBottomIn);
}

double PageSettingsModel::printableWidth() const
{
    return toDisplay(printableWidthIn());
}

double PageSettingsModel::printableHeight() const
{
    return toDisplay(printableHeightIn());
}

double PageSettingsModel::printableAreaPercent() const
{
    const double total = m_widthIn * m_heightIn;
    if (total <= 0.0) {
        return 0.0;
    }
    return std::clamp((printableWidthIn() * printableHeightIn()) / total * 100.0, 0.0, 100.0);
}

double PageSettingsModel::minPageSize() const
{
    return toDisplay(MIN_PAGE_SIZE_IN);
}

double PageSettingsModel::maxPageSize() const
{
    return toDisplay(MAX_PAGE_SIZE_IN);
}

double PageSettingsModel::spatium() const
{
    return spatiumToDisplay(m_spatiumPx);
}

void PageSettingsModel::setSpatium(double val)
{
    if (!isLoaded()) {
        return;
    }

    const double rawPx = spatiumFromDisplay(val);
    const double clampedPx = std::clamp(rawPx, MIN_SPATIUM_MM * DPMM, MAX_SPATIUM_MM * DPMM);
    if (nearlyEqual(clampedPx, m_spatiumPx, 1e-3)) {
        return;
    }

    m_spatiumPx = clampedPx;

    if (m_liveScoreSync) {
        writeSingleStyleValue(Sid::spatium, m_spatiumPx);
    } else {
        m_hasPendingStyleSync = true;
    }

    emit spatiumChanged();
    emit modifiedChanged();
}

double PageSettingsModel::spatiumMm() const
{
    return m_spatiumPx / DPMM;
}

void PageSettingsModel::setSpatiumMm(double mm)
{
    if (!isLoaded()) {
        return;
    }

    const double clampedPx = std::clamp(mm, MIN_SPATIUM_MM, MAX_SPATIUM_MM) * DPMM;
    if (nearlyEqual(clampedPx, m_spatiumPx, 1e-3)) {
        return;
    }

    m_spatiumPx = clampedPx;

    if (m_liveScoreSync) {
        writeSingleStyleValue(Sid::spatium, m_spatiumPx);
    } else {
        m_hasPendingStyleSync = true;
    }

    emit spatiumChanged();
    emit modifiedChanged();
}

double PageSettingsModel::minSpatium() const
{
    return m_metricUnit ? MIN_SPATIUM_MM : (MIN_SPATIUM_MM / INCH);
}

double PageSettingsModel::maxSpatium() const
{
    return m_metricUnit ? MAX_SPATIUM_MM : (MAX_SPATIUM_MM / INCH);
}

double PageSettingsModel::staffHeight() const
{
    return spatium() * 4.0;
}

double PageSettingsModel::staffHeightMm() const
{
    return spatiumMm() * 4.0;
}

int PageSettingsModel::activeRastralIndex() const
{
    const double curSpMm = spatiumMm();
    for (size_t i = 0; i < RASTRAL_PRESETS.size(); ++i) {
        const double presetSpMm = RASTRAL_PRESETS[i].staffHeightMm / 4.0;
        if (std::abs(curSpMm - presetSpMm) <= RASTRAL_MATCH_TOLERANCE_MM) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

QVariantList PageSettingsModel::rastralPresets() const
{
    QVariantList result;
    for (const RastralPreset& preset : RASTRAL_PRESETS) {
        const double spMm = preset.staffHeightMm / 4.0;
        result.append(QVariantMap {
            { "number", preset.number },
            { "title", QString::number(preset.number) },
            { "staffHeightMm", preset.staffHeightMm },
            { "spatiumMm", spMm }
        });
    }
    return result;
}

bool PageSettingsModel::twoSided() const
{
    return m_twoSided;
}

void PageSettingsModel::setTwoSided(bool enabled)
{
    if (!isLoaded() || m_twoSided == enabled) {
        return;
    }

    m_twoSided = enabled;
    if (m_twoSided) {
        m_evenLeftIn = m_oddRightIn;
        m_evenRightIn = m_oddLeftIn;
    } else {
        m_evenLeftIn = m_oddLeftIn;
        m_evenRightIn = m_oddRightIn;
        m_evenTopIn = m_oddTopIn;
        m_evenBottomIn = m_oddBottomIn;
        m_linkEvenVertical = true;
    }

    if (m_liveScoreSync) {
        writeStyleValuesToNotation();
    } else {
        m_hasPendingStyleSync = true;
    }

    emit marginsChanged();
    emit marginLinkChanged();
    emit modifiedChanged();
}

bool PageSettingsModel::linkAllMargins() const
{
    return m_linkAllMargins;
}

void PageSettingsModel::setLinkAllMargins(bool linked)
{
    if (m_linkAllMargins == linked) {
        return;
    }

    m_linkAllMargins = linked;
    if (linked) {
        m_linkEvenVertical = true;
        applyEqualMargins(oddTopMargin());
    }

    emit marginLinkChanged();
}

bool PageSettingsModel::linkEvenVertical() const
{
    return m_linkEvenVertical;
}

void PageSettingsModel::setLinkEvenVertical(bool linked)
{
    if (m_linkEvenVertical == linked) {
        return;
    }

    m_linkEvenVertical = linked;
    if (linked && isLoaded()) {
        const bool changed = !nearlyEqual(m_evenTopIn, m_oddTopIn) || !nearlyEqual(m_evenBottomIn, m_oddBottomIn);
        m_evenTopIn = m_oddTopIn;
        m_evenBottomIn = m_oddBottomIn;
        if (changed) {
            if (m_liveScoreSync) {
                writeStyleValuesToNotation();
            } else {
                m_hasPendingStyleSync = true;
            }
            emit marginsChanged();
            emit modifiedChanged();
        }
    }

    emit marginLinkChanged();
}

double PageSettingsModel::oddTopMargin() const { return toDisplay(m_oddTopIn); }
double PageSettingsModel::oddBottomMargin() const { return toDisplay(m_oddBottomIn); }
double PageSettingsModel::oddLeftMargin() const { return toDisplay(m_oddLeftIn); }
double PageSettingsModel::oddRightMargin() const { return toDisplay(m_oddRightIn); }
double PageSettingsModel::evenTopMargin() const { return toDisplay(m_evenTopIn); }
double PageSettingsModel::evenBottomMargin() const { return toDisplay(m_evenBottomIn); }
double PageSettingsModel::evenLeftMargin() const { return toDisplay(m_evenLeftIn); }
double PageSettingsModel::evenRightMargin() const { return toDisplay(m_evenRightIn); }

double PageSettingsModel::oddTopMarginIn() const { return m_oddTopIn; }
double PageSettingsModel::oddBottomMarginIn() const { return m_oddBottomIn; }
double PageSettingsModel::oddLeftMarginIn() const { return m_oddLeftIn; }
double PageSettingsModel::oddRightMarginIn() const { return m_oddRightIn; }
double PageSettingsModel::evenTopMarginIn() const { return m_evenTopIn; }
double PageSettingsModel::evenBottomMarginIn() const { return m_evenBottomIn; }
double PageSettingsModel::evenLeftMarginIn() const { return m_evenLeftIn; }
double PageSettingsModel::evenRightMarginIn() const { return m_evenRightIn; }

double PageSettingsModel::maxHorizontalMargin() const
{
    return toDisplay(std::max(0.0, m_widthIn - MIN_PRINTABLE_WIDTH_IN));
}

double PageSettingsModel::maxVerticalMargin() const
{
    return toDisplay(std::max(0.0, m_heightIn - MIN_PRINTABLE_HEIGHT_IN));
}

void PageSettingsModel::setOddTopMargin(double val)
{
    setMarginIn(QStringLiteral("oddTop"), fromDisplay(val));
}

void PageSettingsModel::setOddBottomMargin(double val)
{
    setMarginIn(QStringLiteral("oddBottom"), fromDisplay(val));
}

void PageSettingsModel::setOddLeftMargin(double val)
{
    setMarginIn(QStringLiteral("oddLeft"), fromDisplay(val));
}

void PageSettingsModel::setOddRightMargin(double val)
{
    setMarginIn(QStringLiteral("oddRight"), fromDisplay(val));
}

void PageSettingsModel::setEvenTopMargin(double val)
{
    setMarginIn(QStringLiteral("evenTop"), fromDisplay(val));
}

void PageSettingsModel::setEvenBottomMargin(double val)
{
    setMarginIn(QStringLiteral("evenBottom"), fromDisplay(val));
}

void PageSettingsModel::setEvenLeftMargin(double val)
{
    setMarginIn(QStringLiteral("evenLeft"), fromDisplay(val));
}

void PageSettingsModel::setEvenRightMargin(double val)
{
    setMarginIn(QStringLiteral("evenRight"), fromDisplay(val));
}

void PageSettingsModel::applyEqualMargins(double margin)
{
    if (!isLoaded()) {
        return;
    }

    const double maxUniformIn = std::max(0.0, std::min((m_widthIn - MIN_PRINTABLE_WIDTH_IN) * 0.5,
                                                       (m_heightIn - MIN_PRINTABLE_HEIGHT_IN) * 0.5));
    const double valIn = std::clamp(fromDisplay(margin), 0.0, maxUniformIn);

    m_oddTopIn = valIn;
    m_oddBottomIn = valIn;
    m_oddLeftIn = valIn;
    m_oddRightIn = valIn;
    m_evenTopIn = valIn;
    m_evenBottomIn = valIn;
    m_evenLeftIn = valIn;
    m_evenRightIn = valIn;

    if (m_liveScoreSync) {
        writeStyleValuesToNotation();
    } else {
        m_hasPendingStyleSync = true;
    }

    emit geometryChanged();
    emit marginsChanged();
    emit modifiedChanged();
}

void PageSettingsModel::setMarginIn(const QString& edge, double inches)
{
    if (!isLoaded()) {
        return;
    }

    if (m_linkAllMargins) {
        applyEqualMargins(toDisplay(inches));
        return;
    }

    const double maxW = std::max(0.0, m_widthIn - MIN_PRINTABLE_WIDTH_IN);
    const double maxH = std::max(0.0, m_heightIn - MIN_PRINTABLE_HEIGHT_IN);

    bool changed = false;

    if (edge == QLatin1String("oddTop")) {
        const double clamped = std::clamp(inches, 0.0, std::max(0.0, maxH - m_oddBottomIn));
        if (!nearlyEqual(clamped, m_oddTopIn)) {
            m_oddTopIn = clamped;
            if (!m_twoSided || m_linkEvenVertical) {
                m_evenTopIn = clamped;
            }
            changed = true;
        }
    } else if (edge == QLatin1String("oddBottom")) {
        const double clamped = std::clamp(inches, 0.0, std::max(0.0, maxH - m_oddTopIn));
        if (!nearlyEqual(clamped, m_oddBottomIn)) {
            m_oddBottomIn = clamped;
            if (!m_twoSided || m_linkEvenVertical) {
                m_evenBottomIn = clamped;
            }
            changed = true;
        }
    } else if (edge == QLatin1String("oddLeft") || (m_twoSided && edge == QLatin1String("evenRight"))) {
        const double clamped = std::clamp(inches, 0.0, std::max(0.0, maxW - m_oddRightIn));
        if (!nearlyEqual(clamped, m_oddLeftIn)) {
            m_oddLeftIn = clamped;
            if (m_twoSided) {
                m_evenRightIn = clamped;
            } else {
                m_evenLeftIn = clamped;
            }
            changed = true;
        }
    } else if (edge == QLatin1String("oddRight") || (m_twoSided && edge == QLatin1String("evenLeft"))) {
        const double clamped = std::clamp(inches, 0.0, std::max(0.0, maxW - m_oddLeftIn));
        if (!nearlyEqual(clamped, m_oddRightIn)) {
            m_oddRightIn = clamped;
            if (m_twoSided) {
                m_evenLeftIn = clamped;
            } else {
                m_evenRightIn = clamped;
            }
            changed = true;
        }
    } else if (edge == QLatin1String("evenTop")) {
        const double clamped = std::clamp(inches, 0.0, std::max(0.0, maxH - m_evenBottomIn));
        if (!nearlyEqual(clamped, m_evenTopIn)) {
            m_evenTopIn = clamped;
            if (!m_twoSided) {
                m_oddTopIn = clamped;
            } else if (m_linkEvenVertical) {
                m_linkEvenVertical = false;
                emit marginLinkChanged();
            }
            changed = true;
        }
    } else if (edge == QLatin1String("evenBottom")) {
        const double clamped = std::clamp(inches, 0.0, std::max(0.0, maxH - m_evenTopIn));
        if (!nearlyEqual(clamped, m_evenBottomIn)) {
            m_evenBottomIn = clamped;
            if (!m_twoSided) {
                m_oddBottomIn = clamped;
            } else if (m_linkEvenVertical) {
                m_linkEvenVertical = false;
                emit marginLinkChanged();
            }
            changed = true;
        }
    } else if (!m_twoSided && edge == QLatin1String("evenLeft")) {
        setMarginIn(QStringLiteral("oddLeft"), inches);
        return;
    } else if (!m_twoSided && edge == QLatin1String("evenRight")) {
        setMarginIn(QStringLiteral("oddRight"), inches);
        return;
    }

    if (!changed) {
        return;
    }

    if (m_liveScoreSync) {
        writeStyleValuesToNotation();
    } else {
        m_hasPendingStyleSync = true;
    }

    emit geometryChanged();
    emit marginsChanged();
    emit modifiedChanged();
}

void PageSettingsModel::clampMarginsToPage()
{
    const double maxW = std::max(0.0, m_widthIn - MIN_PRINTABLE_WIDTH_IN);
    const double maxH = std::max(0.0, m_heightIn - MIN_PRINTABLE_HEIGHT_IN);

    if (m_oddLeftIn + m_oddRightIn > maxW && (m_oddLeftIn + m_oddRightIn) > 0.0) {
        const double scale = maxW / (m_oddLeftIn + m_oddRightIn);
        m_oddLeftIn *= scale;
        m_oddRightIn *= scale;
    }

    if (m_oddTopIn + m_oddBottomIn > maxH && (m_oddTopIn + m_oddBottomIn) > 0.0) {
        const double scale = maxH / (m_oddTopIn + m_oddBottomIn);
        m_oddTopIn *= scale;
        m_oddBottomIn *= scale;
    }

    if (m_evenTopIn + m_evenBottomIn > maxH && (m_evenTopIn + m_evenBottomIn) > 0.0) {
        const double scale = maxH / (m_evenTopIn + m_evenBottomIn);
        m_evenTopIn *= scale;
        m_evenBottomIn *= scale;
    }

    if (m_twoSided) {
        m_evenLeftIn = m_oddRightIn;
        m_evenRightIn = m_oddLeftIn;
    } else {
        m_evenLeftIn = m_oddLeftIn;
        m_evenRightIn = m_oddRightIn;
        m_evenTopIn = m_oddTopIn;
        m_evenBottomIn = m_oddBottomIn;
    }
}

int PageSettingsModel::firstPageNumber() const
{
    return m_firstPageNumber;
}

void PageSettingsModel::setFirstPageNumber(int pageNumber)
{
    if (!isLoaded()) {
        return;
    }

    const int clamped = std::clamp(pageNumber, -99, 999);
    if (clamped == m_firstPageNumber) {
        return;
    }

    m_firstPageNumber = clamped;
    if (m_liveScoreSync) {
        writePageOffsetToNotation();
    } else {
        m_hasPendingOffsetSync = true;
    }

    emit paginationChanged();
    emit modifiedChanged();
}

int PageSettingsModel::pageCount() const
{
    if (!m_notation || !m_notation->elements()) {
        return 0;
    }
    return static_cast<int>(m_notation->elements()->pages().size());
}

int PageSettingsModel::partsCount() const
{
    return m_partsCount;
}

bool PageSettingsModel::hasParts() const
{
    return m_partsCount > 0;
}

bool PageSettingsModel::isModified() const
{
    const INotationStylePtr s = style();
    if (!s) {
        return false;
    }

    if (m_firstPageNumber != 1) {
        return true;
    }

    const auto differsDouble = [&](Sid id, double currentVal, double tol = EPSILON) {
        return !nearlyEqual(currentVal, s->defaultStyleValue(id).toDouble(), tol);
    };

    if (differsDouble(Sid::pageWidth, m_widthIn)
        || differsDouble(Sid::pageHeight, m_heightIn)
        || differsDouble(Sid::pagePrintableWidth, printableWidthIn())
        || differsDouble(Sid::pageOddTopMargin, m_oddTopIn)
        || differsDouble(Sid::pageOddBottomMargin, m_oddBottomIn)
        || differsDouble(Sid::pageOddLeftMargin, m_oddLeftIn)
        || differsDouble(Sid::pageEvenTopMargin, m_evenTopIn)
        || differsDouble(Sid::pageEvenBottomMargin, m_evenBottomIn)
        || differsDouble(Sid::pageEvenLeftMargin, m_evenLeftIn)
        || differsDouble(Sid::spatium, m_spatiumPx, 1e-2)) {
        return true;
    }

    return m_twoSided != s->defaultStyleValue(Sid::pageTwosided).toBool();
}

bool PageSettingsModel::liveScoreSync() const
{
    return m_liveScoreSync;
}

void PageSettingsModel::setLiveScoreSync(bool enabled)
{
    if (m_liveScoreSync == enabled) {
        return;
    }

    m_liveScoreSync = enabled;
    if (enabled && isLoaded()) {
        if (m_hasPendingStyleSync) {
            writeStyleValuesToNotation();
        }
        if (m_hasPendingOffsetSync) {
            writePageOffsetToNotation();
        }
    }

    emit liveScoreSyncChanged();
}

void PageSettingsModel::resetToDefaults()
{
    if (!isLoaded()) {
        return;
    }

    const INotationStylePtr s = style();
    if (!s) {
        return;
    }

    if (m_liveScoreSync) {
        if (Score* sc = msScore()) {
            sc->undoChangePageNumberOffset(0);
        }
        s->resetStyleValues(pageStyles());
        readFromNotation();
        m_notation->notationChanged().notify();
    } else {
        m_widthIn = std::clamp(s->defaultStyleValue(Sid::pageWidth).toDouble(), MIN_PAGE_SIZE_IN, MAX_PAGE_SIZE_IN);
        m_heightIn = std::clamp(s->defaultStyleValue(Sid::pageHeight).toDouble(), MIN_PAGE_SIZE_IN, MAX_PAGE_SIZE_IN);
        m_twoSided = s->defaultStyleValue(Sid::pageTwosided).toBool();
        const double printableWIn = s->defaultStyleValue(Sid::pagePrintableWidth).toDouble();
        m_oddTopIn = std::max(0.0, s->defaultStyleValue(Sid::pageOddTopMargin).toDouble());
        m_oddBottomIn = std::max(0.0, s->defaultStyleValue(Sid::pageOddBottomMargin).toDouble());
        m_oddLeftIn = std::max(0.0, s->defaultStyleValue(Sid::pageOddLeftMargin).toDouble());
        m_oddRightIn = std::max(0.0, m_widthIn - printableWIn - m_oddLeftIn);
        m_evenTopIn = std::max(0.0, s->defaultStyleValue(Sid::pageEvenTopMargin).toDouble());
        m_evenBottomIn = std::max(0.0, s->defaultStyleValue(Sid::pageEvenBottomMargin).toDouble());
        m_evenLeftIn = m_twoSided ? m_oddRightIn : m_oddLeftIn;
        m_evenRightIn = m_twoSided ? m_oddLeftIn : m_oddRightIn;
        m_spatiumPx = s->defaultStyleValue(Sid::spatium).toDouble();
        m_firstPageNumber = 1;
        m_linkEvenVertical = nearlyEqual(m_evenTopIn, m_oddTopIn) && nearlyEqual(m_evenBottomIn, m_oddBottomIn);
        m_linkAllMargins = false;
        m_hasPendingStyleSync = true;
        m_hasPendingOffsetSync = true;
    }

    emitAllStateSignals();
}

void PageSettingsModel::applyToAllParts()
{
    if (!isLoaded() || !hasParts()) {
        return;
    }

    Score* sc = msScore();
    if (!sc || !sc->masterScore()) {
        return;
    }

    const auto& excerpts = sc->masterScore()->excerpts();
    if (excerpts.empty()) {
        return;
    }

    const double printableWIn = printableWidthIn();
    int appliedCount = 0;

    for (Excerpt* excerpt : excerpts) {
        Score* partScore = excerpt ? excerpt->excerptScore() : nullptr;
        if (!partScore) {
            continue;
        }

        std::unordered_map<Sid, PropertyValue> values;
        values.emplace(Sid::pageWidth, m_widthIn);
        values.emplace(Sid::pageHeight, m_heightIn);
        values.emplace(Sid::pagePrintableWidth, printableWIn);
        values.emplace(Sid::pageEvenTopMargin, m_evenTopIn);
        values.emplace(Sid::pageEvenBottomMargin, m_evenBottomIn);
        values.emplace(Sid::pageEvenLeftMargin, m_evenLeftIn);
        values.emplace(Sid::pageOddTopMargin, m_oddTopIn);
        values.emplace(Sid::pageOddBottomMargin, m_oddBottomIn);
        values.emplace(Sid::pageOddLeftMargin, m_oddLeftIn);
        values.emplace(Sid::pageTwosided, m_twoSided);
        values.emplace(Sid::spatium, m_spatiumPx);

        partScore->undoChangeStyleValues(std::move(values));
        partScore->undoChangePageNumberOffset(m_firstPageNumber - 1);
        partScore->update();
        ++appliedCount;
    }

    if (appliedCount > 0) {
        emit appliedToAllParts(appliedCount);
    }
}

void PageSettingsModel::writeStyleValuesToNotation()
{
    const INotationStylePtr s = style();
    if (!s) {
        return;
    }

    const std::array<std::pair<Sid, PropertyValue>, 11> desired { {
        { Sid::pageWidth, PropertyValue(m_widthIn) },
        { Sid::pageHeight, PropertyValue(m_heightIn) },
        { Sid::pagePrintableWidth, PropertyValue(printableWidthIn()) },
        { Sid::pageEvenTopMargin, PropertyValue(m_evenTopIn) },
        { Sid::pageEvenBottomMargin, PropertyValue(m_evenBottomIn) },
        { Sid::pageEvenLeftMargin, PropertyValue(m_evenLeftIn) },
        { Sid::pageOddTopMargin, PropertyValue(m_oddTopIn) },
        { Sid::pageOddBottomMargin, PropertyValue(m_oddBottomIn) },
        { Sid::pageOddLeftMargin, PropertyValue(m_oddLeftIn) },
        { Sid::pageTwosided, PropertyValue(m_twoSided) },
        { Sid::spatium, PropertyValue(m_spatiumPx) }
    } };

    if (Score* sc = msScore()) {
        std::unordered_map<Sid, PropertyValue> changed;
        changed.reserve(desired.size());

        for (const auto& [id, value] : desired) {
            if (sc->style().styleV(id) != value) {
                changed.emplace(id, value);
            }
        }

        if (!changed.empty()) {
            sc->undoChangeStyleValues(std::move(changed));
            sc->update();
            s->styleChanged().notify();
        }
    } else {
        for (const auto& [id, value] : desired) {
            if (s->styleValue(id) != value) {
                s->setStyleValue(id, value);
            }
        }
    }

    m_hasPendingStyleSync = false;
}

void PageSettingsModel::writeSingleStyleValue(StyleId id, const PropertyValue& value)
{
    const INotationStylePtr s = style();
    if (!s) {
        return;
    }

    s->setStyleValue(id, value);
    m_hasPendingStyleSync = false;
}

void PageSettingsModel::writePageOffsetToNotation()
{
    if (Score* sc = msScore()) {
        sc->undoChangePageNumberOffset(m_firstPageNumber - 1);
    }

    if (m_notation) {
        m_notation->notationChanged().notify();
    }

    m_hasPendingOffsetSync = false;
}

void PageSettingsModel::emitAllStateSignals()
{
    emit geometryChanged();
    emit spatiumChanged();
    emit marginsChanged();
    emit marginLinkChanged();
    emit paginationChanged();
    emit scoreStatsChanged();
    emit modifiedChanged();
}
