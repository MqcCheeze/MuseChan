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

#include "textlinesettingsmodel.h"

namespace mu::inspector {
class OttavaSettingsModel : public TextLineSettingsModel
{
    Q_OBJECT
    QML_ELEMENT;
    QML_UNCREATABLE("Not creatable from QML")

    Q_PROPERTY(mu::inspector::PropertyItem * ottavaType READ ottavaType CONSTANT)
    Q_PROPERTY(mu::inspector::PropertyItem * showNumbersOnly READ showNumbersOnly CONSTANT)
    Q_PROPERTY(mu::inspector::PropertyItem * advancedEnabled READ advancedEnabled CONSTANT)
    Q_PROPERTY(int advancedAnchorCount READ advancedAnchorCount NOTIFY advancedAnchorsChanged)
    Q_PROPERTY(int advancedAnchorValuesRevision READ advancedAnchorValuesRevision NOTIFY advancedAnchorsChanged)

public:
    explicit OttavaSettingsModel(QObject* parent, const muse::modularity::ContextPtr& iocCtx, IElementRepositoryService* repository);

    PropertyItem* ottavaType() const;
    PropertyItem* showNumbersOnly() const;
    PropertyItem* advancedEnabled() const;
    int advancedAnchorCount() const;
    int advancedAnchorValuesRevision() const { return m_advancedAnchorValuesRevision; }

    Q_INVOKABLE QVariantList possibleOttavaTypes() const;
    Q_INVOKABLE QVariantMap advancedAnchor(int index) const;
    Q_INVOKABLE QVariantMap startAnchorOffset() const;
    Q_INVOKABLE QVariantMap endAnchorOffset() const;
    Q_INVOKABLE void setStartAnchorOffset(double x, double y);
    Q_INVOKABLE void setEndAnchorOffset(double x, double y);
    Q_INVOKABLE void resetStartAnchorOffset();
    Q_INVOKABLE void resetEndAnchorOffset();
    Q_INVOKABLE void setAdvancedAnchor(int index, double position, double verticalOffset);
    Q_INVOKABLE void resetAdvancedAnchor(int index);
    Q_INVOKABLE void removeAdvancedAnchor(int index);
    Q_INVOKABLE void addAdvancedAnchor();
    Q_INVOKABLE void resetAdvancedOttava();

signals:
    void advancedAnchorsChanged();

protected:
    void updateStartAndEndHookTypes() override;

private:
    void createProperties() override;
    void loadProperties() override;
    void resetProperties() override;
    void onNotationChanged(const mu::engraving::PropertyIdSet& changedPropertyIdSet,
                           const mu::engraving::StyleIdSet& changedStyleIdSet) override;
    void notifyAdvancedAnchorsChanged();

    PropertyItem* m_ottavaType = nullptr;
    PropertyItem* m_showNumbersOnly = nullptr;
    PropertyItem* m_advancedEnabled = nullptr;
    int m_advancedAnchorValuesRevision = 0;
};
}
