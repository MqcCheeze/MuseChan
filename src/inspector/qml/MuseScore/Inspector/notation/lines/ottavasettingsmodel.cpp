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

#include "ottavasettingsmodel.h"

#include <algorithm>
#include <utility>

#include "translation.h"

#include "engraving/dom/ottava.h"

#include "ui/view/iconcodes.h"

using namespace mu::inspector;

using IconCode = muse::ui::IconCode::Code;

OttavaSettingsModel::OttavaSettingsModel(QObject* parent, const muse::modularity::ContextPtr& iocCtx, IElementRepositoryService* repository)
    : TextLineSettingsModel(parent, iocCtx, repository, mu::engraving::ElementType::OTTAVA)
{
    setTitle(muse::qtrc("inspector", "Ottava"));
    setModelType(InspectorModelType::TYPE_OTTAVA);
    setIcon(muse::ui::IconCode::Code::OTTAVA);

    createProperties();
}

PropertyItem* OttavaSettingsModel::ottavaType() const
{
    return m_ottavaType;
}

PropertyItem* OttavaSettingsModel::showNumbersOnly() const
{
    return m_showNumbersOnly;
}

PropertyItem* OttavaSettingsModel::advancedEnabled() const
{
    return m_advancedEnabled;
}

static mu::engraving::Ottava* selectedOttava(const QList<mu::engraving::EngravingItem*>& elements)
{
    if (elements.size() != 1 || !elements.front()) {
        return nullptr;
    }
    if (elements.front()->isOttava()) {
        return mu::engraving::toOttava(elements.front());
    }
    if (elements.front()->isOttavaSegment()) {
        return mu::engraving::toOttavaSegment(elements.front())->ottava();
    }
    return nullptr;
}

static mu::engraving::OttavaSegment* selectedOttavaSegment(const IElementRepositoryService* repository,
                                                           const mu::engraving::Ottava* ottava)
{
    if (!repository || !ottava) {
        return nullptr;
    }
    for (mu::engraving::EngravingItem* item : repository->takeAllElements()) {
        if (item && item->isOttavaSegment()) {
            auto* segment = mu::engraving::toOttavaSegment(item);
            if (segment->ottava() == ottava) {
                return segment;
            }
        }
    }
    return nullptr;
}

static std::pair<double, double> advancedAnchorPositionBounds(const mu::engraving::OttavaAdvancedState& state, int index)
{
    const double leftPosition = index == 0 ? 0.0 : state.anchors[size_t(index - 1)].x();
    const double rightPosition = index + 1 == static_cast<int>(state.anchors.size())
                                 ? 1.0 : state.anchors[size_t(index + 1)].x();
    const double minAnchorGap = std::min(0.005, (rightPosition - leftPosition) * 0.25);
    return { leftPosition + minAnchorGap, rightPosition - minAnchorGap };
}

int OttavaSettingsModel::advancedAnchorCount() const
{
    const auto* ottava = selectedOttava(m_elementList);
    return ottava ? ottava->advancedAnchorCount() : 0;
}

QVariantMap OttavaSettingsModel::advancedAnchor(int index) const
{
    const auto* ottava = selectedOttava(m_elementList);
    if (!ottava || index < 0 || index >= ottava->advancedAnchorCount()) {
        return {};
    }
    const mu::engraving::PointF anchor = ottava->advancedAnchor(index);
    return { { "position", anchor.x() * 100.0 }, { "verticalOffset", anchor.y() } };
}

static QVariantMap ottavaAnchorOffset(const mu::engraving::PointF& offset)
{
    return { { "x", offset.x() }, { "y", offset.y() } };
}

QVariantMap OttavaSettingsModel::startAnchorOffset() const
{
    const auto* ottava = selectedOttava(m_elementList);
    return ottava ? ottavaAnchorOffset(ottava->advancedStartOffset()) : QVariantMap();
}

QVariantMap OttavaSettingsModel::endAnchorOffset() const
{
    const auto* ottava = selectedOttava(m_elementList);
    return ottava ? ottavaAnchorOffset(ottava->advancedEndOffset()) : QVariantMap();
}

void OttavaSettingsModel::setStartAnchorOffset(double x, double y)
{
    if (auto* ottava = selectedOttava(m_elementList)) {
        mu::engraving::OttavaAdvancedState state = ottava->advancedState();
        state.startOffset = mu::engraving::PointF(x, y);
        beginCommand(TranslatableString("undoableAction", "Change ottava start anchor offset"));
        ottava->undoChangeAdvancedState(state);
        endCommand();
        updateNotation();
        notifyAdvancedAnchorsChanged();
    }
}

void OttavaSettingsModel::setEndAnchorOffset(double x, double y)
{
    if (auto* ottava = selectedOttava(m_elementList)) {
        mu::engraving::OttavaAdvancedState state = ottava->advancedState();
        state.endOffset = mu::engraving::PointF(x, y);
        beginCommand(TranslatableString("undoableAction", "Change ottava end anchor offset"));
        ottava->undoChangeAdvancedState(state);
        endCommand();
        updateNotation();
        notifyAdvancedAnchorsChanged();
    }
}

void OttavaSettingsModel::resetStartAnchorOffset()
{
    setStartAnchorOffset(0.0, 0.0);
}

void OttavaSettingsModel::resetEndAnchorOffset()
{
    setEndAnchorOffset(0.0, 0.0);
}

void OttavaSettingsModel::setAdvancedAnchor(int index, double position, double verticalOffset)
{
    if (auto* ottava = selectedOttava(m_elementList)) {
        if (index < 0 || index >= ottava->advancedAnchorCount()) {
            return;
        }
        mu::engraving::OttavaAdvancedState state = ottava->advancedState();
        const auto [minPosition, maxPosition] = advancedAnchorPositionBounds(state, index);
        const mu::engraving::PointF anchor(std::clamp(position / 100.0, minPosition, maxPosition), verticalOffset);
        state.anchors[size_t(index)] = ottava->snappedAdvancedAnchor(index, anchor);
        beginCommand(TranslatableString("undoableAction", "Change ottava anchor point"));
        ottava->undoChangeAdvancedState(state);
        endCommand();
        updateNotation();
        notifyAdvancedAnchorsChanged();
    }
}

void OttavaSettingsModel::resetAdvancedAnchor(int index)
{
    if (auto* ottava = selectedOttava(m_elementList)) {
        if (index < 0 || index >= ottava->advancedAnchorCount()) {
            return;
        }
        mu::engraving::OttavaAdvancedState state = ottava->advancedState();
        const auto [minPosition, maxPosition] = advancedAnchorPositionBounds(state, index);
        const double defaultPosition = double(index + 1) / double(state.anchors.size() + 1);
        const mu::engraving::PointF anchor(std::clamp(defaultPosition, minPosition, maxPosition), 0.0);
        state.anchors[size_t(index)] = ottava->snappedAdvancedAnchor(index, anchor);
        beginCommand(TranslatableString("undoableAction", "Reset ottava anchor point"));
        ottava->undoChangeAdvancedState(state);
        endCommand();
        updateNotation();
        notifyAdvancedAnchorsChanged();
    }
}

void OttavaSettingsModel::removeAdvancedAnchor(int index)
{
    if (auto* ottava = selectedOttava(m_elementList)) {
        if (index < 0 || index >= ottava->advancedAnchorCount()) {
            return;
        }
        mu::engraving::OttavaAdvancedState state = ottava->advancedState();
        state.anchors.erase(state.anchors.begin() + index);
        beginCommand(TranslatableString("undoableAction", "Remove ottava anchor point"));
        ottava->undoChangeAdvancedState(state);
        endCommand();
        updateNotation();
        notifyAdvancedAnchorsChanged();
    }
}

void OttavaSettingsModel::addAdvancedAnchor()
{
    if (auto* ottava = selectedOttava(m_elementList)) {
        double rangeStart = 0.0;
        double rangeEnd = 1.0;
        if (const auto* segment = selectedOttavaSegment(m_repository, ottava)) {
            const auto range = segment->anchorPositionRange();
            rangeStart = range.first;
            rangeEnd = range.second;
        }
        mu::engraving::OttavaAdvancedState state = ottava->advancedStateWithAddedAnchor(rangeStart, rangeEnd);
        beginCommand(TranslatableString("undoableAction", "Add ottava anchor point"));
        ottava->undoChangeAdvancedState(state);
        endCommand();
        updateNotation();
        notifyAdvancedAnchorsChanged();
    }
}

void OttavaSettingsModel::resetAdvancedOttava()
{
    if (auto* ottava = selectedOttava(m_elementList)) {
        beginCommand(TranslatableString("undoableAction", "Reset advanced ottava"));
        ottava->undoChangeAdvancedState({});
        endCommand();
        updateNotation();
        loadPropertyItem(m_advancedEnabled);
        notifyAdvancedAnchorsChanged();
    }
}

QVariantList OttavaSettingsModel::possibleOttavaTypes() const
{
    QMap<mu::engraving::OttavaType, QString> ottavaTypes {
        { mu::engraving::OttavaType::OTTAVA_8VA, muse::qtrc("inspector", "8va alta") },
        { mu::engraving::OttavaType::OTTAVA_8VB, muse::qtrc("inspector", "8va bassa") },
        { mu::engraving::OttavaType::OTTAVA_15MA, muse::qtrc("inspector", "15ma alta") },
        { mu::engraving::OttavaType::OTTAVA_15MB, muse::qtrc("inspector", "15ma bassa") },
        { mu::engraving::OttavaType::OTTAVA_22MA, muse::qtrc("inspector", "22ma alta") },
        { mu::engraving::OttavaType::OTTAVA_22MB, muse::qtrc("inspector", "22ma bassa") }
    };

    QVariantList result;

    for (mu::engraving::OttavaType type : ottavaTypes.keys()) {
        QVariantMap obj;
        obj["value"] = static_cast<int>(type);
        obj["text"] = ottavaTypes[type];

        result << obj;
    }

    return result;
}

void OttavaSettingsModel::updateStartAndEndHookTypes()
{
    setPossibleStartHookTypes({});

    static const QList<HookTypeInfo> endHookTypes {
        { mu::engraving::HookType::NONE, IconCode::LINE_NORMAL, muse::qtrc("inspector", "Normal", "hook type") },
        { mu::engraving::HookType::HOOK_90, IconCode::LINE_WITH_END_HOOK, muse::qtrc("inspector", "Hooked 90°", "hook type") },
        { mu::engraving::HookType::HOOK_45, IconCode::LINE_WITH_ANGLED_END_HOOK, muse::qtrc("inspector", "Hooked 45°", "hook type") },
        { mu::engraving::HookType::ARROW, IconCode::LINE_ARROW_RIGHT, muse::qtrc("inspector", "Line arrow", "hook type") },
        { mu::engraving::HookType::ARROW_FILLED, IconCode::FILLED_ARROW_RIGHT, muse::qtrc("inspector", "Filled arrow", "hook type") }
    };

    setPossibleEndHookTypes(endHookTypes);
}

void OttavaSettingsModel::createProperties()
{
    TextLineSettingsModel::createProperties();

    m_ottavaType = buildPropertyItem(mu::engraving::Pid::OTTAVA_TYPE);
    m_showNumbersOnly = buildPropertyItem(mu::engraving::Pid::NUMBERS_ONLY);
    m_advancedEnabled = buildPropertyItem(mu::engraving::Pid::OTTAVA_ADVANCED_ENABLED);

    isLineVisible()->setIsVisible(true);
    allowDiagonal()->setIsVisible(true);
    placement()->setIsVisible(false);
}

void OttavaSettingsModel::loadProperties()
{
    TextLineSettingsModel::loadProperties();

    loadPropertyItem(m_ottavaType);
    loadPropertyItem(m_showNumbersOnly);
    loadPropertyItem(m_advancedEnabled);
    if (auto* ottava = selectedOttava(m_elementList)) {
        m_advancedEnabled->setIsModified(ottava->advancedEnabled() || ottava->advancedAnchorCount() > 0
                                         || !ottava->advancedStartOffset().isNull() || !ottava->advancedEndOffset().isNull());
    }
    updateStartAndEndHookTypes();
    notifyAdvancedAnchorsChanged();
}

void OttavaSettingsModel::resetProperties()
{
    TextLineSettingsModel::resetProperties();

    m_ottavaType->resetToDefault();
    m_showNumbersOnly->resetToDefault();
    resetAdvancedOttava();
}

void OttavaSettingsModel::onNotationChanged(const mu::engraving::PropertyIdSet& changedPropertyIdSet,
                                            const mu::engraving::StyleIdSet& changedStyleIdSet)
{
    TextLineSettingsModel::onNotationChanged(changedPropertyIdSet, changedStyleIdSet);
    notifyAdvancedAnchorsChanged();
}

void OttavaSettingsModel::notifyAdvancedAnchorsChanged()
{
    ++m_advancedAnchorValuesRevision;
    if (m_advancedEnabled) {
        if (auto* ottava = selectedOttava(m_elementList)) {
            m_advancedEnabled->setIsModified(ottava->advancedEnabled() || ottava->advancedAnchorCount() > 0
                                             || !ottava->advancedStartOffset().isNull() || !ottava->advancedEndOffset().isNull());
        }
    }
    emit advancedAnchorsChanged();
}
