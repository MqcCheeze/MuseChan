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

#pragma once

#include "slurtie.h"

#include "global/allocator.h"
#include <array>
#include <utility>
#include <vector>

namespace mu::engraving {
//---------------------------------------------------------
//   @@ SlurSegment
///    a single segment of slur; also used for Tie
//---------------------------------------------------------

class SlurSegment : public SlurTieSegment
{
    OBJECT_ALLOCATOR(engraving, SlurSegment)
    DECLARE_CLASSOF(ElementType::SLUR_SEGMENT)

    M_PROPERTY2(double, extraHeight, setExtraHeight, 0.0)
    M_PROPERTY2(PointF, endPointOff1, setEndPointOff1, PointF(0.0, 0.0))
    M_PROPERTY2(PointF, endPointOff2, setEndPointOff2, PointF(0.0, 0.0))

public:
    struct AdvancedAnchorState {
        PointF bezier1Offset;
        PointF bezier2Offset;
        std::vector<PointF> extraOffsets;
        std::vector<double> angles;
        double startAngle = 0.0;
        double endAngle = 0.0;
        std::vector<double> extraPositions;
    };

    SlurSegment(System* parent, ElementType type = ElementType::SLUR_SEGMENT);
    SlurSegment(const SlurSegment& ss);

    SlurSegment* clone() const override { return new SlurSegment(*this); }

    bool isEdited() const;
    bool isUserModified() const override;
    void reset() override;
    void startEdit(EditData& ed) override;
    bool isEndPointsEdited() const;
    int gripsCount() const override;
    std::vector<PointF> gripsPositions(const EditData& ed = EditData()) const override;
    bool isEditAllowed(EditData&) const override;
    bool edit(EditData&) override;

    void startDragGrip(EditData& ed) override;
    void endDragGrip(EditData& ed) override;
    void dragGrip(EditData& ed) override;

    Slur* slur() const { return toSlur(spanner()); }

    double endWidth() const override;
    double midWidth() const override;
    double dottedWidth() const override;

    Color curColor(const rendering::PaintOptions& opt) const override;
    int advancedAnchorCount() const;
    PointF advancedAnchorOffset(int index) const;
    double advancedAnchorPositionParameter(int index) const;
    double advancedAnchorAngle(int index) const;
    bool hasAdvancedBendAngles() const;
    PointF advancedAnchorAngleGripPosition(int index) const;
    int activeAdvancedAnchor() const { return m_activeAdvancedAnchor; }
    AdvancedAnchorState advancedAnchorState() const;
    AdvancedAnchorState advancedAnchorStateWithAddedAnchor() const;
    void setAdvancedAnchorState(const AdvancedAnchorState& state);
    void undoChangeAdvancedAnchorState(const AdvancedAnchorState& state);
    PointF advancedAnchorPosition(int index) const;
    const std::vector<PointF>& advancedAnchorPositions() const { return m_advancedAnchorPositions; }
    void setAdvancedAnchorPositions(std::vector<PointF> positions) { m_advancedAnchorPositions = std::move(positions); }
    const std::vector<std::array<PointF, 4>>& advancedAnchorCurves() const { return m_advancedAnchorCurves; }
    void setAdvancedAnchorCurves(std::vector<std::array<PointF, 4>> curves) { m_advancedAnchorCurves = std::move(curves); }
    void setAdvancedAnchorOffset(int index, PointF offset);
    void setAdvancedAnchorAngle(int index, double angle);
    void appendAdvancedAnchorAngle(double angle);
    void appendAdvancedAnchor(PointF offset);
    void appendAdvancedAnchorPosition(double position);
    void addAdvancedAnchor();
    void removeAdvancedAnchor(int index);
    void resetAdvancedAnchors();

protected:
    void changeAnchor(EditData&, EngravingItem*) override;
private:
    std::vector<PointF> m_extraAnchorOffsets;
    std::vector<double> m_extraAnchorPositions;
    std::vector<double> m_advancedAnchorAngles;
    double m_startAngle = 0.0;
    double m_endAngle = 0.0;
    int m_activeAdvancedAnchor = -1;
    AdvancedAnchorState m_dragStartAdvancedAnchorState;
    bool m_hasDragStartAdvancedAnchorState = false;
    std::vector<PointF> m_advancedAnchorPositions;
    std::vector<std::array<PointF, 4>> m_advancedAnchorCurves;
};

//---------------------------------------------------------
//   @@ Slur
//---------------------------------------------------------

class Slur : public SlurTie
{
    OBJECT_ALLOCATOR(engraving, Slur)
    DECLARE_CLASSOF(ElementType::SLUR)

public:
    Slur(EngravingItem* parent, ElementType type = ElementType::SLUR);
    Slur(const Slur&);

    struct StemFloated
    {
        bool left = false;
        bool right = false;
        void reset()
        {
            left = false;
            right = false;
        }
    };

    /// temporary HACK for correct guitar pro import
    enum ConnectedElement : unsigned char {
        NONE,
        GLISSANDO
    };

    ~Slur() {}

    Slur* clone() const override { return new Slur(*this); }

    void setTrack(track_idx_t val) override;

    PropertyValue getProperty(Pid propertyId) const override;
    PropertyValue propertyDefault(Pid propertyId) const override;
    bool setProperty(Pid propertyId, const PropertyValue& v) override;

    SlurSegment* frontSegment() { return toSlurSegment(Spanner::frontSegment()); }
    const SlurSegment* frontSegment() const { return toSlurSegment(Spanner::frontSegment()); }
    SlurSegment* backSegment() { return toSlurSegment(Spanner::backSegment()); }
    const SlurSegment* backSegment() const { return toSlurSegment(Spanner::backSegment()); }
    SlurSegment* segmentAt(int n) { return toSlurSegment(Spanner::segmentAt(n)); }
    const SlurSegment* segmentAt(int n) const { return toSlurSegment(Spanner::segmentAt(n)); }

    bool isCrossStaff();
    bool hasCrossBeams();
    const StemFloated& stemFloated() const { return m_stemFloated; }
    StemFloated& stemFloated() { return m_stemFloated; }

    SlurTieSegment* newSlurTieSegment(System* parent) override { return new SlurSegment(parent); }

    double scalingFactor() const override;

    void undoSetIncoming(bool incoming);
    void undoSetOutgoing(bool outgoing);
    void setIncoming(bool incoming);
    void setOutgoing(bool outgoing);
    bool isIncoming() const;
    bool isOutgoing() const;
    bool advancedEnabled() const { return m_advancedEnabled; }
    void setAdvancedEnabled(bool value) { m_advancedEnabled = value; }

    void undoChangeStartEndElements(ChordRest* scr, ChordRest* ecr);

private:
    M_PROPERTY2(ConnectedElement, connectedElement, setConnectedElement, ConnectedElement::NONE)
    M_PROPERTY2(PartialSpannerDirection, partialSpannerDirection, setPartialSpannerDirection, PartialSpannerDirection::NONE)

    PartialSpannerDirection calcIncomingDirection(bool incoming);
    PartialSpannerDirection calcOutgoingDirection(bool outgoing);

    friend class Factory;

    StemFloated m_stemFloated; // end point position is attached to stem but floated towards the note
    bool m_advancedEnabled = false;
};
} // namespace mu::engraving
