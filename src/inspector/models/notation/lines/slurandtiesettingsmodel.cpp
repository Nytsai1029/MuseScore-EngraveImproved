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

#include "slurandtiesettingsmodel.h"

#include "inspector/types/linetypes.h"
#include "inspector/types/commontypes.h"

#include "engraving/dom/slur.h"
#include "engraving/types/types.h"

#include "translation.h"

using namespace mu::inspector;
using namespace mu::engraving;

using IconCode = muse::ui::IconCode::Code;

namespace {
bool hasSegmentMultiBezierData(const SlurSegment* seg)
{
    return seg && !seg->getProperty(Pid::SLUR_MULTI_BEZIER_DATA).value<muse::String>().empty();
}

bool hasSegmentGripOffsets(const SlurSegment* seg)
{
    if (!seg) {
        return false;
    }

    for (Grip grip : { Grip::START, Grip::BEZIER1, Grip::BEZIER2, Grip::END }) {
        if (!seg->ups(grip).off.isNull()) {
            return true;
        }
    }

    return false;
}
}

SlurAndTieSettingsModel::SlurAndTieSettingsModel(QObject* parent, IElementRepositoryService* repository, ElementType elementType)
    : AbstractInspectorModel(parent, repository)
{
    if (elementType == ElementType::Slur) {
        setModelType(InspectorModelType::TYPE_SLUR);
        setElementType(mu::engraving::ElementType::SLUR);
        setTitle(muse::qtrc("inspector", "Slur"));
        setIcon(IconCode::NOTE_SLUR);
    } else if (elementType == ElementType::Tie) {
        setModelType(InspectorModelType::TYPE_TIE);
        setElementType(mu::engraving::ElementType::TIE);
        setTitle(muse::qtrc("inspector", "Tie"));
        setIcon(IconCode::NOTE_TIE);
    } else if (elementType == ElementType::LaissezVib) {
        setModelType(InspectorModelType::TYPE_LAISSEZ_VIB);
        setElementType(mu::engraving::ElementType::LAISSEZ_VIB);
        setTitle(muse::qtrc("inspector", "Laissez vibrer"));
        setIcon(IconCode::NOTE_LV);
        m_isLaissezVib = true;
    } else if (elementType == ElementType::PartialTie) {
        setModelType(InspectorModelType::TYPE_PARTIAL_TIE);
        setElementType(mu::engraving::ElementType::PARTIAL_TIE);
        setTitle(muse::qtrc("inspector", "Tie (partial)"));
        setIcon(IconCode::NOTE_TIE);
    } else if (elementType == ElementType::HammerOnPullOff) {
        setModelType(InspectorModelType::TYPE_HAMMER_ON_PULL_OFF);
        setElementType(mu::engraving::ElementType::HAMMER_ON_PULL_OFF);
        setTitle(muse::qtrc("inspector", "Hammer-on/pull-off"));
        setIcon(IconCode::NOTE_SLUR);
    }

    createProperties();
}

PropertyItem* SlurAndTieSettingsModel::lineStyle() const
{
    return m_lineStyle;
}

PropertyItem* SlurAndTieSettingsModel::direction() const
{
    return m_direction;
}

PropertyItem* SlurAndTieSettingsModel::tiePlacement() const
{
    return m_tiePlacement;
}

PropertyItem* SlurAndTieSettingsModel::minLength() const
{
    return m_minLength;
}

PropertyItem* SlurAndTieSettingsModel::slurCurveMode() const
{
    return m_slurCurveMode;
}

PropertyItem* SlurAndTieSettingsModel::multiBezierEnabled() const
{
    return m_multiBezierEnabled;
}

PropertyItem* SlurAndTieSettingsModel::multiBezierKnotCount() const
{
    return m_multiBezierKnotCount;
}

bool SlurAndTieSettingsModel::isLaissezVib() const
{
    return m_isLaissezVib;
}

bool SlurAndTieSettingsModel::isTiePlacementAvailable() const
{
    return m_isTiePlacementAvailable;
}

bool SlurAndTieSettingsModel::isMinLengthAvailable() const
{
    return m_isMinLengthAvailable;
}

bool SlurAndTieSettingsModel::isLineStyleAvailable() const
{
    return m_isLineStyleAvailable;
}

bool SlurAndTieSettingsModel::isMultiBezierOptionsAvailable() const
{
    return m_isMultiBezierOptionsAvailable;
}

bool SlurAndTieSettingsModel::hasEditedShape() const
{
    return m_hasEditedShape;
}

QVariantList SlurAndTieSettingsModel::possibleLineStyles() const
{
    QVariantList result {
        object(SlurStyleType::Solid, muse::qtrc("inspector", "Normal"), IconCode::LINE_NORMAL),
        object(SlurStyleType::WideDashed, muse::qtrc("inspector", "Wide dashed"), IconCode::LINE_WIDE_DASHED),
        object(SlurStyleType::Dashed, muse::qtrc("inspector", "Dashed"), IconCode::LINE_DASHED),
        object(SlurStyleType::Dotted, muse::qtrc("inspector", "Dotted"), IconCode::LINE_DOTTED)
    };

    return result;
}

void SlurAndTieSettingsModel::resetShape()
{
    const QList<SlurSegment*> segments = targetSlurSegments();
    if (segments.isEmpty()) {
        return;
    }

    beginCommand(muse::TranslatableString("undoableAction", "Reset slur shape"));

    for (SlurSegment* seg : segments) {
        if (seg) {
            seg->reset();
        }
    }

    updateNotation();
    endCommand();
    loadProperties();
}

void SlurAndTieSettingsModel::onNotationChanged(const PropertyIdSet& changedPropertyIdSet,
                                                const StyleIdSet&)
{
    if (muse::contains(changedPropertyIdSet, Pid::SLUR_STYLE_TYPE)) {
        loadPropertyItem(m_lineStyle);
    }
    if (muse::contains(changedPropertyIdSet, Pid::SLUR_DIRECTION)) {
        loadPropertyItem(m_direction);
    }
    if (muse::contains(changedPropertyIdSet, Pid::TIE_PLACEMENT)) {
        loadPropertyItem(m_tiePlacement);
    }
    if (muse::contains(changedPropertyIdSet, Pid::MIN_LENGTH)) {
        loadPropertyItem(m_minLength);
    }
    if (muse::contains(changedPropertyIdSet, Pid::SLUR_CURVE_MODE)) {
        loadPropertyItem(m_slurCurveMode);
    }
    if (muse::contains(changedPropertyIdSet, Pid::SLUR_MULTI_BEZIER_ENABLED)) {
        loadPropertyItem(m_multiBezierEnabled);
    }
    if (muse::contains(changedPropertyIdSet, Pid::SLUR_MULTI_BEZIER_KNOT_COUNT)) {
        loadPropertyItem(m_multiBezierKnotCount);
    }

    updateHasEditedShape();
}

void SlurAndTieSettingsModel::createProperties()
{
    m_lineStyle = buildPropertyItem(mu::engraving::Pid::SLUR_STYLE_TYPE);
    m_direction = buildPropertyItem(mu::engraving::Pid::SLUR_DIRECTION);
    m_tiePlacement = buildPropertyItem(mu::engraving::Pid::TIE_PLACEMENT);
    m_minLength = buildPropertyItem(mu::engraving::Pid::MIN_LENGTH);
    m_slurCurveMode = buildPropertyItem(mu::engraving::Pid::SLUR_CURVE_MODE,
                                        [this](const Pid pid, const QVariant& newValue) {
        onSlurCurveModeChanged(pid, newValue);
    });
    m_multiBezierEnabled = buildPropertyItem(mu::engraving::Pid::SLUR_MULTI_BEZIER_ENABLED);
    m_multiBezierKnotCount = buildPropertyItem(mu::engraving::Pid::SLUR_MULTI_BEZIER_KNOT_COUNT);
    updateIsTiePlacementAvailable();
    updateIsMinLengthAvailable();
    updateisLineStyleAvailable();
    updateIsMultiBezierOptionsAvailable();
    updateHasEditedShape();
}

void SlurAndTieSettingsModel::loadProperties()
{
    loadPropertyItem(m_lineStyle);
    loadPropertyItem(m_direction);
    loadPropertyItem(m_tiePlacement);
    loadPropertyItem(m_minLength);
    loadPropertyItem(m_slurCurveMode);
    loadPropertyItem(m_multiBezierEnabled);
    loadPropertyItem(m_multiBezierKnotCount);
    updateIsTiePlacementAvailable();
    updateIsMinLengthAvailable();
    updateisLineStyleAvailable();
    updateIsMultiBezierOptionsAvailable();
    updateHasEditedShape();
}

void SlurAndTieSettingsModel::resetProperties()
{
    m_lineStyle->resetToDefault();
    m_direction->resetToDefault();
    m_tiePlacement->resetToDefault();
    m_minLength->resetToDefault();
    m_slurCurveMode->resetToDefault();
    m_multiBezierEnabled->resetToDefault();
    m_multiBezierKnotCount->resetToDefault();
}

void SlurAndTieSettingsModel::updateIsTiePlacementAvailable()
{
    bool available = false;
    for (EngravingItem* item : m_elementList) {
        if (item->isTie()) {
            available = true;
            break;
        }
    }

    if (available != m_isTiePlacementAvailable) {
        m_isTiePlacementAvailable = available;
        emit isTiePlacementAvailableChanged(m_isTiePlacementAvailable);
    }
}

void SlurAndTieSettingsModel::updateIsMinLengthAvailable()
{
    bool available = false;
    for (EngravingItem* item : m_elementList) {
        if (item->isLaissezVib() && !item->style().styleB(Sid::laissezVibUseSmuflSym)) {
            available = true;
            break;
        }
    }

    if (available != m_isMinLengthAvailable) {
        m_isMinLengthAvailable = available;
        emit isMinLengthAvailableChanged(m_isMinLengthAvailable);
    }
}

void SlurAndTieSettingsModel::updateisLineStyleAvailable()
{
    bool available = true;
    for (EngravingItem* item : m_elementList) {
        if (item->isLaissezVib() && item->style().styleB(Sid::laissezVibUseSmuflSym)) {
            available = false;
            break;
        }
    }

    if (available != m_isLineStyleAvailable) {
        m_isLineStyleAvailable = available;
        emit isLineStyleAvailableChanged(m_isLineStyleAvailable);
    }
}

void SlurAndTieSettingsModel::updateIsMultiBezierOptionsAvailable()
{
    bool available = false;
    for (EngravingItem* item : m_elementList) {
        if (item->isSlur()) {
            available = true;
            break;
        }
    }

    if (available != m_isMultiBezierOptionsAvailable) {
        m_isMultiBezierOptionsAvailable = available;
        emit isMultiBezierOptionsAvailableChanged(m_isMultiBezierOptionsAvailable);
    }
}

void SlurAndTieSettingsModel::updateHasEditedShape()
{
    bool edited = false;
    for (const SlurSegment* seg : targetSlurSegments()) {
        if (seg && (seg->hasFrozenShape() || seg->isShapeFrozen() || hasSegmentMultiBezierData(seg)
                    || hasSegmentGripOffsets(seg))) {
            edited = true;
            break;
        }
    }

    if (edited != m_hasEditedShape) {
        m_hasEditedShape = edited;
        emit hasEditedShapeChanged(m_hasEditedShape);
    }
}

QList<SlurSegment*> SlurAndTieSettingsModel::targetSlurSegments() const
{
    QList<SlurSegment*> result;

    if (m_repository) {
        for (EngravingItem* item : m_repository->takeAllElements()) {
            if (item && item->isSlurSegment()) {
                result << toSlurSegment(item);
            }
        }
    }

    if (!result.isEmpty()) {
        return result;
    }

    for (EngravingItem* item : m_elementList) {
        if (!item || !item->isSlur()) {
            continue;
        }
        for (SpannerSegment* spSeg : toSlur(item)->spannerSegments()) {
            if (spSeg && spSeg->isSlurSegment()) {
                result << toSlurSegment(spSeg);
            }
        }
    }

    return result;
}

bool SlurAndTieSettingsModel::hasSelectedMultiBezierData() const
{
    for (EngravingItem* item : m_elementList) {
        if (!item || !item->isSlur()) {
            continue;
        }
        for (SpannerSegment* spSeg : toSlur(item)->spannerSegments()) {
            if (spSeg && spSeg->isSlurSegment() && hasSegmentMultiBezierData(toSlurSegment(spSeg))) {
                return true;
            }
        }
    }

    return false;
}

void SlurAndTieSettingsModel::onSlurCurveModeChanged(const Pid pid, const QVariant& newValue)
{
    const bool switchingToFlatMiddle = newValue.toInt()
                                       == static_cast<int>(mu::engraving::Slur::CurveMode::FlatMiddle);
    if (!switchingToFlatMiddle) {
        onPropertyValueChanged(pid, newValue);
        return;
    }

    //! NOTE FlatMiddle shares SLUR_MULTI_BEZIER_DATA with multi-segment Bezier mode and truncates
    //! it to 2 knots on layout, so ask before discarding edited multi-segment curve points.
    if (hasSelectedMultiBezierData() && interactive()) {
        loadPropertyItem(m_slurCurveMode);

        interactive()->question(
            muse::trc("inspector", "Switch to flat middle?"),
            muse::trc("inspector",
                      "This slur has edited multi-segment curve points. Switching to flat middle will turn off "
                      "multi-segment curves and clear those points."),
            { muse::IInteractive::Button::Cancel, muse::IInteractive::Button::Continue },
            muse::IInteractive::Button::Cancel)
        .onResolve(this, [this](const muse::IInteractive::Result& res) {
            if (res.isButton(muse::IInteractive::Button::Continue)) {
                applyFlatMiddleCurveMode();
            } else {
                loadPropertyItem(m_slurCurveMode);
            }
        });
        return;
    }

    applyFlatMiddleCurveMode();
}

void SlurAndTieSettingsModel::applyFlatMiddleCurveMode()
{
    if (m_elementList.empty()) {
        return;
    }

    beginCommand(muse::TranslatableString("undoableAction", "Edit %1").arg(propertyUserName(Pid::SLUR_CURVE_MODE)));

    for (EngravingItem* item : m_elementList) {
        if (!item || !item->isSlur()) {
            continue;
        }

        mu::engraving::Slur* slur = toSlur(item);
        for (SpannerSegment* spSeg : slur->spannerSegments()) {
            if (spSeg && spSeg->isSlurSegment() && hasSegmentMultiBezierData(toSlurSegment(spSeg))) {
                spSeg->undoResetProperty(Pid::SLUR_MULTI_BEZIER_DATA);
            }
        }

        if (slur->multiBezierEnabled()) {
            slur->undoChangeProperty(Pid::SLUR_MULTI_BEZIER_ENABLED, false, PropertyFlags::NOSTYLE);
        }

        slur->undoChangeProperty(Pid::SLUR_CURVE_MODE,
                                 static_cast<int>(mu::engraving::Slur::CurveMode::FlatMiddle),
                                 PropertyFlags::NOSTYLE);
    }

    updateNotation();
    endCommand();
    loadProperties();
}
