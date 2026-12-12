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

#include "laissezvib.h"

#include <algorithm>

#include "../editing/editdata.h"
#include "../editing/mscoreview.h"

#include "chord.h"
#include "measure.h"
#include "note.h"
#include "page.h"
#include "score.h"
#include "staff.h"

namespace mu::engraving {
static const ElementStyle laissezVibStyle {
    { Sid::minLaissezVibLength, Pid::MIN_LENGTH }
};

LaissezVib::LaissezVib(Note* parent)
    : Tie(ElementType::LAISSEZ_VIB, parent)
{
    initElementStyle(&laissezVibStyle);
}

PropertyValue LaissezVib::getProperty(Pid propertyId) const
{
    switch (propertyId) {
    case Pid::MIN_LENGTH:
        return minLength();
    default:
        return Tie::getProperty(propertyId);
    }
}

PropertyValue LaissezVib::propertyDefault(Pid propertyId) const
{
    switch (propertyId) {
    case Pid::MIN_LENGTH:
        return 2.0_sp;
    default:
        return Tie::propertyDefault(propertyId);
    }
}

bool LaissezVib::setProperty(Pid propertyId, const PropertyValue& v)
{
    switch (propertyId) {
    case Pid::MIN_LENGTH:
        setMinLength(v.value<Spatium>());
        break;
    default:
        return Tie::setProperty(propertyId, v);
    }
    triggerLayout();
    return true;
}

SymId LaissezVib::symId() const
{
    return up() ? SymId::articLaissezVibrerAbove : SymId::articLaissezVibrerBelow;
}

SlurTieSegment* LaissezVib::newSlurTieSegment(System* parent)
{
    LaissezVibSegment* seg =  new LaissezVibSegment(parent);
    seg->setTrack(track());
    return seg;
}

void LaissezVib::setEndNote(Note* note)
{
    setEndElement(note);
}

void LaissezVib::setEndElement(EngravingItem* e)
{
    UNUSED(e);
    ASSERT_X("Laissez vibrer ties do not have an end note");
}

LaissezVibSegment::LaissezVibSegment(System* parent)
    : TieSegment(ElementType::LAISSEZ_VIB_SEGMENT, parent)
{
}

LaissezVibSegment::LaissezVibSegment(const LaissezVibSegment& s)
    : TieSegment(s)
{
}

std::vector<PointF> LaissezVibSegment::gripsPositions(const EditData&) const
{
    return { ups(Grip::END).pos() + pagePos() };
}

std::vector<LineF> LaissezVibSegment::gripAnchorLines(Grip grip) const
{
    if (grip != Grip::START || !system()) {
        return {};
    }

    const PointF start = ups(Grip::START).pos() + pagePos();
    const PointF end = ups(Grip::END).pos() + pagePos();
    const Page* page = system()->page();
    const PointF pageOffset = page ? page->pos() : PointF();
    return { LineF(start, end).translated(pageOffset) };
}

void LaissezVibSegment::startDragGrip(EditData& ed)
{
    SlurTieSegment::startDragGrip(ed);
    m_dragStartMinLength = laissezVib()->minLength();
    m_dragStartMinLengthFlags = laissezVib()->propertyFlags(Pid::MIN_LENGTH);
}

void LaissezVibSegment::dragGrip(EditData& ed)
{
    if (ed.curGrip != Grip::START) {
        return;
    }

    constexpr double minimumLength = 1.0;
    constexpr double maximumLength = 50.0;
    const double currentLength = laissezVib()->minLength().val();
    const double length = std::clamp(currentLength + ed.delta.x() / spatium(), minimumLength, maximumLength);
    if (muse::RealIsEqual(length, currentLength)) {
        return;
    }

    laissezVib()->setPropertyFlags(Pid::MIN_LENGTH, PropertyFlags::UNSTYLED);
    laissezVib()->setProperty(Pid::MIN_LENGTH, Spatium(length));
}

void LaissezVibSegment::endDragGrip(EditData& ed)
{
    SlurTieSegment::endDragGrip(ed);
    score()->undoPropertyChanged(laissezVib(), Pid::MIN_LENGTH, m_dragStartMinLength, m_dragStartMinLengthFlags);
}

String LaissezVibSegment::formatBarsAndBeats() const
{
    const Spanner* spanner = this->spanner();
    const Segment* startSeg = spanner ? spanner->startSegment() : nullptr;

    if (!startSeg) {
        return EngravingItem::formatBarsAndBeats();
    }

    return startSeg->formatBarsAndBeats();
}
}
