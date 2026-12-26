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

#include <QAbstractListModel>
#include <qqmlintegration.h>
#include "async/asyncable.h"
#include "modularity/ioc.h"
#include "notation/inotationconfiguration.h"

namespace mu::preferences {
class SelectionFilterPreferencesModel : public QAbstractListModel, public muse::Contextable, public muse::async::Asyncable
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QVariantList presets READ presets NOTIFY presetsChanged)
    Q_PROPERTY(QString currentPresetName READ currentPresetName NOTIFY currentPresetChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged)

    muse::GlobalInject<notation::INotationConfiguration> configuration;

public:
    explicit SelectionFilterPreferencesModel(QObject* parent = nullptr);
    Q_INVOKABLE void load();
    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    QVariantList presets() const;
    QString currentPresetName() const;
    QString errorMessage() const;

    Q_INVOKABLE void setSelected(int row, bool selected);
    Q_INVOKABLE void choosePreset(const QString& name);
    Q_INVOKABLE bool savePreset(const QString& name);
    Q_INVOKABLE void deletePreset();
    Q_INVOKABLE void saveAsDefault();
    Q_INVOKABLE void resetDefaults();

signals:
    void presetsChanged();
    void currentPresetChanged();
    void errorMessageChanged();

private:
    enum Roles {
        TitleRole = Qt::UserRole + 1, SelectedRole, CategoryRole, StartsCategoryRole
    };
    struct Option {
        QString title;
        QString category;
        engraving::SelectionFilterTypesVariant type;
        bool singleNotes = false;
    };
    void notifyFilterChanged();
    void setError(const QString& error);
    std::vector<Option> m_options;
    engraving::SelectionFilter m_filter;
    QString m_currentPresetName;
    QString m_error;
};
}
