/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2025 MuseScore Limited and others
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

#include "abstractselectionfiltermodel.h"
#include "notation/inotationconfiguration.h"
#include "uicomponents/qml/Muse/UiComponents/menuitem.h"

namespace mu::notation {
class ElementsSelectionFilterModel : public AbstractSelectionFilterModel
{
    Q_OBJECT

    QML_ELEMENT

    Q_PROPERTY(QVariantList presets READ presets NOTIFY presetsChanged)
    Q_PROPERTY(QString currentPresetId READ currentPresetId NOTIFY maskStatesChanged)
    Q_PROPERTY(int repeatsRow READ repeatsRow NOTIFY maskStatesChanged)
    Q_PROPERTY(QVariantList repeatOptions READ repeatOptions NOTIFY maskStatesChanged)
    Q_PROPERTY(bool timeSignaturesSelected READ timeSignaturesSelected WRITE setTimeSignaturesSelected NOTIFY maskStatesChanged)
    Q_PROPERTY(QString timeSignaturesToolTip READ timeSignaturesToolTip CONSTANT)

    muse::GlobalInject<INotationConfiguration> configuration;

public:
    explicit ElementsSelectionFilterModel(QObject* parent = nullptr);

    QVariant data(const QModelIndex& index, int role) const override;
    QVariantList presets() const;
    QString currentPresetId() const;
    Q_INVOKABLE void applyPreset(const QString& id);
    int repeatsRow() const;
    QVariantList repeatOptions();
    Q_INVOKABLE void toggleRepeatOption(const QString& id);

    bool timeSignaturesSelected() const;
    void setTimeSignaturesSelected(bool selected);
    QString timeSignaturesToolTip() const;

signals:
    void presetsChanged();

private:
    void loadTypes() override;
    muse::uicomponents::MenuItemList m_repeatOptions;
    QString m_lastPresetId;

    SelectionFilterTypesVariant getAllMask() const override { return engraving::ElementsSelectionFilterTypes::ALL; }
    SelectionFilterTypesVariant getNoneMask() const override { return engraving::ElementsSelectionFilterTypes::NONE; }

    QString titleForType(const engraving::SelectionFilterTypesVariant& variant) const override;
    QString toolTipForType(const engraving::SelectionFilterTypesVariant& variant) const override;
};
}
