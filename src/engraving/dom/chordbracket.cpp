#include "chordbracket.h"

#include <algorithm>

#include "../editing/elementeditdata.h"

#include "style/style.h"

namespace mu::engraving {
static const ElementStyle chordBracketStyle {
    { Sid::chordBracketHookLen, Pid::BRACKET_HOOK_LEN },
};

ChordBracket::ChordBracket(Chord* parent)
    : Arpeggio(parent, ElementType::CHORD_BRACKET)
{
    setArpeggioType(ArpeggioType::BRACKET);

    initElementStyle(&chordBracketStyle);
}

PropertyValue ChordBracket::getProperty(Pid propertyId) const
{
    switch (propertyId) {
    case Pid::BRACKET_HOOK_LEN:
        return m_hookLength;
    case Pid::BRACKET_VERTICAL_LEN:
        return m_verticalLength;
    case Pid::BRACKET_HOOK_POS:
        return m_hookPos;
    case Pid::BRACKET_RIGHT_SIDE:
        return m_rightSide;
    case Pid::BRACKET_AVOID_MORE_ELEMENTS:
        return m_avoidMoreElements;
    default:
        break;
    }
    return Arpeggio::getProperty(propertyId);
}

//---------------------------------------------------------
//   setProperty
//---------------------------------------------------------

bool ChordBracket::setProperty(Pid propertyId, const PropertyValue& val)
{
    switch (propertyId) {
    case Pid::BRACKET_HOOK_LEN:
        m_hookLength = val.value<Spatium>();
        break;
    case Pid::BRACKET_VERTICAL_LEN:
        m_verticalLength = val.value<Spatium>();
        break;
    case Pid::BRACKET_HOOK_POS:
        m_hookPos = val.value<DirectionV>();
        break;
    case Pid::BRACKET_RIGHT_SIDE:
        m_rightSide = val.toBool();
        break;
    case Pid::BRACKET_AVOID_MORE_ELEMENTS:
        m_avoidMoreElements = val.toBool();
        if (!m_avoidMoreElements && !autoplace()) {
            mutldata()->setPosX(0.0);
        }
        break;
    default:
        if (!Arpeggio::setProperty(propertyId, val)) {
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

PropertyValue ChordBracket::propertyDefault(Pid propertyId) const
{
    switch (propertyId) {
    case Pid::BRACKET_HOOK_LEN:
        return style().styleS(Sid::chordBracketHookLen);
    case Pid::BRACKET_VERTICAL_LEN:
        return Spatium(0);
    case Pid::BRACKET_HOOK_POS:
        return DirectionV::AUTO; // Both
    case Pid::BRACKET_RIGHT_SIDE:
        return false;
    case Pid::BRACKET_AVOID_MORE_ELEMENTS:
        return false;
    default:
        break;
    }
    return Arpeggio::propertyDefault(propertyId);
}

void ChordBracket::reset()
{
    undoResetProperty(Pid::BRACKET_HOOK_LEN);
    undoResetProperty(Pid::BRACKET_VERTICAL_LEN);
    undoResetProperty(Pid::BRACKET_HOOK_POS);
    undoResetProperty(Pid::BRACKET_RIGHT_SIDE);
    undoResetProperty(Pid::BRACKET_AVOID_MORE_ELEMENTS);

    Arpeggio::reset();
}

void ChordBracket::startDragGrip(EditData& ed)
{
    EngravingItem::startDragGrip(ed);
    if (ElementEditDataPtr eed = ed.getData(this)) {
        eed->pushProperty(Pid::ARP_USER_LEN1);
        eed->pushProperty(Pid::ARP_USER_LEN2);
        eed->pushProperty(Pid::BRACKET_VERTICAL_LEN);
    }
}

void ChordBracket::dragGrip(EditData& ed)
{
    if (ed.curGrip == Grip::MIDDLE) {
        Arpeggio::dragGrip(ed);
        return;
    }

    const double deltaY = ed.delta.y();
    if (!(m_verticalLength > Spatium(0)) && (ed.curGrip == Grip::START || ed.curGrip == Grip::END)) {
        // The first hook drag opts out of automatic chord-based sizing. Seed
        // the explicit length from the currently laid out bracket so the
        // drag continues from the visible position and the inspector can
        // expose the resulting value.
        m_verticalLength = Spatium(std::max(0.1, ldata()->bottom / spatium()));
    }
    if (ed.curGrip == Grip::START) {
        setUserLen1(userLen1() - deltaY);
        if (m_verticalLength > Spatium(0)) {
            m_verticalLength = std::max(Spatium(0.1), m_verticalLength - Spatium(deltaY / spatium()));
        }
    } else if (ed.curGrip == Grip::END) {
        if (m_verticalLength > Spatium(0)) {
            m_verticalLength = std::max(Spatium(0.1), m_verticalLength + Spatium(deltaY / spatium()));
        } else {
            setUserLen2(userLen2() + deltaY);
        }
    } else {
        Arpeggio::dragGrip(ed);
        return;
    }

    triggerLayout();
}
}
