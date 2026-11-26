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

#include "ottavasettingsmodel.h"

#include "translation.h"

#include "engraving/dom/ottava.h"

#include "ui/view/iconcodes.h"

using namespace mu::inspector;

using IconCode = muse::ui::IconCode::Code;

OttavaSettingsModel::OttavaSettingsModel(QObject* parent, IElementRepositoryService* repository)
    : TextLineSettingsModel(parent, repository, mu::engraving::ElementType::OTTAVA)
{
    setTitle(muse::qtrc("inspector", "Ottava"));
    setModelType(InspectorModelType::TYPE_OTTAVA);
    setIcon(muse::ui::IconCode::Code::OTTAVA);

    setPossibleStartHookTypes({});

    static const QList<HookTypeInfo> endHookTypes {
        { mu::engraving::HookType::NONE, IconCode::LINE_NORMAL, muse::qtrc("inspector", "Normal") },
        { mu::engraving::HookType::HOOK_90, IconCode::LINE_WITH_END_HOOK, muse::qtrc("inspector", "Hooked 90°") },
        { mu::engraving::HookType::HOOK_45, IconCode::LINE_WITH_ANGLED_END_HOOK, muse::qtrc("inspector", "Hooked 45°") }
    };

    setPossibleEndHookTypes(endHookTypes);

    createProperties();
}

PropertyItem* OttavaSettingsModel::ottavaType() const
{
    return m_ottavaType;
}

PropertyItem* OttavaSettingsModel::showNumbersOnly() const
{
    return m_showNumbersOnly;
}

PropertyItem* OttavaSettingsModel::allowBrokenLine() const
{
    return m_allowBrokenLine;
}

PropertyItem* OttavaSettingsModel::turningPointsCount() const
{
    return m_turningPointsCount;
}

int OttavaSettingsModel::maxTurningPointsCount() const
{
    return mu::engraving::OttavaSegment::MAX_TURNING_POINTS;
}

PointFPropertyItem* OttavaSettingsModel::turningPointOffset(int index) const
{
    if (index < 0 || index >= m_turningPointOffsets.size()) {
        return nullptr;
    }

    return m_turningPointOffsets.at(index);
}

QVariantList OttavaSettingsModel::possibleOttavaTypes() const
{
    QMap<mu::engraving::OttavaType, QString> ottavaTypes {
        { mu::engraving::OttavaType::OTTAVA_8VA, muse::qtrc("inspector", "8va alta") },
        { mu::engraving::OttavaType::OTTAVA_8VB, muse::qtrc("inspector", "8va bassa") },
        { mu::engraving::OttavaType::OTTAVA_15MA, muse::qtrc("inspector", "15ma alta") },
        { mu::engraving::OttavaType::OTTAVA_15MB, muse::qtrc("inspector", "15ma bassa") },
        { mu::engraving::OttavaType::OTTAVA_22MA, muse::qtrc("inspector", "22ma alta") },
        { mu::engraving::OttavaType::OTTAVA_22MB, muse::qtrc("inspector", "22ma bassa") }
    };

    QVariantList result;

    for (mu::engraving::OttavaType type : ottavaTypes.keys()) {
        QVariantMap obj;
        obj["value"] = static_cast<int>(type);
        obj["text"] = ottavaTypes[type];

        result << obj;
    }

    return result;
}

void OttavaSettingsModel::requestElements()
{
    TextLineSettingsModel::requestElements();

    m_segmentList.clear();

    //! NOTE Turning-point offsets live on OttavaSegment rather than the parent Ottava spanner.
    for (mu::engraving::EngravingItem* item : m_repository->takeAllElements()) {
        if (item && item->isOttavaSegment()) {
            m_segmentList << item;
        }
    }

    if (m_segmentList.isEmpty()) {
        for (mu::engraving::EngravingItem* item : m_elementList) {
            if (!item || !item->isOttava()) {
                continue;
            }
            for (mu::engraving::SpannerSegment* seg : mu::engraving::toOttava(item)->spannerSegments()) {
                if (seg && seg->isOttavaSegment()) {
                    m_segmentList << seg;
                }
            }
        }
    }
}

void OttavaSettingsModel::createProperties()
{
    TextLineSettingsModel::createProperties();

    m_ottavaType = buildPropertyItem(mu::engraving::Pid::OTTAVA_TYPE);
    m_showNumbersOnly = buildPropertyItem(mu::engraving::Pid::NUMBERS_ONLY);
    m_allowBrokenLine = buildPropertyItem(mu::engraving::Pid::OTTAVA_ALLOW_BROKEN_LINE);
    m_turningPointsCount = buildPropertyItem(mu::engraving::Pid::OTTAVA_BREAK_POINTS_COUNT);

    auto onTurningPointChanged = [this](const mu::engraving::Pid pid, const QVariant& newValue) {
        setPropertyValue(m_segmentList, pid, newValue);
        loadTurningPointProperties(mu::engraving::PropertyIdSet { pid });
    };

    auto onTurningPointReset = [this](const mu::engraving::Pid pid) {
        resetPropertyValue(m_segmentList, pid);
        loadTurningPointProperties(mu::engraving::PropertyIdSet { pid });
    };

    m_turningPointOffsets.clear();
    m_turningPointOffsets.reserve(mu::engraving::OttavaSegment::MAX_TURNING_POINTS);
    for (int i = 0; i < mu::engraving::OttavaSegment::MAX_TURNING_POINTS; ++i) {
        const mu::engraving::Pid pid = mu::engraving::OttavaSegment::turningPointOffsetPid(i);
        m_turningPointOffsets << buildPointFPropertyItem(pid, onTurningPointChanged, onTurningPointReset);
    }

    isLineVisible()->setIsVisible(true);
    allowDiagonal()->setIsVisible(true);
    placement()->setIsVisible(false);
}

void OttavaSettingsModel::loadProperties()
{
    TextLineSettingsModel::loadProperties();

    loadPropertyItem(m_ottavaType);
    loadPropertyItem(m_showNumbersOnly);
    loadPropertyItem(m_allowBrokenLine);
    loadPropertyItem(m_turningPointsCount);
    loadTurningPointProperties();
}

void OttavaSettingsModel::resetProperties()
{
    TextLineSettingsModel::resetProperties();

    m_ottavaType->resetToDefault();
    m_showNumbersOnly->resetToDefault();
    m_allowBrokenLine->resetToDefault();
    m_turningPointsCount->resetToDefault();

    for (PointFPropertyItem* item : m_turningPointOffsets) {
        if (item) {
            item->resetToDefault();
        }
    }
}

void OttavaSettingsModel::onNotationChanged(const mu::engraving::PropertyIdSet& changedPropertyIdSet,
                                            const mu::engraving::StyleIdSet& changedStyleIdSet)
{
    TextLineSettingsModel::onNotationChanged(changedPropertyIdSet, changedStyleIdSet);

    if (muse::contains(changedPropertyIdSet, mu::engraving::Pid::OTTAVA_TYPE)) {
        loadPropertyItem(m_ottavaType);
    }
    if (muse::contains(changedPropertyIdSet, mu::engraving::Pid::NUMBERS_ONLY)) {
        loadPropertyItem(m_showNumbersOnly);
    }
    if (muse::contains(changedPropertyIdSet, mu::engraving::Pid::OTTAVA_ALLOW_BROKEN_LINE)) {
        loadPropertyItem(m_allowBrokenLine);
    }
    if (muse::contains(changedPropertyIdSet, mu::engraving::Pid::OTTAVA_BREAK_POINTS_COUNT)) {
        loadPropertyItem(m_turningPointsCount);
    }

    loadTurningPointProperties(changedPropertyIdSet);
}

void OttavaSettingsModel::loadTurningPointProperties(const mu::engraving::PropertyIdSet& propertyIdSet)
{
    for (int i = 0; i < m_turningPointOffsets.size(); ++i) {
        const mu::engraving::Pid pid = mu::engraving::OttavaSegment::turningPointOffsetPid(i);
        if (muse::contains(propertyIdSet, pid)) {
            loadPropertyItem(m_turningPointOffsets.at(i), m_segmentList);
        }
    }
}

void OttavaSettingsModel::loadTurningPointProperties()
{
    for (PointFPropertyItem* item : m_turningPointOffsets) {
        loadPropertyItem(item, m_segmentList);
    }
}
