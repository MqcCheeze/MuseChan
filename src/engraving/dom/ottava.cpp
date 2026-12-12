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

#include "ottava.h"

#include <algorithm>
#include <cmath>

#include "types/translatablestring.h"

#include "chordrest.h"
#include "score.h"
#include "staff.h"
#include "system.h"
#include "text.h"
#include "../editing/undo.h"
#include "measure.h"

#include "log.h"

using namespace mu;
using namespace mu::engraving;

namespace mu::engraving {
namespace {
constexpr double ADVANCED_ANCHOR_VERTICAL_SNAP_TOLERANCE = 0.1;

class ChangeOttavaAdvancedState final : public UndoCommand
{
public:
    ChangeOttavaAdvancedState(Ottava* ottava, OttavaAdvancedState state)
        : m_ottava(ottava), m_state(std::move(state)) {}

    void flip(EditData*) override
    {
        OttavaAdvancedState current = m_ottava->advancedState();
        m_ottava->setAdvancedState(m_state);
        m_state = std::move(current);
    }

    CommandType type() const override { return CommandType::ChangeProperty; }
    const char* name() const override { return "ChangeOttavaAdvancedState"; }
    std::vector<EngravingObject*> objectItems() const override { return { m_ottava }; }

private:
    Ottava* m_ottava = nullptr;
    OttavaAdvancedState m_state;
};

bool sameOttavaAdvancedState(const OttavaAdvancedState& lhs, const OttavaAdvancedState& rhs)
{
    return lhs.enabled == rhs.enabled && lhs.startOffset == rhs.startOffset && lhs.endOffset == rhs.endOffset
           && lhs.anchors == rhs.anchors;
}

}

//---------------------------------------------------------
//   ottavaStyle
//---------------------------------------------------------

static const ElementStyle ottavaStyle {
    { Sid::ottavaNumbersOnly,                  Pid::NUMBERS_ONLY },
    { Sid::ottava8VAPlacement,                 Pid::PLACEMENT },
    { Sid::ottava8VAText,                      Pid::BEGIN_TEXT },
    { Sid::ottava8VAContinueText,              Pid::CONTINUE_TEXT },
    { Sid::ottavaHookAbove,                    Pid::END_HOOK_HEIGHT },
    { Sid::ottavaFontFace,                     Pid::BEGIN_FONT_FACE },
    { Sid::ottavaFontFace,                     Pid::CONTINUE_FONT_FACE },
    { Sid::ottavaFontFace,                     Pid::END_FONT_FACE },
    { Sid::ottavaFontSize,                     Pid::BEGIN_FONT_SIZE },
    { Sid::ottavaFontSize,                     Pid::CONTINUE_FONT_SIZE },
    { Sid::ottavaFontSize,                     Pid::END_FONT_SIZE },
    { Sid::ottavaFontStyle,                    Pid::BEGIN_FONT_STYLE },
    { Sid::ottavaFontStyle,                    Pid::CONTINUE_FONT_STYLE },
    { Sid::ottavaFontStyle,                    Pid::END_FONT_STYLE },
    { Sid::ottavaMusicalSymbolsScale,          Pid::BEGIN_TEXT_MUSICAL_SYMBOLS_SCALE },
    { Sid::ottavaMusicalSymbolsScale,          Pid::CONTINUE_TEXT_MUSICAL_SYMBOLS_SCALE },
    { Sid::ottavaMusicalSymbolsScale,          Pid::END_TEXT_MUSICAL_SYMBOLS_SCALE },
    { Sid::dummyMusicalSymbolSize,             Pid::BEGIN_TEXT_MUSIC_SYMBOLS_SIZE },
    { Sid::dummyMusicalSymbolSize,             Pid::CONTINUE_TEXT_MUSIC_SYMBOLS_SIZE },
    { Sid::dummyMusicalSymbolSize,             Pid::END_TEXT_MUSIC_SYMBOLS_SIZE },
    { Sid::ottavaTextAlignAbove,               Pid::BEGIN_TEXT_ALIGN },
    { Sid::ottavaTextAlignAbove,               Pid::CONTINUE_TEXT_ALIGN },
    { Sid::ottavaTextAlignAbove,               Pid::END_TEXT_ALIGN },
    { Sid::ottavaPosition,                     Pid::BEGIN_TEXT_POSITION },
    { Sid::ottavaPosition,                     Pid::CONTINUE_TEXT_POSITION },
    { Sid::ottavaPosition,                     Pid::END_TEXT_POSITION },
    { Sid::ottavaLineWidth,                    Pid::LINE_WIDTH },
    { Sid::ottavaLineStyle,                    Pid::LINE_STYLE },
    { Sid::ottavaDashLineLen,                  Pid::DASH_LINE_LEN },
    { Sid::ottavaDashGapLen,                   Pid::DASH_GAP_LEN },
    { Sid::ottavaPosAbove,                     Pid::OFFSET },
    { Sid::ottavaFontSpatiumDependent,         Pid::TEXT_SIZE_SPATIUM_DEPENDENT },
    { Sid::ottavaEndLineArrowHeight,           Pid::END_LINE_ARROW_HEIGHT },
    { Sid::ottavaEndLineArrowWidth,            Pid::END_LINE_ARROW_WIDTH },
    { Sid::ottavaBeginLineArrowHeight,         Pid::BEGIN_LINE_ARROW_HEIGHT },
    { Sid::ottavaBeginLineArrowWidth,          Pid::BEGIN_LINE_ARROW_WIDTH },
    { Sid::ottavaEndFilledArrowHeight,         Pid::END_FILLED_ARROW_HEIGHT },
    { Sid::ottavaEndFilledArrowWidth,          Pid::END_FILLED_ARROW_WIDTH },
    { Sid::ottavaBeginFilledArrowHeight,       Pid::BEGIN_FILLED_ARROW_HEIGHT },
    { Sid::ottavaBeginFilledArrowWidth,        Pid::BEGIN_FILLED_ARROW_WIDTH },
};

OttavaSegment::OttavaSegment(Ottava* sp, System* parent)
    : TextLineBaseSegment(ElementType::OTTAVA_SEGMENT, sp, parent, ElementFlag::MOVABLE | ElementFlag::ON_STAFF)
{
    m_text->setTextStyleType(propertyDefault(Pid::TEXT_STYLE).value<TextStyleType>());
    m_endText->setTextStyleType(propertyDefault(Pid::TEXT_STYLE).value<TextStyleType>());
}

//---------------------------------------------------------
//   propertyDelegate
//---------------------------------------------------------

EngravingObject* OttavaSegment::propertyDelegate(Pid pid) const
{
    if (pid == Pid::OTTAVA_TYPE || pid == Pid::NUMBERS_ONLY) {
        return spanner();
    }
    return TextLineBaseSegment::propertyDelegate(pid);
}

int OttavaSegment::gripsCount() const
{
    const int standardGripCount = ottava()->advancedEnabled() ? int(Grip::GRIPS) - 1 : int(Grip::GRIPS);
    return standardGripCount + static_cast<int>(advancedAnchorIndices().size());
}

int OttavaSegment::advancedGripStart() const
{
    return ottava()->advancedEnabled() ? int(Grip::GRIPS) - 1 : int(Grip::GRIPS);
}

std::vector<int> OttavaSegment::advancedAnchorIndices() const
{
    return ottava()->advancedAnchorIndices(this);
}

std::pair<double, double> OttavaSegment::anchorPositionRange() const
{
    return ottava()->segmentPositionRange(this);
}

PointF OttavaSegment::lineStartPosition() const
{
    const LayoutData* layoutData = ldata();
    return layoutData && layoutData->lineStartIndex < layoutData->npoints
           ? layoutData->points[size_t(layoutData->lineStartIndex)] : PointF();
}

PointF OttavaSegment::lineEndPosition() const
{
    const LayoutData* layoutData = ldata();
    return layoutData && layoutData->lineEndIndex < layoutData->npoints
           ? layoutData->points[size_t(layoutData->lineEndIndex)] : pos2();
}

PointF OttavaSegment::advancedAnchorGripPosition(int index) const
{
    const std::vector<int> indices = advancedAnchorIndices();
    if (index < 0 || index >= static_cast<int>(indices.size())) {
        return PointF();
    }

    const int anchorIndex = indices[size_t(index)];
    const PointF anchor = ottava()->advancedAnchor(anchorIndex);
    const auto [rangeStart, rangeEnd] = anchorPositionRange();
    const double range = rangeEnd - rangeStart;
    const double t = range > 0.0 ? (anchor.x() - rangeStart) / range : 0.5;
    const PointF start = lineStartPosition();
    const PointF end = lineEndPosition();
    PointF position = start + (end - start) * t;
    position.ry() += anchor.y() * spatium();
    return position;
}

std::vector<PointF> OttavaSegment::gripsPositions(const EditData& ed) const
{
    if (!ottava()->advancedEnabled()) {
        return LineSegment::gripsPositions(ed);
    }

    std::vector<PointF> result(static_cast<size_t>(gripsCount()));
    const PointF pageOffset = pagePos();
    result[size_t(Grip::START)] = lineStartPosition() + pageOffset;
    result[size_t(Grip::END)] = lineEndPosition() + pageOffset;
    const int extraCount = static_cast<int>(advancedAnchorIndices().size());
    for (int i = 0; i < extraCount; ++i) {
        result[size_t(advancedGripStart() + i)] = advancedAnchorGripPosition(i) + pageOffset;
    }
    return result;
}

void OttavaSegment::startDragGrip(EditData& ed)
{
    m_dragStartAdvancedState = ottava()->advancedState();
    m_hasAdvancedDragState = ottava()->advancedEnabled();
    m_dragAdvancedAnchorDragDelta = PointF();
    m_dragAdvancedAnchorIndex = -1;
    if (m_hasAdvancedDragState && static_cast<int>(ed.curGrip) >= advancedGripStart()) {
        const int localIndex = static_cast<int>(ed.curGrip) - advancedGripStart();
        const std::vector<int> indices = advancedAnchorIndices();
        if (localIndex >= 0 && localIndex < static_cast<int>(indices.size())) {
            m_dragAdvancedAnchorIndex = indices[size_t(localIndex)];
            m_dragStartAdvancedAnchorGripPosition = advancedAnchorGripPosition(localIndex) + pagePos();
        }
    }
    LineSegment::startDragGrip(ed);
}

void OttavaSegment::dragGrip(EditData& ed)
{
    if (!ottava()->advancedEnabled()) {
        LineSegment::dragGrip(ed);
        return;
    }

    if ((ed.curGrip == Grip::START && isSingleBeginType()) || (ed.curGrip == Grip::END && isSingleEndType())) {
        OttavaAdvancedState state = ottava()->advancedState();
        PointF& offset = ed.curGrip == Grip::START ? state.startOffset : state.endOffset;
        const bool moveStart = ed.curGrip == Grip::START;
        const PointF oldStart = lineStartPosition();
        const PointF oldEnd = lineEndPosition();
        const PointF newStart = oldStart + (moveStart ? ed.delta : PointF());
        const PointF newEnd = oldEnd + (!moveStart ? ed.delta : PointF());
        const double newDx = newEnd.x() - newStart.x();
        const auto [rangeStart, rangeEnd] = anchorPositionRange();
        const double range = rangeEnd - rangeStart;

        for (int anchorIndex : advancedAnchorIndices()) {
            PointF& anchor = state.anchors[size_t(anchorIndex)];
            const double oldT = range > 0.0 ? (anchor.x() - rangeStart) / range : 0.5;
            PointF oldPosition = oldStart + (oldEnd - oldStart) * oldT;
            oldPosition.ry() += anchor.y() * spatium();
            const double newT = std::abs(newDx) > 1e-6
                                ? std::clamp((oldPosition.x() - newStart.x()) / newDx, 0.0, 1.0) : oldT;
            anchor.setX(rangeStart + newT * range);
            const double newBaselineY = newStart.y() + (newEnd.y() - newStart.y()) * newT;
            anchor.setY((oldPosition.y() - newBaselineY) / spatium());
        }

        offset += ed.delta / spatium();
        ottava()->setAdvancedState(state);
        renderer()->layoutItem(spanner());
        return;
    }

    if (ed.curGrip == Grip::START || ed.curGrip == Grip::END) {
        LineSegment::dragGrip(ed);
        return;
    }

    if (m_dragAdvancedAnchorIndex < 0 || m_dragAdvancedAnchorIndex >= ottava()->advancedAnchorCount()) {
        return;
    }

    m_dragAdvancedAnchorDragDelta += ed.evtDelta;
    PointF target = m_dragStartAdvancedAnchorGripPosition + m_dragAdvancedAnchorDragDelta;
    const PointF start = lineStartPosition();
    const PointF end = lineEndPosition();
    const double dx = end.x() - start.x();
    const double localPosition = std::abs(dx) > 1e-6 ? (target.x() - pagePos().x() - start.x()) / dx : 0.5;
    const double segmentPosition = std::clamp(localPosition, 0.0, 1.0);
    const auto [rangeStart, rangeEnd] = anchorPositionRange();
    PointF anchor = ottava()->advancedAnchor(m_dragAdvancedAnchorIndex);
    anchor.setX(rangeStart + segmentPosition * (rangeEnd - rangeStart));
    const double baselineY = start.y() + (end.y() - start.y()) * segmentPosition;
    anchor.setY((target.y() - pagePos().y() - baselineY) / spatium());
    ottava()->setAdvancedAnchor(m_dragAdvancedAnchorIndex, anchor);
    renderer()->layoutItem(spanner());
}

void OttavaSegment::endDragGrip(EditData& ed)
{
    EngravingItem::endDragGrip(ed);
    if (m_hasAdvancedDragState) {
        if (!sameOttavaAdvancedState(m_dragStartAdvancedState, ottava()->advancedState())) {
            score()->undoStack()->pushWithoutPerforming(new ChangeOttavaAdvancedState(ottava(), m_dragStartAdvancedState));
        }
        m_hasAdvancedDragState = false;
    }
    m_dragAdvancedAnchorIndex = -1;
}

void OttavaSegment::reset()
{
    TextLineBaseSegment::reset();
}

//---------------------------------------------------------
//   setOttavaType
//---------------------------------------------------------

void Ottava::setOttavaType(OttavaType val)
{
    if (m_ottavaType == val) {
        return;
    }
    m_ottavaType = val;
    styleChanged();
}

//---------------------------------------------------------
//   setNumbersOnly
//---------------------------------------------------------

void Ottava::setNumbersOnly(bool val)
{
    m_numbersOnly = val;
}

PointF Ottava::advancedAnchor(int index) const
{
    return index >= 0 && index < advancedAnchorCount() ? m_advancedAnchors[size_t(index)] : PointF();
}

PointF Ottava::snappedAdvancedAnchor(int index, PointF anchor) const
{
    if (index < 0 || index >= advancedAnchorCount()) {
        return anchor;
    }

    for (const SpannerSegment* spannerSegment : spannerSegments()) {
        if (!spannerSegment || !spannerSegment->isOttavaSegment()) {
            continue;
        }
        const auto* segment = toOttavaSegment(spannerSegment);
        const std::vector<int> indices = advancedAnchorIndices(segment);
        if (std::find(indices.begin(), indices.end(), index) != indices.end()) {
            return segment->snappedAdvancedAnchor(index, anchor);
        }
    }

    // If layout data is not available yet, fall back to the stored offsets.
    const double previousY = index == 0 ? m_advancedStartOffset.y() : m_advancedAnchors[size_t(index - 1)].y();
    const double nextY = index + 1 == advancedAnchorCount()
                         ? m_advancedEndOffset.y() : m_advancedAnchors[size_t(index + 1)].y();
    const double previousDistance = std::abs(anchor.y() - previousY);
    const double nextDistance = std::abs(anchor.y() - nextY);
    if (std::min(previousDistance, nextDistance) < ADVANCED_ANCHOR_VERTICAL_SNAP_TOLERANCE) {
        anchor.setY(previousDistance <= nextDistance ? previousY : nextY);
    }
    return anchor;
}

PointF OttavaSegment::snappedAdvancedAnchor(int anchorIndex, PointF anchor) const
{
    const std::vector<int> indices = advancedAnchorIndices();
    const auto anchorIt = std::find(indices.begin(), indices.end(), anchorIndex);
    const LayoutData* layoutData = ldata();
    if (anchorIt == indices.end() || !layoutData || layoutData->lineStartIndex >= layoutData->npoints
        || layoutData->lineEndIndex >= layoutData->npoints) {
        return anchor;
    }

    const int localIndex = static_cast<int>(anchorIt - indices.begin());
    const auto [rangeStart, rangeEnd] = anchorPositionRange();
    const double range = rangeEnd - rangeStart;
    const double t = range > 0.0 ? std::clamp((anchor.x() - rangeStart) / range, 0.0, 1.0) : 0.5;
    const PointF start = lineStartPosition();
    const PointF end = lineEndPosition();
    const double baselineY = start.y() + (end.y() - start.y()) * t;
    const double candidateY = baselineY + anchor.y() * spatium();
    const double previousY = localIndex == 0 ? start.y() : advancedAnchorGripPosition(localIndex - 1).y();
    const double nextY = localIndex + 1 == static_cast<int>(indices.size())
                         ? end.y() : advancedAnchorGripPosition(localIndex + 1).y();
    const double previousDistance = std::abs(candidateY - previousY);
    const double nextDistance = std::abs(candidateY - nextY);
    const double snapTolerance = ADVANCED_ANCHOR_VERTICAL_SNAP_TOLERANCE * spatium();
    if (std::min(previousDistance, nextDistance) < snapTolerance) {
        const double snappedY = previousDistance <= nextDistance ? previousY : nextY;
        anchor.setY((snappedY - baselineY) / spatium());
    }
    return anchor;
}

OttavaAdvancedState Ottava::advancedStateWithAddedAnchor(double rangeStart, double rangeEnd) const
{
    OttavaAdvancedState state = advancedState();
    rangeStart = std::clamp(rangeStart, 0.0, 1.0);
    rangeEnd = std::clamp(rangeEnd, rangeStart, 1.0);

    double rangeStartOffset = rangeStart == 0.0 ? state.startOffset.y() : 0.0;
    double rangeEndOffset = rangeEnd == 1.0 ? state.endOffset.y() : 0.0;
    constexpr double POSITION_EPSILON = 1e-9;
    for (const PointF& anchor : state.anchors) {
        if (std::abs(anchor.x() - rangeStart) <= POSITION_EPSILON) {
            rangeStartOffset = anchor.y();
        }
        if (std::abs(anchor.x() - rangeEnd) <= POSITION_EPSILON) {
            rangeEndOffset = anchor.y();
        }
    }

    auto verticalOffsetAt = [&state, rangeStart, rangeEnd, rangeStartOffset, rangeEndOffset](double position) {
        double leftPosition = rangeStart;
        double leftOffset = rangeStartOffset;
        for (const PointF& anchor : state.anchors) {
            if (anchor.x() <= rangeStart || anchor.x() >= rangeEnd) {
                continue;
            }
            if (position <= anchor.x()) {
                const double distance = anchor.x() - leftPosition;
                const double t = distance > 0.0 ? (position - leftPosition) / distance : 0.0;
                return leftOffset + (anchor.y() - leftOffset) * t;
            }
            leftPosition = anchor.x();
            leftOffset = anchor.y();
        }
        const double distance = rangeEnd - leftPosition;
        const double t = distance > 0.0 ? (position - leftPosition) / distance : 0.0;
        return leftOffset + (rangeEndOffset - leftOffset) * t;
    };

    double widestGap = -1.0;
    int insertionIndex = static_cast<int>(std::lower_bound(state.anchors.begin(), state.anchors.end(), rangeStart,
                                                           [](const PointF& anchor, double position) {
                                                               return anchor.x() < position;
                                                           }) - state.anchors.begin());
    double bestLeftPosition = rangeStart;
    double bestRightPosition = rangeEnd;
    double bestLeftOffset = verticalOffsetAt(rangeStart);
    double bestRightOffset = verticalOffsetAt(rangeEnd);
    double leftPosition = rangeStart;
    double leftOffset = bestLeftOffset;
    int i = insertionIndex;
    for (; i < static_cast<int>(state.anchors.size()) && state.anchors[size_t(i)].x() < rangeEnd; ++i) {
        const double rightPosition = state.anchors[size_t(i)].x();
        const double rightOffset = state.anchors[size_t(i)].y();
        const double gap = rightPosition - leftPosition;
        if (gap >= widestGap) {
            widestGap = gap;
            insertionIndex = i;
            bestLeftPosition = leftPosition;
            bestRightPosition = rightPosition;
            bestLeftOffset = leftOffset;
            bestRightOffset = rightOffset;
        }
        leftPosition = rightPosition;
        leftOffset = rightOffset;
    }
    const double gap = rangeEnd - leftPosition;
    if (gap >= widestGap) {
        insertionIndex = i;
        bestLeftPosition = leftPosition;
        bestRightPosition = rangeEnd;
        bestLeftOffset = leftOffset;
        bestRightOffset = verticalOffsetAt(rangeEnd);
    }
    state.anchors.insert(state.anchors.begin() + insertionIndex,
                         PointF((bestLeftPosition + bestRightPosition) * 0.5, (bestLeftOffset + bestRightOffset) * 0.5));
    return state;
}

void Ottava::setAdvancedState(const OttavaAdvancedState& state)
{
    m_advancedEnabled = state.enabled;
    m_advancedStartOffset = state.startOffset;
    m_advancedEndOffset = state.endOffset;
    m_advancedAnchors = state.anchors;
    triggerLayout();
}

void Ottava::undoChangeAdvancedState(const OttavaAdvancedState& state)
{
    if (!sameOttavaAdvancedState(advancedState(), state)) {
        score()->undo(new ChangeOttavaAdvancedState(this, state));
    }
}

void Ottava::setAdvancedAnchor(int index, PointF anchor)
{
    if (index < 0 || index >= advancedAnchorCount()) {
        return;
    }

    const double leftPosition = index == 0 ? 0.0 : m_advancedAnchors[size_t(index - 1)].x();
    const double rightPosition = index + 1 == advancedAnchorCount() ? 1.0 : m_advancedAnchors[size_t(index + 1)].x();
    const double minAnchorGap = std::min(0.005, (rightPosition - leftPosition) * 0.25);
    const double minPosition = leftPosition + minAnchorGap;
    const double maxPosition = rightPosition - minAnchorGap;
    anchor.setX(std::clamp(anchor.x(), minPosition, maxPosition));
    m_advancedAnchors[size_t(index)] = snappedAdvancedAnchor(index, anchor);
    triggerLayout();
}

std::pair<double, double> Ottava::segmentPositionRange(const OttavaSegment* segment) const
{
    const double totalTicks = (tick2() - tick()).toDouble();
    if (totalTicks <= 0.0 || !segment->system()) {
        return { 0.0, 1.0 };
    }

    Fraction segmentStart = tick();
    Fraction segmentEnd = tick2();
    if (!segment->isSingleBeginType()) {
        if (Measure* firstMeasure = segment->system()->firstMeasure()) {
            segmentStart = firstMeasure->tick();
        }
    }
    if (!segment->isSingleEndType()) {
        segmentEnd = segment->system()->endTick();
    }

    if (segmentStart < tick()) {
        segmentStart = tick();
    }
    if (segmentEnd > tick2()) {
        segmentEnd = tick2();
    }
    return { (segmentStart - tick()).toDouble() / totalTicks,
             (segmentEnd - tick()).toDouble() / totalTicks };
}

std::pair<double, double> Ottava::legacySegmentPositionRange(const OttavaSegment* segment) const
{
    double totalLength = 0.0;
    double precedingLength = 0.0;
    bool foundSegment = false;
    for (const SpannerSegment* spannerSegment : spannerSegments()) {
        if (!spannerSegment || !spannerSegment->isOttavaSegment()) {
            continue;
        }
        const auto* ottavaSegment = toOttavaSegment(spannerSegment);
        const PointF lineVector = ottavaSegment->pos2();
        const double length = std::hypot(lineVector.x(), lineVector.y());
        totalLength += length;
        if (spannerSegment == segment) {
            foundSegment = true;
        } else if (!foundSegment) {
            precedingLength += length;
        }
    }
    if (foundSegment && totalLength > 0.0) {
        const PointF lineVector = segment->pos2();
        const double segmentLength = std::hypot(lineVector.x(), lineVector.y());
        return { precedingLength / totalLength, (precedingLength + segmentLength) / totalLength };
    }

    const double totalTicks = (tick2() - tick()).toDouble();
    if (totalTicks <= 0.0 || !segment->system()) {
        return { 0.0, 1.0 };
    }

    Fraction segmentStart = tick();
    Fraction segmentEnd = tick2();
    if (!segment->isSingleBeginType()) {
        if (Measure* firstMeasure = segment->system()->firstMeasure()) {
            segmentStart = firstMeasure->tick();
        }
    }
    if (!segment->isSingleEndType()) {
        segmentEnd = segment->system()->endTick();
    }

    if (segmentStart < tick()) {
        segmentStart = tick();
    }
    if (segmentEnd > tick2()) {
        segmentEnd = tick2();
    }
    return { (segmentStart - tick()).toDouble() / totalTicks,
             (segmentEnd - tick()).toDouble() / totalTicks };
}

void Ottava::normalizeAdvancedAnchorPositionsForLayout()
{
    if (m_advancedAnchorPositionsAreTimeBased || m_advancedAnchors.empty()) {
        m_advancedAnchorPositionsAreTimeBased = true;
        return;
    }

    for (PointF& anchor : m_advancedAnchors) {
        for (const SpannerSegment* spannerSegment : spannerSegments()) {
            if (!spannerSegment || !spannerSegment->isOttavaSegment()) {
                continue;
            }
            const auto* segment = toOttavaSegment(spannerSegment);
            const auto [legacyStart, legacyEnd] = legacySegmentPositionRange(segment);
            if (anchor.x() < legacyStart - 1e-9 || anchor.x() > legacyEnd + 1e-9) {
                continue;
            }

            const double legacyRange = legacyEnd - legacyStart;
            const double localPosition = legacyRange > 0.0
                                         ? std::clamp((anchor.x() - legacyStart) / legacyRange, 0.0, 1.0) : 0.5;
            const auto [timeStart, timeEnd] = segmentPositionRange(segment);
            anchor.setX(timeStart + localPosition * (timeEnd - timeStart));
            break;
        }
    }
    m_advancedAnchorPositionsAreTimeBased = true;
}

std::vector<int> Ottava::advancedAnchorIndices(const OttavaSegment* segment) const
{
    std::vector<int> indices;
    if (!m_advancedEnabled) {
        return indices;
    }

    const auto [rangeStart, rangeEnd] = segmentPositionRange(segment);
    constexpr double RANGE_EPSILON = 1e-9;
    for (int i = 0; i < advancedAnchorCount(); ++i) {
        const double position = advancedAnchor(i).x();
        // Give a point exactly on a system boundary to the segment before it,
        // so the handle remains movable at the end of a continuing system.
        const bool afterRangeStart = segment->isSingleBeginType() ? position >= rangeStart - RANGE_EPSILON
                                                                  : position > rangeStart + RANGE_EPSILON;
        const bool beforeRangeEnd = position <= rangeEnd + RANGE_EPSILON;
        if (afterRangeStart && beforeRangeEnd) {
            indices.push_back(i);
        }
    }
    return indices;
}

void OttavaSegment::applyAdvancedAnchorsToLayout()
{
    const std::vector<int> indices = advancedAnchorIndices();
    TextLineBaseSegment::LayoutData* layoutData = mutldata();
    if (!ottava()->advancedEnabled() || layoutData->lineEndIndex >= layoutData->npoints) {
        return;
    }

    if (isSingleBeginType()) {
        const PointF offset = ottava()->advancedStartOffset() * spatium();
        for (int i = 0; i <= layoutData->lineStartIndex; ++i) {
            layoutData->points[size_t(i)] += offset;
        }
        layoutData->beginArrow.translate(offset);
        text()->mutldata()->move(offset);
    }
    if (isSingleEndType()) {
        const PointF offset = ottava()->advancedEndOffset() * spatium();
        for (int i = layoutData->lineEndIndex; i < layoutData->npoints; ++i) {
            layoutData->points[size_t(i)] += offset;
        }
        layoutData->endArrow.translate(offset);
    }

    const PointF start = lineStartPosition();
    const PointF end = lineEndPosition();
    const auto [rangeStart, rangeEnd] = anchorPositionRange();
    const double range = rangeEnd - rangeStart;
    std::vector<PointF> points;
    points.reserve(indices.size());
    for (int index : indices) {
        const PointF anchor = ottava()->advancedAnchor(index);
        const double t = range > 0.0 ? (anchor.x() - rangeStart) / range : 0.5;
        PointF position = start + (end - start) * t;
        position.ry() += anchor.y() * spatium();
        points.push_back(position);
    }

    if (!points.empty()) {
        const auto insertAt = layoutData->points.begin() + layoutData->lineEndIndex;
        layoutData->points.insert(insertAt, points.begin(), points.end());
        layoutData->npoints += static_cast<int>(points.size());
        layoutData->lineEndIndex += static_cast<int>(points.size());
    }

    double lineLength = 0.0;
    for (int i = layoutData->lineStartIndex; i < layoutData->lineEndIndex; ++i) {
        const PointF delta = layoutData->points[size_t(i + 1)] - layoutData->points[size_t(i)];
        lineLength += std::sqrt(PointF::dotProduct(delta, delta));
    }
    layoutData->lineLength = lineLength;
}

//---------------------------------------------------------
//   setPlacement
//---------------------------------------------------------

void Ottava::setPlacement(PlacementV p)
{
    TextLineBase::setPlacement(p);
}

//---------------------------------------------------------
//   undoChangeProperty
//---------------------------------------------------------

void OttavaSegment::undoChangeProperty(Pid id, const PropertyValue& v, PropertyFlags ps)
{
    if (id == Pid::OTTAVA_TYPE || id == Pid::NUMBERS_ONLY) {
        EngravingObject::undoChangeProperty(id, v, ps);
    } else {
        EngravingObject::undoChangeProperty(id, v, ps);
    }
}

void Ottava::undoChangeProperty(Pid id, const PropertyValue& v, PropertyFlags ps)
{
    if (id == Pid::OTTAVA_TYPE || id == Pid::NUMBERS_ONLY) {
        TextLineBase::undoChangeProperty(id, v, ps);
        styleChanged();       // these properties may change style settings
    } else {
        TextLineBase::undoChangeProperty(id, v, ps);
    }
}

//---------------------------------------------------------
//   getPropertyStyle
//---------------------------------------------------------

Sid OttavaSegment::getPropertyStyle(Pid pid) const
{
    switch (pid) {
    case Pid::OFFSET:
        return spanner()->placeAbove() ? Sid::ottavaPosAbove : Sid::ottavaPosBelow;
    default:
        return TextLineBaseSegment::getPropertyStyle(pid);
    }
}

Sid Ottava::getPropertyStyle(Pid pid) const
{
    static_assert(int(OttavaType::OTTAVA_22MB) - int(OttavaType::OTTAVA_8VA) == 5);

    static const std::vector<Sid> ss = {
        Sid::ottava8VAPlacement,
        Sid::ottava8VAnoText,
        Sid::ottava8VAnoContinueText,
        Sid::ottava8VBPlacement,
        Sid::ottava8VBnoText,
        Sid::ottava8VBnoContinueText,
        Sid::ottava15MAPlacement,
        Sid::ottava15MAnoText,
        Sid::ottava15MAnoContinueText,
        Sid::ottava15MBPlacement,
        Sid::ottava15MBnoText,
        Sid::ottava15MBnoContinueText,
        Sid::ottava22MAPlacement,
        Sid::ottava22MAnoText,
        Sid::ottava22MAnoContinueText,
        Sid::ottava22MBPlacement,
        Sid::ottava22MBnoText,
        Sid::ottava22MBnoContinueText,

        Sid::ottava8VAPlacement,
        Sid::ottava8VAText,
        Sid::ottava8VAContinueText,
        Sid::ottava8VBPlacement,
        Sid::ottava8VBText,
        Sid::ottava8VBContinueText,
        Sid::ottava15MAPlacement,
        Sid::ottava15MAText,
        Sid::ottava15MAContinueText,
        Sid::ottava15MBPlacement,
        Sid::ottava15MBText,
        Sid::ottava15MBContinueText,
        Sid::ottava22MAPlacement,
        Sid::ottava22MAText,
        Sid::ottava22MAContinueText,
        Sid::ottava22MBPlacement,
        Sid::ottava22MBText,
        Sid::ottava22MBContinueText,
    };

    size_t idx = size_t(m_ottavaType) * 3 + (m_numbersOnly ? 0 : ss.size() / 2);
    switch (pid) {
    case Pid::OFFSET:
        return placeAbove() ? Sid::ottavaPosAbove : Sid::ottavaPosBelow;
    case Pid::PLACEMENT:
        return ss[idx];
    case Pid::BEGIN_TEXT:
        return ss[idx + 1];               // BEGIN_TEXT
    case Pid::CONTINUE_TEXT:
        return ss[idx + 2];               // CONTINUE_TEXT
    case Pid::END_HOOK_HEIGHT:
        if (isStyled(Pid::PLACEMENT)) {
            return style().styleV(ss[idx]).value<PlacementV>() == PlacementV::ABOVE
                   ? Sid::ottavaHookAbove
                   : Sid::ottavaHookBelow;
        } else {
            return placeAbove() ? Sid::ottavaHookAbove : Sid::ottavaHookBelow;
        }
    case Pid::BEGIN_TEXT_ALIGN:
    case Pid::CONTINUE_TEXT_ALIGN:
    case Pid::END_TEXT_ALIGN:
        return placeAbove() ? Sid::ottavaTextAlignAbove : Sid::ottavaTextAlignBelow;
    default:
        return TextLineBase::getPropertyStyle(pid);
    }
}

//---------------------------------------------------------
//   Ottava
//---------------------------------------------------------

Ottava::Ottava(EngravingItem* parent)
    : TextLineBase(ElementType::OTTAVA, parent, ElementFlag::ON_STAFF | ElementFlag::MOVABLE)
{
    m_ottavaType  = OttavaType::OTTAVA_8VA;
    m_numbersOnly = false;
    setBeginTextPlace(TextPlace::LEFT);
    setContinueTextPlace(TextPlace::LEFT);
    setEndHookType(HookType::HOOK_90);
    setLineVisible(true);
    setBeginHookHeight(0_sp);
    setEndText(u"");

    initElementStyle(&ottavaStyle);
}

Ottava::Ottava(const Ottava& o)
    : TextLineBase(o)
{
    setOttavaType(o.m_ottavaType);
    m_numbersOnly = o.m_numbersOnly;
    m_advancedEnabled = o.m_advancedEnabled;
    m_advancedAnchorPositionsAreTimeBased = o.m_advancedAnchorPositionsAreTimeBased;
    m_advancedStartOffset = o.m_advancedStartOffset;
    m_advancedEndOffset = o.m_advancedEndOffset;
    m_advancedAnchors = o.m_advancedAnchors;
}

//---------------------------------------------------------
//   pitchShift
//---------------------------------------------------------

int Ottava::pitchShift() const
{
    return ottavaDefault[int(m_ottavaType)].shift;
}

//---------------------------------------------------------
//   createLineSegment
//---------------------------------------------------------

static const ElementStyle ottavaSegmentStyle {
    { Sid::ottavaPosAbove, Pid::OFFSET },
    { Sid::ottavaMinDistance, Pid::MIN_DISTANCE },
};

LineSegment* Ottava::createLineSegment(System* parent)
{
    OttavaSegment* os = new OttavaSegment(this, parent);
    os->setTrack(track());
    os->initElementStyle(&ottavaSegmentStyle);
    return os;
}

//---------------------------------------------------------
//   getProperty
//---------------------------------------------------------

PropertyValue Ottava::getProperty(Pid propertyId) const
{
    switch (propertyId) {
    case Pid::OTTAVA_TYPE:
        return int(ottavaType());

    case Pid::NUMBERS_ONLY:
        return m_numbersOnly;

    case Pid::OTTAVA_ADVANCED_ENABLED:
        return m_advancedEnabled;

    case Pid::END_TEXT_PLACE:                         // HACK
        return TextPlace::LEFT;

    default:
        break;
    }
    return TextLineBase::getProperty(propertyId);
}

//---------------------------------------------------------
//   setProperty
//---------------------------------------------------------

bool Ottava::setProperty(Pid propertyId, const PropertyValue& val)
{
    switch (propertyId) {
    case Pid::PLAY:
        setPlaySpanner(val.toBool());
        staff()->updateOttava();
        break;

    case Pid::OTTAVA_TYPE:
        setOttavaType(OttavaType(val.toInt()));
        break;

    case Pid::NUMBERS_ONLY:
        m_numbersOnly = val.toBool();
        break;

    case Pid::OTTAVA_ADVANCED_ENABLED:
        setAdvancedEnabled(val.toBool());
        break;

    case Pid::SPANNER_TICKS:
        setTicks(val.value<Fraction>());
        staff()->updateOttava();
        break;

    case Pid::SPANNER_TICK:
        setTick(val.value<Fraction>());
        staff()->updateOttava();
        break;

    default:
        if (!TextLineBase::setProperty(propertyId, val)) {
            return false;
        }
        break;
    }
    triggerLayout();
    return true;
}

//---------------------------------------------------------
//   propertyDefault
//---------------------------------------------------------

PropertyValue Ottava::propertyDefault(Pid pid) const
{
    switch (pid) {
    case Pid::OTTAVA_TYPE:
        return PropertyValue();
    case Pid::OTTAVA_ADVANCED_ENABLED:
        return false;
    case Pid::END_HOOK_TYPE:
        return HookType::HOOK_90;
    case Pid::LINE_VISIBLE:
        return true;
    case Pid::BEGIN_TEXT_OFFSET:
    case Pid::CONTINUE_TEXT_OFFSET:
    case Pid::END_TEXT_OFFSET:
        return PropertyValue::fromValue(PointF());
    case Pid::BEGIN_TEXT_PLACE:
    case Pid::CONTINUE_TEXT_PLACE:
    case Pid::END_TEXT_PLACE:
        return TextPlace::LEFT;
    case Pid::BEGIN_HOOK_TYPE:
        return HookType::NONE;
    case Pid::BEGIN_HOOK_HEIGHT:
        return 0_sp;
    case Pid::END_TEXT:
        return String();
    case Pid::PLACEMENT:
        return styleValue(Pid::PLACEMENT, getPropertyStyle(Pid::PLACEMENT));
    case Pid::TEXT_STYLE:
        return TextStyleType::OTTAVA;

    default:
        return TextLineBase::propertyDefault(pid);
    }
}

void Ottava::reset()
{
    TextLineBase::reset();
    undoChangeAdvancedState({});
}

//---------------------------------------------------------
//   accessibleInfo
//---------------------------------------------------------

String Ottava::accessibleInfo() const
{
    return String(u"%1: %2").arg(EngravingItem::accessibleInfo(), String::fromUtf8(ottavaDefault[static_cast<int>(ottavaType())].name));
}

//---------------------------------------------------------
//   subtypeUserName
//---------------------------------------------------------

muse::TranslatableString Ottava::subtypeUserName() const
{
    return ottavaDefault[int(ottavaType())].userName;
}

void OttavaSegment::rebaseOffsetsOnAnchorChanged(Grip grip, const PointF& oldPos, System* sys)
{
    if (grip == Grip::MIDDLE || grip == Grip::END) {
        ottava()->computeEndElement();
    }
    LineSegment::rebaseOffsetsOnAnchorChanged(grip, oldPos, sys);
}

//---------------------------------------------------------
//   ottavaTypeName
//---------------------------------------------------------

const char* Ottava::ottavaTypeName(OttavaType type)
{
    return ottavaDefault[int(type)].name;
}

PointF Ottava::linePos(Grip grip, System** system) const
{
    if (grip == Grip::START) {
        return TextLineBase::linePos(grip, system);
    }

    bool extendToEndOfDuration = false; // TODO: style
    if (extendToEndOfDuration) {
        return SLine::linePos(grip, system);
    }

    ChordRest* endCr = endElement() && endElement()->isChordRest() ? toChordRest(endElement()) : nullptr;
    if (!endCr) {
        return PointF();
    }

    Segment* seg = endCr->segment();

    *system = seg->measure()->system();

    // End 1sp after the right edge of the end chord, but don't overlap followig segments
    Shape staffShape = seg->staffShape(endCr->vStaffIdx());
    staffShape.remove_if([](ShapeElement& el) { return el.height() == 0; });
    double x = staffShape.right() + seg->x() + seg->measure()->x() + spatium();
    Segment* followingCRseg = score()->tick2segment(endCr->endTick(), true, SegmentType::ChordRest);
    if (followingCRseg && followingCRseg->system() == seg->system()) {
        x = std::min(x, followingCRseg->x() + followingCRseg->measure()->x());
    }

    x -= 0.5 * absoluteFromSpatium(lineWidth());

    return PointF(x, 0.0);
}

void Ottava::doComputeEndElement()
{
    setEndElement(score()->findChordRestEndingBeforeTickInStaff(tick2(), track2staff(track())));
}
}
