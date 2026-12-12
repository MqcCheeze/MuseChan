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
#include "slur.h"

#include <algorithm>
#include <cmath>

#include "../editing/editspanner.h"
#include "../editing/mscoreview.h"
#include "../editing/undo.h"

#include "arpeggio.h"
#include "beam.h"
#include "chord.h"
#include "measure.h"
#include "navigate.h"
#include "note.h"
#include "part.h"
#include "score.h"
#include "staff.h"
#include "stafftype.h"
#include "stem.h"
#include "system.h"
#include "tremolotwochord.h"

#include "log.h"

using namespace mu;
using namespace mu::engraving;
using namespace muse::draw;

namespace mu::engraving {
namespace {
class ChangeAdvancedAnchorState final : public UndoCommand
{
public:
    ChangeAdvancedAnchorState(SlurSegment* segment, SlurSegment::AdvancedAnchorState state)
        : m_segment(segment), m_state(std::move(state)) {}

    void flip(EditData*) override
    {
        SlurSegment::AdvancedAnchorState current = m_segment->advancedAnchorState();
        m_segment->setAdvancedAnchorState(m_state);
        m_state = std::move(current);
    }

    CommandType type() const override { return CommandType::ChangeProperty; }
    const char* name() const override { return "ChangeAdvancedAnchorState"; }
    std::vector<EngravingObject*> objectItems() const override { return { m_segment }; }

private:
    SlurSegment* m_segment = nullptr;
    SlurSegment::AdvancedAnchorState m_state;
};

bool sameAdvancedAnchorState(const SlurSegment::AdvancedAnchorState& lhs, const SlurSegment::AdvancedAnchorState& rhs)
{
    return lhs.bezier1Offset == rhs.bezier1Offset && lhs.bezier2Offset == rhs.bezier2Offset
           && lhs.extraOffsets == rhs.extraOffsets && lhs.angles == rhs.angles
           && lhs.startAngle == rhs.startAngle && lhs.endAngle == rhs.endAngle
           && lhs.extraPositions == rhs.extraPositions;
}

int advancedAnchorIndexForGrip(const SlurSegment* segment, Grip grip)
{
    if (grip == Grip::START) {
        return -2;
    }
    if (grip == Grip::END) {
        return segment->advancedAnchorCount();
    }
    if (grip == Grip::BEZIER1) {
        return 0;
    }
    if (grip == Grip::BEZIER2) {
        return 1;
    }
    if (static_cast<int>(grip) < static_cast<int>(Grip::GRIPS)) {
        return -1;
    }
    const int dynamicGrip = static_cast<int>(grip) - static_cast<int>(Grip::GRIPS);
    const int extraCount = segment->advancedAnchorCount() - 2;
    if (dynamicGrip < extraCount) {
        return dynamicGrip + 2;
    }
    const int angleIndex = dynamicGrip - extraCount;
    return angleIndex == 0 ? -2 : angleIndex - 1;
}
}

SlurSegment::SlurSegment(System* parent, ElementType type)
    : SlurTieSegment(type, parent)
{
}

SlurSegment::SlurSegment(const SlurSegment& ss)
    : SlurTieSegment(ss)
{
    m_extraAnchorOffsets = ss.m_extraAnchorOffsets;
    m_extraAnchorPositions = ss.m_extraAnchorPositions;
    m_advancedAnchorAngles = ss.m_advancedAnchorAngles;
    m_startAngle = ss.m_startAngle;
    m_endAngle = ss.m_endAngle;
}

int SlurSegment::advancedAnchorCount() const
{
    return 2 + static_cast<int>(m_extraAnchorOffsets.size());
}

PointF SlurSegment::advancedAnchorOffset(int index) const
{
    if (index == 0) {
        return ups(Grip::BEZIER1).off;
    }
    if (index == 1) {
        return ups(Grip::BEZIER2).off;
    }
    return index >= 2 && index < advancedAnchorCount() ? m_extraAnchorOffsets[size_t(index - 2)] : PointF();
}

double SlurSegment::advancedAnchorPositionParameter(int index) const
{
    if (index < 0 || index >= advancedAnchorCount() - 2) {
        return 0.0;
    }
    if (index < static_cast<int>(m_extraAnchorPositions.size())) {
        return m_extraAnchorPositions[size_t(index)];
    }
    const int extraCount = advancedAnchorCount() - 2;
    return double(index + 1) / double(extraCount + 1);
}

double SlurSegment::advancedAnchorAngle(int index) const
{
    if (index == -1) {
        return m_startAngle;
    }
    if (index == advancedAnchorCount()) {
        return m_endAngle;
    }
    return index >= 0 && index < static_cast<int>(m_advancedAnchorAngles.size())
           ? m_advancedAnchorAngles[size_t(index)] : 0.0;
}

bool SlurSegment::hasAdvancedBendAngles() const
{
    return m_startAngle != 0.0 || m_endAngle != 0.0
           || std::any_of(m_advancedAnchorAngles.begin(), m_advancedAnchorAngles.end(), [](double angle) { return angle != 0.0; });
}

SlurSegment::AdvancedAnchorState SlurSegment::advancedAnchorState() const
{
    return { ups(Grip::BEZIER1).off, ups(Grip::BEZIER2).off, m_extraAnchorOffsets,
             m_advancedAnchorAngles, m_startAngle, m_endAngle, m_extraAnchorPositions };
}

SlurSegment::AdvancedAnchorState SlurSegment::advancedAnchorStateWithAddedAnchor() const
{
    AdvancedAnchorState state = advancedAnchorState();
    const int extraCount = static_cast<int>(state.extraOffsets.size());
    if (static_cast<int>(state.extraPositions.size()) != extraCount) {
        state.extraPositions.clear();
        for (int i = 0; i < extraCount; ++i) {
            state.extraPositions.push_back(double(i + 1) / double(extraCount + 1));
        }
    }

    const PointF first = advancedAnchorPosition(0).isNull()
                         ? ups(Grip::BEZIER1).p + ups(Grip::BEZIER1).off : advancedAnchorPosition(0);
    const PointF last = advancedAnchorPosition(1).isNull()
                        ? ups(Grip::BEZIER2).p + ups(Grip::BEZIER2).off : advancedAnchorPosition(1);
    const PointF end = ups(Grip::END).p + ups(Grip::END).off;
    const double previousPosition = extraCount == 0 ? 0.0 : state.extraPositions.back();
    const PointF previous = extraCount == 0
                            ? first
                            : first + (end - first) * previousPosition + state.extraOffsets.back();
    const double position = (previousPosition + 1.0) * 0.5;
    const PointF target = (previous + last) * 0.5;

    state.extraOffsets.push_back(target - (first + (end - first) * position));
    state.extraPositions.push_back(position);
    state.angles.resize(state.extraOffsets.size() + 2, 0.0);
    return state;
}

void SlurSegment::setAdvancedAnchorState(const AdvancedAnchorState& state)
{
    ups(Grip::BEZIER1).off = state.bezier1Offset;
    ups(Grip::BEZIER2).off = state.bezier2Offset;
    m_extraAnchorOffsets = state.extraOffsets;
    m_extraAnchorPositions = state.extraPositions;
    m_advancedAnchorAngles = state.angles;
    m_startAngle = state.startAngle;
    m_endAngle = state.endAngle;
    renderer()->computeBezier(this);
    triggerLayout();
}

void SlurSegment::undoChangeAdvancedAnchorState(const AdvancedAnchorState& state)
{
    if (!sameAdvancedAnchorState(advancedAnchorState(), state)) {
        score()->undo(new ChangeAdvancedAnchorState(this, state));
    }
}

PointF SlurSegment::advancedAnchorAngleGripPosition(int index) const
{
    if (index < -1 || index > advancedAnchorCount()) {
        return PointF();
    }
    const PointF start = ups(Grip::START).pos();
    const PointF end = ups(Grip::END).pos();
    const PointF anchor = index == -1 ? start : index == advancedAnchorCount() ? end : advancedAnchorPosition(index);
    const PointF previous = index <= 0 ? start : advancedAnchorPosition(index - 1);
    const PointF next = index >= advancedAnchorCount() - 1 ? end : advancedAnchorPosition(index + 1);
    PointF tangent = next - previous;
    const double length = std::hypot(tangent.x(), tangent.y());
    if (length <= 1e-6) {
        tangent = PointF(1.0, 0.0);
    } else {
        tangent /= length;
    }
    constexpr double degreesToRadians = 0.017453292519943295;
    const double angle = advancedAnchorAngle(index) * degreesToRadians;
    const double c = std::cos(angle);
    const double s = std::sin(angle);
    const PointF rotated(tangent.x() * c - tangent.y() * s, tangent.x() * s + tangent.y() * c);
    return anchor + rotated * (1.25 * spatium());
}

void SlurSegment::setAdvancedAnchorAngle(int index, double angle)
{
    if (index == -1) {
        m_startAngle = angle;
    } else if (index == advancedAnchorCount()) {
        m_endAngle = angle;
    } else if (index >= 0 && index < advancedAnchorCount()) {
        m_advancedAnchorAngles.resize(size_t(advancedAnchorCount()), 0.0);
        m_advancedAnchorAngles[size_t(index)] = angle;
    } else {
        return;
    }
    triggerLayout();
}

void SlurSegment::appendAdvancedAnchorAngle(double angle)
{
    m_advancedAnchorAngles.push_back(angle);
}

PointF SlurSegment::advancedAnchorPosition(int index) const
{
    return index >= 0 && index < static_cast<int>(m_advancedAnchorPositions.size())
           ? m_advancedAnchorPositions[size_t(index)] : PointF();
}

void SlurSegment::setAdvancedAnchorOffset(int index, PointF offset)
{
    if (index == 0) {
        ups(Grip::BEZIER1).off = offset;
    } else if (index == 1) {
        ups(Grip::BEZIER2).off = offset;
    } else if (index >= 2 && index < advancedAnchorCount()) {
        m_extraAnchorOffsets[size_t(index - 2)] = offset;
    }
    triggerLayout();
}

void SlurSegment::addAdvancedAnchor()
{
    setAdvancedAnchorState(advancedAnchorStateWithAddedAnchor());
}

int SlurSegment::gripsCount() const
{
    return int(Grip::GRIPS) + (slur()->advancedEnabled()
                               ? static_cast<int>(m_extraAnchorOffsets.size()) + advancedAnchorCount() + 2 : 0);
}

std::vector<PointF> SlurSegment::gripsPositions(const EditData& ed) const
{
    std::vector<PointF> result = SlurTieSegment::gripsPositions(ed);
    if (slur()->advancedEnabled()) {
        result.reserve(size_t(gripsCount()));
        const PointF pageOffset = pagePos();
        for (int i = 2; i < advancedAnchorCount(); ++i) {
            PointF position = advancedAnchorPosition(i);
            // Layout may not have run yet after adding an anchor. Keep the
            // grip near the existing control points until its curve position
            // has been calculated, instead of exposing the default (0, 0).
            if (i >= static_cast<int>(m_advancedAnchorPositions.size())) {
                const PointF first = ups(Grip::BEZIER1).p + ups(Grip::BEZIER1).off;
                const PointF second = ups(Grip::BEZIER2).p + ups(Grip::BEZIER2).off;
                const int extraCount = advancedAnchorCount() - 2;
                const double t = double(i - 1) / double(extraCount + 1);
                position = first + (second - first) * t;
            }
            result.push_back(position + pageOffset);
        }
        for (int i = -1; i <= advancedAnchorCount(); ++i) {
            result.push_back(advancedAnchorAngleGripPosition(i) + pageOffset);
        }
    }
    return result;
}

void SlurSegment::appendAdvancedAnchor(PointF offset)
{
    m_extraAnchorOffsets.push_back(offset);
    triggerLayout();
}

void SlurSegment::appendAdvancedAnchorPosition(double position)
{
    m_extraAnchorPositions.push_back(position);
    triggerLayout();
}

void SlurSegment::removeAdvancedAnchor(int index)
{
    if (index < 2 || index >= advancedAnchorCount()) {
        return;
    }
    m_extraAnchorOffsets.erase(m_extraAnchorOffsets.begin() + (index - 2));
    if (index - 2 < static_cast<int>(m_extraAnchorPositions.size())) {
        m_extraAnchorPositions.erase(m_extraAnchorPositions.begin() + (index - 2));
    }
    if (index < static_cast<int>(m_advancedAnchorAngles.size())) {
        m_advancedAnchorAngles.erase(m_advancedAnchorAngles.begin() + index);
    }
    triggerLayout();
}

void SlurSegment::resetAdvancedAnchors()
{
    ups(Grip::BEZIER1).off = PointF();
    ups(Grip::BEZIER2).off = PointF();
    m_extraAnchorOffsets.clear();
    m_extraAnchorPositions.clear();
    m_advancedAnchorAngles.clear();
    m_startAngle = 0.0;
    m_endAngle = 0.0;
    m_activeAdvancedAnchor = -1;
    triggerLayout();
}

void SlurSegment::reset()
{
    SlurTieSegment::reset();
    undoChangeAdvancedAnchorState({});
    m_activeAdvancedAnchor = -1;
}

//---------------------------------------------------------
//   searchCR
//---------------------------------------------------------

static ChordRest* searchCR(Segment* segment, track_idx_t startTrack, track_idx_t endTrack)
{
    for (Segment* s = segment; s; s = s->next(SegmentType::ChordRest)) {       // restrict search to measure
        if (startTrack > endTrack) {
            for (int t = static_cast<int>(startTrack) - 1; t >= static_cast<int>(endTrack); --t) {
                if (s->element(t)) {
                    return toChordRest(s->element(t));
                }
            }
        } else {
            for (track_idx_t t = startTrack; t < endTrack; ++t) {
                if (s->element(t)) {
                    return toChordRest(s->element(t));
                }
            }
        }
    }
    return 0;
}

bool SlurSegment::isEditAllowed(EditData& ed) const
{
    if (SlurTieSegment::isEditAllowed(ed)) {
        return true;
    }

    const bool moveStart = ed.curGrip == Grip::START;
    const bool moveEnd = ed.curGrip == Grip::END || ed.curGrip == Grip::DRAG;

    if (!((ed.modifiers & ShiftModifier) && (isSingleType()
                                             || (isBeginType() && moveStart) || (isEndType() && moveEnd)))) {
        return false;
    }

    static const std::set<int> navigationKeys {
        Key_Left,
        Key_Up,
        Key_Down,
        Key_Right
    };

    return muse::contains(navigationKeys, ed.key);
}

void SlurSegment::startEdit(EditData& ed)
{
    SlurTieSegment::startEdit(ed);
    m_activeAdvancedAnchor = slur()->advancedEnabled() ? advancedAnchorIndexForGrip(this, ed.curGrip) : -1;
}

//---------------------------------------------------------
//   edit
//    return true if event is accepted
//---------------------------------------------------------

bool SlurSegment::edit(EditData& ed)
{
    if (!isEditAllowed(ed)) {
        return false;
    }

    if (SlurTieSegment::edit(ed)) {
        return true;
    }

    Slur* sl = slur();

    ChordRest* cr = nullptr;
    ChordRest* e;
    ChordRest* e1;
    const bool start = ed.curGrip == Grip::START;
    if (start) {
        e  = sl->startCR();
        e1 = sl->endCR();
    } else {
        e  = sl->endCR();
        e1 = sl->startCR();
    }

    const bool altMod = ed.modifiers & AltModifier;
    const bool shiftMod = ed.modifiers & ShiftModifier;
    const bool ctrlMod = ed.modifiers & ControlModifier;
    const bool extendToBarLine = shiftMod && altMod;
    const bool isPartialSlur = sl->isIncoming() || sl->isOutgoing();

    ChordRestNavigateOptions options;
    options.disableOverRepeats = true;

    if (ed.key == Key_Left) {
        if (extendToBarLine) {
            const Measure* measure = e->measure();
            if (start) {
                cr = measure->firstChordRest(e->track());
                if (!cr->hasPrecedingJumpItem()) {
                    return false;
                }
                sl->undoSetIncoming(true);
            } else if (e->hasFollowingJumpItem()) {
                sl->undoSetOutgoing(false);
            }
        } else {
            if (!start && sl->isOutgoing()) {
                sl->undoSetOutgoing(false);
            } else {
                if (start && sl->isIncoming()) {
                    sl->undoSetIncoming(false);
                }
                if (ctrlMod) {
                    cr = score()->prevMeasure(cr, true);
                } else {
                    cr = prevChordRest(e, options);
                }
            }
        }
    } else if (ed.key == Key_Right) {
        if (extendToBarLine) {
            const Measure* measure = e->measure();
            if (start && e->hasPrecedingJumpItem()) {
                sl->undoSetIncoming(false);
            } else if (!start) {
                cr = measure->lastChordRest(e->track());
                if (!cr->hasFollowingJumpItem()) {
                    return false;
                }
                sl->undoSetOutgoing(true);
            }
        } else {
            if (start && sl->isIncoming()) {
                sl->undoSetIncoming(false);
            } else {
                if (!start && sl->isOutgoing()) {
                    sl->undoSetOutgoing(false);
                }
                if (ctrlMod) {
                    cr = score()->nextMeasure(cr, false, true);
                } else {
                    cr = nextChordRest(e, options);
                }
            }
        }
    } else if (ed.key == Key_Up) {
        track_idx_t startTrack = e->part()->startTrack();
        track_idx_t endTrack   = e->track();
        cr = searchCR(e->segment(), endTrack, startTrack);
    } else if (ed.key == Key_Down) {
        track_idx_t startTrack = e->track() + 1;
        track_idx_t endTrack   = e->part()->endTrack();
        cr = searchCR(e->segment(), startTrack, endTrack);
    } else {
        return false;
    }
    if (cr && (cr != e1 || isPartialSlur)) {
        if (cr->staff() != e->staff() && (cr->staffType()->isTabStaff() || e->staffType()->isTabStaff())) {
            return false; // Cross-staff slurs don't make sense for TAB staves
        }
        if (cr->staff()->isLinked(e->staff())) {
            return false; // Don't allow slur to cross into staff that's linked to this
        }
        changeAnchor(ed, cr);
    }
    return true;
}

//---------------------------------------------------------
//   changeAnchor
//---------------------------------------------------------

void SlurSegment::changeAnchor(EditData& ed, EngravingItem* element)
{
    ChordRest* cr = element->isChordRest() ? toChordRest(element) : nullptr;
    ChordRest* scr = spanner()->startCR();
    ChordRest* ecr = spanner()->endCR();
    if (!cr || !scr || !ecr) {
        return;
    }

    // save current start/end elements
    for (EngravingObject* e : spanner()->linkList()) {
        Spanner* sp = toSpanner(e);
        score()->undoStack()->pushWithoutPerforming(new ChangeStartEndSpanner(sp, sp->startElement(), sp->endElement()));
    }

    if (ed.curGrip == Grip::START) {
        spanner()->undoChangeProperty(Pid::SPANNER_TICK, cr->tick());
        Fraction ticks = ecr->tick() - cr->tick();
        spanner()->undoChangeProperty(Pid::SPANNER_TICKS, ticks);
        int diff = static_cast<int>(cr->track() - spanner()->track());
        for (auto e : spanner()->linkList()) {
            Spanner* s = toSpanner(e);
            s->undoChangeProperty(Pid::TRACK, s->track() + diff);
        }
        scr = cr;
    } else {
        Fraction ticks = cr->tick() - scr->tick();
        spanner()->undoChangeProperty(Pid::SPANNER_TICKS, ticks);
        int diff = static_cast<int>(cr->track() - spanner()->track());
        for (auto e : spanner()->linkList()) {
            Spanner* s = toSpanner(e);
            s->undoChangeProperty(Pid::SPANNER_TRACK2, s->track() + diff);
        }
        ecr = cr;
    }

    // update start/end elements (which could be grace notes)
    slur()->undoChangeStartEndElements(scr, ecr);

    const size_t segments  = spanner()->spannerSegments().size();
    ups(ed.curGrip).off = PointF();
    renderer()->layoutItem(spanner());
    if (spanner()->spannerSegments().size() != segments) {
        const std::vector<SpannerSegment*>& ss = spanner()->spannerSegments();
        const bool moveEnd = ed.curGrip == Grip::END || ed.curGrip == Grip::DRAG;
        SlurSegment* newSegment = toSlurSegment(moveEnd ? ss.back() : ss.front());
        ed.view()->changeEditElement(newSegment);
        triggerLayout();
    }
}

void SlurSegment::startDragGrip(EditData& ed)
{
    m_dragStartAdvancedAnchorState = advancedAnchorState();
    m_hasDragStartAdvancedAnchorState = slur()->advancedEnabled();
    SlurTieSegment::startDragGrip(ed);
    m_activeAdvancedAnchor = slur()->advancedEnabled() ? advancedAnchorIndexForGrip(this, ed.curGrip) : -1;
}

void SlurSegment::endDragGrip(EditData& ed)
{
    SlurTieSegment::endDragGrip(ed);
    if (m_hasDragStartAdvancedAnchorState) {
        const AdvancedAnchorState current = advancedAnchorState();
        if (m_dragStartAdvancedAnchorState.extraOffsets != current.extraOffsets
            || m_dragStartAdvancedAnchorState.angles != current.angles
            || m_dragStartAdvancedAnchorState.startAngle != current.startAngle
            || m_dragStartAdvancedAnchorState.endAngle != current.endAngle) {
            score()->undoStack()->pushWithoutPerforming(new ChangeAdvancedAnchorState(this, m_dragStartAdvancedAnchorState));
        }
    }
    m_hasDragStartAdvancedAnchorState = false;
}

void SlurSegment::dragGrip(EditData& ed)
{
    Grip g = ed.curGrip;
    if (static_cast<int>(g) >= static_cast<int>(Grip::GRIPS)) {
        if (!slur()->advancedEnabled()) {
            return;
        }
        const int dynamicGrip = static_cast<int>(g) - static_cast<int>(Grip::GRIPS);
        const int extraCount = advancedAnchorCount() - 2;
        if (dynamicGrip < extraCount) {
            const int anchorIndex = dynamicGrip + 2;
            setAdvancedAnchorOffset(anchorIndex, advancedAnchorOffset(anchorIndex) + ed.delta);
        } else {
            const int anchorIndex = dynamicGrip - extraCount - 1;
            if (anchorIndex < -1 || anchorIndex > advancedAnchorCount()) {
                return;
            }
            const PointF anchor = (anchorIndex == -1 ? ups(Grip::START).pos()
                                   : anchorIndex == advancedAnchorCount() ? ups(Grip::END).pos()
                                   : advancedAnchorPosition(anchorIndex)) + pagePos();
            const PointF currentHandle = advancedAnchorAngleGripPosition(anchorIndex) + pagePos();
            const PointF target = currentHandle + ed.delta;
            const PointF previous = anchorIndex <= 0 ? ups(Grip::START).pos() + pagePos()
                                    : advancedAnchorPosition(anchorIndex - 1) + pagePos();
            const PointF next = anchorIndex >= advancedAnchorCount() - 1
                                ? ups(Grip::END).pos() + pagePos() : advancedAnchorPosition(anchorIndex + 1) + pagePos();
            const PointF tangent = next - previous;
            constexpr double radiansToDegrees = 57.29577951308232;
            const double baseAngle = std::atan2(tangent.y(), tangent.x());
            const double targetAngle = std::atan2(target.y() - anchor.y(), target.x() - anchor.x());
            setAdvancedAnchorAngle(anchorIndex, std::atan2(std::sin(targetAngle - baseAngle), std::cos(targetAngle - baseAngle))
                                   * radiansToDegrees);
        }
        renderer()->computeBezier(this);
        triggerLayout();
        return;
    }

    switch (g) {
    case Grip::START:
    case Grip::END:
        ups(g).off += ed.delta;
        //
        // move anchor for slurs/ties
        //
        if ((g == Grip::START && isSingleBeginType()) || (g == Grip::END && isSingleEndType())) {
            Slur* slr = slur();
            KeyboardModifiers km = ed.modifiers;
            EngravingItem* e = ed.view()->elementNear(ed.pos);
            if (e && e->isNote()) {
                Note* note = toNote(e);
                Fraction tick = note->chord()->tick();
                if ((g == Grip::END && tick > slr->tick()) || (g == Grip::START && tick < slr->tick2())) {
                    if (km != (ShiftModifier | ControlModifier)) {
                        Chord* c = note->chord();
                        ed.view()->setDropTarget(note);
                        if (c->part() == slr->part() && c != slr->endCR()) {
                            changeAnchor(ed, c);
                        }
                    }
                }
            } else {
                ed.view()->setDropTarget(0);
            }
        }
        renderer()->computeBezier(this);
        break;
    case Grip::BEZIER1:
    case Grip::BEZIER2:
        ups(g).off += ed.delta;
        renderer()->computeBezier(this);
        break;
    case Grip::SHOULDER:
        ups(g).off = PointF();
        renderer()->computeBezier(this, ed.delta);
        break;
    case Grip::DRAG:
        ups(Grip::DRAG).off = PointF();
        roffset() += ed.delta;
        break;
    default:
        UNREACHABLE;
        return;
    }

    triggerLayout();
}

//---------------------------------------------------------
//   isEdited
//---------------------------------------------------------

bool SlurSegment::isEdited() const
{
    if (!m_extraAnchorOffsets.empty() || m_startAngle != 0.0 || m_endAngle != 0.0
        || std::any_of(m_advancedAnchorAngles.begin(), m_advancedAnchorAngles.end(), [](double angle) { return angle != 0.0; })) {
        return true;
    }
    for (int i = 0; i < int(Grip::GRIPS); ++i) {
        if (!m_ups[i].off.isNull()) {
            return true;
        }
    }
    return false;
}

bool SlurSegment::isUserModified() const
{
    return !m_extraAnchorOffsets.empty() || m_startAngle != 0.0 || m_endAngle != 0.0
           || std::any_of(m_advancedAnchorAngles.begin(), m_advancedAnchorAngles.end(), [](double angle) { return angle != 0.0; })
           || SlurTieSegment::isUserModified();
}

bool SlurSegment::isEndPointsEdited() const
{
    return !(m_ups[int(Grip::START)].off.isNull() && m_ups[int(Grip::END)].off.isNull());
}

double SlurSegment::endWidth() const
{
    return style().styleMM(Sid::slurEndWidth);
}

double SlurSegment::midWidth() const
{
    return style().styleMM(Sid::slurMidWidth);
}

double SlurSegment::dottedWidth() const
{
    return style().styleMM(Sid::slurDottedWidth);
}

Color SlurSegment::curColor(const rendering::PaintOptions& opt) const
{
    return EngravingItem::curColor(getProperty(Pid::VISIBLE).toBool(), getProperty(Pid::COLOR).value<Color>(), opt);
}

Slur::Slur(const Slur& s)
    : SlurTie(s)
{
    _connectedElement = s._connectedElement;
    _partialSpannerDirection = s._partialSpannerDirection;
    m_advancedEnabled = s.m_advancedEnabled;
}

//---------------------------------------------------------
//   Slur
//---------------------------------------------------------

Slur::Slur(EngravingItem* parent, ElementType type)
    : SlurTie(type, parent)
{
    setAnchor(Anchor::CHORD);
}

double Slur::scalingFactor() const
{
    Chord* startC = startElement() && startElement()->isChord() ? toChord(startElement()) : nullptr;
    Chord* endC = endElement() && endElement()->isChord() ? toChord(endElement()) : nullptr;

    if (!startC || !endC) {
        return 1.0;
    }

    if ((startC->isGraceBefore() && startC->parent() == endC)
        || (endC->isGraceAfter() && endC->parent() == startC)) {
        return style().styleD(Sid::graceNoteMag);
    }

    if (startC->isGrace()) {
        startC = toChord(startC->parent());
    }
    if (endC->isGrace()) {
        endC = toChord(endC->parent());
    }

    return 0.5 * (startC->intrinsicMag() + endC->intrinsicMag());
}

void Slur::undoSetIncoming(bool incoming)
{
    if (incoming == isIncoming()) {
        return;
    }

    undoChangeProperty(Pid::PARTIAL_SPANNER_DIRECTION, calcIncomingDirection(incoming), PropertyFlags::UNSTYLED);
}

void Slur::undoSetOutgoing(bool outgoing)
{
    if (outgoing == isOutgoing()) {
        return;
    }

    undoChangeProperty(Pid::PARTIAL_SPANNER_DIRECTION, calcOutgoingDirection(outgoing), PropertyFlags::UNSTYLED);
}

void Slur::setIncoming(bool incoming)
{
    if (incoming == isIncoming()) {
        return;
    }

    _partialSpannerDirection = calcIncomingDirection(incoming);
}

void Slur::setOutgoing(bool outgoing)
{
    if (outgoing == isOutgoing()) {
        return;
    }

    _partialSpannerDirection = calcOutgoingDirection(outgoing);
}

PartialSpannerDirection Slur::calcIncomingDirection(bool incoming)
{
    PartialSpannerDirection dir = PartialSpannerDirection::INCOMING;
    if (incoming) {
        SlurSegment* firstSeg = nsegments() > 0 ? frontSegment() : nullptr;
        if (firstSeg) {
            firstSeg->setSlurOffset(Grip::START, PointF(0, 0));
        }
        dir = _partialSpannerDirection
              == PartialSpannerDirection::OUTGOING ? PartialSpannerDirection::BOTH : PartialSpannerDirection::INCOMING;
    } else {
        dir = _partialSpannerDirection == PartialSpannerDirection::BOTH ? PartialSpannerDirection::OUTGOING : PartialSpannerDirection::NONE;
    }
    return dir;
}

PartialSpannerDirection Slur::calcOutgoingDirection(bool outgoing)
{
    PartialSpannerDirection dir = PartialSpannerDirection::OUTGOING;
    if (outgoing) {
        SlurSegment* lastSeg = nsegments() > 0 ? backSegment() : nullptr;
        if (lastSeg) {
            lastSeg->setSlurOffset(Grip::END, PointF(0, 0));
        }
        dir = _partialSpannerDirection
              == PartialSpannerDirection::INCOMING ? PartialSpannerDirection::BOTH : PartialSpannerDirection::OUTGOING;
    } else {
        dir = _partialSpannerDirection == PartialSpannerDirection::BOTH ? PartialSpannerDirection::INCOMING : PartialSpannerDirection::NONE;
    }
    return dir;
}

bool Slur::isIncoming() const
{
    return _partialSpannerDirection == PartialSpannerDirection::BOTH || _partialSpannerDirection == PartialSpannerDirection::INCOMING;
}

bool Slur::isOutgoing() const
{
    return _partialSpannerDirection == PartialSpannerDirection::BOTH || _partialSpannerDirection == PartialSpannerDirection::OUTGOING;
}

void Slur::undoChangeStartEndElements(ChordRest* scr, ChordRest* ecr)
{
    for (EngravingObject* lsp : linkList()) {
        Spanner* sp = toSpanner(lsp);
        if (sp == this) {
            score()->undo(new ChangeSpannerElements(this, scr, ecr));
        } else {
            EngravingItem* se = 0;
            EngravingItem* ee = 0;
            if (scr) {
                std::list<EngravingObject*> sel = scr->linkList();
                for (EngravingObject* lcr : sel) {
                    EngravingItem* le = toEngravingItem(lcr);
                    if (le->score() == sp->score() && le->track() == sp->track()) {
                        se = le;
                        break;
                    }
                }
            }
            if (ecr) {
                std::list<EngravingObject*> sel = ecr->linkList();
                for (EngravingObject* lcr : sel) {
                    EngravingItem* le = toEngravingItem(lcr);
                    if (le->score() == sp->score() && le->track() == sp->track2()) {
                        ee = le;
                        break;
                    }
                }
            }
            if (se && ee) {
                score()->undo(new ChangeStartEndSpanner(sp, se, ee));
                renderer()->layoutItem(sp);
            }
        }
    }
}

//---------------------------------------------------------
//   setTrack
//---------------------------------------------------------

void Slur::setTrack(track_idx_t n)
{
    EngravingItem::setTrack(n);
    for (SpannerSegment* ss : spannerSegments()) {
        ss->setTrack(n);
    }
}

bool Slur::isCrossStaff()
{
    return startCR() && endCR()
           && (startCR()->staffMove() != 0 || endCR()->staffMove() != 0
               || startCR()->vStaffIdx() != endCR()->vStaffIdx());
}

bool Slur::hasCrossBeams()
{
    return (startCR() && startCR()->beam() && startCR()->beam()->cross()) || (endCR() && endCR()->beam() && endCR()->beam()->cross());
}

PropertyValue Slur::getProperty(Pid propertyId) const
{
    switch (propertyId) {
    case Pid::SLUR_ADVANCED_ENABLED:
        return advancedEnabled();
    case Pid::PARTIAL_SPANNER_DIRECTION:
        return partialSpannerDirection();
    default:
        return SlurTie::getProperty(propertyId);
    }
}

PropertyValue Slur::propertyDefault(Pid id) const
{
    switch (id) {
    case Pid::SLUR_ADVANCED_ENABLED:
        return false;
    case Pid::PARTIAL_SPANNER_DIRECTION:
        return PartialSpannerDirection::NONE;
    default:
        return SlurTie::propertyDefault(id);
    }
}

bool Slur::setProperty(Pid propertyId, const PropertyValue& v)
{
    switch (propertyId) {
    case Pid::SLUR_ADVANCED_ENABLED:
        setAdvancedEnabled(v.toBool());
        break;
    case Pid::PARTIAL_SPANNER_DIRECTION:
        setPartialSpannerDirection(v.value<PartialSpannerDirection>());
        break;
    default:
        return SlurTie::setProperty(propertyId, v);
    }
    triggerLayout();
    return true;
}
}
