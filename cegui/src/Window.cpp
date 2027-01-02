/***********************************************************************
    created:    21/2/2004
    author:     Paul D Turner

    purpose:    Implements the Window base class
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
#include "CEGUI/Window.h"
#include "CEGUI/SmallVector.h"
#include "CEGUI/GUIContext.h"
#include "CEGUI/System.h"
#include "CEGUI/Renderer.h"
#include "CEGUI/WindowManager.h"
#include "CEGUI/FontManager.h"
#include "CEGUI/ImageManager.h"
#include "CEGUI/CoordConverter.h"
#include "CEGUI/WindowRendererManager.h"
#include "CEGUI/WindowFactoryManager.h"
#include "CEGUI/AnimationManager.h"
#include "CEGUI/AnimationInstance.h"
#include "CEGUI/Animation.h"
#include "CEGUI/falagard/WidgetLookManager.h"
#include "CEGUI/falagard/WidgetLookFeel.h"
#include "CEGUI/GeometryBuffer.h"
#include "CEGUI/RenderingContext.h"
#include "CEGUI/RenderEffectManager.h"
#include "CEGUI/RenderingWindow.h"
#include "CEGUI/RenderTarget.h"
#include "CEGUI/SharedStringStream.h"
#include "CEGUI/Logger.h"
#include "CEGUI/widgets/DragContainer.h"


namespace CEGUI
{
//----------------------------------------------------------------------------//
const String Window::AlphaPropertyName("Alpha");
const String Window::AlwaysOnTopPropertyName("AlwaysOnTop");
const String Window::ClippedByParentPropertyName("ClippedByParent");
const String Window::DestroyedByParentPropertyName("DestroyedByParent");
const String Window::DisabledPropertyName("Disabled");
const String Window::FontPropertyName("Font");
const String Window::IDPropertyName("ID");
const String Window::InheritsAlphaPropertyName("InheritsAlpha");
const String Window::CursorImagePropertyName("CursorImage");
const String Window::VisiblePropertyName("Visible");
const String Window::ActivePropertyName("Active");
const String Window::RestoreOldCapturePropertyName("RestoreOldCapture");
const String Window::TextPropertyName("Text");
const String Window::ZOrderingEnabledPropertyName("ZOrderingEnabled");
const String Window::CursorAutoRepeatEnabledPropertyName("CursorAutoRepeatEnabled");
const String Window::AutoRepeatDelayPropertyName("AutoRepeatDelay");
const String Window::AutoRepeatRatePropertyName("AutoRepeatRate");
const String Window::DistributeCapturedInputsPropertyName("DistributeCapturedInputs");
const String Window::TooltipTypePropertyName("TooltipType");
const String Window::TooltipTextPropertyName("TooltipText");
const String Window::InheritsTooltipTextPropertyName("InheritsTooltipText");
const String Window::RiseOnClickEnabledPropertyName("RiseOnClickEnabled");
const String Window::CursorPassThroughEnabledPropertyName("CursorPassThroughEnabled");
const String Window::DragDropTargetPropertyName("DragDropTarget");
const String Window::AutoRenderingSurfacePropertyName("AutoRenderingSurface");
const String Window::AutoRenderingSurfaceStencilEnabledPropertyName("AutoRenderingSurfaceStencilEnabled");
const String Window::MarginPropertyName("MarginProperty");
const String Window::UpdateModePropertyName("UpdateMode");
const String Window::CursorInputPropagationEnabledPropertyName("CursorInputPropagationEnabled");
const String Window::AutoWindowPropertyName("AutoWindow");
const String Window::DrawModeMaskPropertyName("DrawModeMask");
//----------------------------------------------------------------------------//
const String Window::EventNamespace("Window");
const String Window::EventUpdated ("Updated");
const String Window::EventNameChanged("NameChanged");
const String Window::EventTextChanged("TextChanged");
const String Window::EventFontChanged("FontChanged");
const String Window::EventTooltipTypeChanged("TooltipTypeChanged");
const String Window::EventTooltipTextChanged("TooltipTextChanged");
const String Window::EventAlphaChanged("AlphaChanged");
const String Window::EventIDChanged("IDChanged");
const String Window::EventActivated("Activated");
const String Window::EventDeactivated("Deactivated");
const String Window::EventShown("Shown");
const String Window::EventHidden("Hidden");
const String Window::EventEnabled("Enabled");
const String Window::EventDisabled("Disabled");
const String Window::EventClippedByParentChanged( "ClippedByParentChanged" );
const String Window::EventDestroyedByParentChanged("DestroyedByParentChanged");
const String Window::EventInheritsAlphaChanged( "InheritsAlphaChanged" );
const String Window::EventAlwaysOnTopChanged("AlwaysOnTopChanged");
const String Window::EventInputCaptureGained( "InputCaptureGained" );
const String Window::EventInputCaptureLost( "InputCaptureLost" );
const String Window::EventInvalidated( "Invalidated" );
const String Window::EventRenderingStarted( "RenderingStarted" );
const String Window::EventRenderingEnded( "RenderingEnded" );
const String Window::EventDestructionStarted( "DestructionStarted" );
const String Window::EventDragDropItemEnters("DragDropItemEnters");
const String Window::EventDragDropItemLeaves("DragDropItemLeaves");
const String Window::EventDragDropItemDropped("DragDropItemDropped");
const String Window::EventWindowRendererAttached("WindowRendererAttached");
const String Window::EventWindowRendererDetached("WindowRendererDetached");
const String Window::EventMarginChanged("MarginChanged");
const String Window::EventCursorEntersArea("CursorEntersArea");
const String Window::EventCursorLeavesArea("CursorLeavesArea");
const String Window::EventCursorEntersSurface("CursorEntersSurface");
const String Window::EventCursorLeavesSurface("CursorLeavesSurface");
const String Window::EventCursorMove("CursorMove");
const String Window::EventMouseButtonDown("MouseButtonDown");
const String Window::EventMouseButtonUp("MouseButtonUp");
const String Window::EventClick("Click");
const String Window::EventDoubleClick("DoubleClick");
const String Window::EventTripleClick("TripleClick");
const String Window::EventKeyDown("KeyDown");
const String Window::EventKeyUp("KeyUp");
const String Window::EventCharacterKey("CharacterKey");
const String Window::EventScroll("Scroll");
const String Window::EventSemanticEvent("SemanticEvent");

//----------------------------------------------------------------------------//
// XML element and attribute names that relate to Window.
const String Window::WindowXMLElementName("Window");
const String Window::AutoWindowXMLElementName("AutoWindow");
const String Window::UserStringXMLElementName("UserString");
const String Window::WindowTypeXMLAttributeName("type");
const String Window::WindowNameXMLAttributeName("name");
const String Window::AutoWindowNamePathXMLAttributeName("namePath");
const String Window::UserStringNameXMLAttributeName("name");
const String Window::UserStringValueXMLAttributeName("value");

//----------------------------------------------------------------------------//
Window::WindowRendererProperty Window::d_windowRendererProperty;
Window::LookNFeelProperty Window::d_lookNFeelProperty;

//----------------------------------------------------------------------------//
Window::WindowRendererProperty::WindowRendererProperty() : TplWindowProperty<Window,String>(
    "WindowRenderer",
    "Property to get/set the assigned WindowRenderer object type. For "
    "advanced use only. See the api reference for Window::setWindowRenderer "
    "for more information. "
    "Value is a string.",
    "Window", &Window::setWindowRenderer,&Window::getWindowRendererName, "")
{}

//----------------------------------------------------------------------------//
void Window::WindowRendererProperty::writeXMLToStream(const PropertyReceiver* receiver,
                                                      XMLSerializer& xml_stream) const
{
    const Window* wnd = static_cast<const Window*>(receiver);

    if (!WindowFactoryManager::getSingleton().isFalagardMappedType(wnd->getType()))
        Property::writeXMLToStream(receiver, xml_stream);
}

//----------------------------------------------------------------------------//
Window::LookNFeelProperty::LookNFeelProperty() : TplWindowProperty<Window,String>(
    "LookNFeel",
    "Property to get/set the assigned look'n'feel. For advanced use only. See "
    "the api reference for Window::setLookNFeel for more informaton. "
    "Value is a string.",
    "Window", &Window::setLookNFeel,&Window::getLookNFeel, "")
{}

//----------------------------------------------------------------------------//
void Window::LookNFeelProperty::writeXMLToStream(const PropertyReceiver* receiver,
                                                 XMLSerializer& xml_stream) const
{
    const Window* wnd = static_cast<const Window*>(receiver);

    if (!WindowFactoryManager::getSingleton().isFalagardMappedType(wnd->getType()))
        Property::writeXMLToStream(receiver, xml_stream);
}

//----------------------------------------------------------------------------//
Window::Window(const String& type, const String& name):
    Element(),

    // basic types and initial window name
    d_type(type),
    d_name(name),
    d_autoWindow(false),

    // basic state
    d_initialising(false),
    d_destructionStarted(false),
    d_enabled(true),
    d_visible(true),

    d_destroyedByParent(true),
    d_clippedByParent(true),

    // rendering components and options
    d_needsRedraw(true),
    d_autoRenderingWindow(false),
    d_autoRenderingSurfaceStencilEnabled(false),

    // alpha transparency set up
    d_inheritsAlpha(true),

    // cursor input capture set up
    d_restoreOldCapture(false),
    d_distCapturedInputs(false),

    // z-order related options
    d_alwaysOnTop(false),
    d_riseOnCursorActivation(true),
    d_zOrderingEnabled(true),

    d_cursorPassThroughEnabled(false),
    d_autoRepeat(false),

    d_dragDropTarget(true),

    // tool tip related
    d_inheritsTooltipText(true),
    d_tooltipEnabled(true),

    d_allowWriteXML(true),

    // cached pixel rect validity flags
    d_outerRectClipperValid(false),
    d_innerRectClipperValid(false),
    d_hitTestRectValid(false),

    d_propagatePointerInputs(false),
    d_containsPointer(false)
{
    addWindowProperties();
}

//----------------------------------------------------------------------------//
// most of the cleanup actually happened earlier in Window::destroy.
Window::~Window() = default;

//----------------------------------------------------------------------------//
void Window::endInitialisation()
{
    d_initialising = false;
    performChildLayout(false, false);
}

//----------------------------------------------------------------------------//
void Window::destroy()
{
    // because we know that people do not read the API ref properly,
    // here is some protection to ensure that WindowManager does the
    // destruction and not anyone else.
    WindowManager& wmgr = WindowManager::getSingleton();

    if (wmgr.isAlive(this))
    {
        wmgr.destroyWindow(this);

        // now return, the rest of what we need to do will happen
        // once WindowManager re-calls this method.
        return;
    }

    // signal our imminent destruction
    WindowEventArgs args(this);
    onDestructionStarted(args);

    // Check we are detached from parent, or from context in the case of root
    if (d_parent)
        d_parent->removeChild(this);
    else if (d_guiContext)
        attachToGUIContext(nullptr);

    // clean up looknfeel related things
    if (!d_lookName.empty())
    {
        d_windowRenderer->onLookNFeelUnassigned();
        WidgetLookManager::getSingleton().getWidgetLook(d_lookName).cleanUpWidget(*this);
    }

    // free any assigned WindowRenderer
    if (d_windowRenderer)
    {
        d_windowRenderer->onDetach();
        WindowRendererManager::getSingleton().destroyWindowRenderer(d_windowRenderer);
        d_windowRenderer = nullptr;
    }

    AnimationManager::getSingleton().destroyAnimationInstances(this);
    d_showAnimInst = nullptr;
    d_hideAnimInst = nullptr;

    cleanupChildren();

    if (needsAutoRenderingWindow())
        releaseRenderingWindow();
    invalidate();

    for (auto buffer : d_geometryBuffers)
        System::getSingleton().getRenderer()->destroyGeometryBuffer(*buffer);
    d_geometryBuffers.clear();
}

//----------------------------------------------------------------------------//
Window* Window::getChild(const String& name_path) const
{
    if (Window* w = findChild(name_path))
        return w;

    throw UnknownObjectException("The Element object "
        "referenced by '" + name_path + "' is not attached to Element at '"
        + getNamePath() + "'.");
}

//----------------------------------------------------------------------------//
Window* Window::getChildRecursive(const String& name) const
{
    SmallVector<Element*, 128> openList(d_children);

    // breadth-first search for the child to find
    for (size_t head = 0; head < openList.size(); ++head)
    {
        Element* child = openList[head];
        if (!child) continue;

        Window* window = static_cast<Window*>(child);
        if (window->getName() == name)
            return window;

        const size_t childCount = child->getChildCount();
        for (size_t i = 0; i < childCount; ++i)
            openList.push_back(child->getChildElementAtIndex(i));
    }

    return nullptr;
}

//----------------------------------------------------------------------------//
bool Window::isDescendantOf(const String& name) const
{
    const Window* current = getParent();
    while (current)
    {
        if (current->getName() == name)
            return true;

        current = current->getParent();
    }

    return false;
}

//----------------------------------------------------------------------------//
void Window::setID(unsigned int ID)
{
    if (d_ID == ID)
        return;

    d_ID = ID;

    WindowEventArgs args(this);
    onIDChanged(args);
}

//----------------------------------------------------------------------------//
Window* Window::getChild(unsigned int id) const
{
    if (Window* w = findChild(id))
        return w;

    std::stringstream& sstream = SharedStringstream::GetPreparedStream();
    sstream << std::hex << id << std::dec;

    throw UnknownObjectException("A Window with ID: '" +
        sstream.str() + "' is not attached to Window '" + d_name + "'.");
}

//----------------------------------------------------------------------------//
Window* Window::findChild(unsigned int id) const
{
    const size_t childCount = getChildCount();
    for (size_t i = 0; i < childCount; ++i)
        if (getChildAtIndex(i)->getID() == id)
            return getChildAtIndex(i);

    return nullptr;
}

//----------------------------------------------------------------------------//
Window* Window::getChildRecursive(unsigned int ID) const
{
    SmallVector<Element*, 128> openList(d_children);

    // breadth-first search for the child to find
    for (size_t head = 0; head < openList.size(); ++head)
    {
        Element* child = openList[head];
        if (!child) continue;

        Window* window = static_cast<Window*>(child);
        if (window->getID() == ID)
            return window;

        const size_t childCount = child->getChildCount();
        for (size_t i = 0; i < childCount; ++i)
            openList.push_back(child->getChildElementAtIndex(i));
    }

    return nullptr;
}

//----------------------------------------------------------------------------//
bool Window::isDescendantOf(unsigned int ID) const
{
    const Window* current = getParent();
    while (current)
    {
        if (current->getID() == ID)
            return true;

        current = current->getParent();
    }

    return false;
}

//----------------------------------------------------------------------------//
Font* Window::getEffectiveFont() const
{
    return d_font ? d_font :
        d_guiContext ? d_guiContext->getDefaultFont() :
        nullptr;
}

//----------------------------------------------------------------------------//
float Window::getEffectiveAlpha() const
{
    if (!d_parent || !d_inheritsAlpha)
        return d_alpha;

    return d_alpha * getParent()->getEffectiveAlpha();
}

//----------------------------------------------------------------------------//
const Rectf& Window::getOuterRectClipper() const
{
    if (!d_outerRectClipperValid)
    {
        d_outerRectClipper = getOuterRectClipper_impl();
        d_outerRectClipperValid = true;
    }

    return d_outerRectClipper;
}

//----------------------------------------------------------------------------//
const Rectf& Window::getInnerRectClipper() const
{
    if (!d_innerRectClipperValid)
    {
        d_innerRectClipper = getInnerRectClipper_impl();
        d_innerRectClipperValid = true;
    }

    return d_innerRectClipper;
}

//----------------------------------------------------------------------------//
const Rectf& Window::getHitTestRect() const
{
    if (!d_hitTestRectValid)
    {
        d_hitTestRect = getHitTestRect_impl();
        d_hitTestRectValid = true;
    }

    return d_hitTestRect;
}

//----------------------------------------------------------------------------//
Rectf Window::getParentClipRect() const
{
    return (d_parent && d_clippedByParent) ?
        getParent()->getClipRect(d_nonClient) :
        Rectf(glm::vec2(0.f, 0.f), getRootContainerSize());
}

//----------------------------------------------------------------------------//
Rectf Window::getUnclippedInnerRect_impl(bool skipAllPixelAlignment) const
{
    // TODO: handle skipAllPixelAlignment in a window renderer!
    return d_windowRenderer ?
        d_windowRenderer->getUnclippedInnerRect() :
        Element::getUnclippedInnerRect_impl(skipAllPixelAlignment);
}

//----------------------------------------------------------------------------//
Rectf Window::getOuterRectClipper_impl() const
{
    return (d_surface && d_surface->isRenderingWindow()) ?
        getUnclippedOuterRect().get() :
        getUnclippedOuterRect().get().getIntersection(getParentClipRect());
}

//----------------------------------------------------------------------------//
Rectf Window::getInnerRectClipper_impl() const
{
    return (d_surface && d_surface->isRenderingWindow()) ?
        getUnclippedInnerRect().get() :
        getUnclippedInnerRect().get().getIntersection(getParentClipRect());
}

//----------------------------------------------------------------------------//
Rectf Window::getHitTestRect_impl() const
{
    // if clipped by parent wnd, hit test area is the intersection of our
    // outer rect with the parent's hit test area intersected with the
    // parent's clipper.
    if (d_parent && d_clippedByParent)
    {
        return getUnclippedOuterRect().get().getIntersection(
            getParent()->getHitTestRect().getIntersection(
                getParent()->getClipRect(d_nonClient)));
    }
    // not clipped to parent wnd, so get intersection with screen area.
    else
    {
        return getUnclippedOuterRect().get().getIntersection(
            Rectf(glm::vec2(0, 0), getRootContainerSize()));
    }
}

//----------------------------------------------------------------------------//
bool Window::isHit(const glm::vec2& position, bool allow_disabled) const
{
    // cannot be hit if we are disabled.
    if (!allow_disabled && isEffectiveDisabled())
        return false;

    const Rectf& test_area = getHitTestRect();
    return !test_area.empty() && test_area.isPointInRectf(position);
}

//----------------------------------------------------------------------------//
Window* Window::getChildAtPosition(const glm::vec2& position) const
{
    return getChildAtPosition(position, &Window::isHit);
}

//----------------------------------------------------------------------------//
Window* Window::getChildAtPosition(const glm::vec2& position,
                    bool (Window::*hittestfunc)(const glm::vec2&, bool) const,
                    bool allow_disabled,
                    const Window* exclude) const
{
    glm::vec2 p;
    if (d_surface && d_surface->isRenderingWindow())
        static_cast<RenderingWindow*>(d_surface)->unprojectPoint(position, p);
    else
        p = position;

    const auto end = d_drawList.crend();
    for (auto child = d_drawList.rbegin(); child != end; ++child)
    {
        // NB: d_destructionStarted is checked for the case of calling this from EventDestructionStarted handler
        if ((*child) != exclude && (*child)->isEffectiveVisible() && !(*child)->d_destructionStarted)
        {
            // recursively scan for hit on children of this child window...
            if (Window* const wnd = (*child)->getChildAtPosition(p, hittestfunc, allow_disabled, exclude))
                return wnd;
            // see if this child is hit and return it's cursor if it is
            else if (((*child)->*hittestfunc)(p, allow_disabled))
                return *child;
        }
    }

    // nothing hit
    return nullptr;
}

//----------------------------------------------------------------------------//
Window* Window::getTargetChildAtPosition(const glm::vec2& position,
                                         bool allow_disabled,
                                         const Window* const exclude) const
{
    return getChildAtPosition(position, &Window::isHitTargetWindow, allow_disabled, exclude);
}

//----------------------------------------------------------------------------//
void Window::setEnabled(bool enabled)
{
    if (d_enabled == enabled)
        return;

    d_enabled = enabled;
    WindowEventArgs args(this);

    if (d_enabled)
    {
        // check to see if the window is actually enabled (which depends
        // upon all ancestor windows being enabled) we do this so that
        // events we fire give an accurate indication of the state of a
        // window.
        if (!d_parent || !getParent()->isEffectiveDisabled())
            onEnabled(args);
    }
    else
    {
        onDisabled(args);
    }

    if (d_guiContext)
        d_guiContext->updateWindowContainingCursor();
}

//----------------------------------------------------------------------------//
bool Window::isEffectiveDisabled() const
{
    const Window* current = this;
    while (current)
    {
        if (!current->d_enabled)
            return true;

        current = current->getParent();
    }

    return false;
}

//----------------------------------------------------------------------------//
void Window::setVisible(bool setting, bool force)
{
    // TODO: need events onStartShowing, onStartHiding?
    AnimationInstance* animToPlay = nullptr;
    if (setting)
    {
        if (!d_visible)
            changeVisibility(true);
        else if (d_hideAnimInst && d_hideAnimInst->isRunning())
        {
            d_visibilityAnimEndConnection.disconnect();
            d_hideAnimInst->stop();
        }

        if (d_showAnimInst)
            animToPlay = d_showAnimInst;
    }
    else
    {
        if (!d_visible)
            return;
        else if (d_showAnimInst && d_showAnimInst->isRunning())
            d_showAnimInst->stop();

        if (d_hideAnimInst)
        {
            animToPlay = d_hideAnimInst;

            if (!d_hideAnimInst->isRunning())
            {
                d_visibilityAnimEndConnection = subscribeEvent(AnimationInstance::EventAnimationEnded,
                    [this](const EventArgs& e)
                {
                    if (static_cast<const AnimationEventArgs&>(e).instance == d_hideAnimInst)
                    {
                        d_visibilityAnimEndConnection.disconnect();
                        changeVisibility(false);
                    }
                });
            }
        }
        else
        {
            changeVisibility(false);
        }
    }

    if (animToPlay)
    {
        const auto lifetime = animToPlay->getLifetimeToken();
        if (!animToPlay->isRunning())
            animToPlay->start();

        // An event handler may have destroyed the window
        if (lifetime.expired())
            return;

        if (force)
            animToPlay->setPosition(animToPlay->getDefinition()->getDuration());

        animToPlay->step(0.f); // Apply and at the same time allow to trigger animation end event synchronously
    }
}

//----------------------------------------------------------------------------//
void Window::changeVisibility(bool setting)
{
    if (d_visible == setting)
        return;

    d_visible = setting;
    WindowEventArgs args(this);
    d_visible ? onShown(args) : onHidden(args);

    if (d_guiContext)
        d_guiContext->updateWindowContainingCursor();
}

//----------------------------------------------------------------------------//
void Window::setShowAnimationName(const String& animName)
{
    if (d_showAnimInst)
    {
        if (d_showAnimInst->getDefinition()->getName() == animName)
            return;

        if (d_showAnimInst->isRunning())
        {
            d_showAnimInst->setPosition(d_showAnimInst->getDefinition()->getDuration());
            d_showAnimInst->step(0.f);
        }
    }

    // Instance might have been already created (e.g. by LnF)
    d_showAnimInst = AnimationManager::getSingleton().getAnimationInstance(animName, this);
    if (!d_showAnimInst && !animName.empty())
    {
        d_showAnimInst = AnimationManager::getSingleton().instantiateAnimation(animName);
        d_showAnimInst->setTargetWindow(this);
    }
}

//----------------------------------------------------------------------------//
const String& Window::getShowAnimationName() const
{
    return d_showAnimInst ? d_showAnimInst->getDefinition()->getName() : EmptyString;
}

//----------------------------------------------------------------------------//
void Window::setHideAnimationName(const String& animName)
{
    if (d_hideAnimInst)
    {
        if (d_hideAnimInst->getDefinition()->getName() == animName)
            return;

        if (d_hideAnimInst->isRunning())
        {
            d_hideAnimInst->setPosition(d_hideAnimInst->getDefinition()->getDuration());
            d_hideAnimInst->step(0.f);
            d_visibilityAnimEndConnection.disconnect();
        }
    }

    // Instance might have been already created (e.g. by LnF)
    d_hideAnimInst = AnimationManager::getSingleton().getAnimationInstance(animName, this);
    if (!d_hideAnimInst && !animName.empty())
    {
        d_hideAnimInst = AnimationManager::getSingleton().instantiateAnimation(animName);
        d_hideAnimInst->setTargetWindow(this);
    }
}

//----------------------------------------------------------------------------//
const String& Window::getHideAnimationName() const
{
    return d_hideAnimInst ? d_hideAnimInst->getDefinition()->getName() : EmptyString;
}

//----------------------------------------------------------------------------//
bool Window::isEffectiveVisible() const
{
    const Window* current = this;
    while (current)
    {
        if (!current->d_visible)
            return false;

        current = current->getParent();
    }

    return true;
}

//----------------------------------------------------------------------------//
void Window::setActive(bool setting)
{
    if (isActive() == setting)
        return;

    if (setting)
        activate();
    else
        deactivate();
}

//----------------------------------------------------------------------------//
bool Window::activate()
{
    return d_guiContext && d_guiContext->setActiveWindow(this, true);
}

//----------------------------------------------------------------------------//
void Window::deactivate()
{
    // an event handler can remove the window from its context
    if (isActive() && !d_guiContext->setActiveWindow(getParent(), false) && d_guiContext)
        d_guiContext->setActiveWindow(nullptr, false);
}

//----------------------------------------------------------------------------//
bool Window::isActive() const
{
    return d_guiContext && d_guiContext->isWindowActive(this);
}

//----------------------------------------------------------------------------//
bool Window::canFocus() const
{
    // by default all widgets can be focused if they and their parents are not disabled
    return !isEffectiveDisabled();
}

//----------------------------------------------------------------------------//
bool Window::isFocused() const
{
    return d_guiContext && d_guiContext->getActiveWindow() == this;
}

//----------------------------------------------------------------------------//
void Window::setClippedByParent(bool setting)
{
    if (d_clippedByParent == setting)
        return;

    d_clippedByParent = setting;
    WindowEventArgs args(this);
    onClippingChanged(args);
}

//----------------------------------------------------------------------------//
const String& Window::getText() const
{
    // NB: text API is popular so it is not removed from a generic Window, but
    // since not all windows want to store text, it is stored in user properties.
    auto it = d_userStrings.find(TextPropertyName);
    return (it == d_userStrings.cend()) ? EmptyString : (*it).second;
}

//----------------------------------------------------------------------------//
void Window::setText(const String& text)
{
    auto it = d_userStrings.find(TextPropertyName);

    if (text.empty())
    {
        if (it == d_userStrings.cend())
            return;
        else
            d_userStrings.erase(it); // Don't waste space on empty data
    }
    else
    {
        if (it == d_userStrings.cend())
            d_userStrings.emplace(TextPropertyName, text);
        else if ((*it).second == text)
                return;
        else
            (*it).second = text;
    }

    WindowEventArgs args(this);
    onTextChanged(args);
}

//----------------------------------------------------------------------------//
void Window::insertText(const String& text, const String::size_type position)
{
    if (text.empty())
        return;

    auto it = d_userStrings.find(TextPropertyName);
    if (it == d_userStrings.cend())
        d_userStrings.emplace(TextPropertyName, text);
    else
        (*it).second.insert(position, text);

    WindowEventArgs args(this);
    onTextChanged(args);
}

//----------------------------------------------------------------------------//
void Window::appendText(const String& text)
{
    if (text.empty())
        return;

    auto it = d_userStrings.find(TextPropertyName);
    if (it == d_userStrings.cend())
        d_userStrings.emplace(TextPropertyName, text);
    else
        (*it).second.append(text);

    WindowEventArgs args(this);
    onTextChanged(args);
}

//----------------------------------------------------------------------------//
void Window::setFont(Font* font)
{
    if (d_font == font)
        return;

    d_font = font;
    WindowEventArgs args(this);
    onFontChanged(args);
}

//----------------------------------------------------------------------------//
void Window::setFont(const String& name)
{
    setFont(!name.empty() ? &FontManager::getSingleton().get(name) : nullptr);
}

//----------------------------------------------------------------------------//
Window* Window::createChild(const String& type, const String& name)
{
    Window* ret = WindowManager::getSingleton().createWindow(type, name);
    addChild(ret);
    return ret;
}

//----------------------------------------------------------------------------//
void Window::destroyChild(Window* wnd)
{
    // Not isChild(): the window can be a child of a child or in the inner pane of a container like ScrollablePane
    if (!wnd || !wnd->isDescendantOf(this))
        throw InvalidRequestException("The window to destroy is no child of '" + getNamePath() + "'.");

    WindowManager::getSingleton().destroyWindow(wnd);
}

//----------------------------------------------------------------------------//
bool Window::moveToFront()
{
    // no siblings - no Z-ordering
    if (!d_parent)
        return false;

    // bring parent window to front of it's siblings
    const bool parentMoved = getParent()->moveToFront();

    if (!d_zOrderingEnabled || isInFront())
        return parentMoved;

    // re-attach ourselves to our parent's draw list which will move us in
    // front of sibling windows with the same 'always-on-top' setting
    getParent()->removeWindowFromDrawList(*this);
    getParent()->addWindowToDrawList(*this);

    // notify relevant windows about the z-order change.
    onZChange_impl();

    return true;
}

//----------------------------------------------------------------------------//
void Window::moveToBack()
{
    // no siblings - no Z-ordering
    if (!d_parent)
        return;

    if (d_zOrderingEnabled)
    {
        // remove us from our parent's draw list
        getParent()->removeWindowFromDrawList(*this);
        // re-attach ourselves to our parent's draw list which will move us
        // in behind sibling windows with the same 'always-on-top' setting
        // as we have.
        getParent()->addWindowToDrawList(*this, true);
        // notify relevant windows about the z-order change.
        onZChange_impl();
    }
}

//----------------------------------------------------------------------------//
void Window::moveInFront(const Window* window)
{
    if (!window || !window->d_parent || window->d_parent != d_parent ||
        window == this || window->d_alwaysOnTop != d_alwaysOnTop ||
        !d_zOrderingEnabled)
        return;

    // erase us from our current position
    const auto p = std::find(getParent()->d_drawList.begin(),
        getParent()->d_drawList.end(),
        this);
    if (p != getParent()->d_drawList.end())
        getParent()->d_drawList.erase(p);

    // find window we're to be moved in front of in parent's draw list
    auto i = std::find(getParent()->d_drawList.begin(),
        getParent()->d_drawList.end(),
        window);
    // sanity check that target window was also attached to correct parent.
    assert(i != getParent()->d_drawList.end());

    // reinsert ourselves at the right location
    getParent()->d_drawList.insert(++i, this);

    // handle event notifications for affected windows.
    onZChange_impl();
}

//----------------------------------------------------------------------------//
void Window::moveBehind(const Window* window)
{
    if (!window || !window->d_parent || window->d_parent != d_parent ||
        window == this || window->d_alwaysOnTop != d_alwaysOnTop ||
        !d_zOrderingEnabled)
        return;

    // find our position in the parent child draw list
    const auto p = std::find(getParent()->d_drawList.begin(),
        getParent()->d_drawList.end(),
        this);
    // sanity checK that we were attached to our parent.
    assert(p != getParent()->d_drawList.end());

    // erase us from our current position
    getParent()->d_drawList.erase(p);

    // find window we're to be moved in front of in parent's draw list
    const auto i = std::find(getParent()->d_drawList.begin(),
        getParent()->d_drawList.end(),
        window);
    // sanity check that target window was also attached to correct parent.
    assert(i != getParent()->d_drawList.end());

    // reinsert ourselves at the right location
    getParent()->d_drawList.insert(i, this);

    // handle event notifications for affected windows.
    onZChange_impl();
}

//----------------------------------------------------------------------------//
bool Window::isInFront(const Window& window) const
{
    const auto siblings = getSiblingsInCommonAncestor(&window, this);

    // Children are always in front of their ancestors
    if (siblings.first == siblings.second)
        return siblings.first == &window;

    return siblings.second->getZIndex() > siblings.first->getZIndex();
}

//----------------------------------------------------------------------------//
bool Window::isInFront() const
{
    // root is always on top
    if (!d_parent)
        return true;

    const auto& parentDrawList = getParent()->d_drawList;
    if (parentDrawList.empty())
        return false;

    if (d_alwaysOnTop)
        return parentDrawList.back() == this;

    // Find the topmost of all window without d_alwaysOnTop.
    // NB: could use std::lower_bound, but linear is more readable and we
    // probably have very few always-on-top windows so it is generally faster.
    for (auto it = parentDrawList.crbegin(); it != parentDrawList.crend(); ++it)
        if (!(*it)->isAlwaysOnTop())
            return *it == this;

    return false;
}

//----------------------------------------------------------------------------//
size_t Window::getZIndex() const
{
    if (!d_parent)
        return 0;

    const auto& parentDrawList = getParent()->d_drawList;
    auto it = std::find(parentDrawList.begin(), parentDrawList.end(), this);
    if (it == getParent()->d_drawList.end())
        throw InvalidRequestException(
            "Window is not in its parent's draw list.");

    return std::distance(parentDrawList.begin(), it);
}

//----------------------------------------------------------------------------//
void Window::setAlwaysOnTop(bool setting)
{
    if (d_alwaysOnTop == setting)
        return;

    d_alwaysOnTop = setting;

    if (d_parent)
    {
        // The draw list stores topmost windows after the normal ones, so the
        // window should change its place even if z-ordering is disabled.
        getParent()->removeWindowFromDrawList(*this);
        getParent()->addWindowToDrawList(*this);
        onZChange_impl();
    }

    WindowEventArgs args(this);
    onAlwaysOnTopChanged(args);
}

//----------------------------------------------------------------------------//
bool Window::captureInput()
{
    return d_guiContext && d_guiContext->captureInput(this);
}

//----------------------------------------------------------------------------//
void Window::releaseInput()
{
    if (d_guiContext)
        d_guiContext->releaseInputCapture(true, this);
}

//----------------------------------------------------------------------------//
void Window::setRestoreOldCapture(bool setting)
{
    d_restoreOldCapture = setting;

    for (Element* child : d_children)
        static_cast<Window*>(child)->setRestoreOldCapture(setting);
}

//----------------------------------------------------------------------------//
void Window::setAlpha(const float alpha)
{
    // clamp this to the valid range [0.0, 1.0]
    const float clampedAlpha = std::max(std::min(alpha, 1.0f), 0.0f);

    // Ensure that the new alpha value is actually different from the currently set one
    // to avoid unnecessary invalidating and re-caching of textures and children
    if (d_alpha == clampedAlpha)
        return;

    d_alpha = clampedAlpha;

    WindowEventArgs args(this);
    onAlphaChanged(args);
}

//----------------------------------------------------------------------------//
void Window::setInheritsAlpha(bool setting)
{
    if (d_inheritsAlpha == setting)
        return;

    // store old effective alpha so we can test if alpha value changes due
    // to new setting.
    const float oldAlpha = getEffectiveAlpha();

    // notify about the setting change.
    d_inheritsAlpha = setting;

    WindowEventArgs args(this);
    onInheritsAlphaChanged(args);

    // if effective alpha has changed fire notification about that too
    if (oldAlpha != getEffectiveAlpha())
    {
        args.handled = 0;
        onAlphaChanged(args);
    }
}

//----------------------------------------------------------------------------//
void Window::invalidate(bool recursive)
{
    invalidate_impl(recursive);

    if (d_guiContext)
        d_guiContext->markAsDirty();
}

//----------------------------------------------------------------------------//
void Window::invalidate_impl(bool recursive)
{
    d_needsRedraw = true;

    if (auto rs = getTargetRenderingSurface())
        rs->invalidate();

    WindowEventArgs args(this);
    onInvalidated(args);

    // Event handlers can change the list
    if (recursive)
        for (size_t i = 0; i < d_children.size(); ++i)
            static_cast<Window*>(d_children[i])->invalidate_impl(true);
}

//----------------------------------------------------------------------------//
void Window::draw(std::uint32_t drawModeMask)
{
    // don't do anything if window is not visible
    if (!isEffectiveVisible())
        return;

    // get rendering context
    RenderingContext ctx;
    getRenderingContext(ctx);

    // clear geometry from surface if it's ours
    if (ctx.owner == this)
        ctx.surface->clearGeometry();

    const bool allowDrawing = checkIfDrawMaskAllowsDrawing(drawModeMask);

    // redraw if no surface set, or if surface is invalidated
    if (!d_surface || d_surface->isInvalidated())
    {
        // perform drawing for 'this' Window
        if (allowDrawing)
            drawSelf(ctx, drawModeMask);

        // render any child windows
        // Event handlers can change the list
        for (size_t i = 0; i < d_drawList.size(); ++i)
            d_drawList[i]->draw(drawModeMask);
    }

    // do final rendering for surface if it's ours
    // An event handler may have released it
    if (ctx.owner == this && ctx.surface == d_surface && allowDrawing)
        ctx.surface->draw(drawModeMask);
}

//----------------------------------------------------------------------------//
void Window::drawSelf(const RenderingContext& ctx, std::uint32_t drawModeMask)
{
    bufferGeometry(ctx, drawModeMask);

    // An event handler may have detached the window
    if (d_guiContext)
        ctx.surface->addGeometryBuffers(ctx.queue, d_geometryBuffers);
}

//----------------------------------------------------------------------------//
void Window::bufferGeometry(const RenderingContext&, std::uint32_t /*drawModeMask*/)
{
    if (!d_needsRedraw)
        return;

    // dispose of already cached geometry.
    for (auto buffer : d_geometryBuffers)
        System::getSingleton().getRenderer()->destroyGeometryBuffer(*buffer);
    d_geometryBuffers.clear();

    // signal rendering started
    WindowEventArgs args(this);
    onRenderingStarted(args);

    // re-populate geometry buffers
    if (d_windowRenderer)
        d_windowRenderer->createRenderGeometry();
    else
        populateGeometryBuffer();

    // NB: it is important to do this after rendering to buffers but before setting them up
    d_needsRedraw = false;

    // Setup newly created geometry with our settings
    updateGeometryTransformAndClipping();
    updateGeometryAlpha();

    // signal rendering ended
    args.handled = 0;
    onRenderingEnded(args);
}

//----------------------------------------------------------------------------//
void Window::cleanupChildren()
{
    while (!d_children.empty())
    {
        // Destroy the first child first because handlers can rely on this order
        Window* wnd = static_cast<Window*>(d_children.front());

        // always remove child
        removeChild(wnd);

        // destroy child if that is required
        if (wnd->isDestroyedByParent())
            WindowManager::getSingleton().destroyWindow(wnd);
    }
}

//----------------------------------------------------------------------------//
void Window::addChild_impl(Element* element)
{
    Window* wnd = dynamic_cast<Window*>(element);

    if (!wnd)
        throw InvalidRequestException(
            "Window can only have Elements of type Window added as children "
            "(Window path: " + getNamePath() + ").");

    const Window* const existing = findChild(wnd->getName());

    if (existing && wnd != existing)
        throw AlreadyExistsException("Failed to add "
            "Element named: " + wnd->getName() + " to element at: " +
            getNamePath() + " since an Element with that name is already "
            "attached.");

    // Leaving the old parent fires events. The handlers can move or destroy the window, or destroy this one.
    if (Element* const oldParent = wnd->getParentElement())
    {
        oldParent->removeChild(wnd);
        if (wnd->getParentElement() || wnd->d_destructionStarted || d_destructionStarted || isDescendantOf(wnd))
            return;
    }

    addToChildList(element);

    // Register the new child for drawing
    addWindowToDrawList(*wnd);
    if (!d_drawList.empty() && d_drawList.back() == wnd)
    {
        // Appending at the top leaves existing siblings' z-order unchanged
        WindowEventArgs args(wnd);
        wnd->onZChanged(args);
        if (d_guiContext)
            d_guiContext->updateWindowContainingCursor();
    }
    else
        wnd->onZChange_impl();

    // An event handler may have moved or destroyed the child
    if (wnd->getParent() != this)
        return;

    if (d_guiContext)
        wnd->attachToGUIContext(d_guiContext);
    // TODO: improve this logic! If wnd size is relative and 'this' size is absolute, wnd
    // will not be resized on attach to context otherwise, because 'this' size isn't changed.
    else
        wnd->notifyScreenAreaChanged();

    wnd->invalidate(true);
}

//----------------------------------------------------------------------------//
void Window::removeChild_impl(Element* element)
{
    if (element->getParentElement() != this)
        return;

    Window* wnd = static_cast<Window*>(element);

    // remove from draw list
    removeWindowFromDrawList(*wnd);

    wnd->attachToGUIContext(nullptr);

    Element::removeChild_impl(wnd);

    wnd->onZChange_impl();
}

//----------------------------------------------------------------------------//
void Window::onZChange_impl()
{
    if (!d_parent)
    {
        WindowEventArgs args(this);
        onZChanged(args);
    }
    else
    {
        // Event handlers can add and remove windows, including this one
        const Window* const parent = getParent();
        for (size_t i = 0; i < parent->getChildCount(); ++i)
        {
            Window* const child = parent->getChildAtIndex(i);
            WindowEventArgs args(child);
            child->onZChanged(args);
        }

    }

    if (d_guiContext)
        d_guiContext->updateWindowContainingCursor();
}

//----------------------------------------------------------------------------//
const Image* Window::getEffectiveCursor() const
{
    return d_cursor ? d_cursor :
        d_guiContext ? d_guiContext->getDefaultCursorImage() :
        nullptr;
}

//----------------------------------------------------------------------------//
void Window::setCursor(const String& name)
{
    setCursor(&ImageManager::getSingleton().get(name));
}

//----------------------------------------------------------------------------//
void Window::setCursor(const Image* image)
{
    d_cursor = image;

    if (d_guiContext && d_guiContext->getWindowContainingCursor() == this)
        d_guiContext->setCursorImage(getEffectiveCursor());
}

//----------------------------------------------------------------------------//
void Window::setDestroyedByParent(bool setting)
{
    if (d_destroyedByParent == setting)
        return;

    d_destroyedByParent = setting;

    WindowEventArgs args(this);
    onParentDestroyChanged(args);
}

//----------------------------------------------------------------------------//
void Window::update(float elapsed)
{
    // perform update for 'this' Window
    updateSelf(elapsed);

    // update underlying RenderingWindow if needed
    if (d_surface && d_surface->isRenderingWindow())
        static_cast<RenderingWindow*>(d_surface)->update(elapsed);

    UpdateEventArgs e(this,elapsed);
    fireEvent(EventUpdated,e,EventNamespace);

    // update child windows
    for (size_t i = 0; i < getChildCount(); ++i)
    {
        // update children based on their WindowUpdateMode setting.
        if (getChildAtIndex(i)->d_updateMode == WindowUpdateMode::Always ||
                (getChildAtIndex(i)->d_updateMode == WindowUpdateMode::Visible &&
                 getChildAtIndex(i)->isVisible()))
        {
            getChildAtIndex(i)->update(elapsed);
        }
    }
}

//----------------------------------------------------------------------------//
void Window::updateSelf(float elapsed)
{
    // allow for updates within an assigned WindowRenderer
    if (d_windowRenderer)
        d_windowRenderer->update(elapsed);
}

//----------------------------------------------------------------------------//
void Window::notifyDragDropItemEnters(DragContainer* item)
{
    if (!item)
        return;

    DragDropEventArgs args(this, item);
    onDragDropItemEnters(args);
}

//----------------------------------------------------------------------------//
void Window::notifyDragDropItemLeaves(DragContainer* item)
{
    if (!item)
        return;

    DragDropEventArgs args(this, item);
    onDragDropItemLeaves(args);
}

//----------------------------------------------------------------------------//
bool Window::notifyDragDropItemDropped(DragContainer* item)
{
    if (!item)
        return false;

    DragDropEventArgs args(this, item);
    onDragDropItemDropped(args);

    return args.handled;
}

//----------------------------------------------------------------------------//
void Window::setTooltipType(const String& tooltipType)
{
    if (d_tooltipType == tooltipType)
        return;

    d_tooltipType = tooltipType;

    WindowEventArgs args(this);
    onTooltipTypeChanged(args);
}

//----------------------------------------------------------------------------//
void Window::setTooltipText(const String& tip)
{
    if (d_tooltipText == tip)
        return;

    d_tooltipText = tip;

    WindowEventArgs args(this);
    onTooltipTextChanged(args);
}

//----------------------------------------------------------------------------//
const String& Window::getTooltipTextIncludingInheritance() const
{
    const Window* current = this;
    do
    {
        if (!current->d_inheritsTooltipText || !current->d_parent || !current->d_tooltipText.empty())
            return current->d_tooltipText;

        current = current->getParent();
    }
    while (current);

    return d_tooltipText; // guaranteed to be empty and is used to return a reference
}

//----------------------------------------------------------------------------//
void Window::setLookNFeel(const String& look)
{
    if (d_lookName == look)
        return;

    if (!d_windowRenderer)
        throw NullObjectException("There must be a "
            "window renderer assigned to the window '" + d_name +
            "' to set its look'n'feel");

    WidgetLookManager& wlMgr = WidgetLookManager::getSingleton();
    // Get the new look before removing the old one, getWidgetLook throws if the look is unknown
    const WidgetLookFeel& newLnf = wlMgr.getWidgetLook(look);
    if (!d_lookName.empty())
    {
        const auto& prevLnf = wlMgr.getWidgetLook(d_lookName);

        if (prevLnf.isAnimationPresent(getShowAnimationName()))
            setShowAnimationName(EmptyString);
        if (prevLnf.isAnimationPresent(getHideAnimationName()))
            setHideAnimationName(EmptyString);

        d_windowRenderer->onLookNFeelUnassigned();
        prevLnf.cleanUpWidget(*this);
    }

    d_lookName = look;
    Logger::getSingleton().logEvent("Assigning LookNFeel '" + look +
        "' to window '" + d_name + "'.", LoggingLevel::Informative);

    // Get look and feel to initialise the widget as it needs.
    // Set init flag to prevent premature child layouting by LNF.
    const bool prevInit = d_initialising;
    d_initialising = true;
    newLnf.initialiseWidget(*this);
    d_initialising = prevInit;

    // do the necessary binding to the stuff added by the look and feel
    initialiseComponents();
    // let the window renderer know about this
    d_windowRenderer->onLookNFeelAssigned();

    performChildLayout(false, false);
    invalidate();
}

//----------------------------------------------------------------------------//
void Window::setName(const String& name)
{
    if (d_name == name)
        return;

    if (getParent() && getParent()->isChild(name))
    {
        throw AlreadyExistsException("Failed to rename "
            "Window at: " + getNamePath() + " as: " + name + ". A Window "
            "with that name is already attached as a sibling.");
    }

    // log this under informative level
    Logger::getSingleton().logEvent("Renamed element at: " + getNamePath() +
        " as: " + name, LoggingLevel::Informative);

    d_name = name;

    WindowEventArgs args(this);
    onNameChanged(args);
}

//----------------------------------------------------------------------------//
String Window::getNamePath() const
{
    SmallVector<const Window*, 16> chain;
    size_t length = 0;
    for (const Window* window = this; window; window = window->getParent())
    {
        length += window->d_name.length() + 1;
        chain.push_back(window);
    }

    String path;
    path.reserve(length);
    for (auto it = chain.rbegin(); it != chain.rend(); ++it)
    {
        if (it != chain.rbegin())
            path.append(1, '/');
        path.append((*it)->d_name);
    }

    return path;
}

//----------------------------------------------------------------------------//
const String& Window::getUserString(const String& name) const
{
    auto iter = d_userStrings.find(name);

    if (iter == d_userStrings.end())
        throw UnknownObjectException(
            "a user string named '" + name + "' is not defined for Window '" +
            d_name + "'.");

    return (*iter).second;
}

//----------------------------------------------------------------------------//
bool Window::isUserStringDefined(const String& name) const
{
     return d_userStrings.find(name) != d_userStrings.end();
}

//----------------------------------------------------------------------------//
void Window::setUserString(const String& name, const String& value)
{
    d_userStrings[name] = value;
}

//----------------------------------------------------------------------------//
void Window::writeXMLToStream(XMLSerializer& xml_stream) const
{
    // just stop now if we are'nt allowed to write XML
    if (!d_allowWriteXML)
        return;

    // output opening Window tag
    xml_stream.openTag(WindowXMLElementName)
        .attribute(WindowTypeXMLAttributeName, getType());
    // write name if not auto-generated
    if (getName().compare(0, WindowManager::GeneratedWindowNameBase.length(),
                          WindowManager::GeneratedWindowNameBase) != 0)
    {
        xml_stream.attribute(WindowNameXMLAttributeName, getName());
    }
    // write out properties.
    writePropertiesXML(xml_stream);
    // user strings
    const String UserStringXMLElementName("UserString");
    for (const auto& pair : d_userStrings)
    {
        const String& name = pair.first;
        // ignore auto props
        if (name.rfind("_auto_prop__") != CEGUI::String::npos)
            continue;

        // saved as a property
        if (name == TextPropertyName)
            continue;

        xml_stream.openTag(UserStringXMLElementName)
            .attribute(Property::NameXMLAttributeName, name);
        // Detect whether it is a long property or not
        const String& value = pair.second;
        if (value.find(static_cast<String::value_type>('\n')) != String::npos)
            xml_stream.text(value);
        else
            xml_stream.attribute(Property::ValueXMLAttributeName, value);
        xml_stream.closeTag();
    }
    // write out attached child windows.
    writeChildWindowsXML(xml_stream);
    // now ouput closing Window tag
    xml_stream.closeTag();
}

//----------------------------------------------------------------------------//
static bool isWindowPropertyAtDefault(const Window& window, const Property* property,
    const WidgetLookFeel* look, const WidgetLookFeel* parentLook, const WidgetComponent* widgetComp)
{
    // The area of a new window depends on its type and look, so save it even if it is empty
    if (!window.isAutoWindow() && property->getName() == "Area")
        return false;

    if (look)
    {
        if (parentLook)
        {
            // If this property is a target of a PropertyLink, we always report it as being at default.
            if (parentLook->isPropertyLinkDefinitionPresent(property->getName()))
                return true;

            if (widgetComp)
            {
                if (const PropertyInitialiser* const propInitialiser = widgetComp->findPropertyInitialiser(property->getName()))
                    return (property->get(&window) == propInitialiser->getInitialiserValue());
            }
        }

        if (const PropertyInitialiser* const propinit = look->findPropertyInitialiser(property->getName()))
            return (property->get(&window) == propinit->getInitialiserValue());
    }

    return property->isDefault(&window);
}

//----------------------------------------------------------------------------//
int Window::writePropertiesXML(XMLSerializer& xml_stream) const
{
    int propertiesWritten = 0;

    const WidgetLookFeel* look = nullptr;
    const WidgetLookFeel* parentLook = nullptr;
    const WidgetComponent* widgetComp = nullptr;
    if (!d_lookName.empty())
    {
        const auto& wlm = WidgetLookManager::getSingleton();
        look = wlm.findWidgetLook(d_lookName);
        if (d_autoWindow && d_parent && !getParent()->getLookNFeel().empty())
        {
            parentLook = wlm.findWidgetLook(getParent()->getLookNFeel());
            if (parentLook)
                widgetComp = parentLook->findWidgetComponent(getName());
        }
    }

    for (PropertySet::PropertyIterator propertyIt = getPropertyIterator();
        !propertyIt.isAtEnd();
        ++propertyIt)
    {
        const Property* const prop = propertyIt.getCurrentValue();

        // first we check to make sure the property is'nt banned from XML
        if (isPropertyBannedFromXML(prop))
            continue;

        try
        {
            // only write property if it's not at the default state
            if (!isWindowPropertyAtDefault(*this, prop, look, parentLook, widgetComp))
            {
                prop->writeXMLToStream(this, xml_stream);
                ++propertiesWritten;
            }
        }
        catch (InvalidRequestException&)
        {
            // This catches errors from the MultiLineColumnList for example
            Logger::getSingleton().logEvent(
                "Window::writePropertiesXML: property receiving failed.  "
                "Continuing...", LoggingLevel::Error);
        }
    }

    return propertiesWritten;
}

//----------------------------------------------------------------------------//
int Window::writeChildWindowsXML(XMLSerializer& xml_stream) const
{
    int windowsWritten = 0;

    for (unsigned int i = 0; i < getChildCount(); ++i)
    {
        const Window* const child = getChildAtIndex(i);

        // conditional to ensure that auto created windows are handled
        // seperately.
        if (!child->isAutoWindow())
        {
            child->writeXMLToStream(xml_stream);
            ++windowsWritten;
        }
        // this is one of those auto created windows so we do some special
        // handling
        else if (child->writeAutoChildWindowXML(xml_stream))
        {
            ++windowsWritten;
        }
    }

    return windowsWritten;
}

//----------------------------------------------------------------------------//
bool Window::writeAutoChildWindowXML(XMLSerializer& xml_stream) const
{
    // just stop now if we aren't allowed to write XML
    if (!d_allowWriteXML)
        return false;

    xml_stream.openOptionalTag(AutoWindowXMLElementName)
        .attribute(AutoWindowNamePathXMLAttributeName, getName());
    writePropertiesXML(xml_stream);
    writeChildWindowsXML(xml_stream);
    return xml_stream.closeOptionalTag();
}

//----------------------------------------------------------------------------//
void Window::addWindowToDrawList(Window& wnd, bool at_back)
{
    // add behind other windows in same group
    if (at_back)
    {
        // calculate position where window should be added for drawing
        auto pos = d_drawList.begin();
        if (wnd.isAlwaysOnTop())
        {
            // find first topmost window
            while ((pos != d_drawList.end()) && (!(*pos)->isAlwaysOnTop()))
                ++pos;
        }
        // add window to draw list
        d_drawList.insert(pos, &wnd);
    }
    // add in front of other windows in group
    else
    {
        // calculate position where window should be added for drawing
        auto position = d_drawList.rbegin();
        if (!wnd.isAlwaysOnTop())
        {
            // find last non-topmost window
            while ((position != d_drawList.rend()) && ((*position)->isAlwaysOnTop()))
                ++position;
        }
        // add window to draw list
        d_drawList.insert(position.base(), &wnd);
    }
}

//----------------------------------------------------------------------------//
void Window::removeWindowFromDrawList(const Window& wnd)
{
    const auto position = std::find(d_drawList.begin(), d_drawList.end(), &wnd);
    if (position != d_drawList.end())
        d_drawList.erase(position);
}

//----------------------------------------------------------------------------//
void Window::onNameChanged(WindowEventArgs& e)
{
    fireEvent(EventNameChanged, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onTextChanged(WindowEventArgs& e)
{
    // TODO: invalidate only widgets that really render text?! Falagard and Window subclasses.
    invalidate();
    fireEvent(EventTextChanged, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onFontChanged(WindowEventArgs& e)
{
    // This was added to enable the Falagard FontDim to work
    // properly. A better, more selective, solution would
    // probably be to do something funky with events ;)
    if (!d_initialising)
        performChildLayout(false, false);

    invalidate();
    fireEvent(EventFontChanged, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onTooltipTypeChanged(WindowEventArgs& e)
{
    fireEvent(EventTooltipTypeChanged, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onTooltipTextChanged(WindowEventArgs& e)
{
    // call this method for all children that inherit the tooltip text
    for (size_t i = 0; i < getChildCount(); ++i)
    {
        Window* child = getChildAtIndex(i);
        if (child->d_inheritsTooltipText && child->d_tooltipText.empty())
        {
            WindowEventArgs args(child);
            child->onTooltipTextChanged(args);
        }
    }

    fireEvent(EventTooltipTextChanged, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onAlphaChanged(WindowEventArgs& e)
{
    // call this method for all children that inherit alpha
    for (size_t i = 0; i < getChildCount(); ++i)
    {
        Window* child = getChildAtIndex(i);
        if (child->inheritsAlpha())
        {
            WindowEventArgs args(child);
            child->onAlphaChanged(args);
        }
    }

    updateGeometryAlpha();
    if (auto rs = getTargetRenderingSurface())
        rs->invalidate();
    if (d_guiContext)
        d_guiContext->markAsDirty();

    fireEvent(EventAlphaChanged, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onIDChanged(WindowEventArgs& e)
{
    fireEvent(EventIDChanged, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onShown(WindowEventArgs& e)
{
    invalidate();
    fireEvent(EventShown, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onHidden(WindowEventArgs& e)
{
    releaseInput();
    deactivate();
    invalidate();
    fireEvent(EventHidden, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onEnabled(WindowEventArgs& e)
{
    // signal all non-disabled children that they are now enabled
    // (via inherited state)
    for (size_t i = 0; i < getChildCount(); ++i)
    {
        if (getChildAtIndex(i)->d_enabled)
        {
            WindowEventArgs args(getChildAtIndex(i));
            getChildAtIndex(i)->onEnabled(args);
        }
    }

    invalidate();
    fireEvent(EventEnabled, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onDisabled(WindowEventArgs& e)
{
    // signal all non-disabled children that they are now disabled
    // (via inherited state)
    for (size_t i = 0; i < getChildCount(); ++i)
    {
        if (getChildAtIndex(i)->d_enabled)
        {
            WindowEventArgs args(getChildAtIndex(i));
            getChildAtIndex(i)->onDisabled(args);
        }
    }

    if (isFocused() && !canFocus())
        deactivate();
    invalidate();
    fireEvent(EventDisabled, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onClippingChanged(WindowEventArgs& e)
{
    invalidate();
    notifyClippingChanged();
    fireEvent(EventClippedByParentChanged, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onParentDestroyChanged(WindowEventArgs& e)
{
    fireEvent(EventDestroyedByParentChanged, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onInheritsAlphaChanged(WindowEventArgs& e)
{
    invalidate();
    fireEvent(EventInheritsAlphaChanged, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onAlwaysOnTopChanged(WindowEventArgs& e)
{
    // we no longer want a total redraw here, instead we just get each window
    // to resubmit it's imagery to the Renderer.
    if (d_guiContext)
        d_guiContext->markAsDirty();
    fireEvent(EventAlwaysOnTopChanged, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onCaptureGained(WindowEventArgs& e)
{
    fireEvent(EventInputCaptureGained, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onCaptureLost(WindowEventArgs& e)
{
    fireEvent(EventInputCaptureLost, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onInvalidated(WindowEventArgs& e)
{
    fireEvent(EventInvalidated, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onRenderingStarted(WindowEventArgs& e)
{
    fireEvent(EventRenderingStarted, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onRenderingEnded(WindowEventArgs& e)
{
    fireEvent(EventRenderingEnded, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onZChanged(WindowEventArgs& e)
{
    // we no longer want a total redraw here, instead we just get each window
    // to resubmit it's imagery to the Renderer.
    if (d_guiContext)
        d_guiContext->markAsDirty();
    fireEvent(EventZOrderChanged, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onDestructionStarted(WindowEventArgs& e)
{
    d_destructionStarted = true;
    fireEvent(EventDestructionStarted, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onActivated(ActivationEventArgs& e)
{
    invalidate();
    fireEvent(EventActivated, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onDeactivated(ActivationEventArgs& e)
{
    invalidate();
    fireEvent(EventDeactivated, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onChildAdded(ElementEventArgs& e)
{
    // we no longer want a total redraw here, instead we just get each window
    // to resubmit it's imagery to the Renderer.
    if (d_guiContext)
        d_guiContext->markAsDirty();
    Element::onChildAdded(e);
}

//----------------------------------------------------------------------------//
void Window::onChildRemoved(ElementEventArgs& e)
{
    // we no longer want a total redraw here, instead we just get each window
    // to resubmit it's imagery to the Renderer.
    if (d_guiContext)
        d_guiContext->markAsDirty();

    // Though we do need to invalidate the rendering surface!
    if (auto rs = getTargetRenderingSurface())
        rs->invalidate();

    Element::onChildRemoved(e);
}

//----------------------------------------------------------------------------//
void Window::onCursorEntersArea(CursorInputEventArgs& e)
{
    d_containsPointer = true;
    fireEvent(EventCursorEntersArea, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onCursorLeavesArea(CursorInputEventArgs& e)
{
    d_containsPointer = false;
    fireEvent(EventCursorLeavesArea, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onCursorEnters(CursorInputEventArgs& e)
{
    fireEvent(EventCursorEntersSurface, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onCursorLeaves(CursorInputEventArgs& e)
{
    fireEvent(EventCursorLeavesSurface, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onCursorMove(CursorMoveEventArgs& e)
{
    fireEvent(EventCursorMove, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onMouseButtonDown(MouseButtonEventArgs& e)
{
    fireEvent(EventMouseButtonDown, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onMouseButtonUp(MouseButtonEventArgs& e)
{
    fireEvent(EventMouseButtonUp, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onClick(MouseButtonEventArgs& e)
{
    fireEvent(EventClick, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onDoubleClick(MouseButtonEventArgs& e)
{
    fireEvent(EventDoubleClick, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onTripleClick(MouseButtonEventArgs& e)
{
    fireEvent(EventTripleClick, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onScroll(ScrollEventArgs& e)
{
    fireEvent(EventScroll, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onKeyDown(KeyEventArgs& e)
{
    fireEvent(EventKeyDown, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onKeyUp(KeyEventArgs& e)
{
    fireEvent(EventKeyUp, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onCharacter(TextEventArgs& e)
{
    fireEvent(EventCharacterKey, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onDragDropItemEnters(DragDropEventArgs& e)
{
    fireEvent(EventDragDropItemEnters, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onDragDropItemLeaves(DragDropEventArgs& e)
{
    fireEvent(EventDragDropItemLeaves, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onDragDropItemDropped(DragDropEventArgs& e)
{
    fireEvent(EventDragDropItemDropped, e, EventNamespace);

    // FIXME: this hack ensures that dragging can be cancelled by dropping on
    // the target that doesn't have a drop handler. Otherwise it could be tricky
    // to cancel dragging by mouse clicks. Still a better way should exist.
    if (!e.handled && !d_muted)
    {
        Event* ev = getEventObject(EventDragDropItemDropped);
        if (!ev || !ev->getConnectionCount())
            e.d_dragDropItem->cancelDragging();
    }
}

//----------------------------------------------------------------------------//
void Window::setWindowRenderer(const String& name)
{
    if (getWindowRendererName() == name)
        return;

    WindowRendererManager& wrm = WindowRendererManager::getSingleton();

    if (name.empty())
    {
        WindowEventArgs args(this);
        onWindowRendererDetached(args);
        wrm.destroyWindowRenderer(d_windowRenderer);
        d_windowRenderer = nullptr;
        invalidate();
        return;
    }

    Logger::getSingleton().logEvent("Assigning the window renderer '" +
        name + "' to the window '" + d_name + "'", LoggingLevel::Informative);

    // Keep the old renderer if the new one is unknown or not compatible
    WindowRenderer* const newRenderer = wrm.createWindowRenderer(name);
    if (!validateWindowRenderer(newRenderer))
    {
        wrm.destroyWindowRenderer(newRenderer);
        throw InvalidRequestException(
            "The window renderer '" + name + "' is not "
            "compatible with this widget type (" + getType() + ")");
    }

    if (d_windowRenderer)
    {
        WindowEventArgs e(this);
        onWindowRendererDetached(e);
        wrm.destroyWindowRenderer(d_windowRenderer);
    }

    d_windowRenderer = newRenderer;
    WindowEventArgs e(this);
    onWindowRendererAttached(e);
}

//----------------------------------------------------------------------------//
void Window::onWindowRendererAttached(WindowEventArgs& e)
{
    d_windowRenderer->d_window = this;
    d_windowRenderer->onAttach();
    fireEvent(EventWindowRendererAttached, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void Window::onWindowRendererDetached(WindowEventArgs& e)
{
    d_windowRenderer->onDetach();
    d_windowRenderer->d_window = nullptr;
    fireEvent(EventWindowRendererDetached, e, EventNamespace);
}

//----------------------------------------------------------------------------//
const String& Window::getWindowRendererName() const
{
    return d_windowRenderer ? d_windowRenderer->getName() : EmptyString;
}

//----------------------------------------------------------------------------//
void Window::banPropertyFromXML(const String& propertyName)
{
    const auto property = getPropertyInstance(propertyName);
    if (!property || !property->doesWriteXML() || !property->isWritable())
    {
        Logger::getSingleton().logEvent("Property '" + propertyName + "' "
                "is implicitly banned from XML. No need to ban it manually", LoggingLevel::Warning);
        return;
    }

    auto it = std::lower_bound(d_bannedXMLProperties.begin(), d_bannedXMLProperties.end(), propertyName);
    if (it != d_bannedXMLProperties.end() && (*it) == propertyName)
        CEGUI_LOGINSANE("Window::banPropertyFromXML: The property '" +
            propertyName + "' is already banned in window '" + d_name + "'")
    else
        d_bannedXMLProperties.insert(it, propertyName);
}

//----------------------------------------------------------------------------//
void Window::banPropertyFromXMLRecursive(const String& propertyName)
{
    banPropertyFromXML(propertyName);

    const size_t childCount = getChildCount();
    for(size_t i = 0; i < childCount; ++i)
        getChildAtIndex(i)->banPropertyFromXMLRecursive(propertyName);
}

//----------------------------------------------------------------------------//
void Window::unbanPropertyFromXML(const String& propertyName)
{
    auto it = std::lower_bound(d_bannedXMLProperties.begin(), d_bannedXMLProperties.end(), propertyName);
    if (it != d_bannedXMLProperties.end() && (*it) == propertyName)
        d_bannedXMLProperties.erase(it);
}

//----------------------------------------------------------------------------//
void Window::unbanPropertyFromXMLRecursive(const String& propertyName)
{
    unbanPropertyFromXML(propertyName);

    const size_t childCount = getChildCount();
    for(size_t i = 0; i < childCount; ++i)
        getChildAtIndex(i)->unbanPropertyFromXMLRecursive(propertyName);
}

//----------------------------------------------------------------------------//
bool Window::isPropertyBannedFromXML(const String& propertyName) const
{
    // generally, there are always less banned properties than all properties,
    // so it makes sense to check that first before querying the property instance
    auto it = std::lower_bound(d_bannedXMLProperties.begin(), d_bannedXMLProperties.end(), propertyName);
    if (it != d_bannedXMLProperties.end() && (*it) == propertyName)
        return true;

    // properties that don't write any XML code are implicitly banned
    // read-only properties are implicitly banned (such stored information wouldn't
    // be of any value in the XML anyways, no way to apply it to the widget)
    const Property* instance = getPropertyInstance(propertyName);
    return !instance->doesWriteXML() || !instance->isWritable();
}

//----------------------------------------------------------------------------//
bool Window::isPropertyBannedFromXML(const Property* property) const
{
    if (!property || !property->doesWriteXML() || !property->isWritable())
        return true;

    if (d_bannedXMLProperties.empty())
        return false;

    const String& name = property->getName();
    if (d_bannedXMLProperties.size() <= 16)
    {
        for (const String& banned : d_bannedXMLProperties)
            if (banned == name)
                return true;
        return false;
    }

    auto it = std::lower_bound(d_bannedXMLProperties.begin(), d_bannedXMLProperties.end(), name);
    return (it != d_bannedXMLProperties.end() && (*it) == name);
}

//----------------------------------------------------------------------------//
bool Window::isPropertyAtDefault(const Property* property) const
{
    const WidgetLookFeel* look = nullptr;
    const WidgetLookFeel* parentLook = nullptr;
    const WidgetComponent* widgetComp = nullptr;
    if (!d_lookName.empty())
    {
        const auto& wlm = WidgetLookManager::getSingleton();
        look = wlm.findWidgetLook(d_lookName);
        if (d_autoWindow && d_parent && !getParent()->getLookNFeel().empty())
        {
            parentLook = wlm.findWidgetLook(getParent()->getLookNFeel());
            if (parentLook)
                widgetComp = parentLook->findWidgetComponent(getName());
        }
    }
    return isWindowPropertyAtDefault(*this, property, look, parentLook, widgetComp);
}

//----------------------------------------------------------------------------//
void Window::notifyClippingChanged()
{
    d_outerRectClipperValid = false;
    d_innerRectClipperValid = false;
    d_hitTestRectValid = false;

    updateRenderingWindow(false);
    updateGeometryTransformAndClipping();

    // inform children that their clipped screen areas must be updated
    for (Element* child : d_children)
        if (static_cast<Window*>(child)->isClippedByParent())
            static_cast<Window*>(child)->notifyClippingChanged();
}

//----------------------------------------------------------------------------//
void Window::notifyDefaultFontChanged()
{
    if (!d_font)
    {
        WindowEventArgs args(this);
        onFontChanged(args);
    }

    // Event handlers can add and remove children
    for (Element* child : SmallVector(d_children))
        if (child->getParentElement() == this)
            static_cast<Window*>(child)->notifyDefaultFontChanged();
}

//----------------------------------------------------------------------------//
bool Window::notifyFontRenderSizeChanged(const Font& font)
{
    bool result = handleFontRenderSizeChange(font);

    // Event handlers can add and remove children
    for (Element* child : SmallVector(d_children))
        if (child->getParentElement() == this)
            result |= static_cast<Window*>(child)->notifyFontRenderSizeChanged(font);

    return result;
}

//----------------------------------------------------------------------------//
bool Window::handleFontRenderSizeChange(const Font& font)
{
    return d_windowRenderer && d_windowRenderer->handleFontRenderSizeChange(&font);
}

//----------------------------------------------------------------------------//
uint8_t Window::handleAreaChanges(bool movedOnScreen, bool /*movedInParent*/, bool sized)
{
    // NB: we don't call Element::handleAreaChanges because we completely override its behaviour

    // !!!FIXME: HACK!!!
    // The problem: movedOnScreen detects visual movement of windows inside a context. When the window
    // is cached into a surface, it may be shifted inside it and at the same time the surface is shifted
    // oppositely in the context. So screen position of a Window doesn't change but its position on the
    // imagery cache surface does. But update is skipped and cache becomes wrong.
    // Hack solution: roughly detect possible shift in imagery cache here and patch an argument.
    // Good solution: rework an algorithm to consider this case out of the box.
    {
        RenderingContext ctx;
        getRenderingContext(ctx);
        if (ctx.surface && ctx.surface->isRenderingWindow() &&
            (d_geometryBuffers.empty() || glm::vec3(getUnclippedOuterRect().get().getPosition() - ctx.offset, 0.f) != d_geometryBuffers.front()->getTranslation()))
        {
            movedOnScreen = true;
        }
    }

    if (movedOnScreen || sized)
        d_unclippedInnerRect.invalidateCache();

    // Either our position, size or parent clip rects changed.
    // In any case we need to recalculate our clipping rects.
    d_outerRectClipperValid = false;
    d_innerRectClipperValid = false;

    // Always invalidate hit rect because we can't guess how it is calculated
    d_hitTestRectValid = false;
    if (d_guiContext)
        d_guiContext->updateWindowContainingCursor();

    // Check base area changes to update our children
    uint8_t flags = 0;
    if (!d_children.empty())
    {
        // When check move, we can occasionally update an inner rect.
        // To check sizing we must remember its old size here.
        const Sizef innerRectOldSize = d_unclippedInnerRect.getCurrent().getSize();

        if (movedOnScreen)
        {
            // If we moved, consider all our children moved too
            flags |= (NonClientMoved | ClientMoved | NonClientClippingChanged | ClientClippingChanged);
        }
        else
        {
            // NB: if some of children use an outer rect, 'moved' flag already took care of them

            const auto& clientArea = getChildContentArea(false);
            if (&d_unclippedOuterRect != &clientArea)
            {
                const Rectf oldClientContent = clientArea.getCurrent();
                clientArea.invalidateCache();
                if (oldClientContent != clientArea.get())
                    flags |= ClientMoved;
            }

            const auto& nonClientArea = getChildContentArea(true);
            if (&d_unclippedOuterRect != &nonClientArea)
            {
                if (&clientArea == &nonClientArea)
                {
                    // All children use the same area, reuse comparison results
                    if (flags & ClientMoved)
                        flags |= NonClientMoved;
                }
                else
                {
                    // Check a non-client area if it is not the same as client
                    const Rectf oldNonClientContent = nonClientArea.getCurrent();
                    nonClientArea.invalidateCache();
                    if (oldNonClientContent != nonClientArea.get())
                        flags |= NonClientMoved;
                }
            }
        }

        if (sized)
        {
            // If we were resized, consider all our children are resized too
            flags |= (NonClientSized | ClientSized | NonClientClippingChanged | ClientClippingChanged);
        }
        else
        {
            // Non-client size depends on the outer rect, and 'sized' flags handles it.
            // Client size depends on the inner rect, and we check its resizing here.
            if (innerRectOldSize != d_unclippedInnerRect.get().getSize())
                flags |= ClientSized;
        }

        // Even if our area didn't change our clippers could still be changed
        // due to changes in the parent clipper
        if (!movedOnScreen && !sized)
        {
            const Rectf oldOuterClipper = d_outerRectClipper;
            if (oldOuterClipper != getOuterRectClipper())
                flags |= NonClientClippingChanged;

            const Rectf oldInnerClipper = d_innerRectClipper;
            if (oldInnerClipper != getInnerRectClipper())
                flags |= ClientClippingChanged;
        }
    }

    if (sized)
        invalidate();

    // Always update the clipping, otherwise the window is drawn outside of a parent that was made smaller
    updateRenderingWindow(sized);
    updateGeometryTransformAndClipping();

    return flags;
}

//----------------------------------------------------------------------------//
void Window::performChildLayout(bool client, bool nonClient)
{
    // Will call it once after init in endInitialisation() / setLookNFeel()
    if (d_initialising)
        return;

    bool changed = false;

    // Layout child widgets with LNF
    if (!d_lookName.empty())
    {
        try
        {
            changed |= WidgetLookManager::getSingleton().getWidgetLook(d_lookName).layoutChildWidgets(*this);
        }
        catch (UnknownObjectException&)
        {
            Logger::getSingleton().logEvent(
                "Window::performChildLayout: "
                "WidgetLook '" + d_lookName + "' was not found.", LoggingLevel::Error);
        }
    }

    // Layout child widgets with a window renderer
    if (d_windowRenderer)
        changed |= d_windowRenderer->performChildWindowLayout();

    // Inner rect may depend on children (e.g. Titlebar), so recalculate if their areas changed
    if (changed)
    {
        d_unclippedInnerRect.invalidateCache();
        d_innerRectClipperValid = false;
        d_hitTestRectValid = false;

        // Relayout client children if an inner rect size has changed
        if (!client)
        {
            const Sizef innerRectOldSize = d_unclippedInnerRect.getCurrent().getSize();
            if (innerRectOldSize != d_unclippedInnerRect.get().getSize())
                client = true;
        }
    }

    // Layout child widgets normally
    Element::performChildLayout(client, nonClient);
}

//-----------------------------------------------------------------------
void Window::setFalagardType(const String& type, const String& rendererType)
{
    // Retrieve the new widget look
    const String separator("/");
    String::size_type pos = type.find(separator);
    const String newLook(type, 0, pos);

    // Check if old one is the same. If so, ignore since we don't need to do
    // anything (type is already assigned)
    pos = d_falagardType.find(separator);
    String oldLook(d_falagardType, 0, pos);
    if(oldLook == newLook)
        return;

    // Obtain widget kind
    String widget(d_falagardType, pos + 1);

    // Build new type (look/widget)
    d_falagardType = newLook + separator + widget;

    // Set new renderer
    if(rendererType.length() > 0)
        setWindowRenderer(rendererType);

    // Apply the new look to the widget
    setLookNFeel(type);
}

//----------------------------------------------------------------------------//
void Window::getRenderingContext(RenderingContext& ctx) const
{
    if (d_windowRenderer)
        d_windowRenderer->getRenderingContext(ctx);
    else
        getRenderingContext_impl(ctx);
}

//----------------------------------------------------------------------------//
void Window::getRenderingContext_impl(RenderingContext& ctx) const
{
    if (d_surface)
    {
        ctx.surface = d_surface;
        ctx.owner = this;
        ctx.offset = getUnclippedOuterRect().get().getPosition();
        ctx.queue = RenderQueueID::Base;
    }
    else if (d_parent)
    {
        getParent()->getRenderingContext(ctx);
    }
    else
    {
        ctx.surface = d_guiContext;
        ctx.owner = nullptr;
        ctx.offset = glm::vec2(0.f, 0.f);
        ctx.queue = RenderQueueID::Base;
    }
}

//----------------------------------------------------------------------------//
RenderingSurface* Window::getTargetRenderingSurface() const
{
    const Window* curr = this;
    do
    {
        if (curr->d_surface)
            return curr->d_surface;

        curr = curr->getParent();
    }
    while (curr);

    return d_guiContext;
}

//----------------------------------------------------------------------------//
void Window::setRenderingSurface(RenderingSurface* surface)
{
    if (d_surface == surface)
        return;

    if (needsAutoRenderingWindow())
    {
        releaseRenderingWindow();
        d_autoRenderingWindow = false;
        d_rotationRenderingWindow = false;
    }

    d_surface = surface;

    // transfer child surfaces to this new surface
    if (d_surface)
    {
        transferChildSurfaces();
        notifyScreenAreaChanged(); //???or only update geometry if size not changed?
    }
}

//----------------------------------------------------------------------------//
void Window::setUsingAutoRenderingSurface(bool setting)
{
    const bool ownedSurface = needsAutoRenderingWindow();
    d_autoRenderingWindow = setting;
    updateAutoRenderingWindow(ownedSurface);
}

//----------------------------------------------------------------------------//
void Window::updateAutoRenderingWindow(bool ownedSurface)
{
    if (!needsAutoRenderingWindow())
    {
        if (ownedSurface)
            releaseRenderingWindow();
    }
    else if (!ownedSurface || !d_surface)
        allocateRenderingWindow(d_autoRenderingSurfaceStencilEnabled);
}

//----------------------------------------------------------------------------//
void Window::setAutoRenderingSurfaceStencilEnabled(bool setting)
{
    if (d_autoRenderingSurfaceStencilEnabled == setting)
        return;

    d_autoRenderingSurfaceStencilEnabled = setting;

    if (!needsAutoRenderingWindow() || !d_surface)
        return;

    // We need to recreate the auto rendering window since we just changed a crucial setting for it
    releaseRenderingWindow();
    allocateRenderingWindow(setting);
}

//----------------------------------------------------------------------------//
void Window::allocateRenderingWindow(bool addStencilBuffer)
{
    CEGUI::RenderingSurface* rs = getTargetRenderingSurface();
    if (!rs)
    {
        d_surface = nullptr;
        return;
    }

    TextureTarget* const t =
        System::getSingleton().getRenderer()->createTextureTarget(addStencilBuffer);

    // TextureTargets may not be available, so check that first.
    if (!t)
    {
        Logger::getSingleton().logEvent("Window::allocateRenderingWindow - "
            "Failed to create a suitable TextureTarget for use by Window '"
            + d_name + "'", LoggingLevel::Error);

        d_surface = nullptr;
        return;
    }

    d_surface = &rs->createRenderingWindow(*t);
    createRenderEffect();
    transferChildSurfaces();
    updateRenderingWindow(true);
    updateGeometryTransformAndClipping();
    if (d_guiContext)
        d_guiContext->markAsDirty();
}

//----------------------------------------------------------------------------//
void Window::createRenderEffect()
{
    const auto& factories = WindowFactoryManager::getSingleton();
    if (!factories.isFalagardMappedType(d_falagardType))
        return;

    const String& effect = factories.getFalagardMappingForType(d_falagardType).d_effectName;
    auto& effects = RenderEffectManager::getSingleton();
    if (effect.empty() || !effects.isEffectAvailable(effect))
        return;

    d_renderEffect = &effects.create(effect, this);
    static_cast<RenderingWindow*>(d_surface)->setRenderEffect(d_renderEffect);
}

//----------------------------------------------------------------------------//
void Window::releaseRenderingWindow()
{
    if (!d_surface)
        return;

    auto oldSurface = static_cast<RenderingWindow*>(d_surface);
    d_surface = nullptr;
    // detach child surfaces prior to destroying the owning surface
    transferChildSurfaces();
    // destroy surface and texture target it used
    TextureTarget* tt = &oldSurface->getTextureTarget();
    oldSurface->getOwner().destroyRenderingWindow(*oldSurface);
    System::getSingleton().getRenderer()->destroyTextureTarget(tt);
    if (d_renderEffect)
    {
        RenderEffectManager::getSingleton().destroy(*d_renderEffect);
        d_renderEffect = nullptr;
    }

    updateGeometryTransformAndClipping();
    if (d_guiContext)
        d_guiContext->markAsDirty();
}

//----------------------------------------------------------------------------//
void Window::transferChildSurfaces()
{
    RenderingSurface* rs = getTargetRenderingSurface();
    if (!rs)
        return;

    for (auto child : d_children)
    {
        Window* childWnd = static_cast<Window*>(child);

        if (childWnd->d_surface && childWnd->d_surface->isRenderingWindow())
            rs->transferRenderingWindow(
                *static_cast<RenderingWindow*>(childWnd->d_surface));
        else
            childWnd->transferChildSurfaces();
    }
}

//----------------------------------------------------------------------------//
void Window::onRotated(ElementEventArgs& e)
{
    Element::onRotated(e);

    // A surface that was set manually is used as it is
    const bool ownedSurface = needsAutoRenderingWindow();
    if (ownedSurface || !d_surface)
    {
        // The vector part is zero for both quaternions of the identity
        const glm::vec3 axis(d_rotation.x, d_rotation.y, d_rotation.z);
        d_rotationRenderingWindow = glm::dot(axis, axis) > 1e-12f;
        updateAutoRenderingWindow(ownedSurface);

        // still no surface? Renderer or HW must not support what we need :(
        if (d_rotationRenderingWindow && !d_surface && d_guiContext)
        {
            Logger::getSingleton().logEvent("Window::setRotation - "
                "Failed to obtain a suitable ReneringWindow surface for "
                "Window '" + d_name + "'.  Rotation will not be available.",
                LoggingLevel::Error);

            return;
        }
    }

    if (d_surface)
    {
        // ensure surface we have is the right type
        if (!d_surface->isRenderingWindow())
        {
            Logger::getSingleton().logEvent("Window::setRotation - "
                "Window '" + d_name + "' has a manual RenderingSurface that is not "
                "a RenderingWindow.  Rotation will not be available.", LoggingLevel::Error);

            return;
        }

        // Checks / setup complete!  Now we can finally set the rotation.
        // Also sets the pivot because Element::setPivot notifies us only with onRotated
        updateRenderingWindow(false);
    }
}

//----------------------------------------------------------------------------//
glm::vec2 Window::getUnprojectedPosition(const glm::vec2& pos) const
{
    RenderingSurface* rs = getTargetRenderingSurface();
    if (!rs)
        return pos;

    // if window is not backed by RenderingWindow, return same pos.
    if (!rs->isRenderingWindow())
        return pos;

    // get first target RenderingWindow
    RenderingWindow* rw = static_cast<RenderingWindow*>(rs);

    glm::vec2 out_pos(pos);
    while (rw)
    {
        // unproject the point for the current rw
        const glm::vec2 in_pos(out_pos);
        rw->unprojectPoint(in_pos, out_pos);

        // get next rendering window, if any
        rw = (rs = &rw->getOwner())->isRenderingWindow() ?
                static_cast<RenderingWindow*>(rs) : nullptr;
    }

    return out_pos;
}

//----------------------------------------------------------------------------//
void Window::setMargin(const UBox& margin)
{
    if (d_margin == margin)
        return;

    d_margin = margin;

    WindowEventArgs args(this);
    onMarginChanged(args);
}

//----------------------------------------------------------------------------//
void Window::onMarginChanged(WindowEventArgs& e)
{
    fireEvent(EventMarginChanged, e, EventNamespace);
}

//----------------------------------------------------------------------------//
Window* Window::clone(bool deepCopy) const
{
    Window* ret =
        WindowManager::getSingleton().createWindow(getType(), getName());

    // always copy properties
    clonePropertiesTo(*ret);

    // if user requested deep copy, we should copy children as well
    if (deepCopy)
        cloneChildWidgetsTo(*ret);

    return ret;
}

//----------------------------------------------------------------------------//
void Window::clonePropertiesTo(Window& target) const
{
    // The look'n'feel needs the renderer, and it adds further properties
    target.setWindowRenderer(getWindowRendererName());
    if (!d_lookName.empty())
        target.setLookNFeel(d_lookName);

    for (PropertySet::PropertyIterator propertyIt = getPropertyIterator();
         !propertyIt.isAtEnd();
         ++propertyIt)
    {
        const String& name = propertyIt.getCurrentKey();
        Property* const property = propertyIt.getCurrentValue();

        // we never copy stuff that doesn't get written into XML
        if (isPropertyBannedFromXML(property) || name == "WindowRenderer" || name == "LookNFeel")
            continue;

        // Setting the same visibility again would start the show animation of the target
        if (name == "Visible" && target.isVisible() == isVisible())
            continue;

        if (target.getPropertyInstance(name) == property)
            property->copyValue(this, &target);
        else
            target.setProperty(name, property->get(this));
    }

    // Same rules as in writeXMLToStream()
    for (const auto& pair : d_userStrings)
        if (pair.first != TextPropertyName && pair.first.rfind("_auto_prop__") == String::npos)
            target.setUserString(pair.first, pair.second);
}

//----------------------------------------------------------------------------//
void Window::cloneChildWidgetsTo(Window& target) const
{
    if (&target == this)
        return;

    for (size_t childI = 0; childI < getChildCount(); ++childI)
    {
        const Window* const child = getChildAtIndex(childI);
        if (child->isAutoWindow())
            cloneAutoWindowTo(*child, target);
        else
            target.addChild(child->clone(true));
    }
}

//----------------------------------------------------------------------------//
void Window::cloneAutoWindowTo(const Window& autoWindow, Window& target)
{
    // The target has created its own auto windows
    for (size_t i = 0; i < target.getChildCount(); ++i)
    {
        Window* const child = target.getChildAtIndex(i);
        if (child->isAutoWindow() && child->getName() == autoWindow.getName())
        {
            autoWindow.cloneChildWidgetsTo(*child);
            autoWindow.clonePropertiesTo(*child);
            return;
        }
    }

    // Keep at least the children of an auto window that the target does not have
    autoWindow.cloneChildWidgetsTo(target);
}

//----------------------------------------------------------------------------//
void Window::updateRenderingWindow(bool updateSize)
{
    if (!d_surface || !d_surface->isRenderingWindow())
        return;

    auto rw = static_cast<RenderingWindow*>(d_surface);
    const GeometryBuffer& buffer = rw->getGeometryBuffer();
    const glm::vec3 oldTranslation = buffer.getTranslation();
    const Rectf oldClippingRegion = buffer.getClippingRegion();
    const glm::quat oldRotation = rw->getRotation();
    const glm::vec3 oldPivot = rw->getPivot();

    rw->setPosition(getUnclippedOuterRect().get().getPosition());
    rw->setClippingRegion(getParentClipRect());
    rw->setRotation(d_rotation);
    rw->setPivot(
        glm::vec3(CoordConverter::asAbsolute(d_pivot.d_x, d_pixelSize.d_width, false),
            CoordConverter::asAbsolute(d_pivot.d_y, d_pixelSize.d_height, false),
            CoordConverter::asAbsolute(d_pivot.d_z, 0, false)));

    if (oldTranslation != buffer.getTranslation() || oldClippingRegion != buffer.getClippingRegion() ||
        oldRotation != rw->getRotation() || oldPivot != rw->getPivot())
    {
        // The texture of the owning rendering window still shows this window at the old place
        const bool isNested = rw->getOwner().isRenderingWindow();
        if (isNested)
            rw->getOwner().invalidate();
        if (d_guiContext)
            isNested ? d_guiContext->markAsDirty() : d_guiContext->requestRedraw();
    }

    // This invalidates the window geometry so we prefer to touch it only when necessary
    if (updateSize)
        rw->setSize(d_pixelSize);
}

//----------------------------------------------------------------------------//
void Window::updateGeometryTransformAndClipping()
{
    if (d_needsRedraw || d_geometryBuffers.empty())
        return;

    glm::vec3 translation;
    Rectf clippingRegion;
    if (d_surface && d_surface->isRenderingWindow())
    {
        translation = glm::vec3(0.f, 0.f, 0.f);
        clippingRegion = Rectf(glm::vec2(0.f, 0.f), d_pixelSize);
    }
    else
    {
        RenderingContext ctx;
        getRenderingContext(ctx);

        // if we're not texture backed, update geometry position.
        // position is the offset of the window on the dest surface.
        translation = glm::vec3(getUnclippedOuterRect().get().getPosition() - ctx.offset, 0.f);

        clippingRegion = getOuterRectClipper();
        if (!clippingRegion.empty())
            clippingRegion.offset(-ctx.offset);

        const GeometryBuffer* anyBuffer = d_geometryBuffers.front();
        if (translation != anyBuffer->getTranslation() || clippingRegion != anyBuffer->getClippingRegion())
        {
            // The texture of the rendering window still shows this window at the old place
            const bool isInTexture = ctx.surface && ctx.surface->isRenderingWindow();
            if (isInTexture)
                ctx.surface->invalidate();
            if (d_guiContext)
                isInTexture ? d_guiContext->markAsDirty() : d_guiContext->requestRedraw();
        }
    }

    for (CEGUI::GeometryBuffer* currentBuffer : d_geometryBuffers)
    {
        currentBuffer->setTranslation(translation);
        currentBuffer->setClippingRegion(clippingRegion);
    }
}

//----------------------------------------------------------------------------//
void Window::updateGeometryAlpha()
{
    if (d_needsRedraw || d_geometryBuffers.empty())
        return;

    const float finalAlpha = getEffectiveAlpha();
    for (CEGUI::GeometryBuffer* currentBuffer : d_geometryBuffers)
        currentBuffer->setAlpha(finalAlpha);
}

//----------------------------------------------------------------------------//
GUIContext& Window::getGUIContext() const
{
    if (!d_guiContext)
        throw NullObjectException("There is no GUI context for the window " + d_name);

    return *d_guiContext;
}

//----------------------------------------------------------------------------//
void Window::setGUIContextRecursively(GUIContext* context)
{
    // NB: we don't check d_guiContext != context here because it is impossible
    // in the current logic. Be careful not to break this. Better not call this
    // method by yourself. Most likely it is never what you really need.
    if (d_guiContext)
        d_guiContext->onWindowDetached(this);

    d_guiContext = context;

    // Event handlers can add and remove children
    for (Element* child : SmallVector(d_children))
        if (child->getParentElement() == this)
            static_cast<Window*>(child)->setGUIContextRecursively(context);
}

//----------------------------------------------------------------------------//
void Window::attachToGUIContext(GUIContext* context)
{
    if (d_guiContext == context)
        return;

    const Font* prevDefaultFont = d_guiContext ? d_guiContext->getDefaultFont() : nullptr;

    setGUIContextRecursively(context);
    onTargetSurfaceChanged(context ? getTargetRenderingSurface() : nullptr);

    if (context)
    {
        notifyScreenAreaChanged();

        // Event handlers can detach the window again
        if (d_guiContext != context)
            return;

        if (prevDefaultFont != d_guiContext->getDefaultFont())
            notifyDefaultFontChanged();

        if (d_guiContext != context)
            return;

        // Need to call this since we could have missed notifications while we were detached
        if (auto font = getEffectiveFont())
            notifyFontRenderSizeChanged(*font);
    }
}

//----------------------------------------------------------------------------//
void Window::onTargetSurfaceChanged(RenderingSurface* newSurface)
{
    // Surface was set manually, we don't control it
    //???if (d_surface && !d_surface->isRenderingWindow())?
    //???any window must be processed, even the one that was set externally?
    //!!!transferRenderingWindow!
    if (d_surface && !needsAutoRenderingWindow())
        return;

    if (needsAutoRenderingWindow())
    {
        if (newSurface == d_surface)
            return;

        // We use our own auto-window and must update its state
        if (!d_surface)
        {
            allocateRenderingWindow(d_autoRenderingSurfaceStencilEnabled);

            // Propagate our auto-window as a new host surface for our children
            for (auto child : d_children)
                static_cast<Window*>(child)->onTargetSurfaceChanged(d_surface);
        }
        else if (!newSurface)
        {
            // We are about to destroy our auto-window, so enforce children that use it
            // as a host surface to destroy their windows first.
            for (auto child : d_children)
                static_cast<Window*>(child)->onTargetSurfaceChanged(nullptr);

            releaseRenderingWindow();
        }
        else
        {
            // Since we have a surface, child surfaces stay with us. Though we
            // must now ensure /our/ surface is transferred.
            newSurface->transferRenderingWindow(static_cast<RenderingWindow&>(*d_surface));
        }
    }
    else
    {
        // If we do not have a surface, transfer any surfaces from our children to
        // whatever our target surface now is.
        for (auto child : d_children)
            static_cast<Window*>(child)->onTargetSurfaceChanged(newSurface);
    }

    // Update our transformation to render into the new target
    updateRenderingWindow(false);
    updateGeometryTransformAndClipping();
}

//----------------------------------------------------------------------------//
Sizef Window::getRootContainerSize() const
{
    if (auto root = getRootWindow())
    {
        if (d_guiContext)
            return d_guiContext->getSurfaceSize();
        else if (root->getRenderingSurface())
            return root->getRenderingSurface()->getRenderTarget().getArea().getSize();
    }

    return Sizef(0.f, 0.f);
}

//----------------------------------------------------------------------------//
Sizef Window::getContentSize() const
{ 
    if (d_windowRenderer)
        return d_windowRenderer->getContentSize();
    return Element::getContentSize();
}

//----------------------------------------------------------------------------//
UDim Window::getWidthOfAreaReservedForContentLowerBoundAsFuncOfElementWidth() const
{
    if (d_windowRenderer)
        return d_windowRenderer->getWidthOfAreaReservedForContentLowerBoundAsFuncOfWindowWidth();
    return Element::getWidthOfAreaReservedForContentLowerBoundAsFuncOfElementWidth();
}

//----------------------------------------------------------------------------//
UDim Window::getHeightOfAreaReservedForContentLowerBoundAsFuncOfElementHeight() const
{
    if (d_windowRenderer)
        return d_windowRenderer->getHeightOfAreaReservedForContentLowerBoundAsFuncOfWindowHeight();
    return Element::getHeightOfAreaReservedForContentLowerBoundAsFuncOfElementHeight();
}

//----------------------------------------------------------------------------//
void Window::adjustSizeToContent()
{
    if (!isSizeAdjustedToContent())
        return;

    if (d_windowRenderer)
        d_windowRenderer->adjustSizeToContent();
    else
        Element::adjustSizeToContent();
}

//----------------------------------------------------------------------------//
bool Window::contentFitsForSpecifiedElementSize(const Sizef& element_size) const
{
    if (d_windowRenderer)
        return d_windowRenderer->contentFitsForSpecifiedWindowSize(element_size);
    return Element::contentFitsForSpecifiedElementSize(element_size);
}

//----------------------------------------------------------------------------//
bool Window::contentFits() const
{
    if (d_windowRenderer)
        return d_windowRenderer->contentFits();
    return Element::contentFits();
}

//----------------------------------------------------------------------------//
void Window::setAutoWindow(bool is_auto)
{
    d_autoWindow = is_auto;

    if (d_autoWindow)
        banPropertiesForAutoWindow();
}

//----------------------------------------------------------------------------//
void Window::banPropertiesForAutoWindow()
{
    banPropertyFromXML("AutoWindow"); // :-D
    banPropertyFromXML("DestroyedByParent");
    banPropertyFromXML("VerticalAlignment");
    banPropertyFromXML("HorizontalAlignment");
    banPropertyFromXML("Area");
    banPropertyFromXML("MinSize");
    banPropertyFromXML("MaxSize");
    banPropertyFromXML(d_windowRendererProperty.getName());
    banPropertyFromXML(d_lookNFeelProperty.getName());
}

//----------------------------------------------------------------------------//
Window* Window::findChildByNamePath_impl(const String& name_path) const
{
    const size_t sep = name_path.find_first_of('/');
    const size_t name_length = (sep == String::npos) ? name_path.length() : sep;

    const size_t child_count = d_children.size();
    for (size_t i = 0; i < child_count; ++i)
    {
        auto child = getChildAtIndex(i);
        if (child->getName().length() == name_length && name_path.compare(0, name_length, child->getName()) == 0)
        {
            if (sep != String::npos && sep < name_path.length() - 1)
                return child->findChild(name_path.substr(sep + 1));
            else
                return child;
        }
    }

    return nullptr;
}

//----------------------------------------------------------------------------//
void Window::setDrawModeMask(std::uint32_t drawModeMask)
{
    if (d_drawModeMask == drawModeMask)
        return;

    d_drawModeMask = drawModeMask;
    if (d_guiContext)
        d_guiContext->markAsDirty();
}

//----------------------------------------------------------------------------//
void Window::addWindowProperties()
{
    const String propertyOrigin("Window");

    CEGUI_DEFINE_PROPERTY(Window, float,
        AlphaPropertyName, "Property to get/set the alpha value of the Window. Value is floating point number.",
        &Window::setAlpha, &Window::getAlpha, 1.0f
    );

    CEGUI_DEFINE_PROPERTY(Window, bool,
        AlwaysOnTopPropertyName, "Property to get/set the 'always on top' setting for the Window. Value is either \"true\" or \"false\".",
        &Window::setAlwaysOnTop, &Window::isAlwaysOnTop, false
    );

    CEGUI_DEFINE_PROPERTY(Window, bool,
        ClippedByParentPropertyName, "Property to get/set the 'clipped by parent' setting for the Window. Value is either \"true\" or \"false\".",
        &Window::setClippedByParent, &Window::isClippedByParent, true
    );

    CEGUI_DEFINE_PROPERTY(Window, bool,
        DestroyedByParentPropertyName, "Property to get/set the 'destroyed by parent' setting for the Window. Value is either \"true\" or \"false\".",
        &Window::setDestroyedByParent, &Window::isDestroyedByParent, true
    );

    CEGUI_DEFINE_PROPERTY(Window, bool,
        DisabledPropertyName, "Property to get/set the 'disabled state' setting for the Window.  Value is either \"true\" or \"false\".",
        &Window::setDisabled, &Window::isDisabled, false
    );

    CEGUI_DEFINE_PROPERTY(Window, Font*,
        FontPropertyName, "Property to get/set the font for the Window.  Value is the name of the font to use (must be loaded already).",
        &Window::setFont, &Window::getFont, nullptr
    );

    CEGUI_DEFINE_PROPERTY(Window, unsigned int,
        IDPropertyName, "Property to get/set the ID value of the Window. Value is an unsigned integer number.",
        &Window::setID, &Window::getID, 0
    );

    CEGUI_DEFINE_PROPERTY(Window, bool,
        InheritsAlphaPropertyName, "Property to get/set the 'inherits alpha' setting for the Window. Value is either \"true\" or \"false\".",
        &Window::setInheritsAlpha, &Window::inheritsAlpha, true
    );

    CEGUI_DEFINE_PROPERTY(Window, Image*,
        CursorImagePropertyName, "Property to get/set the mouse cursor image for the Window.  Value should be \"<image name>\".",
        &Window::setCursor, &Window::getCursor, nullptr
    );

    CEGUI_DEFINE_PROPERTY(Window, bool,
        VisiblePropertyName, "Property to get/set the 'visible state' setting for the Window. Value is either \"true\" or \"false\".",
        &Window::setVisibleForced, &Window::isVisible, true
    );

    // NB: activity isn't saved to XML but the property is still here (e.g. for animations)
    CEGUI_DEFINE_PROPERTY_NO_XML(Window, bool,
        ActivePropertyName, "Property to get/set the 'active' setting for the Window. Value is either \"true\" or \"false\".",
        &Window::setActive, &Window::isActive, false
    );

    CEGUI_DEFINE_PROPERTY(Window, bool,
        RestoreOldCapturePropertyName, "Property to get/set the 'restore old capture' setting for the Window. Value is either \"true\" or \"false\".",
        &Window::setRestoreOldCapture, &Window::restoresOldCapture, false
    );

    CEGUI_DEFINE_PROPERTY(Window, String,
        "ShowAnimation", "Animation name to play when the window is shown.",
        &Window::setShowAnimationName, &Window::getShowAnimationName, ""
    );

    CEGUI_DEFINE_PROPERTY(Window, String,
        "HideAnimation", "Animation name to play when the window is hidden.",
        &Window::setHideAnimationName, &Window::getHideAnimationName, ""
    );

    // "Name" is already stored in <Window> element
    CEGUI_DEFINE_PROPERTY_NO_XML(Window, String,
        "Name", "Property to get/set the name of the Window. Make sure it's unique in its parent if any.",
        &Window::setName, &Window::getName, ""
    );

    // A name path is a string that describes a path down the element
    // hierarchy using names and the forward slash '/' as a separator.
    // For example, if this element has a child attached to it named "Panel"
    // which has its own children attached named "Okay" and "Cancel",
    // you can check for the element "Okay" from this element by using the
    // name path "Panel/Okay".  To check for "Panel", you would simply pass
    // the name "Panel".
    CEGUI_DEFINE_PROPERTY_NO_XML(Window, String,
        "NamePath", "Property to get the absolute name path of this Element.",
        nullptr, &Window::getNamePath, ""
    );

    CEGUI_DEFINE_PROPERTY(Window, String,
        TextPropertyName, "Property to get/set the text / caption for the Window. Value is the text string to use. Meaning of this property heavily depends on the type of the Window.",
        &Window::setText, &Window::getText, ""
    );

    CEGUI_DEFINE_PROPERTY(Window, bool,
        ZOrderingEnabledPropertyName, "Property to get/set the 'z-order changing enabled' setting for the Window. Value is either \"true\" or \"false\".",
        &Window::setZOrderingEnabled, &Window::isZOrderingEnabled, true
    );

    CEGUI_DEFINE_PROPERTY(Window, bool,
        CursorAutoRepeatEnabledPropertyName, "Property to get/set whether the window will receive autorepeat cursor down events."
        "Note: clicks are not repeated because they require down & up. Value is either \"true\" or \"false\".",
        &Window::setCursorAutoRepeatEnabled, &Window::isCursorAutoRepeatEnabled, false
    );

    CEGUI_DEFINE_PROPERTY(Window, float,
        AutoRepeatDelayPropertyName, "Property to get/set the autorepeat delay. Value is a floating point number indicating the delay required in seconds.",
        &Window::setAutoRepeatDelay, &Window::getAutoRepeatDelay, 0.3f
    );

    CEGUI_DEFINE_PROPERTY(Window, float,
        AutoRepeatRatePropertyName, "Property to get/set the autorepeat rate. Value is a floating point number indicating the rate required in seconds.",
        &Window::setAutoRepeatRate, &Window::getAutoRepeatRate, 0.06f
    );

    CEGUI_DEFINE_PROPERTY(Window, bool,
        DistributeCapturedInputsPropertyName, "Property to get/set whether captured inputs are passed to child windows. Value is either \"true\" or \"false\".",
        &Window::setDistributesCapturedInputs, &Window::distributesCapturedInputs, false
    );

    CEGUI_DEFINE_PROPERTY(Window, String,
        TooltipTypePropertyName, "Property to get/set the custom tooltip for the window. Value is the type name of the custom tooltip. If \"\", the default System tooltip is used.",
        &Window::setTooltipType, &Window::getTooltipType, ""
    );

    CEGUI_DEFINE_PROPERTY(Window, String,
        TooltipTextPropertyName, "Property to get/set the tooltip text for the window. Value is the tooltip text for the window.",
        &Window::setTooltipText, &Window::getTooltipText, ""
    );

    CEGUI_DEFINE_PROPERTY(Window, bool,
        InheritsTooltipTextPropertyName, "Property to get/set whether the window inherits its parents tooltip text when it has none of its own. Value is either \"true\" or \"false\".",
        &Window::setInheritsTooltipText, &Window::inheritsTooltipText, true
    );

    CEGUI_DEFINE_PROPERTY(Window, bool,
        RiseOnClickEnabledPropertyName, "Property to get/set whether the window will come to the top of the Z-order when clicked. Value is either \"true\" or \"false\".",
        &Window::setRiseOnCursorActivationEnabled, &Window::isRiseOnCursorActivationEnabled, true
    );

    CEGUI_DEFINE_PROPERTY(Window, bool,
        CursorPassThroughEnabledPropertyName, "Property to get/set whether the window ignores cursor events and pass them through to any windows behind it. Value is either \"true\" or \"false\".",
        &Window::setCursorPassThroughEnabled, &Window::isCursorPassThroughEnabled, false
    );

    addProperty(&d_windowRendererProperty);
    addProperty(&d_lookNFeelProperty);

    CEGUI_DEFINE_PROPERTY(Window, bool,
        DragDropTargetPropertyName, "Property to get/set whether the Window will receive drag and drop related notifications.  Value is either \"true\" or \"false\".",
        &Window::setDragDropTarget, &Window::isDragDropTarget, true
    );

    CEGUI_DEFINE_PROPERTY(Window, bool,
        AutoRenderingSurfacePropertyName, "Property to get/set whether the Window will automatically attempt to "
        "use a full imagery caching RenderingSurface (if supported by the "
        "renderer).  Here, full imagery caching usually will mean caching a "
        "window's representation onto a texture (although no such "
        "implementation requirement is specified.)"
        "  Value is either \"true\" or \"false\".",
        &Window::setUsingAutoRenderingSurface, &Window::isUsingAutoRenderingSurface, false /* TODO: Inconsistency*/
    );

    CEGUI_DEFINE_PROPERTY(Window, bool,
        AutoRenderingSurfaceStencilEnabledPropertyName, "Property to get/set whether the Window's texture caching (if enabled) "
        "will have a stencil buffer attached. This may be required for proper rendering of SVG images and Custom Shapes."
        "  Value is either \"true\" or \"false\".",
        &Window::setAutoRenderingSurfaceStencilEnabled, &Window::isAutoRenderingSurfaceStencilEnabled, false
    );

    CEGUI_DEFINE_PROPERTY(Window, UBox,
        MarginPropertyName, "Property to get/set margin for the Window. Value format:"
        "{top:{[tops],[topo]},left:{[lefts],[lefto]},bottom:{[bottoms],[bottomo]},right:{[rights],[righto]}}.",
        &Window::setMargin, &Window::getMargin, UBox(UDim(0, 0))
    );

    CEGUI_DEFINE_PROPERTY(Window, WindowUpdateMode,
        UpdateModePropertyName, "Property to get/set the window update mode setting.  "
        "Value is one of \"Always\", \"Never\" or \"Visible\".",
        &Window::setUpdateMode, &Window::getUpdateMode, WindowUpdateMode::Visible
    );

    CEGUI_DEFINE_PROPERTY(Window, bool,
        CursorInputPropagationEnabledPropertyName, "Property to get/set whether unhandled cursor inputs should be "
        "propagated back to the Window's parent.  "
        "Value is either \"true\" or \"false\".",
        &Window::setCursorInputPropagationEnabled, &Window::isCursorInputPropagationEnabled, false
    );

    CEGUI_DEFINE_PROPERTY(Window, bool,
        AutoWindowPropertyName, "Property to access whether the system considers this window to be an "
        "automatically created sub-component window."
        "Value is either \"true\" or \"false\".",
        &Window::setAutoWindow, &Window::isAutoWindow, false
    );

    CEGUI_DEFINE_PROPERTY(Window, std::uint32_t,
        DrawModeMaskPropertyName, "Property to get/set a bitmask that specifies whether the window should be "
        "drawn or not be drawn in a draw call. The draw call may have its own bitmask specified otherwise "
        "a bitmask with all bits at 1 is taken. The bitmask of the draw call and the Window are compared "
        "using a bitwise AND, only if the result is not zero the Window will be drawn."
        "Value is a bitmask of 32 bit size, which will be checked against the bitmask specified for the draw call.",
        &Window::setDrawModeMask, &Window::getDrawModeMask, DrawModeFlagWindowRegular
    );
}

} // End of  CEGUI namespace section
