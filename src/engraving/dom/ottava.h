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

#ifndef MU_ENGRAVING_OTTAVA_H
#define MU_ENGRAVING_OTTAVA_H

#include "types/translatablestring.h"

#include "textlinebase.h"
#include "property.h"

#include <utility>
#include <vector>

namespace mu::engraving {
//---------------------------------------------------------
//   OttavaE
//---------------------------------------------------------

struct OttavaE {
    int offset = 0;
    unsigned start = 0;
    unsigned end = 0;
};

//---------------------------------------------------------
//   OttavaType
//---------------------------------------------------------

enum class OttavaType : unsigned char {
    OTTAVA_8VA,
    OTTAVA_8VB,
    OTTAVA_15MA,
    OTTAVA_15MB,
    OTTAVA_22MA,
    OTTAVA_22MB
};

//---------------------------------------------------------
//   OttavaDefault
//---------------------------------------------------------

struct OttavaDefault {
    OttavaType type = OttavaType::OTTAVA_8VA;
    int shift = 0;
    const char* name = nullptr;
    const TranslatableString userName = TranslatableString();
};

// order is important, should be the same as OttavaType
static const OttavaDefault ottavaDefault[] = {
    { OttavaType::OTTAVA_8VA,  12,  "8va",  TranslatableString("engraving/ottavatype", "8va alta") },
    { OttavaType::OTTAVA_8VB,  -12, "8vb",  TranslatableString("engraving/ottavatype", "8va bassa") },
    { OttavaType::OTTAVA_15MA, 24,  "15ma", TranslatableString("engraving/ottavatype", "15ma alta") },
    { OttavaType::OTTAVA_15MB, -24, "15mb", TranslatableString("engraving/ottavatype", "15ma bassa") },
    { OttavaType::OTTAVA_22MA, 36,  "22ma", TranslatableString("engraving/ottavatype", "22ma alta") },
    { OttavaType::OTTAVA_22MB, -36, "22mb", TranslatableString("engraving/ottavatype", "22ma bassa") }
};

struct OttavaAdvancedState {
    bool enabled = false;
    PointF startOffset;
    PointF endOffset;
    std::vector<PointF> anchors;
};

class Ottava;

//---------------------------------------------------------
//   @@ OttavaSegment
//---------------------------------------------------------

class OttavaSegment final : public TextLineBaseSegment
{
    OBJECT_ALLOCATOR(engraving, OttavaSegment)
    DECLARE_CLASSOF(ElementType::OTTAVA_SEGMENT)

    void undoChangeProperty(Pid id, const PropertyValue&, PropertyFlags ps) override;
    Sid getPropertyStyle(Pid) const override;

public:
    OttavaSegment(Ottava* sp, System* parent);

    OttavaSegment* clone() const override { return new OttavaSegment(*this); }
    Ottava* ottava() const { return (Ottava*)spanner(); }

    EngravingObject* propertyDelegate(Pid) const override;
    int advancedGripStart() const;
    int gripsCount() const override;
    std::vector<PointF> gripsPositions(const EditData& ed = EditData()) const override;
    void startDragGrip(EditData& ed) override;
    void dragGrip(EditData& ed) override;
    void endDragGrip(EditData& ed) override;
    void reset() override;
    void applyAdvancedAnchorsToLayout();
    std::pair<double, double> anchorPositionRange() const;
    PointF snappedAdvancedAnchor(int anchorIndex, PointF anchor) const;

    bool canBeExcludedFromOtherParts() const override { return true; }

private:
    void rebaseOffsetsOnAnchorChanged(Grip grip, const PointF& oldPos, System* sys) override;
    std::vector<int> advancedAnchorIndices() const;
    PointF advancedAnchorGripPosition(int index) const;
    PointF lineStartPosition() const;
    PointF lineEndPosition() const;
    OttavaAdvancedState m_dragStartAdvancedState;
    PointF m_dragStartAdvancedAnchorGripPosition;
    PointF m_dragAdvancedAnchorDragDelta;
    int m_dragAdvancedAnchorIndex = -1;
    bool m_hasAdvancedDragState = false;
};

//---------------------------------------------------------
//   @@ Ottava
//   @P ottavaType  enum (Ottava.OTTAVA_8VA, .OTTAVA_8VB, .OTTAVA_15MA, .OTTAVA_15MB, .OTTAVA_22MA, .OTTAVA_22MB)
//---------------------------------------------------------

class Ottava final : public TextLineBase
{
    OBJECT_ALLOCATOR(engraving, Ottava)
    DECLARE_CLASSOF(ElementType::OTTAVA)

public:
    Ottava(EngravingItem* parent);
    Ottava(const Ottava&);

    Ottava* clone() const override { return new Ottava(*this); }

    void setOttavaType(OttavaType val);
    OttavaType ottavaType() const { return m_ottavaType; }

    int subtype() const override { return int(ottavaType()); }
    TranslatableString subtypeUserName() const override;

    bool numbersOnly() const { return m_numbersOnly; }
    void setNumbersOnly(bool val);
    bool advancedEnabled() const { return m_advancedEnabled; }
    void setAdvancedEnabled(bool val) { m_advancedEnabled = val; }
    PointF advancedStartOffset() const { return m_advancedStartOffset; }
    PointF advancedEndOffset() const { return m_advancedEndOffset; }
    int advancedAnchorCount() const { return static_cast<int>(m_advancedAnchors.size()); }
    PointF advancedAnchor(int index) const;
    PointF snappedAdvancedAnchor(int index, PointF anchor) const;
    bool advancedAnchorPositionsAreTimeBased() const { return m_advancedAnchorPositionsAreTimeBased; }
    void setAdvancedAnchorPositionsAreTimeBased(bool value) { m_advancedAnchorPositionsAreTimeBased = value; }
    void normalizeAdvancedAnchorPositionsForLayout();
    OttavaAdvancedState advancedState() const { return { m_advancedEnabled, m_advancedStartOffset, m_advancedEndOffset, m_advancedAnchors }; }
    OttavaAdvancedState advancedStateWithAddedAnchor(double rangeStart = 0.0, double rangeEnd = 1.0) const;
    void setAdvancedState(const OttavaAdvancedState& state);
    void undoChangeAdvancedState(const OttavaAdvancedState& state);
    void appendAdvancedAnchor(PointF anchor) { m_advancedAnchors.push_back(anchor); }

    void setPlacement(PlacementV);
    void reset() override;

    LineSegment* createLineSegment(System* parent) override;
    int pitchShift() const;

    PropertyValue getProperty(Pid propertyId) const override;
    bool setProperty(Pid propertyId, const PropertyValue&) override;
    PropertyValue propertyDefault(Pid) const override;

    String accessibleInfo() const override;
    static const char* ottavaTypeName(OttavaType type);

    PointF linePos(Grip grip, System** system) const override;
    bool allowTimeAnchor() const override { return false; }

protected:
    void doComputeEndElement() override;

private:

    friend class OttavaSegment;

    void updateStyledProperties();
    std::pair<double, double> segmentPositionRange(const OttavaSegment* segment) const;
    std::pair<double, double> legacySegmentPositionRange(const OttavaSegment* segment) const;
    std::vector<int> advancedAnchorIndices(const OttavaSegment* segment) const;
    void setAdvancedAnchor(int index, PointF anchor);
    Sid getPropertyStyle(Pid) const override;
    void undoChangeProperty(Pid id, const PropertyValue&, PropertyFlags ps) override;

    OttavaType m_ottavaType = OttavaType::OTTAVA_8VA;
    bool m_numbersOnly = false;
    bool m_advancedEnabled = false;
    bool m_advancedAnchorPositionsAreTimeBased = true;
    PointF m_advancedStartOffset;
    PointF m_advancedEndOffset;
    std::vector<PointF> m_advancedAnchors;
};
} // namespace mu::engraving

#endif
