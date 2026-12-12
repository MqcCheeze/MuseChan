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

#include "slurandtiesettingsmodel.h"

#include "types/linetypes.h"
#include "types/commontypes.h"

#include "engraving/types/types.h"
#include "engraving/dom/slur.h"
#include "engraving/rendering/iscorerenderer.h"

#include "translation.h"

using namespace mu::inspector;
using namespace mu::engraving;

using IconCode = muse::ui::IconCode::Code;

SlurAndTieSettingsModel::SlurAndTieSettingsModel(QObject* parent, const muse::modularity::ContextPtr& iocCtx,
                                                 IElementRepositoryService* repository, ElementType elementType)
    : AbstractInspectorModel(parent, iocCtx, repository)
{
    if (elementType == ElementType::Slur) {
        m_isSlur = true;
        setModelType(InspectorModelType::TYPE_SLUR);
        setElementType(mu::engraving::ElementType::SLUR);
        setTitle(muse::qtrc("inspector", "Slur"));
        setIcon(IconCode::NOTE_SLUR);
    } else if (elementType == ElementType::Tie) {
        setModelType(InspectorModelType::TYPE_TIE);
        setElementType(mu::engraving::ElementType::TIE);
        setTitle(muse::qtrc("inspector", "Tie"));
        setIcon(IconCode::NOTE_TIE);
    } else if (elementType == ElementType::LaissezVib) {
        setModelType(InspectorModelType::TYPE_LAISSEZ_VIB);
        setElementType(mu::engraving::ElementType::LAISSEZ_VIB);
        setTitle(muse::qtrc("inspector", "Laissez vibrer"));
        setIcon(IconCode::NOTE_LV);
        m_isLaissezVib = true;
    } else if (elementType == ElementType::PartialTie) {
        setModelType(InspectorModelType::TYPE_PARTIAL_TIE);
        setElementType(mu::engraving::ElementType::PARTIAL_TIE);
        setTitle(muse::qtrc("inspector", "Tie (partial)"));
        setIcon(IconCode::NOTE_TIE);
    } else if (elementType == ElementType::HammerOnPullOff) {
        setModelType(InspectorModelType::TYPE_HAMMER_ON_PULL_OFF);
        setElementType(mu::engraving::ElementType::HAMMER_ON_PULL_OFF);
        setTitle(muse::qtrc("inspector", "Hammer-on/pull-off"));
        setIcon(IconCode::NOTE_SLUR);
    }

    createProperties();
}

PropertyItem* SlurAndTieSettingsModel::lineStyle() const
{
    return m_lineStyle;
}

PropertyItem* SlurAndTieSettingsModel::direction() const
{
    return m_direction;
}

PropertyItem* SlurAndTieSettingsModel::tiePlacement() const
{
    return m_tiePlacement;
}

PropertyItem* SlurAndTieSettingsModel::minLength() const
{
    return m_minLength;
}

PropertyItem* SlurAndTieSettingsModel::advancedEnabled() const
{
    return m_advancedEnabled;
}

static SlurSegment* selectedSlurSegment(const QList<EngravingItem*>& elements)
{
    if (elements.size() != 1 || !elements.front()->isSlur()) {
        return nullptr;
    }
    return toSlur(elements.front())->frontSegment();
}

int SlurAndTieSettingsModel::advancedAnchorCount() const
{
    SlurSegment* segment = selectedSlurSegment(m_elementList);
    return segment ? segment->advancedAnchorCount() : 0;
}

QVariantMap SlurAndTieSettingsModel::advancedAnchorOffset(int index) const
{
    SlurSegment* segment = selectedSlurSegment(m_elementList);
    if (!segment || index < 0 || index >= segment->advancedAnchorCount()) {
        return {};
    }
    PointF offset = segment->advancedAnchorOffset(index) / segment->spatium();
    QVariantMap result;
    result.insert("x", offset.x());
    result.insert("y", offset.y());
    return result;
}

void SlurAndTieSettingsModel::setAdvancedAnchorOffset(int index, double x, double y)
{
    SlurSegment* segment = selectedSlurSegment(m_elementList);
    if (!segment || index < 0 || index >= segment->advancedAnchorCount()) {
        return;
    }
    SlurSegment::AdvancedAnchorState state = segment->advancedAnchorState();
    const PointF offset = PointF(x, y) * segment->spatium();
    if (index == 0) {
        state.bezier1Offset = offset;
    } else if (index == 1) {
        state.bezier2Offset = offset;
    } else {
        state.extraOffsets[size_t(index - 2)] = offset;
    }
    beginCommand(TranslatableString("undoableAction", "Change slur anchor offset"));
    segment->undoChangeAdvancedAnchorState(state);
    endCommand();
    updateNotation();
    notifyAdvancedAnchorValuesChanged();
}

double SlurAndTieSettingsModel::advancedAnchorAngle(int index) const
{
    SlurSegment* segment = selectedSlurSegment(m_elementList);
    return segment && index >= -1 && index <= segment->advancedAnchorCount()
           ? segment->advancedAnchorAngle(index) : 0.0;
}

double SlurAndTieSettingsModel::startBendAngle() const
{
    return advancedAnchorAngle(-1);
}

void SlurAndTieSettingsModel::setStartBendAngle(double angle)
{
    setAdvancedAnchorAngle(-1, angle);
}

double SlurAndTieSettingsModel::endBendAngle() const
{
    SlurSegment* segment = selectedSlurSegment(m_elementList);
    return segment ? segment->advancedAnchorAngle(segment->advancedAnchorCount()) : 0.0;
}

void SlurAndTieSettingsModel::setEndBendAngle(double angle)
{
    SlurSegment* segment = selectedSlurSegment(m_elementList);
    if (segment) {
        setAdvancedAnchorAngle(segment->advancedAnchorCount(), angle);
    }
}

void SlurAndTieSettingsModel::setAdvancedAnchorAngle(int index, double angle)
{
    SlurSegment* segment = selectedSlurSegment(m_elementList);
    if (!segment || index < -1 || index > segment->advancedAnchorCount()) {
        return;
    }
    SlurSegment::AdvancedAnchorState state = segment->advancedAnchorState();
    state.angles.resize(size_t(segment->advancedAnchorCount()), 0.0);
    if (index == -1) {
        state.startAngle = angle;
    } else if (index == segment->advancedAnchorCount()) {
        state.endAngle = angle;
    } else {
        state.angles[size_t(index)] = angle;
    }
    beginCommand(TranslatableString("undoableAction", "Change slur bend angle"));
    segment->undoChangeAdvancedAnchorState(state);
    endCommand();
    updateNotation();
    notifyAdvancedAnchorValuesChanged();
}

void SlurAndTieSettingsModel::resetAdvancedAnchorAngle(int index)
{
    setAdvancedAnchorAngle(index, 0.0);
}

void SlurAndTieSettingsModel::resetAdvancedAnchorOffset(int index)
{
    setAdvancedAnchorOffset(index, 0.0, 0.0);
}

void SlurAndTieSettingsModel::addAdvancedAnchor()
{
    if (SlurSegment* segment = selectedSlurSegment(m_elementList)) {
        SlurSegment::AdvancedAnchorState state = segment->advancedAnchorStateWithAddedAnchor();
        beginCommand(TranslatableString("undoableAction", "Add slur anchor point"));
        segment->undoChangeAdvancedAnchorState(state);
        endCommand();
        updateNotation();
        notifyAdvancedAnchorValuesChanged();
    }
}

void SlurAndTieSettingsModel::removeAdvancedAnchor(int index)
{
    if (SlurSegment* segment = selectedSlurSegment(m_elementList)) {
        if (index >= 2 && index < segment->advancedAnchorCount()) {
            SlurSegment::AdvancedAnchorState state = segment->advancedAnchorState();
            state.extraOffsets.erase(state.extraOffsets.begin() + (index - 2));
            if (index - 2 < static_cast<int>(state.extraPositions.size())) {
                state.extraPositions.erase(state.extraPositions.begin() + (index - 2));
            }
            if (index < static_cast<int>(state.angles.size())) {
                state.angles.erase(state.angles.begin() + index);
            }
            beginCommand(TranslatableString("undoableAction", "Remove slur anchor point"));
            segment->undoChangeAdvancedAnchorState(state);
            endCommand();
            updateNotation();
            notifyAdvancedAnchorValuesChanged();
        }
    }
}

void SlurAndTieSettingsModel::resetAdvancedSlur()
{
    if (m_elementList.empty()) {
        return;
    }

    beginCommand(TranslatableString("undoableAction", "Reset advanced slur"));
    for (EngravingItem* item : m_elementList) {
        if (!item || !item->isSlur()) {
            continue;
        }
        if (SlurSegment* segment = toSlur(item)->frontSegment()) {
            segment->undoChangeAdvancedAnchorState({});
        }
        item->undoResetProperty(Pid::SLUR_ADVANCED_ENABLED);
    }
    updateNotation();
    endCommand();
    loadProperties();
}

bool SlurAndTieSettingsModel::isLaissezVib() const
{
    return m_isLaissezVib;
}

bool SlurAndTieSettingsModel::isSlur() const
{
    return m_isSlur;
}

bool SlurAndTieSettingsModel::isTiePlacementAvailable() const
{
    return m_isTiePlacementAvailable;
}

bool SlurAndTieSettingsModel::isMinLengthAvailable() const
{
    return m_isMinLengthAvailable;
}

bool SlurAndTieSettingsModel::isLineStyleAvailable() const
{
    return m_isLineStyleAvailable;
}

QVariantList SlurAndTieSettingsModel::possibleLineStyles() const
{
    QVariantList result {
        object(SlurStyleType::Solid, muse::qtrc("inspector", "Normal", "slur style"), IconCode::LINE_NORMAL),
        object(SlurStyleType::WideDashed, muse::qtrc("inspector", "Wide dashed", "slur style"), IconCode::LINE_WIDE_DASHED),
        object(SlurStyleType::Dashed, muse::qtrc("inspector", "Dashed", "slur style"), IconCode::LINE_DASHED),
        object(SlurStyleType::Dotted, muse::qtrc("inspector", "Dotted", "slur style"), IconCode::LINE_DOTTED)
    };

    return result;
}

void SlurAndTieSettingsModel::createProperties()
{
    m_lineStyle = buildPropertyItem(mu::engraving::Pid::SLUR_STYLE_TYPE);
    m_direction = buildPropertyItem(mu::engraving::Pid::SLUR_DIRECTION);
    m_tiePlacement = buildPropertyItem(mu::engraving::Pid::TIE_PLACEMENT);
    m_minLength = buildPropertyItem(mu::engraving::Pid::MIN_LENGTH);
    m_advancedEnabled = buildPropertyItem(mu::engraving::Pid::SLUR_ADVANCED_ENABLED);
    updateIsTiePlacementAvailable();
    updateIsMinLengthAvailable();
    updateisLineStyleAvailable();
}

void SlurAndTieSettingsModel::loadProperties()
{
    loadPropertyItem(m_lineStyle);
    loadPropertyItem(m_direction);
    loadPropertyItem(m_tiePlacement);
    loadPropertyItem(m_minLength);
    loadPropertyItem(m_advancedEnabled);
    bool hasAdvancedOffsets = false;
    for (EngravingItem* item : m_elementList) {
        if (!item || !item->isSlur()) {
            continue;
        }
        const SlurSegment* segment = toSlur(item)->frontSegment();
        if (segment && (segment->advancedAnchorCount() > 2
                        || !segment->advancedAnchorOffset(0).isNull()
                        || !segment->advancedAnchorOffset(1).isNull()
                        || segment->advancedAnchorAngle(-1) != 0.0
                        || segment->advancedAnchorAngle(segment->advancedAnchorCount()) != 0.0
                        || segment->advancedAnchorAngle(0) != 0.0
                        || segment->advancedAnchorAngle(1) != 0.0)) {
            hasAdvancedOffsets = true;
            break;
        }
    }
    if (hasAdvancedOffsets) {
        m_advancedEnabled->setIsModified(true);
    } else {
        m_advancedEnabled->setIsModified(false);
    }
    notifyAdvancedAnchorValuesChanged();
    updateIsTiePlacementAvailable();
    updateIsMinLengthAvailable();
    updateisLineStyleAvailable();
}

void SlurAndTieSettingsModel::resetProperties()
{
    m_lineStyle->resetToDefault();
    m_direction->resetToDefault();
    m_tiePlacement->resetToDefault();
    m_minLength->resetToDefault();
    resetAdvancedSlur();
}

void SlurAndTieSettingsModel::onNotationChanged(const PropertyIdSet&, const StyleIdSet&)
{
    loadProperties();
}

void SlurAndTieSettingsModel::notifyAdvancedAnchorValuesChanged()
{
    ++m_advancedAnchorValuesRevision;
    emit advancedAnchorValuesChanged();
    emit advancedAnchorCountChanged();
}

void SlurAndTieSettingsModel::updateIsTiePlacementAvailable()
{
    bool available = false;
    for (EngravingItem* item : m_elementList) {
        if (item->isTie()) {
            available = true;
            break;
        }
    }

    if (available != m_isTiePlacementAvailable) {
        m_isTiePlacementAvailable = available;
        emit isTiePlacementAvailableChanged(m_isTiePlacementAvailable);
    }
}

void SlurAndTieSettingsModel::updateIsMinLengthAvailable()
{
    bool available = false;
    for (EngravingItem* item : m_elementList) {
        if (item->isLaissezVib() && !item->style().styleB(Sid::laissezVibUseSmuflSym)) {
            available = true;
            break;
        }
    }

    if (available != m_isMinLengthAvailable) {
        m_isMinLengthAvailable = available;
        emit isMinLengthAvailableChanged(m_isMinLengthAvailable);
    }
}

void SlurAndTieSettingsModel::updateisLineStyleAvailable()
{
    bool available = true;
    for (EngravingItem* item : m_elementList) {
        if (item->isLaissezVib() && item->style().styleB(Sid::laissezVibUseSmuflSym)) {
            available = false;
            break;
        }
    }

    if (available != m_isLineStyleAvailable) {
        m_isLineStyleAvailable = available;
        emit isLineStyleAvailableChanged(m_isLineStyleAvailable);
    }
}
