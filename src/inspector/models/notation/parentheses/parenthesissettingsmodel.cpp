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
#include "parenthesissettingsmodel.h"

#include "translation.h"

using namespace mu::inspector;
using namespace mu::engraving;

ParenthesisSettingsModel::ParenthesisSettingsModel(QObject* parent, IElementRepositoryService* repository)
    : AbstractInspectorModel(parent, repository)
{
    setModelType(InspectorModelType::TYPE_PARENTHESIS);
    setElementType(ElementType::PARENTHESIS);
    setTitle(muse::qtrc("inspector", "Parentheses"));
    setIcon(muse::ui::IconCode::Code::BRACKET_PARENTHESES);
    createProperties();
}

void ParenthesisSettingsModel::createProperties()
{
    m_startYOffset = buildPropertyItem(Pid::PAREN_START_Y_OFFSET);
    m_endYOffset = buildPropertyItem(Pid::PAREN_END_Y_OFFSET);
}

void ParenthesisSettingsModel::requestElements()
{
    m_elementList = m_repository->findElementsByType(ElementType::PARENTHESIS);
}

void ParenthesisSettingsModel::loadProperties(const PropertyIdSet& propertyIdSet)
{
    if (muse::contains(propertyIdSet, Pid::PAREN_START_Y_OFFSET)) {
        loadPropertyItem(m_startYOffset);
    }
    if (muse::contains(propertyIdSet, Pid::PAREN_END_Y_OFFSET)) {
        loadPropertyItem(m_endYOffset);
    }
}

void ParenthesisSettingsModel::loadProperties()
{
    loadProperties(PropertyIdSet { Pid::PAREN_START_Y_OFFSET, Pid::PAREN_END_Y_OFFSET });
}

void ParenthesisSettingsModel::resetProperties()
{
    m_startYOffset->resetToDefault();
    m_endYOffset->resetToDefault();
}

void ParenthesisSettingsModel::onNotationChanged(const PropertyIdSet& changedPropertyIdSet,
                                                 const StyleIdSet&)
{
    loadProperties(changedPropertyIdSet);
}

PropertyItem* ParenthesisSettingsModel::startYOffset() const
{
    return m_startYOffset;
}

PropertyItem* ParenthesisSettingsModel::endYOffset() const
{
    return m_endYOffset;
}
