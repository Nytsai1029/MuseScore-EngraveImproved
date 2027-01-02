/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited and others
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

#include "models/abstractinspectormodel.h"

#include "iinteractive.h"

#include "engraving/symbols/symboldefinition.h"

namespace mu::inspector {
//! For everything in the score that is drawn after a definition of the user: symbols, lines, boxes and contours
class UserSymbolSettingsModel : public AbstractInspectorModel
{
    Q_OBJECT

    Q_PROPERTY(mu::inspector::PropertyItem * placement READ placement CONSTANT)
    Q_PROPERTY(mu::inspector::PropertyItem * size READ size CONSTANT)
    Q_PROPERTY(mu::inspector::PropertyItem * angle READ angle CONSTANT)
    Q_PROPERTY(mu::inspector::PropertyItem * lineText READ lineText CONSTANT)
    Q_PROPERTY(mu::inspector::PropertyItem * lineAnchor READ lineAnchor CONSTANT)
    Q_PROPERTY(mu::inspector::PropertyItem * isAutoHeight READ isAutoHeight CONSTANT)
    Q_PROPERTY(mu::inspector::PropertyItem * continuation READ continuation CONSTANT)

    //! One definition for all that is selected
    Q_PROPERTY(bool canEditSymbol READ canEditSymbol NOTIFY stateChanged)
    Q_PROPERTY(int selectedCount READ selectedCount NOTIFY stateChanged)
    //! Its thickness or its contour was changed by hand
    Q_PROPERTY(bool hasOwnForm READ hasOwnForm NOTIFY stateChanged)

public:
    INJECT(muse::IInteractive, interactive)

    explicit UserSymbolSettingsModel(QObject* parent, IElementRepositoryService* repository);

    void createProperties() override;
    void requestElements() override;
    void loadProperties() override;
    void resetProperties() override;
    void onNotationChanged(const engraving::PropertyIdSet& changedPropertyIdSet,
                           const engraving::StyleIdSet& changedStyleIdSet) override;
    bool shouldUpdateOnEmptyPropertyAndStyleIdSets() const override { return true; } // the definition can change too

    PropertyItem* placement() const { return m_placement; }
    PropertyItem* size() const { return m_size; }
    PropertyItem* angle() const { return m_angle; }
    PropertyItem* lineText() const { return m_lineText; }
    PropertyItem* lineAnchor() const { return m_lineAnchor; }
    PropertyItem* isAutoHeight() const { return m_isAutoHeight; }
    PropertyItem* continuation() const { return m_continuation; }

    bool canEditSymbol() const { return m_definition != nullptr; }
    int selectedCount() const { return static_cast<int>(m_elementList.size()); }
    bool hasOwnForm() const;

    //! \p isOnlySelected: the others that are drawn after the same definition stay as they are
    Q_INVOKABLE void editSymbol(bool isOnlySelected);
    Q_INVOKABLE void resetForm();

signals:
    void stateChanged();

private:
    QList<engraving::EngravingItem*> elementsOf(engraving::ElementType type) const;
    void setLineText(const engraving::String& text);
    void attachLines(engraving::SymbolDefinition::Anchor anchor);
    void setContinuation(int measures);

    engraving::SymbolDefinitionPtr m_definition;

    PropertyItem* m_placement = nullptr;
    PropertyItem* m_size = nullptr;
    PropertyItem* m_angle = nullptr;
    PropertyItem* m_lineText = nullptr;
    PropertyItem* m_lineAnchor = nullptr;
    PropertyItem* m_isAutoHeight = nullptr;
    PropertyItem* m_continuation = nullptr;
};
}
