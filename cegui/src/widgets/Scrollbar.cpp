/***********************************************************************
    created:    13/4/2004
    author:     Paul D Turner
*************************************************************************/
/***************************************************************************
 *   Copyright (C) 2004 - 2012 Paul D Turner & The CEGUI Development Team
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
#include "CEGUI/widgets/Scrollbar.h"
#include "CEGUI/widgets/Thumb.h"
#include "CEGUI/WindowManager.h"
#include "CEGUI/Exceptions.h"
#include "CEGUI/GUIContext.h"
#include <algorithm>
#include <cmath>

// Start of CEGUI namespace section
namespace CEGUI
{
//----------------------------------------------------------------------------//
const String Scrollbar::EventNamespace("Scrollbar");
const String Scrollbar::WidgetTypeName("CEGUI/Scrollbar");

//----------------------------------------------------------------------------//
const String Scrollbar::EventScrollPositionChanged("ScrollPositionChanged");
const String Scrollbar::EventThumbTrackStarted("ThumbTrackStarted");
const String Scrollbar::EventThumbTrackEnded("ThumbTrackEnded");
const String Scrollbar::EventScrollConfigChanged("ScrollConfigChanged");

//----------------------------------------------------------------------------//
const String Scrollbar::ThumbName("__auto_thumb__");
const String Scrollbar::IncreaseButtonName("__auto_incbtn__");
const String Scrollbar::DecreaseButtonName("__auto_decbtn__");

float Scrollbar::s_wheelScrollTime = 0.f;

//----------------------------------------------------------------------------//
// Choose the scrollbar that reacts to the wheel
static Scrollbar* chooseScrollbar(Scrollbar* vert, Scrollbar* horz, bool horzOnly)
{
    const auto isUsable = [](const Scrollbar* bar)
    {
        return bar && bar->isEffectiveVisible() && bar->getDocumentSize() > bar->getPageSize();
    };

    if (!horzOnly && isUsable(vert))
        return vert;

    return isUsable(horz) ? horz : nullptr;
}

//----------------------------------------------------------------------------//
static bool canScroll(const Scrollbar& bar, float delta)
{
    const float maxPosition = bar.getDocumentSize() - bar.getPageSize();
    const float position = bar.getTargetScrollPosition();
    return (delta > 0.f) ? position < maxPosition - 0.01f : (delta < 0.f && position > 0.01f);
}

//----------------------------------------------------------------------------//
bool Scrollbar::standardProcessing(Scrollbar* vert, Scrollbar* horz, float delta, bool horzOnly)
{
    Scrollbar* const bar = chooseScrollbar(vert, horz, horzOnly);
    if (!bar)
        return false;

    if (canScroll(*bar, delta))
    {
        bar->scrollByWheel(delta);
        return true;
    }

    // We are at the end. Leave the event to an outer scrollable widget if there is one that
    // can move, otherwise consume it so that it doesn't reach anything behind the GUI.
    const Window* const modalWindow = bar->d_guiContext ? bar->d_guiContext->getModalWindow() : nullptr;
    for (const Window* wnd = bar->getParent(); wnd && wnd != modalWindow;)
    {
        wnd = wnd->getParent();
        if (!wnd)
            break;

        const Scrollbar* const outerBar = chooseScrollbar(
            dynamic_cast<Scrollbar*>(wnd->findChild("__auto_vscrollbar__")),
            dynamic_cast<Scrollbar*>(wnd->findChild("__auto_hscrollbar__")), horzOnly);
        if (outerBar && canScroll(*outerBar, delta))
            return false;
    }

    return true;
}

//----------------------------------------------------------------------------//
ScrollbarWindowRenderer::ScrollbarWindowRenderer(const String& name) :
    WindowRenderer(name, Scrollbar::EventNamespace)
{
}

//----------------------------------------------------------------------------//
Scrollbar::Scrollbar(const String& type, const String& name) :
    Window(type, name),
    d_documentSize(1.0f),
    d_pageSize(0.0f),
    d_stepSize(1.0f),
    d_overlapSize(0.0f),
    d_position(0.0f),
    d_endLockPosition(false)
{
    addScrollbarProperties();
}

//----------------------------------------------------------------------------//
Scrollbar::~Scrollbar(void)
{
}

//----------------------------------------------------------------------------//
void Scrollbar::initialiseComponents()
{
    // Set up thumb
    Thumb* const t = getThumb();
    t->subscribeEvent(Thumb::EventThumbPositionChanged,
                      Event::Subscriber(&CEGUI::Scrollbar::handleThumbMoved,
                                        this));

    t->subscribeEvent(Thumb::EventThumbTrackStarted,
                      Event::Subscriber(&CEGUI::Scrollbar::handleThumbTrackStarted,
                                        this));

    t->subscribeEvent(Thumb::EventThumbTrackEnded,
                      Event::Subscriber(&CEGUI::Scrollbar::handleThumbTrackEnded,
                                        this));

    // set up Increase button
    getIncreaseButton()->
    subscribeEvent(PushButton::EventMouseButtonDown,
                   Event::Subscriber(&CEGUI::Scrollbar::handleIncreaseClicked,
                                     this));

    // set up Decrease button
    getDecreaseButton()->
    subscribeEvent(PushButton::EventMouseButtonDown,
                   Event::Subscriber(&CEGUI::Scrollbar::handleDecreaseClicked,
                                     this));

    // do initial layout
    Window::initialiseComponents();
}

//----------------------------------------------------------------------------//
void Scrollbar::setDocumentSize(float document_size)
{
    if (d_documentSize == document_size)
        return;

    const bool reset_max_position = d_endLockPosition && isAtEnd();

    d_documentSize = document_size;

    if (reset_max_position)
        setScrollPosition(getMaxScrollPosition());
    else
        updateThumb();

    WindowEventArgs args(this);
    onScrollConfigChanged(args);
}

//----------------------------------------------------------------------------//
void Scrollbar::setPageSize(float page_size)
{
    if (d_pageSize == page_size)
        return;

    const bool reset_max_position = d_endLockPosition && isAtEnd();

    d_pageSize = page_size;

    if (reset_max_position)
        setScrollPosition(getMaxScrollPosition());
    else
        updateThumb();

    WindowEventArgs args(this);
    onScrollConfigChanged(args);
}

//----------------------------------------------------------------------------//
void Scrollbar::setStepSize(float step_size)
{
    if (d_stepSize == step_size)
        return;

    d_stepSize = step_size;

    WindowEventArgs args(this);
    onScrollConfigChanged(args);
}

//----------------------------------------------------------------------------//
void Scrollbar::setOverlapSize(float overlap_size)
{
    if (d_overlapSize != overlap_size)
    {
        d_overlapSize = overlap_size;

        WindowEventArgs args(this);
        onScrollConfigChanged(args);
    }
}

//----------------------------------------------------------------------------//
void Scrollbar::setScrollPosition(float position)
{
    // A new position ends a smooth movement.
    if (position != d_position)
        d_scrollTimeLeft = 0.f;

    const bool modified = setScrollPosition_impl(position);
    updateThumb();
    if (modified)
    {
        WindowEventArgs args(this);
        onScrollPositionChanged(args);
    }
}

//----------------------------------------------------------------------------//
void Scrollbar::scrollSmoothly(float delta)
{
    const float target = std::max(0.f, std::min(getTargetScrollPosition() + delta, getMaxScrollPosition()));

    // A hidden window is not updated
    if (s_wheelScrollTime <= 0.f || !isEffectiveVisible())
    {
        setScrollPosition(target);
        return;
    }

    d_targetPosition = target;
    d_scrollTimeLeft = s_wheelScrollTime;
}

//----------------------------------------------------------------------------//
float Scrollbar::getTargetScrollPosition() const
{
    return (d_scrollTimeLeft > 0.f) ? std::min(d_targetPosition, getMaxScrollPosition()) : d_position;
}

//----------------------------------------------------------------------------//
void Scrollbar::updateSelf(float elapsed)
{
    Window::updateSelf(elapsed);

    if (d_scrollTimeLeft <= 0.f || elapsed <= 0.f)
        return;

    // Slows down towards the end, independent of the frame rate
    const float target = getTargetScrollPosition();
    const float timeLeft = std::max(0.f, d_scrollTimeLeft - elapsed);
    const float rest = timeLeft / d_scrollTimeLeft;
    d_scrollTimeLeft = timeLeft;
    if (setScrollPosition_impl(target + (d_position - target) * rest * rest))
    {
        updateThumb();
        WindowEventArgs args(this);
        onScrollPositionChanged(args);
    }
}

//----------------------------------------------------------------------------//
void Scrollbar::scrollByWheel(float steps)
{
    // Touchpads send many small parts of a step, they are smooth on their own
    if (std::abs(steps) < 0.5f)
        setScrollPosition(getTargetScrollPosition() + d_stepSize * steps);
    else
        scrollSmoothly(d_stepSize * steps);
}

//----------------------------------------------------------------------------//
bool Scrollbar::validateWindowRenderer(const WindowRenderer* renderer) const
{
    return dynamic_cast<const ScrollbarWindowRenderer*>(renderer) != nullptr;
}

//----------------------------------------------------------------------------//
void Scrollbar::onScrollPositionChanged(WindowEventArgs& e)
{
    fireEvent(EventScrollPositionChanged, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Scrollbar::onThumbTrackStarted(WindowEventArgs& e)
{
    fireEvent(EventThumbTrackStarted, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Scrollbar::onThumbTrackEnded(WindowEventArgs& e)
{
    fireEvent(EventThumbTrackEnded, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Scrollbar::onScrollConfigChanged(WindowEventArgs& e)
{
    performChildLayout(false, false);
    fireEvent(EventScrollConfigChanged, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Scrollbar::onMouseButtonDown(MouseButtonEventArgs& e)
{
    // base class processing
    Window::onMouseButtonDown(e);
    if (isDestructionStarted()) // by an event handler
        return;

    if (e.d_button != MouseButton::Left)
        return;

    const float adj = getAdjustDirectionFromPoint(e.d_surfacePos);

    if (adj > 0)
        scrollForwardsByPage();
    else if (adj < 0)
        scrollBackwardsByPage();

    ++e.handled;
}

//----------------------------------------------------------------------------//
void Scrollbar::onScroll(ScrollEventArgs& e)
{
    // base class processing
    Window::onScroll(e);
    if (isDestructionStarted()) // by an event handler
        return;

    // scroll by vertical scroll * stepSize
    scrollByWheel(-e.d_delta);

    // ensure the message does not go to our parent.
    ++e.handled;
}

//----------------------------------------------------------------------------//
bool Scrollbar::handleThumbMoved(const EventArgs&)
{
    // adjust scroll bar position as required.
    setScrollPosition(getValueFromThumb());

    return true;
}

//----------------------------------------------------------------------------//
bool Scrollbar::handleIncreaseClicked(const EventArgs& e)
{
    if (static_cast<const MouseButtonEventArgs&>(e).d_button != MouseButton::Left)
        return false;

    scrollForwardsByStep();
    return true;
}

//----------------------------------------------------------------------------//
bool Scrollbar::handleDecreaseClicked(const EventArgs& e)
{
    if (static_cast<const MouseButtonEventArgs&>(e).d_button != MouseButton::Left)
        return false;

    scrollBackwardsByStep();
    return true;
}

//----------------------------------------------------------------------------//
bool Scrollbar::handleThumbTrackStarted(const EventArgs&)
{
    // simply trigger our own version of this event
    WindowEventArgs args(this);
    onThumbTrackStarted(args);

    return true;
}

//----------------------------------------------------------------------------//
bool Scrollbar::handleThumbTrackEnded(const EventArgs&)
{
    // simply trigger our own version of this event
    WindowEventArgs args(this);
    onThumbTrackEnded(args);

    return true;
}

//----------------------------------------------------------------------------//
void Scrollbar::addScrollbarProperties(void)
{
    const String& propertyOrigin = WidgetTypeName;

    CEGUI_DEFINE_PROPERTY(Scrollbar, float,
        "DocumentSize", "Property to get/set the document size for the Scrollbar.  Value is a float.",
        &Scrollbar::setDocumentSize, &Scrollbar::getDocumentSize, 1.0f
        );

    CEGUI_DEFINE_PROPERTY(Scrollbar, float,
        "PageSize", "Property to get/set the page size for the Scrollbar.  Value is a float.",
        &Scrollbar::setPageSize, &Scrollbar::getPageSize, 0.0f
        );

    CEGUI_DEFINE_PROPERTY(Scrollbar, float,
        "StepSize", "Property to get/set the step size for the Scrollbar.  Value is a float.",
        &Scrollbar::setStepSize, &Scrollbar::getStepSize, 1.0f
        );

    CEGUI_DEFINE_PROPERTY(Scrollbar, float,
        "OverlapSize", "Property to get/set the overlap size for the Scrollbar.  Value is a float.",
        &Scrollbar::setOverlapSize, &Scrollbar::getOverlapSize, 0.0f
        );

    CEGUI_DEFINE_PROPERTY(Scrollbar, float,
        "ScrollPosition", "Property to get/set the scroll position of the Scrollbar.  Value is a float.",
        &Scrollbar::setScrollPosition, &Scrollbar::getScrollPosition, 0.0f
        );

    CEGUI_DEFINE_PROPERTY(Scrollbar, float,
        "UnitIntervalScrollPosition",
        "Property to access the scroll position of the Scrollbar as a value in "
        "the interval [0, 1].  Value is a float.",
        &Scrollbar::setUnitIntervalScrollPosition,
        &Scrollbar::getUnitIntervalScrollPosition, 0.0f
        );

    CEGUI_DEFINE_PROPERTY(Scrollbar, bool,
        "EndLockEnabled", "Property to get/set the 'end lock' mode setting for the Scrollbar. "
        "Value is either \"true\" or \"false\".",
        &Scrollbar::setEndLockEnabled, &Scrollbar::isEndLockEnabled, false
        );
}

//----------------------------------------------------------------------------//
void Scrollbar::banPropertiesForAutoWindow()
{
    Window::banPropertiesForAutoWindow();

    banPropertyFromXML("DocumentSize");
    banPropertyFromXML("PageSize");
    banPropertyFromXML("StepSize");
    banPropertyFromXML("OverlapSize");
    banPropertyFromXML("ScrollPosition");
    banPropertyFromXML("Visible");
}

//----------------------------------------------------------------------------//
PushButton* Scrollbar::getIncreaseButton() const
{
    return static_cast<PushButton*>(getChild(IncreaseButtonName));
}

//----------------------------------------------------------------------------//
PushButton* Scrollbar::getDecreaseButton() const
{
    return static_cast<PushButton*>(getChild(DecreaseButtonName));
}

//----------------------------------------------------------------------------//
Thumb* Scrollbar::getThumb() const
{
    return static_cast<Thumb*>(getChild(ThumbName));
}

//----------------------------------------------------------------------------//
void Scrollbar::updateThumb(void)
{
    if (!d_windowRenderer)
        throw InvalidRequestException(
            "This function must be implemented by the window renderer object "
            "(no window renderer is assigned.)");

    static_cast<ScrollbarWindowRenderer*>(d_windowRenderer)->updateThumb();
}

//----------------------------------------------------------------------------//
float Scrollbar::getValueFromThumb(void) const
{
    if (!d_windowRenderer)
        throw InvalidRequestException(
            "This function must be implemented by the window renderer object "
            "(no window renderer is assigned.)");

    return static_cast<ScrollbarWindowRenderer*>(
               d_windowRenderer)->getValueFromThumb();
}

//----------------------------------------------------------------------------//
float Scrollbar::getAdjustDirectionFromPoint(const glm::vec2& pt) const
{
    if (!d_windowRenderer)
        throw InvalidRequestException(
            "This function must be implemented by the window renderer object "
            "(no window renderer is assigned.)");

    return static_cast<ScrollbarWindowRenderer*>(
               d_windowRenderer)->getAdjustDirectionFromPoint(pt);
}

//----------------------------------------------------------------------------//
bool Scrollbar::setScrollPosition_impl(const float position)
{
    const float oldPos = d_position;
    d_position = std::max(0.f, std::min(position, getMaxScrollPosition()));
    return d_position != oldPos;
}

//----------------------------------------------------------------------------//
void Scrollbar::setConfig(const float* const document_size,
                          const float* const page_size,
                          const float* const step_size,
                          const float* const overlap_size,
                          const float* const position)
{
    const bool reset_max_position = d_endLockPosition && isAtEnd();
    bool config_changed = false;
    bool position_changed = false;

    if (document_size && (d_documentSize != *document_size))
    {
        d_documentSize = *document_size;
        config_changed = true;
    }

    if (page_size && (d_pageSize != *page_size))
    {
        d_pageSize = *page_size;
        config_changed = true;
    }

    if (step_size && (d_stepSize != *step_size))
    {
        d_stepSize = *step_size;
        config_changed = true;
    }

    if (overlap_size && (d_overlapSize != *overlap_size))
    {
        d_overlapSize = *overlap_size;
        config_changed = true;
    }

    if (position || reset_max_position)
        d_scrollTimeLeft = 0.f;

    if (position)
        position_changed = setScrollPosition_impl(*position);
    else if (reset_max_position)
        position_changed = setScrollPosition_impl(getMaxScrollPosition());

    // _always_ update the thumb to keep things in sync.  (though this
    // can cause a double-trigger of EventScrollPositionChanged, which
    // also happens with setScrollPosition anyway).
    updateThumb();

    //
    // Fire appropriate events based on actions we took.
    //
    if (config_changed)
    {
        WindowEventArgs args(this);
        onScrollConfigChanged(args);
    }

    if (position_changed)
    {
        WindowEventArgs args(this);
        onScrollPositionChanged(args);
    }
}

//----------------------------------------------------------------------------//
float Scrollbar::getMaxScrollPosition() const
{
    // max position is (docSize - pageSize)
    // but must be at least 0 (in case doc size is very small)
    return std::max((d_documentSize - d_pageSize), 0.0f);
}

//----------------------------------------------------------------------------//
bool Scrollbar::isAtEnd() const
{
    return d_position >= getMaxScrollPosition();
}

//----------------------------------------------------------------------------//
void Scrollbar::setEndLockEnabled(const bool enabled)
{
    d_endLockPosition = enabled;
}

//----------------------------------------------------------------------------//
bool Scrollbar::isEndLockEnabled() const
{
    return d_endLockPosition;
}

//----------------------------------------------------------------------------//
float Scrollbar::getUnitIntervalScrollPosition() const
{
    const float range = d_documentSize - d_pageSize;

    return (range > 0) ? d_position / range : 0.0f;
}

//----------------------------------------------------------------------------//
void Scrollbar::setUnitIntervalScrollPosition(float position)
{
    const float range = d_documentSize - d_pageSize;

    setScrollPosition(range > 0 ? position * range : 0.0f);
}

//----------------------------------------------------------------------------//
void Scrollbar::scrollForwardsByStep()
{
    setScrollPosition(d_position + d_stepSize);
}

//----------------------------------------------------------------------------//
void Scrollbar::scrollBackwardsByStep()
{
    setScrollPosition(d_position - d_stepSize);
}

//----------------------------------------------------------------------------//
void Scrollbar::scrollForwardsByPage()
{
    setScrollPosition(d_position + (d_pageSize - d_overlapSize));
}

//----------------------------------------------------------------------------//
void Scrollbar::scrollBackwardsByPage()
{
    setScrollPosition(d_position - (d_pageSize - d_overlapSize));
}

//----------------------------------------------------------------------------//

} // End of  CEGUI namespace section

