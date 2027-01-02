/************************************************************************
    created:    Tue Feb 28 2006
    author:     Paul D Turner <paul@cegui.org.uk>
*************************************************************************/
/***************************************************************************
 *   Copyright (C) 2004 - 2006 Paul D Turner & The CEGUI Development Team
 *   Copyright (C) 2027 Florian Richter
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
#ifndef _CEGUISubscriberSlot_h_
#define _CEGUISubscriberSlot_h_

#include "CEGUI/Base.h"
#include "CEGUI/FunctorReferenceBinder.h"

#include <cstddef>
#include <functional>
#include <type_traits>
#include <utility>

#if defined(_MSC_VER)
#   pragma warning(push)
#   pragma warning(disable : 4251)
#endif

namespace CEGUI
{
class EventArgs;

/*!
\brief
    SubscriberSlot class which is used when subscribing to events.

    For many uses, the construction of the SubscriberSlot may be implicit, so
    you do not have to specify Subscriber in your subscription calls. Notable
    exceptions are for subscribing member functions and references to functor
    objects.
*/
class CEGUIEXPORT SubscriberSlot
{
    template <typename T>
    struct IsFunctorReferenceBinder : std::false_type {};
    template <typename T>
    struct IsFunctorReferenceBinder<FunctorReferenceBinder<T>> : std::true_type {};

public:
    SubscriberSlot() = default;
    SubscriberSlot(std::nullptr_t) noexcept {}
    ~SubscriberSlot() = default;

    SubscriberSlot(bool (*func)(const EventArgs&))
    {
        if (func)
            d_functor = func;
    }

    SubscriberSlot(void (*func)(const EventArgs&))
    {
        if (func)
            d_functor = [func](const EventArgs& args) -> bool { func(args); return true; };
    }

    SubscriberSlot(bool (*func)())
    {
        if (func)
            d_functor = [func](const EventArgs&) -> bool { return func(); };
    }

    SubscriberSlot(void (*func)())
    {
        if (func)
            d_functor = [func](const EventArgs&) -> bool { func(); return true; };
    }

    template <typename T>
    SubscriberSlot(bool (T::*function)(const EventArgs&), T* obj)
    {
        if (function && obj)
            d_functor = [function, obj](const EventArgs& args) -> bool { return (obj->*function)(args); };
    }

    template <typename T>
    SubscriberSlot(bool (T::*function)(const EventArgs&) const, const T* obj)
    {
        if (function && obj)
            d_functor = [function, obj](const EventArgs& args) -> bool { return (obj->*function)(args); };
    }

    template <typename T>
    SubscriberSlot(void (T::*function)(const EventArgs&), T* obj)
    {
        if (function && obj)
            d_functor = [function, obj](const EventArgs& args) -> bool { (obj->*function)(args); return true; };
    }

    template <typename T>
    SubscriberSlot(void (T::*function)(const EventArgs&) const, const T* obj)
    {
        if (function && obj)
            d_functor = [function, obj](const EventArgs& args) -> bool { (obj->*function)(args); return true; };
    }

    template <typename T>
    SubscriberSlot(bool (T::*function)(), T* obj)
    {
        if (function && obj)
            d_functor = [function, obj](const EventArgs&) -> bool { return (obj->*function)(); };
    }

    template <typename T>
    SubscriberSlot(bool (T::*function)() const, const T* obj)
    {
        if (function && obj)
            d_functor = [function, obj](const EventArgs&) -> bool { return (obj->*function)(); };
    }

    template <typename T>
    SubscriberSlot(void (T::*function)(), T* obj)
    {
        if (function && obj)
            d_functor = [function, obj](const EventArgs&) -> bool { (obj->*function)(); return true; };
    }

    template <typename T>
    SubscriberSlot(void (T::*function)() const, const T* obj)
    {
        if (function && obj)
            d_functor = [function, obj](const EventArgs&) -> bool { (obj->*function)(); return true; };
    }

    template <typename T>
    SubscriberSlot(const FunctorReferenceBinder<T>& binder)
    {
        T& functor = binder.d_functor;
        d_functor = [&functor](const EventArgs& args) -> bool { return invokeFunctor(functor, args); };
    }

    template <typename T, typename = std::enable_if_t<
        !std::is_same_v<std::decay_t<T>, SubscriberSlot> &&
        !std::is_same_v<std::decay_t<T>, std::nullptr_t> &&
        !std::is_pointer_v<std::decay_t<T>> &&
        !IsFunctorReferenceBinder<std::decay_t<T>>::value>>
    SubscriberSlot(T&& functor)
    {
        using Fn = std::decay_t<T>;
        if constexpr (std::is_same_v<Fn, std::function<bool(const EventArgs&)>>)
            d_functor = std::forward<T>(functor);
        else
            d_functor = [f = std::forward<T>(functor)](const EventArgs& args) mutable -> bool { return invokeFunctor(f, args); };
    }

    template <typename T, typename = std::enable_if_t<!std::is_function_v<T>>>
    SubscriberSlot(T* functor)
    {
        if (functor)
            d_functor = [functor](const EventArgs& args) -> bool { return invokeFunctor(*functor, args); };
    }

    //! Invokes the bound functor and returns whether the event was handled.
    bool operator()(const EventArgs& args) const
    {
        return d_functor ? d_functor(args) : false;
    }

    //! Returns whether a callable is bound to SubscriberSlot.
    bool connected() const
    {
        return static_cast<bool>(d_functor);
    }

    //! Releases the bound callable.
    void cleanup()
    {
        d_functor = nullptr;
    }

private:
    template <typename Fn>
    static bool invokeFunctor(Fn& functor, const EventArgs& args)
    {
        if constexpr (std::is_invocable_r_v<bool, Fn&, const EventArgs&>)
            return functor(args);
        else if constexpr (std::is_invocable_v<Fn&, const EventArgs&>)
        {
            functor(args);
            return true;
        }
        else if constexpr (std::is_invocable_r_v<bool, Fn&>)
            return functor();
        else
        {
            functor();
            return true;
        }
    }

    std::function<bool(const EventArgs&)> d_functor;
};

} // End of CEGUI namespace section

#if defined(_MSC_VER)
#   pragma warning(pop)
#endif

#endif // end of guard _CEGUISubscriberSlot_h_
