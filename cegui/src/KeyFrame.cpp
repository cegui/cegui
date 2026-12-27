/***********************************************************************
    created:    7/8/2010
    author:     Martin Preisler

    purpose:    Implements the KeyFrame class
*************************************************************************/
/***************************************************************************
 *   Copyright (C) 2004 - 2010 Paul D Turner & The CEGUI Development Team
 *
 *   Permission is hereby granted, free of charge, to any person obtaining
 *   a copy of this software and associated documentation files (the
 *   "Software"), to deal in the Software without restriction, including
 *   without limitation the rights to use, copy, modify, merge, publish,
 *   distribute, sublicense, and/or sell copies of the Software, and to
 *   permit persons to whom the Software is furnished to do so, subject to
 *   the following conditions:
 *
 *   The above copyright notice and this permission notice shall be
 *   included in all copies or substantial portions of the Software.
 *
 *   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 *   EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 *   MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
 *   IN NO EVENT SHALL THE AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR
 *   OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,
 *   ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
 *   OTHER DEALINGS IN THE SOFTWARE.
 ***************************************************************************/
#include "CEGUI/KeyFrame.h"
#include "CEGUI/AnimationInstance.h"
#include "CEGUI/Affector.h"
#include "CEGUI/Animation_xmlHandler.h"
#include "CEGUI/XMLSerializer.h"
#include "CEGUI/PropertyHelper.h"
#include "CEGUI/Exceptions.h"
#include <glm/gtc/constants.hpp>
#include <cassert>
#include <cmath>
#include <utility>
#include <vector>

// Start of CEGUI namespace section
namespace CEGUI
{

//----------------------------------------------------------------------------//
namespace
{

//! XML names of all progressions
const std::vector<std::pair<KeyFrame::Progression, String>>& getProgressionNames()
{
    using P = KeyFrame::Progression;
    // the first name of a progression is the one that is written
    static const std::vector<std::pair<P, String>> names = {
        {P::Linear, AnimationKeyFrameHandler::ProgressionLinear},
        {P::QuadraticAccelerating, AnimationKeyFrameHandler::ProgressionQuadraticAccelerating},
        {P::QuadraticDecelerating, AnimationKeyFrameHandler::ProgressionQuadraticDecelerating},
        {P::Discrete, AnimationKeyFrameHandler::ProgressionDiscrete},
        {P::SineIn, "sine in"},
        {P::SineOut, "sine out"},
        {P::SineInOut, "sine in out"},
        {P::QuadraticAccelerating, "quadratic in"},
        {P::QuadraticOut, "quadratic out"},
        {P::QuadraticInOut, "quadratic in out"},
        {P::CubicIn, "cubic in"},
        {P::CubicOut, "cubic out"},
        {P::CubicInOut, "cubic in out"},
        {P::QuarticIn, "quartic in"},
        {P::QuarticOut, "quartic out"},
        {P::QuarticInOut, "quartic in out"},
        {P::ExponentialIn, "exponential in"},
        {P::ExponentialOut, "exponential out"},
        {P::ExponentialInOut, "exponential in out"},
        {P::BackIn, "back in"},
        {P::BackOut, "back out"},
        {P::BackInOut, "back in out"},
        {P::ElasticOut, "elastic out"},
        {P::BounceOut, "bounce out"},
    };
    return names;
}

//! mirrors an "in" function to its "out" version
template<typename F> float easeOut(F in, const float t)
{
    return 1.0f - in(1.0f - t);
}

//! first half "in", second half "out"
template<typename F> float easeInOut(F in, const float t)
{
    return t < 0.5f ? in(2.0f * t) * 0.5f : 1.0f - in(2.0f - 2.0f * t) * 0.5f;
}

float sineIn(const float t) { return 1.0f - std::cos(t * glm::half_pi<float>()); }
float quadraticIn(const float t) { return t * t; }
float cubicIn(const float t) { return t * t * t; }
float quarticIn(const float t) { return t * t * t * t; }
//! scaled to start at exactly 0
float exponentialIn(const float t) { return (std::exp2(10.0f * t) - 1.0f) / 1023.0f; }
//! goes back by 10% first
float backIn(const float t) { return t * t * (2.70158f * t - 1.70158f); }

float bounceOut(float t)
{
    constexpr float n = 7.5625f;
    if (t < 1.0f / 2.75f)
        return n * t * t;
    if (t < 2.0f / 2.75f)
    {
        t -= 1.5f / 2.75f;
        return n * t * t + 0.75f;
    }
    if (t < 2.5f / 2.75f)
    {
        t -= 2.25f / 2.75f;
        return n * t * t + 0.9375f;
    }
    t -= 2.625f / 2.75f;
    return n * t * t + 0.984375f;
}

}

//----------------------------------------------------------------------------//
float KeyFrame::ease(const Progression progression, const float position)
{
    // exact ends for every function, also catches NaN
    if (!(position > 0.0f))
        return 0.0f;
    if (position >= 1.0f)
        return 1.0f;

    switch (progression)
    {
    case Progression::Linear:                return position;
    case Progression::QuadraticAccelerating: return quadraticIn(position);
    case Progression::QuadraticDecelerating: return std::sqrt(position);
    case Progression::Discrete:              return 0.0f;
    case Progression::SineIn:                return sineIn(position);
    case Progression::SineOut:               return easeOut(sineIn, position);
    case Progression::SineInOut:             return easeInOut(sineIn, position);
    case Progression::QuadraticOut:          return easeOut(quadraticIn, position);
    case Progression::QuadraticInOut:        return easeInOut(quadraticIn, position);
    case Progression::CubicIn:               return cubicIn(position);
    case Progression::CubicOut:              return easeOut(cubicIn, position);
    case Progression::CubicInOut:            return easeInOut(cubicIn, position);
    case Progression::QuarticIn:             return quarticIn(position);
    case Progression::QuarticOut:            return easeOut(quarticIn, position);
    case Progression::QuarticInOut:          return easeInOut(quarticIn, position);
    case Progression::ExponentialIn:         return exponentialIn(position);
    case Progression::ExponentialOut:        return easeOut(exponentialIn, position);
    case Progression::ExponentialInOut:      return easeInOut(exponentialIn, position);
    case Progression::BackIn:                return backIn(position);
    case Progression::BackOut:               return easeOut(backIn, position);
    case Progression::BackInOut:             return easeInOut(backIn, position);
    case Progression::ElasticOut:
        return std::exp2(-10.0f * position) * std::sin((position * 10.0f - 0.75f) * glm::two_pi<float>() / 3.0f) + 1.0f;
    case Progression::BounceOut:             return bounceOut(position);
    }

    assert(0 && "Unknown progression");
    return position;
}

//----------------------------------------------------------------------------//
const String& KeyFrame::progressionToString(const Progression progression)
{
    for (const auto& [value, name] : getProgressionNames())
        if (value == progression)
            return name;

    assert(0 && "Unknown progression");
    return AnimationKeyFrameHandler::ProgressionLinear;
}

//----------------------------------------------------------------------------//
std::optional<KeyFrame::Progression> KeyFrame::progressionFromString(const String& name)
{
    for (const auto& [value, valueName] : getProgressionNames())
        if (valueName == name)
            return value;

    return std::nullopt;
}

//----------------------------------------------------------------------------//
KeyFrame::KeyFrame(Affector* parent, float position):
        d_parent(parent),
        d_position(position),

        d_progression(Progression::Linear)
{}

//----------------------------------------------------------------------------//
KeyFrame::~KeyFrame(void)
{}

//----------------------------------------------------------------------------//
Affector* KeyFrame::getParent() const
{
    return d_parent;
}

//----------------------------------------------------------------------------//
size_t KeyFrame::getIndexInParent() const
{
    const Affector* parent = getParent();
    assert(getParent() && "No parent, no index in parent!");

    size_t i = 0;
    while (i < parent->getNumKeyFrames())
    {
        if (parent->getKeyFrameAtIndex(i) == this)
        {
            return i;
        }

        ++i;
    }

    throw UnknownObjectException(
        "KeyFrame wasn't found in parent, therefore its index is unknown!");
}

//----------------------------------------------------------------------------//
void KeyFrame::moveToPosition(float newPosition)
{
    assert(d_parent);

    d_parent->moveKeyFrameToPosition(this, newPosition);
}

//----------------------------------------------------------------------------//
float KeyFrame::getPosition() const
{
    return d_position;
}

//----------------------------------------------------------------------------//
void KeyFrame::setValue(const String& value)
{
    d_value = value;
}

//----------------------------------------------------------------------------//
const String& KeyFrame::getValue() const
{
    return d_value;
}

//----------------------------------------------------------------------------//
void KeyFrame::setSourceProperty(const String& sourceProperty)
{
    d_sourceProperty = sourceProperty;
}

//----------------------------------------------------------------------------//
const String& KeyFrame::getSourceProperty() const
{
    return d_sourceProperty;
}

//----------------------------------------------------------------------------//
const String& KeyFrame::getValueForAnimation(AnimationInstance* instance) const
{
    if (!d_sourceProperty.empty())
    {
        return instance->getSavedPropertyValue(d_sourceProperty);
    }
    else
    {
        return d_value;
    }
}

//----------------------------------------------------------------------------//
void KeyFrame::setProgression(Progression p)
{
    d_progression = p;
}

//----------------------------------------------------------------------------//
KeyFrame::Progression KeyFrame::getProgression() const
{
    return d_progression;
}

//----------------------------------------------------------------------------//
float KeyFrame::alterInterpolationPosition(float position)
{
    return ease(d_progression, position);
}

//----------------------------------------------------------------------------//
void KeyFrame::savePropertyValue(AnimationInstance* instance)
{
    if (!d_sourceProperty.empty())
    {
        instance->savePropertyValue(d_sourceProperty);
    }
}

//----------------------------------------------------------------------------//
void KeyFrame::notifyPositionChanged(float newPosition)
{
    d_position = newPosition;
}

void KeyFrame::writeXMLToStream(XMLSerializer& xml_stream) const
{
    xml_stream.openTag(AnimationKeyFrameHandler::ElementName);

    xml_stream.attribute(AnimationKeyFrameHandler::PositionAttribute, PropertyHelper<float>::toString(getPosition()));

    if (!d_sourceProperty.empty())
    {
        xml_stream.attribute(AnimationKeyFrameHandler::SourcePropertyAttribute, getSourceProperty());
    }
    else
    {
        xml_stream.attribute(AnimationKeyFrameHandler::ValueAttribute, getValue());
    }

    xml_stream.attribute(AnimationKeyFrameHandler::ProgressionAttribute, progressionToString(getProgression()));

    xml_stream.closeTag();
}

//----------------------------------------------------------------------------//

} // End of  CEGUI namespace section
