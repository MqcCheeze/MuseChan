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

#include "elementsselectionfiltermodel.h"
#include "notation/inotationselectionfilter.h"

#include "log.h"
#include "translation.h"

using namespace mu::notation;
using namespace mu::engraving;

ElementsSelectionFilterModel::ElementsSelectionFilterModel(QObject* parent)
    : AbstractSelectionFilterModel(parent)
{
    configuration()->selectionFilterPreferencesChanged().onNotify(this, [this]() {
        emit presetsChanged();
        emit maskStatesChanged();
    });
    const std::pair<const char*, muse::TranslatableString> options[] = {
        { "barlines", muse::TranslatableString("notation", "Repeat barlines") },
        { "endings", muse::TranslatableString("notation", "Repeat brackets") },
        { "navigation", muse::TranslatableString("notation", "Navigation markings (segno, coda, D.C., D.S.)") }
    };
    for (const auto& option : options) {
        auto item = new muse::uicomponents::MenuItem(this);
        item->setId(option.first);
        item->setTitle(option.second);
        item->setCheckable(true);
        item->setState(muse::ui::UiActionState::make_enabled());
        m_repeatOptions.append(item);
    }
}

void ElementsSelectionFilterModel::loadTypes()
{
    m_types << ElementsSelectionFilterTypes::ALL;

    for (size_t i = 0; i < NUM_ELEMENTS_SELECTION_FILTER_TYPES; i++) {
        const auto type = static_cast<ElementsSelectionFilterTypes>(1 << i);
        if (type == ElementsSelectionFilterTypes::REPEAT_BARLINE) {
            m_types << ElementsSelectionFilterTypes::REPEATS;
        } else if (type != ElementsSelectionFilterTypes::TIME_SIGNATURE
                   && type != ElementsSelectionFilterTypes::REPEAT_ENDING
                   && type != ElementsSelectionFilterTypes::REPEAT_NAVIGATION) {
            m_types << type;
        }
    }
}

QString ElementsSelectionFilterModel::titleForType(const SelectionFilterTypesVariant& variant) const
{
    const ElementsSelectionFilterTypes type = std::get<ElementsSelectionFilterTypes>(variant);

    switch (type) {
    case ElementsSelectionFilterTypes::ALL:
        return muse::qtrc("notation", "All");
    case ElementsSelectionFilterTypes::DYNAMIC:
        return muse::qtrc("notation", "Dynamics");
    case ElementsSelectionFilterTypes::HAIRPIN:
        return muse::qtrc("notation", "Hairpins");
    case ElementsSelectionFilterTypes::FINGERING:
        return muse::qtrc("notation", "Fingerings");
    case ElementsSelectionFilterTypes::LYRICS:
        return muse::qtrc("notation", "Lyrics");
    case ElementsSelectionFilterTypes::CHORD_SYMBOL:
        return muse::qtrc("notation", "Chord symbols");
    case ElementsSelectionFilterTypes::OTHER_TEXT:
        return muse::qtrc("notation", "Other text");
    case ElementsSelectionFilterTypes::ARTICULATION:
        return muse::qtrc("notation", "Articulations");
    case ElementsSelectionFilterTypes::ORNAMENT:
        return muse::qtrc("notation", "Ornaments");
    case ElementsSelectionFilterTypes::SLUR:
        return muse::qtrc("notation", "Slurs");
    case ElementsSelectionFilterTypes::TIE:
        return muse::qtrc("notation", "Ties");
    case ElementsSelectionFilterTypes::FIGURED_BASS:
        return muse::qtrc("notation", "Figured bass");
    case ElementsSelectionFilterTypes::OTTAVA:
        return muse::qtrc("notation", "Ottavas");
    case ElementsSelectionFilterTypes::PEDAL_LINE:
        return muse::qtrc("notation", "Pedal lines");
    case ElementsSelectionFilterTypes::OTHER_LINE:
        return muse::qtrc("notation", "Other lines");
    case ElementsSelectionFilterTypes::ARPEGGIO:
        return muse::qtrc("notation", "Arpeggios");
    case ElementsSelectionFilterTypes::GLISSANDO:
        return muse::qtrc("notation", "Glissandos");
    case ElementsSelectionFilterTypes::FRET_DIAGRAM:
        return muse::qtrc("notation", "Fretboard diagrams");
    case ElementsSelectionFilterTypes::BREATH:
        return muse::qtrc("notation", "Breath marks");
    case ElementsSelectionFilterTypes::TREMOLO:
        return muse::qtrc("notation", "Tremolos");
    case ElementsSelectionFilterTypes::GRACE_NOTE:
        return muse::qtrc("notation", "Grace notes");
    case ElementsSelectionFilterTypes::BARLINE:
        return muse::qtrc("notation", "Barlines");
    case ElementsSelectionFilterTypes::KEY_SIGNATURE:
        return muse::qtrc("notation", "Key signatures");
    case ElementsSelectionFilterTypes::REPEATS:
        return muse::qtrc("notation", "Repeats");
    case ElementsSelectionFilterTypes::REPEAT_BARLINE:
        return muse::qtrc("notation", "Repeat barlines");
    case ElementsSelectionFilterTypes::REPEAT_ENDING:
        return muse::qtrc("notation", "Repeat brackets");
    case ElementsSelectionFilterTypes::REPEAT_NAVIGATION:
        return muse::qtrc("notation", "Repeat navigation markings");
    case ElementsSelectionFilterTypes::TEMPO_MARKING:
        return muse::qtrc("notation", "Tempo markings");
    case ElementsSelectionFilterTypes::INSTRUMENT_CHANGE:
        return muse::qtrc("notation", "Instrument changes");
    case ElementsSelectionFilterTypes::TIME_SIGNATURE:
        return muse::qtrc("notation", "Time signatures");
    case ElementsSelectionFilterTypes::NONE:
        break;
    }

    return {};
}

QString ElementsSelectionFilterModel::toolTipForType(const SelectionFilterTypesVariant& variant) const
{
    if (variant == SelectionFilterTypesVariant(ElementsSelectionFilterTypes::TIME_SIGNATURE)) {
        return muse::qtrc("notation",
                          "When selected, Paste inserts the copied passage with its time signatures and barlines. When deselected, Paste uses normal behavior. Changing this setting updates the copied passage while the source range is still selected. Special Paste uses the filter chosen in Preferences.");
    }
    return {};
}

bool ElementsSelectionFilterModel::timeSignaturesSelected() const
{
    return isFiltered(ElementsSelectionFilterTypes::TIME_SIGNATURE);
}

void ElementsSelectionFilterModel::setTimeSignaturesSelected(bool selected)
{
    setFiltered(ElementsSelectionFilterTypes::TIME_SIGNATURE, selected);
    notifyAboutDataChanged(index(0), ElementsSelectionFilterTypes::TIME_SIGNATURE);
}

QString ElementsSelectionFilterModel::timeSignaturesToolTip() const
{
    return toolTipForType(ElementsSelectionFilterTypes::TIME_SIGNATURE);
}

QVariant ElementsSelectionFilterModel::data(const QModelIndex& index, int role) const
{
    if (index.isValid() && index.row() == repeatsRow() && (role == IsSelectedRole || role == IsIndeterminateRole)) {
        const bool barlines = isFiltered(ElementsSelectionFilterTypes::REPEAT_BARLINE);
        const bool endings = isFiltered(ElementsSelectionFilterTypes::REPEAT_ENDING);
        const bool navigation = isFiltered(ElementsSelectionFilterTypes::REPEAT_NAVIGATION);
        const bool all = barlines && endings && navigation;
        return role == IsSelectedRole ? all : (barlines || endings || navigation) && !all;
    }
    return AbstractSelectionFilterModel::data(index, role);
}

QVariantList ElementsSelectionFilterModel::presets() const
{
    QVariantList result;
    for (const SelectionFilterPreset& preset : configuration()->selectionFilterPresets()) {
        const QString name = QString::fromStdString(preset.name);
        result.append(QVariantMap { { "text", name }, { "value", "preset:" + name } });
    }
    return result;
}

QString ElementsSelectionFilterModel::currentPresetId() const
{
    const auto filter = currentNotationSelectionFilter();
    if (!filter) {
        return "default";
    }
    const SelectionFilter current = filter->filter();
    for (const SelectionFilterPreset& preset : configuration()->selectionFilterPresets()) {
        if (m_lastPresetId == "preset:" + QString::fromStdString(preset.name) && current == preset.filter) {
            return m_lastPresetId;
        }
    }
    if (current == configuration()->defaultSelectionFilter()) {
        return "default";
    }
    for (const SelectionFilterPreset& preset : configuration()->selectionFilterPresets()) {
        if (current == preset.filter) {
            return "preset:" + QString::fromStdString(preset.name);
        }
    }
    return "custom";
}

void ElementsSelectionFilterModel::applyPreset(const QString& id)
{
    const auto filter = currentNotationSelectionFilter();
    if (!filter) {
        return;
    }
    if (id == "default") {
        m_lastPresetId = id;
        filter->setFilter(configuration()->defaultSelectionFilter());
    } else if (id.startsWith("preset:")) {
        for (const SelectionFilterPreset& preset : configuration()->selectionFilterPresets()) {
            if (QString::fromStdString(preset.name) == id.mid(7)) {
                m_lastPresetId = id;
                filter->setFilter(preset.filter);
                break;
            }
        }
    }
    emit maskStatesChanged();
}

int ElementsSelectionFilterModel::repeatsRow() const
{
    return m_types.indexOf(SelectionFilterTypesVariant(ElementsSelectionFilterTypes::REPEATS));
}

QVariantList ElementsSelectionFilterModel::repeatOptions()
{
    const ElementsSelectionFilterTypes types[] = {
        ElementsSelectionFilterTypes::REPEAT_BARLINE, ElementsSelectionFilterTypes::REPEAT_ENDING,
        ElementsSelectionFilterTypes::REPEAT_NAVIGATION
    };
    QVariantList result;
    for (int i = 0; i < m_repeatOptions.size(); ++i) {
        m_repeatOptions[i]->setChecked(isFiltered(types[i]));
        result.append(QVariant::fromValue(m_repeatOptions[i]));
    }
    return result;
}

void ElementsSelectionFilterModel::toggleRepeatOption(const QString& id)
{
    const std::map<QString, ElementsSelectionFilterTypes> types {
        { "barlines", ElementsSelectionFilterTypes::REPEAT_BARLINE },
        { "endings", ElementsSelectionFilterTypes::REPEAT_ENDING },
        { "navigation", ElementsSelectionFilterTypes::REPEAT_NAVIGATION }
    };
    auto item = types.find(id);
    if (item == types.end()) {
        return;
    }
    setFiltered(item->second, !isFiltered(item->second));
    notifyAboutDataChanged(index(repeatsRow()), ElementsSelectionFilterTypes::REPEATS);
}
