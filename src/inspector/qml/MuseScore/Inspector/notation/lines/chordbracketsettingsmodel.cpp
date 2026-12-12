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

#include "chordbracketsettingsmodel.h"

#include <cmath>

#include "engraving/dom/arpeggio.h"
#include "engraving/dom/chordbracket.h"

using namespace mu::inspector;
using namespace mu::engraving;

ChordBracketSettingsModel::ChordBracketSettingsModel(QObject* parent, const muse::modularity::ContextPtr& iocCtx,
                                                     IElementRepositoryService* repository)
    : AbstractInspectorModel{parent, iocCtx, repository}
{
    setModelType(InspectorModelType::TYPE_CHORD_BRACKET);
    setElementType(mu::engraving::ElementType::CHORD_BRACKET);
    setTitle(muse::qtrc("inspector", "Chord bracket"));

    createProperties();
}

void ChordBracketSettingsModel::createProperties()
{
    m_bracketRightSide = buildPropertyItem(Pid::BRACKET_RIGHT_SIDE);
    m_hookPos = buildPropertyItem(Pid::BRACKET_HOOK_POS);
    m_hookLen = buildPropertyItem(Pid::BRACKET_HOOK_LEN);
    m_verticalLen = buildPropertyItem(Pid::BRACKET_VERTICAL_LEN);
    m_avoidMoreElements = buildPropertyItem(Pid::BRACKET_AVOID_MORE_ELEMENTS);
}

void ChordBracketSettingsModel::loadProperties()
{
    loadPropertyItem(m_bracketRightSide);
    loadPropertyItem(m_hookPos);
    loadPropertyItem(m_hookLen);
    loadPropertyItem(m_verticalLen);
    loadPropertyItem(m_avoidMoreElements);

    bool allChordBrackets = !m_elementList.isEmpty();
    bool hasVerticalLength = false;
    bool hasUndefinedVerticalLength = false;
    double verticalLength = 0.0;
    for (EngravingItem* item : m_elementList) {
        if (!item->isChordBracket()) {
            allChordBrackets = false;
            break;
        }

        const ChordBracket* bracket = toChordBracket(item);
        double currentLength = bracket->verticalLength().val();
        if (currentLength == 0.0 && bracket->ldata()) {
            currentLength = bracket->ldata()->bottom / bracket->spatium();
        }

        if (!hasVerticalLength) {
            verticalLength = currentLength;
            hasVerticalLength = true;
        } else if (std::abs(verticalLength - currentLength) > 1e-6) {
            hasUndefinedVerticalLength = true;
            break;
        }
    }
    if (allChordBrackets && hasVerticalLength) {
        m_verticalLen->updateCurrentValue(hasUndefinedVerticalLength ? QVariant() : QVariant(verticalLength));
    }

    updateIsBracket();
}

void ChordBracketSettingsModel::resetProperties()
{
    m_bracketRightSide->resetToDefault();
    m_hookPos->resetToDefault();
    m_hookLen->resetToDefault();
    m_verticalLen->resetToDefault();
    m_avoidMoreElements->resetToDefault();
}

void ChordBracketSettingsModel::onNotationChanged(const PropertyIdSet&, const StyleIdSet&)
{
    loadProperties();
}

void ChordBracketSettingsModel::updateIsBracket()
{
    bool isBracket = true;
    for (EngravingItem* item : m_elementList) {
        if (item->isArpeggio() && toArpeggio(item)->arpeggioType() != ArpeggioType::BRACKET) {
            isBracket = false;
            break;
        }
    }

    if (m_isBracket != isBracket) {
        m_isBracket = isBracket;
        emit isBracketChanged(m_isBracket);
    }
}
