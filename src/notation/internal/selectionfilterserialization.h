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

#include "serialization/json.h"
#include "engraving/dom/selectionfilter.h"

namespace mu::notation::selectionfilterserialization {
template<typename Type>
int filterMask(const mu::engraving::SelectionFilter& filter, size_t count)
{
    int mask = 0;
    for (size_t i = 0; i < count; ++i) {
        if (filter.isFiltered(static_cast<Type>(1u << i))) {
            mask |= 1u << i;
        }
    }
    return mask;
}

inline muse::JsonObject filterToJson(const mu::engraving::SelectionFilter& filter)
{
    using namespace mu::engraving;
    muse::JsonObject json;
    json.set("voices", filterMask<VoicesSelectionFilterTypes>(filter, NUM_VOICES_SELECTION_FILTER_TYPES));
    json.set("notes", filterMask<NotesInChordSelectionFilterTypes>(filter, NUM_NOTES_IN_CHORD_SELECTION_FILTER_TYPES));
    json.set("elements", filterMask<ElementsSelectionFilterTypes>(filter, NUM_ELEMENTS_SELECTION_FILTER_TYPES));
    json.set("includeSingleNotes", filter.includeSingleNotes());
    return json;
}

template<typename Type>
void readMask(mu::engraving::SelectionFilter& filter, const muse::JsonObject& json, const std::string& key, size_t count)
{
    if (!json.contains(key)) {
        return;
    }
    const unsigned int mask = json.value(key, filterMask<Type>(filter, count)).toInt();
    for (size_t i = 0; i < count; ++i) {
        filter.setFiltered(static_cast<Type>(1u << i), mask & (1u << i));
    }
}

inline mu::engraving::SelectionFilter filterFromJson(const muse::JsonObject& json)
{
    using namespace mu::engraving;
    SelectionFilter filter;
    readMask<VoicesSelectionFilterTypes>(filter, json, "voices", NUM_VOICES_SELECTION_FILTER_TYPES);
    readMask<NotesInChordSelectionFilterTypes>(filter, json, "notes", NUM_NOTES_IN_CHORD_SELECTION_FILTER_TYPES);
    readMask<ElementsSelectionFilterTypes>(filter, json, "elements", NUM_ELEMENTS_SELECTION_FILTER_TYPES);
    filter.setIncludeSingleNotes(json.value("includeSingleNotes", true).toBool());
    return filter;
}
}
