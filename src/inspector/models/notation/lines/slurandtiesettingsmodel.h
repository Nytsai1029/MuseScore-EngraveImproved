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
#pragma once

#include "global/iinteractive.h"

#include "models/abstractinspectormodel.h"

namespace mu::engraving {
class SlurSegment;
}

namespace mu::inspector {
class SlurAndTieSettingsModel : public AbstractInspectorModel
{
    Q_OBJECT

    Q_PROPERTY(PropertyItem * lineStyle READ lineStyle CONSTANT)
    Q_PROPERTY(PropertyItem * direction READ direction CONSTANT)
    Q_PROPERTY(PropertyItem * tiePlacement READ tiePlacement CONSTANT)
    Q_PROPERTY(PropertyItem * minLength READ minLength CONSTANT)
    Q_PROPERTY(PropertyItem * slurCurveMode READ slurCurveMode CONSTANT)
    Q_PROPERTY(PropertyItem * multiBezierEnabled READ multiBezierEnabled CONSTANT)
    Q_PROPERTY(PropertyItem * multiBezierKnotCount READ multiBezierKnotCount CONSTANT)
    Q_PROPERTY(bool isTiePlacementAvailable READ isTiePlacementAvailable NOTIFY isTiePlacementAvailableChanged)
    Q_PROPERTY(bool isMinLengthAvailable READ isMinLengthAvailable NOTIFY isMinLengthAvailableChanged)
    Q_PROPERTY(bool isLineStyleAvailable READ isLineStyleAvailable NOTIFY isLineStyleAvailableChanged)
    Q_PROPERTY(bool isMultiBezierOptionsAvailable READ isMultiBezierOptionsAvailable NOTIFY isMultiBezierOptionsAvailableChanged)
    Q_PROPERTY(bool hasEditedShape READ hasEditedShape NOTIFY hasEditedShapeChanged)
    Q_PROPERTY(bool isLaissezVib READ isLaissezVib CONSTANT)

public:
    INJECT(muse::IInteractive, interactive)

    enum ElementType {
        Slur,
        Tie,
        LaissezVib,
        PartialTie,
        HammerOnPullOff,
    };

    explicit SlurAndTieSettingsModel(QObject* parent, IElementRepositoryService* repository, ElementType elementType);

    PropertyItem* lineStyle() const;
    PropertyItem* direction() const;
    PropertyItem* tiePlacement() const;
    PropertyItem* minLength() const;
    PropertyItem* slurCurveMode() const;
    PropertyItem* multiBezierEnabled() const;
    PropertyItem* multiBezierKnotCount() const;

    bool isLaissezVib() const;

    bool isTiePlacementAvailable() const;
    bool isMinLengthAvailable() const;
    bool isLineStyleAvailable() const;
    bool isMultiBezierOptionsAvailable() const;
    bool hasEditedShape() const;

    Q_INVOKABLE QVariantList possibleLineStyles() const;
    Q_INVOKABLE void resetShape();

    void onNotationChanged(const mu::engraving::PropertyIdSet& changedPropertyIdSet,
                           const mu::engraving::StyleIdSet& changedStyleIdSet) override;

signals:
    void isTiePlacementAvailableChanged(bool available);
    void isMinLengthAvailableChanged(bool available);
    void isLineStyleAvailableChanged(bool available);
    void isMultiBezierOptionsAvailableChanged(bool available);
    void hasEditedShapeChanged(bool edited);

private:
    void createProperties() override;
    void loadProperties() override;
    void resetProperties() override;

    void updateIsTiePlacementAvailable();
    void updateIsMinLengthAvailable();
    void updateisLineStyleAvailable();
    void updateIsMultiBezierOptionsAvailable();
    void updateHasEditedShape();

    QList<mu::engraving::SlurSegment*> targetSlurSegments() const;
    bool hasSelectedMultiBezierData() const;
    void onSlurCurveModeChanged(const mu::engraving::Pid pid, const QVariant& newValue);
    void applyFlatMiddleCurveMode();

    PropertyItem* m_lineStyle = nullptr;
    PropertyItem* m_direction = nullptr;
    PropertyItem* m_tiePlacement = nullptr;
    PropertyItem* m_minLength = nullptr;
    PropertyItem* m_slurCurveMode = nullptr;
    PropertyItem* m_multiBezierEnabled = nullptr;
    PropertyItem* m_multiBezierKnotCount = nullptr;

    bool m_isTiePlacementAvailable = false;
    bool m_isMinLengthAvailable = false;
    bool m_isLineStyleAvailable = false;
    bool m_isMultiBezierOptionsAvailable = false;
    bool m_hasEditedShape = false;

    bool m_isLaissezVib = false;
};
}
