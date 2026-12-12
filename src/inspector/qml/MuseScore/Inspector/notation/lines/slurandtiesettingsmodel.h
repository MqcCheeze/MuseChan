/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited and others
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

#include <qqmlintegration.h>

#include "abstractinspectormodel.h"

namespace mu::inspector {
class SlurAndTieSettingsModel : public AbstractInspectorModel
{
    Q_OBJECT
    QML_ELEMENT;
    QML_UNCREATABLE("Not creatable from QML")

    Q_PROPERTY(mu::inspector::PropertyItem * lineStyle READ lineStyle CONSTANT)
    Q_PROPERTY(mu::inspector::PropertyItem * direction READ direction CONSTANT)
    Q_PROPERTY(mu::inspector::PropertyItem * tiePlacement READ tiePlacement CONSTANT)
    Q_PROPERTY(mu::inspector::PropertyItem * minLength READ minLength CONSTANT)
    Q_PROPERTY(bool isTiePlacementAvailable READ isTiePlacementAvailable NOTIFY isTiePlacementAvailableChanged)
    Q_PROPERTY(bool isMinLengthAvailable READ isMinLengthAvailable NOTIFY isMinLengthAvailableChanged)
    Q_PROPERTY(bool isLineStyleAvailable READ isLineStyleAvailable NOTIFY isLineStyleAvailableChanged)
    Q_PROPERTY(bool isLaissezVib READ isLaissezVib CONSTANT)
    Q_PROPERTY(bool isSlur READ isSlur CONSTANT)
    Q_PROPERTY(mu::inspector::PropertyItem * advancedEnabled READ advancedEnabled CONSTANT)
    Q_PROPERTY(int advancedAnchorCount READ advancedAnchorCount NOTIFY advancedAnchorCountChanged)
    Q_PROPERTY(int advancedAnchorValuesRevision READ advancedAnchorValuesRevision NOTIFY advancedAnchorValuesChanged)

public:
    enum ElementType {
        Slur,
        Tie,
        LaissezVib,
        PartialTie,
        HammerOnPullOff,
    };

    explicit SlurAndTieSettingsModel(QObject* parent, const muse::modularity::ContextPtr& iocCtx, IElementRepositoryService* repository,
                                     ElementType elementType);

    PropertyItem* lineStyle() const;
    PropertyItem* direction() const;
    PropertyItem* tiePlacement() const;
    PropertyItem* minLength() const;
    PropertyItem* advancedEnabled() const;
    int advancedAnchorCount() const;
    int advancedAnchorValuesRevision() const { return m_advancedAnchorValuesRevision; }
    Q_INVOKABLE QVariantMap advancedAnchorOffset(int index) const;
    Q_INVOKABLE void setAdvancedAnchorOffset(int index, double x, double y);
    Q_INVOKABLE double advancedAnchorAngle(int index) const;
    Q_INVOKABLE void setAdvancedAnchorAngle(int index, double angle);
    Q_INVOKABLE double startBendAngle() const;
    Q_INVOKABLE void setStartBendAngle(double angle);
    Q_INVOKABLE double endBendAngle() const;
    Q_INVOKABLE void setEndBendAngle(double angle);
    Q_INVOKABLE void resetAdvancedAnchorAngle(int index);
    Q_INVOKABLE void resetAdvancedAnchorOffset(int index);
    Q_INVOKABLE void addAdvancedAnchor();
    Q_INVOKABLE void removeAdvancedAnchor(int index);
    Q_INVOKABLE void resetAdvancedSlur();

    bool isLaissezVib() const;
    bool isSlur() const;

    bool isTiePlacementAvailable() const;
    bool isMinLengthAvailable() const;
    bool isLineStyleAvailable() const;

    Q_INVOKABLE QVariantList possibleLineStyles() const;

signals:
    void isTiePlacementAvailableChanged(bool available);
    void isMinLengthAvailableChanged(bool available);
    void isLineStyleAvailableChanged(bool available);
    void advancedAnchorCountChanged();
    void advancedAnchorValuesChanged();

private:
    void createProperties() override;
    void loadProperties() override;
    void resetProperties() override;
    void onNotationChanged(const mu::engraving::PropertyIdSet& changedPropertyIdSet,
                          const mu::engraving::StyleIdSet& changedStyleIdSet) override;
    bool shouldUpdateOnEmptyPropertyAndStyleIdSets() const override { return true; }

    void updateIsTiePlacementAvailable();
    void updateIsMinLengthAvailable();
    void updateisLineStyleAvailable();
    void notifyAdvancedAnchorValuesChanged();

    PropertyItem* m_lineStyle = nullptr;
    PropertyItem* m_direction = nullptr;
    PropertyItem* m_tiePlacement = nullptr;
    PropertyItem* m_minLength = nullptr;
    PropertyItem* m_advancedEnabled = nullptr;

    bool m_isTiePlacementAvailable = false;
    bool m_isMinLengthAvailable = false;
    bool m_isLineStyleAvailable = false;

    bool m_isLaissezVib = false;
    bool m_isSlur = false;
    int m_advancedAnchorValuesRevision = 0;
};
}
