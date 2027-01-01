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
#ifndef _CEGUIBoundSlot_h_
#define _CEGUIBoundSlot_h_

#include "CEGUI/Base.h"
#include "CEGUI/SubscriberSlot.h"

#include <memory>

#if defined(_MSC_VER)
#   pragma warning(push)
#   pragma warning(disable : 4251)
#endif

namespace CEGUI
{
/*!
\brief
    Class that tracks a SubscriberSlot, its group, and the Event to which it was
    subscribed.  This is effectively what gets returned from the calls to the
    Event::subscribe members, though BoundSlot is always wrapped in a
    reference counted pointer.  When a BoundSlot is deleted, the connection is
    unsubscribed and the SubscriberSlot is deleted.
*/
class CEGUIEXPORT BoundSlot final
{
public:
    typedef unsigned int Group;

    /*!
    \brief
        Constructor.

    \param group
        The subscriber group this slot is attached to.

    \param subscriber
        The actual slot object that is controlling this connection binding.

    \param event
        The Event object to which the subscribed slot is attached.
    */
    BoundSlot(Group group, const SubscriberSlot& subscriber, Event& event);

    BoundSlot(const BoundSlot&) = delete;
    BoundSlot& operator =(const BoundSlot&) = delete;

    ~BoundSlot();

    /*!
    \brief
        Returns whether the slot which this object is tracking is still
        internally connected to the event.
    */
    bool connected() const { return d_subscriber && d_subscriber->connected(); }

    /*!
    \brief
        Disconnects the slot.  Once disconnected, the slot will no longer be
        called when the associated signal / event fires.  There is no way to
        re-connect a slot once it has been disconnected, a new subscription to
        the signal / event is required.
    */
    void disconnect();

    /*!
    \brief
        Equality operator

    \param other
        The BoundSlot to compare against.

    \return
        - true if the BoundSlot objects represent the same connection.
        - false if the BoundSlot objects represent different connections.
    */
    bool operator ==(const BoundSlot& other) const { return d_subscriber == other.d_subscriber; }

    /*!
    \brief
        Non-equality operator

    \param other
        The BoundSlot to compare against.

    \return
        - true if the BoundSlot objects represent different connections.
        - false if the BoundSlot objects represent the same connection.
    */
    bool operator !=(const BoundSlot& other) const { return !(*this == other); }

private:

    friend class Event;

    Group           d_group;        //! The group the slot subscription used.
    std::unique_ptr<SubscriberSlot> d_subscriber; //! The actual slot object.
    Event*          d_event;        //! The event to which the slot was attached
};

} // End of  CEGUI namespace section

#if defined(_MSC_VER)
#   pragma warning(pop)
#endif

#endif  // end of guard _CEGUIBoundSlot_h_
