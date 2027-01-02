/************************************************************************
    created:    Tue Feb 28 2006
    author:     Paul D Turner <paul@cegui.org.uk>
*************************************************************************/
/***************************************************************************
 *   Copyright (C) 2004 - 2006 Paul D Turner & The CEGUI Development Team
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
#include "CEGUI/Event.h"
#include "CEGUI/EventArgs.h"

#include <algorithm>
#include <iterator>

namespace CEGUI
{

//----------------------------------------------------------------------------//
Event::Event(const String& name) :
    d_name(name)
{
}

//----------------------------------------------------------------------------//
Event::~Event()
{
    for (AliveSentinel* s = d_activeSentinel; s; s = s->prev)
        s->destroyed = true;

    unsubscribeAll();
}

//----------------------------------------------------------------------------//
Event::Connection Event::subscribe(const Event::Subscriber& slot)
{
    return subscribe(static_cast<Group>(-1), slot);
}

//----------------------------------------------------------------------------//
Event::Connection Event::subscribe(Event::Group group, const Event::Subscriber& slot)
{
    Event::Connection c = std::make_shared<BoundSlot>(group, slot, *this);
    d_slots.insert(std::pair<Group, Connection>(group, c));
    return c;
}

//----------------------------------------------------------------------------//
void Event::unsubscribeAll()
{
    for (auto& groupAndSlot : d_slots)
    {
        if (!groupAndSlot.second)
            continue;

        // Make all subscribed slots invalid because we can't control their lifetime
        groupAndSlot.second->d_event = nullptr;

        if (d_invocationDepth)
        {
            // One of the handlers is still running, so don't clean it up here
            groupAndSlot.second = nullptr;
            d_hasDisconnectedSlots = true;
        }
        else
            groupAndSlot.second->d_subscriber.cleanup();
    }

    if (!d_invocationDepth)
        d_slots.clear();
}

//----------------------------------------------------------------------------//
void Event::operator()(EventArgs& args)
{
    if (d_slots.empty())
        return;

    // Removes disconnected slots at the end of the call, even if a handler throws an exception.
    // If a handler fires this event again, only the first call removes them, because it still uses the list.
    struct InvocationGuard
    {
        Event& event;
        AliveSentinel sentinel;

        explicit InvocationGuard(Event& e) : event(e)
        {
            sentinel.prev = event.d_activeSentinel;
            event.d_activeSentinel = &sentinel;
            ++event.d_invocationDepth;
        }

        ~InvocationGuard()
        {
            if (sentinel.destroyed)
                return;

            event.d_activeSentinel = sentinel.prev;
            if (--event.d_invocationDepth || !event.d_hasDisconnectedSlots)
                return;

            event.d_hasDisconnectedSlots = false;
            for (auto it = event.d_slots.begin(); it != event.d_slots.end(); )
                it = it->second ? std::next(it) : event.d_slots.erase(it);
        }
    } guard(*this);

    // Execute all subscribers, updating the 'handled' state as we go.
    for (auto it = d_slots.begin(); it != d_slots.end(); ++it)
    {
        // Hold a strong reference to prevent self-destruction
        Connection curr = it->second;

        // Call the handler
        if (curr && curr->d_subscriber(args))
            ++args.handled;

        if (guard.sentinel.destroyed)
            return;
    }
}

//----------------------------------------------------------------------------//
void Event::unsubscribe(const BoundSlot& slot)
{
    // Try to find the slot in our collection using its group bucket
    const auto range = d_slots.equal_range(slot.d_group);
    auto it = std::find_if(range.first, range.second, [&slot](const std::pair<const Group, Connection>& groupAndSlot)
    {
        return groupAndSlot.second && (*groupAndSlot.second) == slot;
    });

    // Erase our reference to the slot, if we had one.
    // Delay erasing if we are in the middle of the invocation loop.
    if (it != range.second)
    {
        if (d_invocationDepth)
        {
            it->second = nullptr;
            d_hasDisconnectedSlots = true;
        }
        else
        {
            // Remove the connection before destroying captures that may call back into the event.
            auto disconnected = d_slots.extract(it);
            disconnected.mapped()->d_subscriber.cleanup();
        }
    }
}

//----------------------------------------------------------------------------//

}
