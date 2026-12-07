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

#include <QObject>
#include <QString>
#include <QVariantList>

#include "async/asyncable.h"
#include "global/iglobalconfiguration.h"
#include "modularity/ioc.h"

#include "context/iglobalcontext.h"
#include "notation/inotation.h"

namespace mu::engraving {
class Score;
}

namespace mu::notation {
class PageSettingsModel : public QObject, public muse::Injectable, public muse::async::Asyncable
{
    Q_OBJECT

    Q_PROPERTY(bool isLoaded READ isLoaded NOTIFY loadedChanged)

    Q_PROPERTY(bool metricUnit READ metricUnit WRITE setMetricUnit NOTIFY unitChanged)
    Q_PROPERTY(QString unitSuffix READ unitSuffix NOTIFY unitChanged)
    Q_PROPERTY(double sizeStep READ sizeStep NOTIFY unitChanged)
    Q_PROPERTY(double spatiumStep READ spatiumStep NOTIFY unitChanged)
    Q_PROPERTY(int sizeDecimals READ sizeDecimals NOTIFY unitChanged)
    Q_PROPERTY(int spatiumDecimals READ spatiumDecimals NOTIFY unitChanged)

    Q_PROPERTY(int pageSizeId READ pageSizeId WRITE setPageSizeId NOTIFY geometryChanged)
    Q_PROPERTY(QString pageSizeName READ pageSizeName NOTIFY geometryChanged)
    Q_PROPERTY(QVariantList commonPageSizes READ commonPageSizes CONSTANT)
    Q_PROPERTY(QVariantList allPageSizes READ allPageSizes CONSTANT)

    Q_PROPERTY(bool landscape READ landscape WRITE setLandscape NOTIFY geometryChanged)
    Q_PROPERTY(double pageWidth READ pageWidth WRITE setPageWidth NOTIFY geometryChanged)
    Q_PROPERTY(double pageHeight READ pageHeight WRITE setPageHeight NOTIFY geometryChanged)
    Q_PROPERTY(double pageWidthIn READ pageWidthIn NOTIFY geometryChanged)
    Q_PROPERTY(double pageHeightIn READ pageHeightIn NOTIFY geometryChanged)
    Q_PROPERTY(double printableWidth READ printableWidth NOTIFY geometryChanged)
    Q_PROPERTY(double printableHeight READ printableHeight NOTIFY geometryChanged)
    Q_PROPERTY(double printableAreaPercent READ printableAreaPercent NOTIFY geometryChanged)
    Q_PROPERTY(double minPageSize READ minPageSize NOTIFY unitChanged)
    Q_PROPERTY(double maxPageSize READ maxPageSize NOTIFY unitChanged)

    Q_PROPERTY(double spatium READ spatium WRITE setSpatium NOTIFY spatiumChanged)
    Q_PROPERTY(double spatiumMm READ spatiumMm WRITE setSpatiumMm NOTIFY spatiumChanged)
    Q_PROPERTY(double minSpatium READ minSpatium NOTIFY unitChanged)
    Q_PROPERTY(double maxSpatium READ maxSpatium NOTIFY unitChanged)
    Q_PROPERTY(double staffHeight READ staffHeight NOTIFY spatiumChanged)
    Q_PROPERTY(double staffHeightMm READ staffHeightMm NOTIFY spatiumChanged)
    Q_PROPERTY(int activeRastralIndex READ activeRastralIndex NOTIFY spatiumChanged)
    Q_PROPERTY(QVariantList rastralPresets READ rastralPresets CONSTANT)

    Q_PROPERTY(bool twoSided READ twoSided WRITE setTwoSided NOTIFY marginsChanged)
    Q_PROPERTY(bool linkAllMargins READ linkAllMargins WRITE setLinkAllMargins NOTIFY marginLinkChanged)
    Q_PROPERTY(bool linkEvenVertical READ linkEvenVertical WRITE setLinkEvenVertical NOTIFY marginLinkChanged)

    Q_PROPERTY(double oddTopMargin READ oddTopMargin WRITE setOddTopMargin NOTIFY marginsChanged)
    Q_PROPERTY(double oddBottomMargin READ oddBottomMargin WRITE setOddBottomMargin NOTIFY marginsChanged)
    Q_PROPERTY(double oddLeftMargin READ oddLeftMargin WRITE setOddLeftMargin NOTIFY marginsChanged)
    Q_PROPERTY(double oddRightMargin READ oddRightMargin WRITE setOddRightMargin NOTIFY marginsChanged)

    Q_PROPERTY(double evenTopMargin READ evenTopMargin WRITE setEvenTopMargin NOTIFY marginsChanged)
    Q_PROPERTY(double evenBottomMargin READ evenBottomMargin WRITE setEvenBottomMargin NOTIFY marginsChanged)
    Q_PROPERTY(double evenLeftMargin READ evenLeftMargin WRITE setEvenLeftMargin NOTIFY marginsChanged)
    Q_PROPERTY(double evenRightMargin READ evenRightMargin WRITE setEvenRightMargin NOTIFY marginsChanged)

    Q_PROPERTY(double oddTopMarginIn READ oddTopMarginIn NOTIFY marginsChanged)
    Q_PROPERTY(double oddBottomMarginIn READ oddBottomMarginIn NOTIFY marginsChanged)
    Q_PROPERTY(double oddLeftMarginIn READ oddLeftMarginIn NOTIFY marginsChanged)
    Q_PROPERTY(double oddRightMarginIn READ oddRightMarginIn NOTIFY marginsChanged)
    Q_PROPERTY(double evenTopMarginIn READ evenTopMarginIn NOTIFY marginsChanged)
    Q_PROPERTY(double evenBottomMarginIn READ evenBottomMarginIn NOTIFY marginsChanged)
    Q_PROPERTY(double evenLeftMarginIn READ evenLeftMarginIn NOTIFY marginsChanged)
    Q_PROPERTY(double evenRightMarginIn READ evenRightMarginIn NOTIFY marginsChanged)

    Q_PROPERTY(double maxHorizontalMargin READ maxHorizontalMargin NOTIFY geometryChanged)
    Q_PROPERTY(double maxVerticalMargin READ maxVerticalMargin NOTIFY geometryChanged)

    Q_PROPERTY(int firstPageNumber READ firstPageNumber WRITE setFirstPageNumber NOTIFY paginationChanged)
    Q_PROPERTY(int pageCount READ pageCount NOTIFY scoreStatsChanged)
    Q_PROPERTY(int partsCount READ partsCount NOTIFY loadedChanged)
    Q_PROPERTY(bool hasParts READ hasParts NOTIFY loadedChanged)
    Q_PROPERTY(bool isModified READ isModified NOTIFY modifiedChanged)
    Q_PROPERTY(bool liveScoreSync READ liveScoreSync WRITE setLiveScoreSync NOTIFY liveScoreSyncChanged)

    muse::Inject<context::IGlobalContext> globalContext = { this };
    muse::Inject<muse::IGlobalConfiguration> globalConfiguration = { this };

public:
    explicit PageSettingsModel(QObject* parent = nullptr);
    ~PageSettingsModel() override;

    bool isLoaded() const;

    bool metricUnit() const;
    void setMetricUnit(bool metric);
    QString unitSuffix() const;
    double sizeStep() const;
    double spatiumStep() const;
    int sizeDecimals() const;
    int spatiumDecimals() const;

    int pageSizeId() const;
    void setPageSizeId(int sizeId);
    QString pageSizeName() const;
    QVariantList commonPageSizes() const;
    QVariantList allPageSizes() const;

    bool landscape() const;
    void setLandscape(bool isLandscape);
    double pageWidth() const;
    void setPageWidth(double width);
    double pageHeight() const;
    void setPageHeight(double height);
    double pageWidthIn() const;
    double pageHeightIn() const;
    double printableWidth() const;
    double printableHeight() const;
    double printableAreaPercent() const;
    double minPageSize() const;
    double maxPageSize() const;

    double spatium() const;
    void setSpatium(double val);
    double spatiumMm() const;
    void setSpatiumMm(double mm);
    double minSpatium() const;
    double maxSpatium() const;
    double staffHeight() const;
    double staffHeightMm() const;
    int activeRastralIndex() const;
    QVariantList rastralPresets() const;

    bool twoSided() const;
    void setTwoSided(bool enabled);
    bool linkAllMargins() const;
    void setLinkAllMargins(bool linked);
    bool linkEvenVertical() const;
    void setLinkEvenVertical(bool linked);

    double oddTopMargin() const;
    void setOddTopMargin(double val);
    double oddBottomMargin() const;
    void setOddBottomMargin(double val);
    double oddLeftMargin() const;
    void setOddLeftMargin(double val);
    double oddRightMargin() const;
    void setOddRightMargin(double val);

    double evenTopMargin() const;
    void setEvenTopMargin(double val);
    double evenBottomMargin() const;
    void setEvenBottomMargin(double val);
    double evenLeftMargin() const;
    void setEvenLeftMargin(double val);
    double evenRightMargin() const;
    void setEvenRightMargin(double val);

    double oddTopMarginIn() const;
    double oddBottomMarginIn() const;
    double oddLeftMarginIn() const;
    double oddRightMarginIn() const;
    double evenTopMarginIn() const;
    double evenBottomMarginIn() const;
    double evenLeftMarginIn() const;
    double evenRightMarginIn() const;

    double maxHorizontalMargin() const;
    double maxVerticalMargin() const;

    int firstPageNumber() const;
    void setFirstPageNumber(int pageNumber);
    int pageCount() const;
    int partsCount() const;
    bool hasParts() const;
    bool isModified() const;
    bool liveScoreSync() const;
    void setLiveScoreSync(bool enabled);

    Q_INVOKABLE void load();
    Q_INVOKABLE void accept();
    Q_INVOKABLE void reject();
    Q_INVOKABLE void resetToDefaults();
    Q_INVOKABLE void applyToAllParts();
    Q_INVOKABLE void applyEqualMargins(double margin);
    Q_INVOKABLE void setMarginIn(const QString& edge, double inches);

signals:
    void loadedChanged();
    void unitChanged();
    void geometryChanged();
    void spatiumChanged();
    void marginsChanged();
    void marginLinkChanged();
    void paginationChanged();
    void scoreStatsChanged();
    void modifiedChanged();
    void liveScoreSyncChanged();
    void appliedToAllParts(int partsCount);

private:
    INotationStylePtr style() const;
    mu::engraving::Score* msScore() const;

    void readFromNotation();
    void endSession(bool accepted);

    double toDisplay(double inches) const;
    double fromDisplay(double displayVal) const;
    double spatiumToDisplay(double spatiumPx) const;
    double spatiumFromDisplay(double displayVal) const;

    double printableWidthIn() const;
    double printableHeightIn() const;
    void clampMarginsToPage();

    void writeStyleValuesToNotation();
    void writeSingleStyleValue(StyleId id, const PropertyValue& value);
    void writePageOffsetToNotation();

    void emitAllStateSignals();

    INotationPtr m_notation;
    bool m_metricUnit = true;
    bool m_liveScoreSync = true;
    bool m_hasPendingStyleSync = false;
    bool m_hasPendingOffsetSync = false;

    double m_widthIn = 0.0;
    double m_heightIn = 0.0;
    double m_oddTopIn = 0.0;
    double m_oddBottomIn = 0.0;
    double m_oddLeftIn = 0.0;
    double m_oddRightIn = 0.0;
    double m_evenTopIn = 0.0;
    double m_evenBottomIn = 0.0;
    double m_evenLeftIn = 0.0;
    double m_evenRightIn = 0.0;
    bool m_twoSided = true;
    double m_spatiumPx = 0.0;
    int m_firstPageNumber = 1;

    bool m_linkAllMargins = false;
    bool m_linkEvenVertical = true;
    int m_partsCount = 0;
};
}
