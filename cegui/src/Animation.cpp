/***********************************************************************
    created:    7/8/2010
    author:     Martin Preisler

    purpose:    Implements the Animation class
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
#include "CEGUI/Animation.h"
#include "CEGUI/Affector.h"
#include "CEGUI/Exceptions.h"
#include "CEGUI/AnimationInstance.h"
#include "CEGUI/EventSet.h"
#include "CEGUI/XMLSerializer.h"
#include "CEGUI/Animation_xmlHandler.h"
#include "CEGUI/PropertyHelper.h"
#include <algorithm>

// Start of CEGUI namespace section
namespace CEGUI
{
//----------------------------------------------------------------------------//
Animation::Animation(const String& name):
        d_name(name),

        d_replayMode(ReplayMode::Loop), // the right default value that confirms things are working
        d_duration(0.0f),
        d_autoStart(false)
{}

//----------------------------------------------------------------------------//
Animation::~Animation(void)
{
}

//----------------------------------------------------------------------------//
const String& Animation::getName() const
{
    return d_name;
}

//----------------------------------------------------------------------------//
void Animation::setReplayMode(ReplayMode mode)
{
    d_replayMode = mode;
}

//----------------------------------------------------------------------------//
Animation::ReplayMode Animation::getReplayMode() const
{
    return d_replayMode;
}

//----------------------------------------------------------------------------//
void Animation::setDuration(float duration)
{
    d_duration = duration;
    // todo: iterate through existing key frames if any and if we
    //       find a keyframe that is now outside of the [0, duration] interval,
    //       rant about it in the log
}

//----------------------------------------------------------------------------//
float Animation::getDuration() const
{
    return d_duration;
}

//----------------------------------------------------------------------------//
void Animation::setAutoStart(bool autoStart)
{
    d_autoStart = autoStart;
}

//----------------------------------------------------------------------------//
bool Animation::getAutoStart() const
{
    return d_autoStart;
}

//----------------------------------------------------------------------------//
Affector* Animation::createAffector(void)
{
    // no checking needed!

    d_affectors.push_back(std::make_unique<Affector>(this));
    return d_affectors.back().get();
}

//----------------------------------------------------------------------------//
Affector* Animation::createAffector(const String& targetProperty,
                                    const String& interpolator)
{
    Affector* ret = createAffector();
    ret->setTargetProperty(targetProperty);
    ret->setInterpolator(interpolator);

    return ret;
}

//----------------------------------------------------------------------------//
void Animation::destroyAffector(Affector* affector)
{
    const auto it = std::find_if(d_affectors.begin(), d_affectors.end(),
        [affector](const auto& owned) { return owned.get() == affector; });

    if (it == d_affectors.end())
    {
        throw InvalidRequestException("Given affector not found!");
    }

    d_affectors.erase(it);
}

//----------------------------------------------------------------------------//
Affector* Animation::getAffectorAtIndex(size_t index) const
{
    if (index >= d_affectors.size())
    {
        throw InvalidRequestException("Out of bounds.");
    }

    return d_affectors[index].get();
}

//----------------------------------------------------------------------------//
size_t Animation::getNumAffectors(void) const
{
    return d_affectors.size();
}

//----------------------------------------------------------------------------//
void Animation::defineAutoSubscription(const String& eventName,
                                       const String& action)
{
    auto it = d_autoSubscriptions.find(eventName);

    while (it != d_autoSubscriptions.end() && it->first == eventName)
    {
        if (it->second == action)
        {
            throw InvalidRequestException(
                            "Unable to define given Auto Subscription - exactly "
                            "the same auto subscription is already there!");
        }

        ++it;
    }

    d_autoSubscriptions.insert(std::make_pair(eventName, action));
}

//----------------------------------------------------------------------------//
void Animation::undefineAutoSubscription(const String& eventName,
        const String& action)
{
    auto it = d_autoSubscriptions.find(eventName);

    while (it != d_autoSubscriptions.end() && it->first == eventName)
    {
        if (it->second == action)
        {
            d_autoSubscriptions.erase(it);
            return;
        }

        ++it;
    }

    throw InvalidRequestException(
        "Unable to undefine given Auto Subscription - not found!");
}

//----------------------------------------------------------------------------//
void Animation::undefineAllAutoSubscriptions()
{
    d_autoSubscriptions.clear();
}

//----------------------------------------------------------------------------//
void Animation::autoSubscribe(AnimationInstance* instance)
{
    EventSet* eventSender = instance->getEventSender();

    if (!eventSender)
        return;

    for (const auto& pair : d_autoSubscriptions)
    {
        const String& e = pair.first;
        const String& a = pair.second;

        Event::Connection connection;

        if (a == "Start")
        {
            connection = eventSender->subscribeEvent(e,
                         CEGUI::Event::Subscriber(&AnimationInstance::handleStart, instance));
        }
        else if (a == "Stop")
        {
            connection = eventSender->subscribeEvent(e,
                         CEGUI::Event::Subscriber(&AnimationInstance::handleStop, instance));
        }
        else if (a == "Pause")
        {
            connection = eventSender->subscribeEvent(e,
                         CEGUI::Event::Subscriber(&AnimationInstance::handlePause, instance));
        }
        else if (a == "Unpause")
        {
            connection = eventSender->subscribeEvent(e,
                         CEGUI::Event::Subscriber(&AnimationInstance::handleUnpause, instance));
        }
        else if (a == "TogglePause")
        {
            connection = eventSender->subscribeEvent(e,
                         CEGUI::Event::Subscriber(&AnimationInstance::handleTogglePause, instance));
        }
        else if (a == "Finish")
        {
            connection = eventSender->subscribeEvent(e,
                         CEGUI::Event::Subscriber(&AnimationInstance::handleFinish, instance));
        }
        else
        {
            throw InvalidRequestException(
                            "Unable to auto subscribe! "
                            "'" + a + "' is not a valid action.");
        }

        instance->addAutoConnection(connection);
    }
}

//----------------------------------------------------------------------------//
void Animation::autoUnsubscribe(AnimationInstance* instance)
{
    // just a delegate to make things clean
    instance->unsubscribeAutoConnections();
}

//----------------------------------------------------------------------------//
void Animation::savePropertyValues(AnimationInstance* instance)
{
    for (const auto& affector : d_affectors)
        affector->savePropertyValues(instance);
}

//----------------------------------------------------------------------------//
void Animation::apply(AnimationInstance* instance)
{
    // Event handlers of the changed properties may destroy the instance and this definition
    const auto lifetime = instance->getLifetimeToken();
    for (const auto& affector : d_affectors)
    {
        affector->apply(instance);
        if (lifetime.expired())
            return;
    }
}

//----------------------------------------------------------------------------//
void Animation::writeXMLToStream(XMLSerializer& xml_stream, const String& name_override) const
{
    xml_stream.openTag(AnimationDefinitionHandler::ElementName);

    xml_stream.attribute(AnimationDefinitionHandler::NameAttribute, name_override.empty() ? getName() : name_override);
    xml_stream.attribute(AnimationDefinitionHandler::DurationAttribute, PropertyHelper<float>::toString(getDuration()));

    String replayMode;
    switch(getReplayMode())
    {
        case ReplayMode::PlayOnce:
            replayMode = AnimationDefinitionHandler::ReplayModeOnce;
            break;
        case ReplayMode::Loop:
            replayMode = AnimationDefinitionHandler::ReplayModeLoop;
            break;
        case ReplayMode::Bounce:
            replayMode = AnimationDefinitionHandler::ReplayModeBounce;
            break;
        default:
            assert(0 && "How did we get here?");
            break;
    }

    xml_stream.attribute(AnimationDefinitionHandler::ReplayModeAttribute, replayMode);
    xml_stream.attribute(AnimationDefinitionHandler::AutoStartAttribute, PropertyHelper<bool>::toString(getAutoStart()));

    for (const auto& affector : d_affectors)
        affector->writeXMLToStream(xml_stream);

    for (const auto& pair : d_autoSubscriptions)
    {
        xml_stream.openTag(AnimationSubscriptionHandler::ElementName);

        xml_stream.attribute(AnimationSubscriptionHandler::EventAttribute, pair.first);
        xml_stream.attribute(AnimationSubscriptionHandler::ActionAttribute, pair.second);

        xml_stream.closeTag();
    }

    xml_stream.closeTag();
}

//----------------------------------------------------------------------------//

} // End of  CEGUI namespace section
