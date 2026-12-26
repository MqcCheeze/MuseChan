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

#include "notationselectionfilter.h"

#include "log.h"

using namespace muse;
using namespace mu::notation;
using namespace mu::engraving;

NotationSelectionFilter::NotationSelectionFilter(const IGetScore* getScore, const std::function<void()>& selectionChangedCallback,
                                                 const std::function<void()>& timeSignaturesChangedCallback)
    : m_getScore(getScore), m_selectionChangedCallback(selectionChangedCallback),
    m_timeSignaturesChangedCallback(timeSignaturesChangedCallback)
{
}

bool NotationSelectionFilter::isSelectionTypeFiltered(const SelectionFilterTypesVariant& variant) const
{
    return score()->selectionFilter().isFiltered(variant);
}

SelectionFilter NotationSelectionFilter::filter() const
{
    return score()->selectionFilter();
}

void NotationSelectionFilter::setSelectionTypeFiltered(const SelectionFilterTypesVariant& variant, bool filtered)
{
    SelectionFilter updated = filter();
    updated.setFiltered(variant, filtered);
    setFilter(updated);
}

void NotationSelectionFilter::setFilter(const SelectionFilter& filter)
{
    engraving::Selection& selection = score()->selection();
    const bool hadTimeSignatures = isSelectionTypeFiltered(ElementsSelectionFilterTypes::TIME_SIGNATURE);

    score()->selectionFilter() = filter;
    score()->setSelectionChanged(true);

    if (selection.isRange()) {
        selection.updateSelectedElements();
    }
    if (hadTimeSignatures != isSelectionTypeFiltered(ElementsSelectionFilterTypes::TIME_SIGNATURE)
        && m_timeSignaturesChangedCallback) {
        m_timeSignaturesChangedCallback();
    }
    m_selectionChangedCallback();
}

bool NotationSelectionFilter::includeSingleNotes() const
{
    return score()->selectionFilter().includeSingleNotes();
}

void NotationSelectionFilter::setIncludeSingleNotes(bool include)
{
    SelectionFilter updated = filter();
    updated.setIncludeSingleNotes(include);
    setFilter(updated);
}

mu::engraving::Score* NotationSelectionFilter::score() const
{
    return m_getScore->score();
}
