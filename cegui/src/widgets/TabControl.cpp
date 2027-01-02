/***********************************************************************
	created:	08/08/2004
	author:		Steve Streeting

	purpose:	Implementation of Tab Control widget base class
*************************************************************************/
/***************************************************************************
 *   Copyright (C) 2004 - 2015 Paul D Turner & The CEGUI Development Team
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
#include "CEGUI/widgets/TabControl.h"
#include "CEGUI/widgets/TabButton.h"
#include "CEGUI/widgets/PushButton.h"
#include "CEGUI/text/Font.h"
#include "CEGUI/WindowManager.h"
#include "CEGUI/CoordConverter.h"
#include "CEGUI/Logger.h"
#include <algorithm>
#include <cmath>

// Start of CEGUI namespace section
namespace CEGUI
{
const String TabControl::EventNamespace("TabControl");
const String TabControl::WidgetTypeName("CEGUI/TabControl");

/*************************************************************************
    TabControlWindowRenderer
*************************************************************************/
TabControlWindowRenderer::TabControlWindowRenderer(const String& name) :
    WindowRenderer(name, TabControl::EventNamespace)
{
}

/*************************************************************************
	Constants
*************************************************************************/
// event names
const String TabControl::EventSelectionChanged( "SelectionChanged" );

/*************************************************************************
    Child Widget name constants
*************************************************************************/
const String TabControl::ContentPaneName( "__auto_TabPane__" );
const String TabControl::TabButtonName( "__auto_btn" );
const String TabControl::TabButtonPaneName( "__auto_TabPane__Buttons" );
const String TabControl::ButtonScrollLeft( "__auto_TabPane__ScrollLeft" );
const String TabControl::ButtonScrollRight( "__auto_TabPane__ScrollRight" );

/*************************************************************************
    Miscellaneous private strings
*************************************************************************/
static const String EnableTop = "EnableTop";
static const String EnableBottom = "EnableBottom";
static const String n0 = "0";
static const String n1 = "1";

/*************************************************************************
	Constructor for TabControl base class.
*************************************************************************/
TabControl::TabControl(const String& type, const String& name)
    : Window(type, name),
    d_tabHeight(0, -1), // means 'to be initialized later'
    d_tabPadding(0, 5),
    d_firstTabOffset(0),
    d_tabPanePos(TabPanePosition::Top)
{
	addTabControlProperties();
}


/*************************************************************************
	Destructor for TabControl base class.
*************************************************************************/
TabControl::~TabControl(void)
{
    // Should be handled in superclass (all child windows)
}

/*************************************************************************
	Initialise the Window based object ready for use.
*************************************************************************/
void TabControl::initialiseComponents()
{
    // ban properties forwarded from here
    CEGUI::Window* buttonScrollLeft = findChild(ButtonScrollLeft);
    CEGUI::Window* buttonScrollRight = findChild(ButtonScrollRight);
    if (buttonScrollLeft)
        buttonScrollLeft->banPropertyFromXML(Window::VisiblePropertyName);
    if (buttonScrollRight)
        buttonScrollRight->banPropertyFromXML(Window::VisiblePropertyName);

    Window::initialiseComponents();

    if (buttonScrollLeft)
        buttonScrollLeft->subscribeEvent (
            PushButton::EventClicked, Event::Subscriber(
                &CEGUI::TabControl::handleScrollPane, this));

    if (buttonScrollRight)
        buttonScrollRight->subscribeEvent (
            PushButton::EventClicked, Event::Subscriber(
                &CEGUI::TabControl::handleScrollPane, this));

    // Contents can also leave the pane without removeTab(), for example when they are destroyed
    getTabPane()->subscribeEvent(Window::EventChildRemoved,
        Event::Subscriber(&TabControl::handleContentWindowRemoved, this));
    getTabPane()->subscribeEvent(Window::EventChildOrderChanged,
        Event::Subscriber(&TabControl::handleContentWindowOrderChanged, this));
    getTabButtonPane()->subscribeEvent(Window::EventChildRemoved,
        Event::Subscriber(&TabControl::handleTabButtonRemoved, this));
}
/*************************************************************************
Get the number of tabs
*************************************************************************/
size_t TabControl::getTabCount(void) const
{
    return d_tabButtonVector.size();
}
/*************************************************************************
Get the tab with a given name
*************************************************************************/
Window*	TabControl::getTabContents(const String& name) const
{
    return getTabPane()->getChild(name);
}
/*************************************************************************
Get the tab at a given ID
*************************************************************************/
Window*	TabControl::getTabContents(unsigned int ID) const
{
    return getTabPane()->getChild(ID);
}
/*************************************************************************
Get the tab for the given index
*************************************************************************/
Window*	TabControl::getTabContentsAtIndex(size_t index) const
{
    if (index >= d_tabButtonVector.size ())
        return nullptr;
    return d_tabButtonVector [index]->getTargetWindow();
}

/*************************************************************************
Return whether the tab content window is currently selected.
*************************************************************************/
bool TabControl::isTabContentsSelected(Window* wnd) const
{
	TabButton* button = getButtonForTabContents(wnd);
	return button->isSelected();
}

/*************************************************************************
Return whether the tab content window is currently selected.
*************************************************************************/
size_t TabControl::getSelectedTabIndex() const
{
    for (size_t i = 0; i < d_tabButtonVector.size (); ++i)
        if (d_tabButtonVector [i]->isSelected ())
            return i;

    throw UnknownObjectException("Current tab not in list?");
}

/*************************************************************************
Set the selected tab by window name
*************************************************************************/
void TabControl::setSelectedTab(const String &name)
{
    Window* const wnd = getTabPane()->getChild(name);
    d_pendingSelectedTab.clear();
    selectTab_impl(wnd);
}
/*************************************************************************
Set the selected tab by window ID
*************************************************************************/
void TabControl::setSelectedTab(unsigned int ID)
{
    Window* const wnd = getTabPane()->getChild(ID);
    d_pendingSelectedTab.clear();
    selectTab_impl(wnd);
}
/*************************************************************************
Set the selected tab by window name
*************************************************************************/
void TabControl::setSelectedTabAtIndex(size_t index)
{
	if (Window* const wnd = getTabContentsAtIndex(index))
	{
		d_pendingSelectedTab.clear();
		selectTab_impl(wnd);
	}
}

//----------------------------------------------------------------------------//
const String& TabControl::getSelectedTabName() const
{
    const auto it = std::find_if(d_tabButtonVector.cbegin(), d_tabButtonVector.cend(),
        [](const TabButton* button) { return button->isSelected(); });
    return (it != d_tabButtonVector.cend()) ? (*it)->getTargetWindow()->getName() : EmptyString;
}

//----------------------------------------------------------------------------//
void TabControl::setSelectedTabName(const String& name)
{
    // A layout file sets the property before it adds the tabs
    if (!name.empty() && getTabPane()->isChild(name))
        setSelectedTab(name);
    else
        d_pendingSelectedTab = name;
}

/*************************************************************************
Make the tab by window name visible
*************************************************************************/
void TabControl::makeTabVisible(const String &name)
{
    makeTabVisible_impl(getTabPane()->getChild(name));
}
/*************************************************************************
Make the tab by window ID visible
*************************************************************************/
void TabControl::makeTabVisible(unsigned int ID)
{
    makeTabVisible_impl(getTabPane()->getChild(ID));
}
/*************************************************************************
Make the tab by window name visible
*************************************************************************/
void TabControl::makeTabVisibleAtIndex(size_t index)
{
	makeTabVisible_impl(getTabContentsAtIndex(index));
}

/*************************************************************************
Set the tab height
*************************************************************************/
void TabControl::setTabHeight(const UDim& height)
{
    d_tabHeight = height;

    performChildLayout(false, false);
}

/*************************************************************************
Set the tab text padding
*************************************************************************/
void TabControl::setTabTextPadding(const UDim& padding)
{
    d_tabPadding = padding;

    performChildLayout(false, false);
}

/*************************************************************************
Add a new tab
*************************************************************************/
void TabControl::addTab(Window* wnd)
{
    // abort attempts to add null window pointers, but log it for tracking.
    if (!wnd)
    {
        Logger::getSingleton().logEvent("Attempt to add null window pointer as "
            "tab to TabControl '" + getName() + "'.  Ignoring!", LoggingLevel::Error);

        return;
    }

    if (findButtonForTabContents(wnd))
        return;

    // Add the window to the content pane
    Window* const contentPane = getTabPane();
    contentPane->addChild(wnd);

    // An event handler may have moved or destroyed the window
    if (wnd->getParent() != contentPane)
        return;

    try
    {
        addButtonForTabContent(wnd);
    }
    catch (...)
    {
        // Every window in the pane needs a button
        contentPane->removeChild(wnd);
        throw;
    }

    // Subscribe to changes of the text and the name to update the button
    d_eventConnections.emplace(wnd, wnd->subscribeEvent(Window::EventTextChanged,
        Event::Subscriber(&TabControl::handleContentWindowTextChanged, this)));
    d_eventConnections.emplace(wnd, wnd->subscribeEvent(Window::EventNameChanged,
        Event::Subscriber(&TabControl::handleContentWindowNameChanged, this)));

    // Auto-select?
    const bool isPending = !d_pendingSelectedTab.empty() && wnd->getName() == d_pendingSelectedTab;
    if (isPending)
        d_pendingSelectedTab.clear();
    if (isPending || getTabCount() == 1)
        selectTab_impl(wnd);
    else
        // initialise invisible content
        wnd->setVisible(false);

	// when adding the 1st page, autosize tab pane height
    initialiseTabHeight();

    // Just request redraw
    performChildLayout(false, false);
    invalidate();
}
//----------------------------------------------------------------------------//
void TabControl::cloneChildWidgetsTo(Window& target) const
{
    auto& targetControl = static_cast<TabControl&>(target);

    // Also creates the tab buttons, so that their properties can be copied below
    for (size_t i = 0; i < getTabCount(); ++i)
        targetControl.addTab(getTabContentsAtIndex(i)->clone(true));

    for (size_t i = 0; i < getChildCount(); ++i)
    {
        const Window* const child = getChildAtIndex(i);
        if (child->getName() == ContentPaneName)
            child->clonePropertiesTo(*targetControl.getTabPane());
        else
            cloneAutoWindowTo(*child, target);
    }

    for (size_t i = 0; i < getTabCount(); ++i)
        if (d_tabButtonVector[i]->isSelected())
            targetControl.setSelectedTabAtIndex(i);
}

//----------------------------------------------------------------------------//
void TabControl::addTabAtIndex(Window* wnd, size_t index)
{
    addTab(wnd);
    if (findButtonForTabContents(wnd)) // an event handler may have removed the tab
        moveTab(getTabPane()->getChildIndex(wnd), index);
}

//----------------------------------------------------------------------------//
void TabControl::moveTab(size_t fromIndex, size_t toIndex)
{
    // Element::moveChildToIndex() takes the index before the child is removed from its old place
    if (toIndex > fromIndex)
        toIndex = std::min(toIndex, getTabCount()) + 1;

    getTabPane()->moveChildToIndex(fromIndex, toIndex);
}

//----------------------------------------------------------------------------//
void TabControl::moveTab(const String& name, size_t toIndex)
{
    Window* const pane = getTabPane();
    moveTab(pane->getChildIndex(pane->getChild(name)), toIndex);
}

/*************************************************************************
Remove a tab
*************************************************************************/
void TabControl::removeTab(const String& name)
{
    // do nothing if given window is not attached as a tab.
    if (auto tab = getTabPane()->findChild(name))
        removeTab_impl(tab);
}
/*************************************************************************
Remove a tab by ID
*************************************************************************/
void TabControl::removeTab(unsigned int ID)
{
    // do nothing if given window is not attached as a tab.
    if (auto tab = getTabPane()->findChild(ID))
        removeTab_impl(tab);
}
/*************************************************************************
Add tab button
*************************************************************************/
void TabControl::addButtonForTabContent(Window* wnd)
{
    // Create the button
    TabButton* tb = createTabButton(makeButtonName(wnd));
    // Copy font
    tb->setFont(getEffectiveFont());
    // Set target window
    tb->setTargetWindow(wnd);
    // add the button
    getTabButtonPane()->addChild(tb);
    d_tabButtonVector.push_back(tb);
    // Subscribe to clicked event so that we can change tab
    tb->subscribeEvent(TabButton::EventClicked,
        Event::Subscriber(&TabControl::handleTabButtonClicked, this));
    tb->subscribeEvent(TabButton::EventDragged,
        Event::Subscriber(&TabControl::handleDraggedPane, this));
    tb->subscribeEvent(TabButton::EventScroll,
        Event::Subscriber(&TabControl::handleWheeledPane, this));
}

/*************************************************************************
	Return the tab button for the given tab content window
*************************************************************************/
TabButton* TabControl::getButtonForTabContents(Window* wnd) const
{
    if (TabButton* const button = findButtonForTabContents(wnd))
        return button;

    throw UnknownObjectException(
        "The Window object is not a tab contents.");
}
/*************************************************************************
    Return the tab button for the given tab content window, if any
*************************************************************************/
TabButton* TabControl::findButtonForTabContents(const Window* wnd) const
{
    const auto it = std::find_if(d_tabButtonVector.cbegin(), d_tabButtonVector.cend(),
        [wnd](TabButton* button) { return button->getTargetWindow() == wnd; });
    return (it != d_tabButtonVector.cend()) ? *it : nullptr;
}
/*************************************************************************
Remove tab button
*************************************************************************/
void TabControl::removeButtonForTabContent(Window* wnd)
{
    TabButton* const button = getButtonForTabContents(wnd);
    d_tabButtonVector.erase(std::find(d_tabButtonVector.begin(), d_tabButtonVector.end(), button));

    // The button pane may have been destroyed first
    if (WindowManager::getSingleton().isAlive(button))
        WindowManager::getSingleton().destroyWindow(button);
}
/*************************************************************************
Remove tab button
*************************************************************************/
String TabControl::makeButtonName(Window* wnd)
{
    return TabButtonName + wnd->getName();
}
/*************************************************************************
Select tab implementation
*************************************************************************/
void TabControl::selectTab_impl(Window* wnd)
{
    // Keep the current selection if there is no such tab
    TabButton* const selectedButton = findButtonForTabContents(wnd);
    if (!selectedButton)
        return;

    makeTabVisible_impl(wnd);

    // Event handlers can remove tabs, select another one or destroy this control
    const auto isStillSelected = [this, wnd, selectedButton]
    {
        return !d_destructionStarted &&
            findButtonForTabContents(wnd) == selectedButton &&
            selectedButton->isSelected();
    };

    bool modified = !selectedButton->isSelected();
    selectedButton->setSelected(true);
    wnd->setVisible(true);

    const auto buttons = d_tabButtonVector;
    for (TabButton* const button : buttons)
    {
        if (!isStillSelected())
            return;

        Window* const contents = button->getTargetWindow();
        if (button == selectedButton || findButtonForTabContents(contents) != button)
            continue;

        modified = modified || button->isSelected();
        button->setSelected(false);
        contents->setVisible(false);
    }

    // Trigger event?
    if (modified && isStillSelected())
    {
        WindowEventArgs args(this);
        onSelectionChanged(args);
    }
}
/*************************************************************************
Make tab visible implementation
*************************************************************************/
void TabControl::makeTabVisible_impl(Window* wnd)
{
    TabButton *tb = nullptr;

    for (size_t i = 0; i < d_tabButtonVector.size (); ++i)
    {
        // get corresponding tab button and content window
        tb = d_tabButtonVector [i];
        Window* child = tb->getTargetWindow();
        if (child == wnd)
            break;
        tb = nullptr;
    }

    if (!tb)
        return;

    float ww = getTabButtonPane()->getPixelSize().d_width;
    float x = CoordConverter::asAbsolute(tb->getPosition().d_x, ww);
    float w = tb->getPixelSize().d_width;
    float lx = 0, rx = ww;

    if (Window* scrollLeftBtn = findChild(ButtonScrollLeft))
        lx = CoordConverter::asAbsolute(scrollLeftBtn->getArea().d_max.d_x, ww);

    if (Window* scrollRightBtn = findChild(ButtonScrollRight))
        rx = CoordConverter::asAbsolute(scrollRightBtn->getPosition().d_x, ww);

    if (x < lx)
        d_firstTabOffset += lx - x;
    else
    {
        if (x + w <= rx)
            return; // nothing to do

        d_firstTabOffset += rx - (x + w);
    }

    performChildLayout(false, false);
}
/*************************************************************************
Add tab control properties
*************************************************************************/
void TabControl::addTabControlProperties(void)
{
    const String& propertyOrigin = WidgetTypeName;

    CEGUI_DEFINE_PROPERTY(TabControl, UDim,
        "TabHeight", "Property to get/set the height of the tabs.",
        &TabControl::setTabHeight, &TabControl::getTabHeight, UDim(0.05f,0.0f)
    );

    CEGUI_DEFINE_PROPERTY(TabControl, UDim,
        "TabTextPadding", "Property to get/set the padding either side of the tab buttons.",
        &TabControl::setTabTextPadding, &TabControl::getTabTextPadding, UDim(0.0f,0.5f)
    );

    CEGUI_DEFINE_PROPERTY(TabControl, TabPanePosition,
        "TabPanePosition", "Property to get/set the position of the buttons pane.",
        &TabControl::setTabPanePosition, &TabControl::getTabPanePosition, TabControl::TabPanePosition::Top
    );

    //! The first tab is the default because it is selected without this property
    class SelectedTabProperty : public TplWindowProperty<TabControl, String>
    {
    public:
        using TplWindowProperty::TplWindowProperty;

        String getDefault(const PropertyReceiver* receiver) const override
        {
            const auto& tabControl = *static_cast<const TabControl*>(receiver);
            return tabControl.getTabCount() > 0 ? tabControl.getTabContentsAtIndex(0)->getName() : String();
        }

        Property* clone() const override { return new SelectedTabProperty(*this); }
    };

    static SelectedTabProperty selectedTab("SelectedTab",
        "Property to get/set the selected tab. Value is the name of its contents.",
        propertyOrigin, &TabControl::setSelectedTabName, &TabControl::getSelectedTabName);
    addProperty(&selectedTab);
}
/*************************************************************************
Internal version of adding a child window
*************************************************************************/
void TabControl::addChild_impl(Element* element)
{
    Window* wnd = dynamic_cast<Window*>(element);

    if (!wnd)
        throw InvalidRequestException(
            "TabControl can only have Elements of type Window added as "
            "children (Window path: " + getNamePath() + ").");

    if (wnd->isAutoWindow())
    {
        // perform normal addChild
        Window::addChild_impl(wnd);
    }
    else
    {
        // This is another control, therefore add as a tab
        addTab(wnd);
    }
}
/*************************************************************************
Internal version of removing a child window
*************************************************************************/
void TabControl::removeChild_impl(Element* element)
{
    Window* wnd = static_cast<Window*>(element);

    // protect against possible null pointers
    if (!wnd) return;

    if (wnd->isAutoWindow())
    {
        // perform normal removeChild
        Window::removeChild_impl(wnd);
    }
    else
    {
        // This is some user window, therefore remove as a tab
        removeTab(wnd->getName());
    }
}
/*************************************************************************
Selection changed event
*************************************************************************/
void TabControl::onSelectionChanged(WindowEventArgs& e)
{
    invalidate();
    fireEvent(EventSelectionChanged, e, EventNamespace);
}
/*************************************************************************
Font changed event
*************************************************************************/
void TabControl::onFontChanged(WindowEventArgs& e)
{
    if (!d_tabButtonVector.empty())
        initialiseTabHeight();

    // Propagate font change to buttons
    for (size_t i = 0; i < d_tabButtonVector.size(); ++i)
        d_tabButtonVector[i]->setFont(getEffectiveFont());

    // Lays out the buttons and fires the event
    Window::onFontChanged(e);
}
/*************************************************************************
	Derive the tab height from the font
*************************************************************************/
void TabControl::initialiseTabHeight()
{
    if (d_tabHeight != UDim(0.f, -1.f))
        return;

    if (const Font* const font = getEffectiveFont())
        d_tabHeight.d_offset = 8 + font->getFontHeight();
}
/*************************************************************************
	Calculate size and position for a tab button
*************************************************************************/
void TabControl::calculateTabButtonSizePosition(size_t index)
{
    TabButton* btn = d_tabButtonVector[index];

    const float paneWidth = getTabButtonPane()->getPixelSize().d_width;
    // Pixel-align position and width so fractional content sizes never leave a 1px gap or overlap between adjacent tabs
    const float x = index
        ? CoordConverter::asAbsolute(d_tabButtonVector[index - 1]->getArea().d_max.d_x, paneWidth)
        : CoordConverter::alignToPixels(d_firstTabOffset);

    // height is always 100% for buttons since they are embedded in a panel of the correct height already
    const float contentWidth = std::ceil(btn->getContentSize().d_width);
    const float pixelWidth = CoordConverter::asAbsolute(
        cegui_absdim(contentWidth) + d_tabPadding + d_tabPadding, paneWidth);

    btn->setArea(UVector2(cegui_absdim(x), cegui_absdim(0.0f)), USize(cegui_absdim(pixelWidth), cegui_reldim(1.0f)));

    btn->setVisible((x < getPixelSize().d_width) && (x + btn->getPixelSize().d_width > 0));
    btn->invalidate();
}
/*************************************************************************
Layout the widgets
*************************************************************************/
void TabControl::performChildLayout(bool client, bool nonClient)
{
    if (d_initialising || d_destructionStarted)
        return;

    Window* tabButtonPane = getTabButtonPane();
    Window* tabContentPane = getTabPane();

    // Enable top/bottom edges of the tabPane control, if supported by looknfeel
    if (tabContentPane->isPropertyPresent(EnableTop))
        tabContentPane->setProperty(EnableTop, (d_tabPanePos == TabPanePosition::Top) ? n0 : n1);
    if (tabContentPane->isPropertyPresent(EnableBottom))
        tabContentPane->setProperty(EnableBottom, (d_tabPanePos == TabPanePosition::Top) ? n1 : n0);
    if (tabButtonPane->isPropertyPresent(EnableTop))
        tabButtonPane->setProperty(EnableTop, (d_tabPanePos == TabPanePosition::Top) ? n0 : n1);
    if (tabButtonPane->isPropertyPresent(EnableBottom))
        tabButtonPane->setProperty(EnableBottom, (d_tabPanePos == TabPanePosition::Top) ? n1 : n0);

    Window::performChildLayout(client, nonClient);

    // Calculate the size & position of the tab scroll buttons
    Window* scrollLeftBtn = findChild(ButtonScrollLeft);
    Window* scrollRightBtn = findChild(ButtonScrollRight);

    // Calculate the positions and sizes of the tab buttons
    if (d_firstTabOffset > 0)
        d_firstTabOffset = 0;

    for (;;)
    {
        size_t i;
        for (i = 0; i < d_tabButtonVector.size (); ++i)
            calculateTabButtonSizePosition (i);

        if (d_tabButtonVector.empty ())
        {
            if (scrollRightBtn)
                scrollRightBtn->setVisible (false);
            if (scrollLeftBtn)
                scrollLeftBtn->setVisible (false);
            break;
        }

        // Now check if tab pane wasn't scrolled too far
        --i;
        float width = tabButtonPane->getPixelSize ().d_width;
        float xmax = CoordConverter::asAbsolute(d_tabButtonVector [i]->getXPosition (), width) +
            d_tabButtonVector [i]->getPixelSize ().d_width;

        // If right button margin exceeds right window margin,
        // or leftmost button is at offset 0, finish
        if ((xmax > (width - 0.5)) || (d_firstTabOffset == 0))
        {
            if (scrollLeftBtn)
                scrollLeftBtn->setVisible (d_firstTabOffset < 0);
            if (scrollRightBtn)
                scrollRightBtn->setVisible (xmax > width);
            break;
        }

        // Scroll the tab pane until the rightmost button
        // touches the right margin
        d_firstTabOffset += width - xmax;
        // If we scrolled it too far, set leftmost button offset to 0
        if (d_firstTabOffset > 0)
            d_firstTabOffset = 0;
    }
}
/*************************************************************************
Text changed on a content window
*************************************************************************/
bool TabControl::handleContentWindowTextChanged(const EventArgs& args)
{
    // update text
    const WindowEventArgs& wargs = static_cast<const WindowEventArgs&>(args);
    Window* tabButton = getButtonForTabContents(wargs.window);
    tabButton->setText(wargs.window->getText());
    // sort out the layout
    performChildLayout(false, false);
	invalidate();

	return true;
}
/*************************************************************************
Name changed on a content window
*************************************************************************/
bool TabControl::handleContentWindowNameChanged(const EventArgs& args)
{
    Window* const wnd = static_cast<const WindowEventArgs&>(args).window;
    getButtonForTabContents(wnd)->setName(makeButtonName(wnd));

    return true;
}
/*************************************************************************
Stops using a tab button that is destroyed before its tab, as WindowManager::destroyAllWindows() does
*************************************************************************/
bool TabControl::handleTabButtonRemoved(const EventArgs& args)
{
    const Element* const removed = static_cast<const ElementEventArgs&>(args).element;
    const auto it = std::find_if(d_tabButtonVector.cbegin(), d_tabButtonVector.cend(),
        [removed](const TabButton* button) { return button == removed; });
    if (it == d_tabButtonVector.cend())
        return false;

    d_eventConnections.erase((*it)->getTargetWindow());
    d_tabButtonVector.erase(it);
    return true;
}
/*************************************************************************
Content window removed from the pane
*************************************************************************/
bool TabControl::handleContentWindowRemoved(const EventArgs& args)
{
    if (d_destructionStarted)
        return false;

    // The window may be under destruction, so it is only used to find its tab
    auto* const wnd = static_cast<Window*>(static_cast<const ElementEventArgs&>(args).element);
    const TabButton* const button = findButtonForTabContents(wnd);
    if (!button)
        return false;

    const bool wasSelected = button->isSelected();
    const size_t index = std::distance(d_tabButtonVector.begin(),
        std::find(d_tabButtonVector.begin(), d_tabButtonVector.end(), button));

    d_eventConnections.erase(wnd);
    removeButtonForTabContent(wnd);

    // The panes are destroyed if the look'n'feel changes
    if (!findChild(ContentPaneName) || !findChild(TabButtonPaneName))
        return true;

    // Select the next tab, or the previous one if the last was removed
    if (wasSelected && !d_tabButtonVector.empty())
        selectTab_impl(d_tabButtonVector[std::min(index, d_tabButtonVector.size() - 1)]->getTargetWindow());

    performChildLayout(false, false);
    invalidate();

    return true;
}
/*************************************************************************
Order of the content windows changed
*************************************************************************/
bool TabControl::handleContentWindowOrderChanged(const EventArgs&)
{
    if (d_destructionStarted)
        return false;

    Window* const pane = getTabPane();
    std::stable_sort(d_tabButtonVector.begin(), d_tabButtonVector.end(), [pane](TabButton* a, TabButton* b)
    {
        return pane->getChildIndex(a->getTargetWindow()) < pane->getChildIndex(b->getTargetWindow());
    });

    performChildLayout(false, false);
    invalidate();

    return true;
}
/*************************************************************************
Tab button clicked
*************************************************************************/
bool TabControl::handleTabButtonClicked(const EventArgs& args)
{
    const WindowEventArgs& wargs = static_cast<const WindowEventArgs&>(args);
    TabButton* tabButton = static_cast<TabButton*>(wargs.window);
    setSelectedTab(tabButton->getTargetWindow()->getName());

	return true;
}

/*************************************************************************
    Return a pointer to the tab button pane (Window)for
    this TabControl.
*************************************************************************/
Window* TabControl::getTabButtonPane() const
{
    return getChild(TabButtonPaneName);
}

/*************************************************************************
    Return a pointer to the TabPane component widget for
    this TabControl.
*************************************************************************/
Window* TabControl::getTabPane() const
{
    return getChild(ContentPaneName);
}

int TabControl::writeChildWindowsXML(XMLSerializer& xml_stream) const
{
    // This is an easy and safe workaround for not writing out the buttonPane and contentPane. While in fact
    // we would eventually want to write these two to XML themselves, we do not want to write out their children
    // but there is no way to control this from inside these windows and currently there is also no way to do it
    // from the outside. This was determined to be the best solution, others would break ABI or are too hacky
    // Negative side-effects: any changes to AutoWindows (properties etc) will be lost in the output
    bool wasButtonPaneWritingAllowed = getTabButtonPane()->isWritingXMLAllowed();
    bool wasContentPaneWritingAllowed = getTabPane()->isWritingXMLAllowed();

    getTabButtonPane()->setWritingXMLAllowed(false);
    getTabPane()->setWritingXMLAllowed(false);

    int childOutputCount = Window::writeChildWindowsXML(xml_stream);

    getTabButtonPane()->setWritingXMLAllowed(wasButtonPaneWritingAllowed);
    getTabPane()->setWritingXMLAllowed(wasContentPaneWritingAllowed);

    // since TabControl content is actually added to the component tab
    // content pane window, this overridden function exists to dump those
    // out as if they were our own children.
    for (size_t i = 0; i < getTabCount(); ++i)
    {
        getTabContentsAtIndex(i)->writeXMLToStream(xml_stream);
        ++childOutputCount;
    }

    return childOutputCount;
}

bool TabControl::validateWindowRenderer(const WindowRenderer* renderer) const
{
	return dynamic_cast<const TabControlWindowRenderer*>(renderer) != nullptr;
}

/*************************************************************************
    create and return a pointer to a TabButton widget for use as a
    clickable tab header
*************************************************************************/
TabButton* TabControl::createTabButton(const String& name) const
{
    if (d_windowRenderer != nullptr)
    {
        TabControlWindowRenderer* wr = static_cast<TabControlWindowRenderer*>(d_windowRenderer);
        return wr->createTabButton(name);
    }
    else
    {
        //return createTabButton_impl(name);
        throw InvalidRequestException(
            "This function must be implemented by the window renderer module");
    }
}

/*************************************************************************
	change the positioning of the tab pane.
*************************************************************************/
void TabControl::setTabPanePosition(TabPanePosition pos)
{
	d_tabPanePos = pos;
    performChildLayout(false, false);
}

/*************************************************************************
    scroll the tab pane to left or right depending of the clicked button
*************************************************************************/
bool TabControl::handleScrollPane(const EventArgs& e)
{
    const WindowEventArgs& wargs = static_cast<const WindowEventArgs&>(e);

    size_t i;
    float delta = 0;
    // Find the leftmost visible button
    for (i = 0; i < d_tabButtonVector.size(); ++i)
    {
        if (d_tabButtonVector [i]->isVisible())
            break;
        delta = d_tabButtonVector [i]->getPixelSize ().d_width;
    }

    if (wargs.window->getName () == ButtonScrollLeft)
    {
        if (delta == 0.0f && i < d_tabButtonVector.size ())
            delta = d_tabButtonVector [i]->getPixelSize ().d_width;

        // scroll button pane to the right
        d_firstTabOffset += delta;
    }
    else if (i < d_tabButtonVector.size ())
        // scroll button pane to left
        d_firstTabOffset -= d_tabButtonVector [i]->getPixelSize ().d_width;

    performChildLayout(false, false);
	return true;
}

bool TabControl::handleDraggedPane(const EventArgs& e)
{
    // The event is fired for a middle button press and for cursor moves after it
    const CursorInputEventArgs& pe = static_cast<const CursorInputEventArgs&>(e);

    if (dynamic_cast<const MouseButtonEventArgs*>(&e))
    {
        // This is the middle cursor source activate event, remember initial drag position
        Window *but_pane = getTabButtonPane();
        d_btGrabPos = (pe.d_surfacePos.x -
            but_pane->getOuterRectClipper().d_min.x) -
            d_firstTabOffset;
    }
    else
    {
        // Regular cursor move event
        Window *but_pane = getTabButtonPane();
        float new_to = (pe.d_surfacePos.x -
            but_pane->getOuterRectClipper().d_min.x) -
            d_btGrabPos;
        if ((new_to < d_firstTabOffset - 0.9) ||
            (new_to > d_firstTabOffset + 0.9))
        {
            d_firstTabOffset = new_to;
            performChildLayout(false, false);
        }
    }

    return true;
}

bool TabControl::handleWheeledPane(const EventArgs& e)
{
    const ScrollEventArgs& me = static_cast<const ScrollEventArgs&>(e);

    Window *but_pane = getTabButtonPane();
    float delta = but_pane->getOuterRectClipper().getWidth () / 20;

    d_firstTabOffset += me.d_delta * delta;
    performChildLayout(false, false);

    return true;
}

void TabControl::removeTab_impl(Window* window)
{
    // silently abort if window to be removed is 0.
    if (!window)
        return;

    // The tab is removed in handleContentWindowRemoved()
    getTabPane()->removeChild(window);
}

Window* TabControl::findChildByNamePath_impl(const String& name_path) const
{
    // FIXME: This is horrible
    //
    if (name_path.substr(0, 7) == "__auto_")
        return Window::findChildByNamePath_impl(name_path);
    else
        return Window::findChildByNamePath_impl(ContentPaneName + '/' + name_path);
}

} // End of  CEGUI namespace section
