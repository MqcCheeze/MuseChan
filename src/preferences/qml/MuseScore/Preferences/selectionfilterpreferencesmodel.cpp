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
#include "selectionfilterpreferencesmodel.h"

#include <algorithm>
#include "translation.h"

using namespace mu::preferences;
using namespace mu::notation;
using namespace mu::engraving;

SelectionFilterPreferencesModel::SelectionFilterPreferencesModel(QObject* parent)
    : QAbstractListModel(parent), muse::Contextable(muse::iocCtxForQmlObject(this))
{
}

void SelectionFilterPreferencesModel::load()
{
    beginResetModel();
    m_options.clear();
    const QString voices = muse::qtrc("notation", "Voices");
    for (size_t i = 0; i < NUM_VOICES_SELECTION_FILTER_TYPES; ++i) {
        m_options.push_back({ muse::qtrc("notation", "Voice %1").arg(i + 1), voices,
                              static_cast<VoicesSelectionFilterTypes>(1u << i) });
    }
    const QString chords = muse::qtrc("notation", "Chords");
    const char* noteNames[] = { QT_TRANSLATE_NOOP("notation", "Top note"), QT_TRANSLATE_NOOP("notation", "Seventh note"), QT_TRANSLATE_NOOP(
                                    "notation", "Sixth note"), QT_TRANSLATE_NOOP("notation", "Fifth note"), QT_TRANSLATE_NOOP("notation",
                                                                                                                              "Fourth note"),
                                QT_TRANSLATE_NOOP("notation", "Third note"), QT_TRANSLATE_NOOP("notation", "Second note"),
                                QT_TRANSLATE_NOOP("notation",
                                                  "Bottom note") };
    for (size_t i = 0; i < NUM_NOTES_IN_CHORD_SELECTION_FILTER_TYPES; ++i) {
        m_options.push_back({ muse::qtrc("notation", noteNames[i]), chords,
                              static_cast<NotesInChordSelectionFilterTypes>(1u << i) });
    }
    m_options.push_back({ muse::qtrc("notation", "Include single notes"), chords, NotesInChordSelectionFilterTypes::NONE, true });
    const QString elements = muse::qtrc("notation", "Notation elements");
    const char* elementNames[] = {
        QT_TRANSLATE_NOOP("notation", "Dynamics"), QT_TRANSLATE_NOOP("notation", "Hairpins"), QT_TRANSLATE_NOOP("notation", "Fingerings"),
        QT_TRANSLATE_NOOP("notation", "Lyrics"), QT_TRANSLATE_NOOP("notation", "Chord symbols"),
        QT_TRANSLATE_NOOP("notation", "Other text"), QT_TRANSLATE_NOOP("notation", "Articulations"), QT_TRANSLATE_NOOP("notation",
                                                                                                                       "Ornaments"),
        QT_TRANSLATE_NOOP("notation", "Slurs"), QT_TRANSLATE_NOOP("notation", "Ties"),
        QT_TRANSLATE_NOOP("notation", "Figured bass"), QT_TRANSLATE_NOOP("notation", "Ottavas"),
        QT_TRANSLATE_NOOP("notation", "Pedal lines"), QT_TRANSLATE_NOOP("notation", "Other lines"), QT_TRANSLATE_NOOP("notation",
                                                                                                                      "Arpeggios"),
        QT_TRANSLATE_NOOP("notation", "Glissandos"), QT_TRANSLATE_NOOP("notation", "Fretboard diagrams"), QT_TRANSLATE_NOOP("notation",
                                                                                                                            "Breath marks"),
        QT_TRANSLATE_NOOP("notation", "Tremolos"),
        QT_TRANSLATE_NOOP("notation", "Grace notes"), QT_TRANSLATE_NOOP("notation", "Time signatures"), QT_TRANSLATE_NOOP("notation",
                                                                                                                          "Key signatures"),
        QT_TRANSLATE_NOOP("notation", "Repeat barlines"), QT_TRANSLATE_NOOP("notation", "Repeat brackets"), QT_TRANSLATE_NOOP("notation",
                                                                                                                              "Repeat navigation markings"),
        QT_TRANSLATE_NOOP("notation", "Tempo markings"),
        QT_TRANSLATE_NOOP("notation", "Instrument changes"), QT_TRANSLATE_NOOP("notation", "Barlines")
    };
    static_assert(std::size(elementNames) == NUM_ELEMENTS_SELECTION_FILTER_TYPES);
    for (size_t i = 0; i < NUM_ELEMENTS_SELECTION_FILTER_TYPES; ++i) {
        m_options.push_back({ muse::qtrc("notation", elementNames[i]), elements,
                              static_cast<ElementsSelectionFilterTypes>(1u << i) });
    }
    m_filter = configuration()->defaultSelectionFilter();
    endResetModel();
    configuration()->selectionFilterPreferencesChanged().onNotify(this, [this]() {
        emit presetsChanged();
    });
    emit presetsChanged();
}

int SelectionFilterPreferencesModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_options.size());
}

QVariant SelectionFilterPreferencesModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= rowCount()) {
        return {};
    }
    const Option& option = m_options[index.row()];
    switch (role) {
    case TitleRole: return option.title;
    case SelectedRole: return option.singleNotes ? m_filter.includeSingleNotes() : m_filter.isFiltered(option.type);
    case CategoryRole: return option.category;
    case StartsCategoryRole: return index.row() == 0 || m_options[index.row() - 1].category != option.category;
    }
    return {};
}

QHash<int, QByteArray> SelectionFilterPreferencesModel::roleNames() const
{
    return { { TitleRole, "title" }, { SelectedRole, "isSelected" }, { CategoryRole, "category" },
        { StartsCategoryRole, "startsCategory" } };
}

QVariantList SelectionFilterPreferencesModel::presets() const
{
    QVariantList result { QVariantMap { { "text", muse::qtrc("notation", "Default") }, { "value", "" } } };
    for (const SelectionFilterPreset& preset : configuration()->selectionFilterPresets()) {
        const QString name = QString::fromStdString(preset.name);
        result.append(QVariantMap { { "text", name }, { "value", name } });
    }
    return result;
}

QString SelectionFilterPreferencesModel::currentPresetName() const { return m_currentPresetName; }
QString SelectionFilterPreferencesModel::errorMessage() const { return m_error; }

void SelectionFilterPreferencesModel::setSelected(int row, bool selected)
{
    if (row < 0 || row >= rowCount()) {
        return;
    }
    const Option& option = m_options[row];
    if (option.singleNotes) {
        m_filter.setIncludeSingleNotes(selected);
    } else {
        m_filter.setFiltered(option.type, selected);
    }
    emit dataChanged(index(row), index(row), { SelectedRole });
}

void SelectionFilterPreferencesModel::notifyFilterChanged()
{
    emit dataChanged(index(0), index(rowCount() - 1), { SelectedRole });
    emit currentPresetChanged();
    setError({});
}

void SelectionFilterPreferencesModel::choosePreset(const QString& name)
{
    if (name.isEmpty()) {
        m_filter = configuration()->defaultSelectionFilter();
    } else {
        const auto presets = configuration()->selectionFilterPresets();
        auto item = std::find_if(presets.begin(), presets.end(), [&name](const SelectionFilterPreset& preset) {
            return QString::fromStdString(preset.name) == name;
        });
        if (item == presets.end()) {
            return;
        }
        m_filter = item->filter;
    }
    m_currentPresetName = name;
    notifyFilterChanged();
}

bool SelectionFilterPreferencesModel::savePreset(const QString& name)
{
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty() || trimmed.size() > 60) {
        setError(muse::qtrc("preferences", "Enter a preset name with 1 to 60 characters."));
        return false;
    }
    auto presets = configuration()->selectionFilterPresets();
    auto item = std::find_if(presets.begin(), presets.end(), [&trimmed](const SelectionFilterPreset& preset) {
        return QString::fromStdString(preset.name) == trimmed;
    });
    if (item == presets.end()) {
        presets.push_back({ trimmed.toStdString(), m_filter });
    } else {
        item->filter = m_filter;
    }
    configuration()->setSelectionFilterPresets(presets);
    m_currentPresetName = trimmed;
    notifyFilterChanged();
    return true;
}

void SelectionFilterPreferencesModel::deletePreset()
{
    if (m_currentPresetName.isEmpty()) {
        return;
    }
    auto presets = configuration()->selectionFilterPresets();
    presets.erase(std::remove_if(presets.begin(), presets.end(), [this](const SelectionFilterPreset& preset) {
        return QString::fromStdString(preset.name) == m_currentPresetName;
    }), presets.end());
    configuration()->setSelectionFilterPresets(presets);
    choosePreset({});
}

void SelectionFilterPreferencesModel::saveAsDefault()
{
    configuration()->setDefaultSelectionFilter(m_filter);
    m_currentPresetName.clear();
    notifyFilterChanged();
}

void SelectionFilterPreferencesModel::resetDefaults()
{
    m_filter = SelectionFilter();
    configuration()->setDefaultSelectionFilter(m_filter);
    m_currentPresetName.clear();
    notifyFilterChanged();
}

void SelectionFilterPreferencesModel::setError(const QString& error)
{
    if (m_error != error) {
        m_error = error;
        emit errorMessageChanged();
    }
}
