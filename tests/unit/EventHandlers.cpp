/***************************************************************************
 *   Copyright (C) 2004 - 2026 Paul D Turner & The CEGUI Development Team
 *   Copyright (C) 2026 Florian Richter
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

#include "TestContext.h"
#include "CEGUI/widgets/Combobox.h"
#include "CEGUI/widgets/Editbox.h"
#include "CEGUI/widgets/FrameWindow.h"
#include "CEGUI/widgets/Menubar.h"
#include "CEGUI/widgets/MenuItem.h"
#include "CEGUI/widgets/MultiColumnList.h"
#include "CEGUI/widgets/PopupMenu.h"
#include "CEGUI/widgets/ScrollablePane.h"
#include "CEGUI/widgets/Scrollbar.h"
#include "CEGUI/widgets/Spinner.h"

#include <boost/test/unit_test.hpp>

#include <utility>

using namespace CEGUI;

/*
 * Event handlers can destroy the window that is just handling input or
 * updating its state.
 */
struct EventHandlersFixture : TestContext
{
    EventHandlersFixture() :
        TestContext(Sizef(800.f, 600.f)),
        d_root(WindowManager::getSingleton().createWindow("DefaultWindow"))
    {
        d_root->setSize(USize(cegui_reldim(1.f), cegui_reldim(1.f)));
        d_context.setRootWindow(d_root);
    }

    // Creates a window that covers the upper left part of the root window
    Window* create(const String& type)
    {
        d_window = d_root->createChild(type);
        d_window->setArea(cegui_absdim(0.f), cegui_absdim(0.f), cegui_absdim(200.f), cegui_absdim(100.f));
        return d_window;
    }

    // Destroys the created window when the sender fires the event
    void destroyOn(Window& sender, const String& eventName)
    {
        sender.subscribeEvent(eventName, [this](const EventArgs&)
        {
            if (Window* const window = std::exchange(d_window, nullptr))
                WindowManager::getSingleton().destroyWindow(window);
            return false;
        });
    }

    void moveCursorOverWindow() { d_context.injectMousePosition(50.f, 50.f); }

    Window* const d_root;
    Window* d_window = nullptr;
};

BOOST_FIXTURE_TEST_SUITE(EventHandlers, EventHandlersFixture)

BOOST_AUTO_TEST_CASE(SiblingsDestroyedByStateChange)
{
    const std::pair<String, String> changes[] = {
        {Window::EventDisabled, "Disabled"}, {Window::EventEnabled, "Disabled"}, {Window::EventAlphaChanged, "Alpha"}};
    for (const auto& change : changes)
    {
        Window* const parent = d_root->createChild("DefaultWindow");
        if (change.first == Window::EventEnabled)
            parent->setEnabled(false);
        Window* const first = parent->createChild("DefaultWindow");
        create("DefaultWindow");
        parent->addChild(d_window);
        destroyOn(*first, change.first);

        if (change.second == "Alpha")
            parent->setAlpha(0.5f);
        else
            parent->setEnabled(change.first == Window::EventEnabled);
        BOOST_TEST(!d_window);
        BOOST_TEST(parent->getChildCount() == 1u);
    }
}

BOOST_AUTO_TEST_CASE(SpinnerDestroyedByScroll)
{
    create("TaharezLook/Spinner");
    destroyOn(*d_window, Window::EventScroll);
    moveCursorOverWindow();
    d_context.injectMouseWheelChange(1.f);
    BOOST_TEST(!d_window);
}

BOOST_AUTO_TEST_CASE(SpinnerDestroyedByValue)
{
    create("TaharezLook/Spinner")->activate();
    destroyOn(*d_window, Spinner::EventValueChanged);
    d_context.injectKeyDown(Key::Scan::ArrowUp);
    BOOST_TEST(!d_window);
}

BOOST_AUTO_TEST_CASE(ComboboxDestroyedByText)
{
    create("TaharezLook/Combobox");
    destroyOn(*static_cast<Combobox*>(d_window)->getEditbox(), Window::EventTextChanged);
    d_window->setText("Text");
    BOOST_TEST(!d_window);
}

BOOST_AUTO_TEST_CASE(ComboboxDestroyedBySize)
{
    create("TaharezLook/Combobox");
    destroyOn(*static_cast<Combobox*>(d_window)->getEditbox(), Element::EventSized);
    d_window->setWidth(cegui_absdim(300.f));
    BOOST_TEST(!d_window);
}

BOOST_AUTO_TEST_CASE(MultiColumnListDestroyedByScroll)
{
    create("TaharezLook/MultiColumnList");
    destroyOn(*d_window, Window::EventScroll);
    moveCursorOverWindow();
    d_context.injectMouseWheelChange(1.f);
    BOOST_TEST(!d_window);
}

BOOST_AUTO_TEST_CASE(MultiColumnListDestroyedByMouseButton)
{
    create("TaharezLook/MultiColumnList");
    destroyOn(*d_window, Window::EventMouseButtonDown);
    moveCursorOverWindow();
    d_context.injectMouseButtonDown(MouseButton::Left);
    d_context.injectMouseButtonUp(MouseButton::Left);
    BOOST_TEST(!d_window);
}

BOOST_AUTO_TEST_CASE(MultiColumnListDestroyedBySize)
{
    create("TaharezLook/MultiColumnList");
    destroyOn(*d_window, Element::EventSized);
    d_window->setHeight(cegui_absdim(150.f));
    BOOST_TEST(!d_window);
}

BOOST_AUTO_TEST_CASE(ScrollbarDestroyedByScroll)
{
    create("TaharezLook/VerticalScrollbar");
    destroyOn(*d_window, Window::EventScroll);
    moveCursorOverWindow();
    d_context.injectMouseWheelChange(1.f);
    BOOST_TEST(!d_window);
}

BOOST_AUTO_TEST_CASE(ScrollbarDestroyedByMouseButton)
{
    create("TaharezLook/VerticalScrollbar");
    destroyOn(*d_window, Window::EventMouseButtonDown);
    moveCursorOverWindow();
    d_context.injectMouseButtonDown(MouseButton::Left);
    d_context.injectMouseButtonUp(MouseButton::Left);
    BOOST_TEST(!d_window);
}

BOOST_AUTO_TEST_CASE(ScrollablePaneDestroyedByScroll)
{
    create("TaharezLook/ScrollablePane");
    destroyOn(*d_window, Window::EventScroll);
    moveCursorOverWindow();
    d_context.injectMouseWheelChange(1.f);
    BOOST_TEST(!d_window);
}

BOOST_AUTO_TEST_CASE(ScrollablePaneDestroyedByShownScrollbar)
{
    auto pane = static_cast<ScrollablePane*>(create("TaharezLook/ScrollablePane"));
    destroyOn(*pane->getVertScrollbar(), Window::EventShown);
    Window* const content = WindowManager::getSingleton().createWindow("DefaultWindow");
    content->setSize(USize(cegui_absdim(900.f), cegui_absdim(900.f)));
    pane->addChild(content);
    BOOST_TEST(!d_window);
}

BOOST_AUTO_TEST_CASE(ScrollablePaneDestroyedByScrollPosition)
{
    auto pane = static_cast<ScrollablePane*>(create("TaharezLook/ScrollablePane"));
    Window* const content = WindowManager::getSingleton().createWindow("DefaultWindow");
    content->setSize(USize(cegui_absdim(900.f), cegui_absdim(900.f)));
    pane->addChild(content);
    pane->setVerticalScrollPosition(1.f);
    destroyOn(*pane->getVertScrollbar(), Scrollbar::EventScrollPositionChanged);
    content->setHeight(cegui_absdim(400.f));
    BOOST_TEST(!d_window);
}

BOOST_AUTO_TEST_CASE(FrameWindowDestroyedByText)
{
    create("TaharezLook/FrameWindow");
    destroyOn(*d_window, Window::EventTextChanged);
    d_window->setText("Text");
    BOOST_TEST(!d_window);
}

BOOST_AUTO_TEST_CASE(FrameWindowDestroyedByCursorMove)
{
    create("TaharezLook/FrameWindow");
    destroyOn(*d_window, Window::EventCursorMove);
    d_context.injectMousePosition(2.f, 50.f);
    d_context.injectMousePosition(3.f, 50.f);
    BOOST_TEST(!d_window);
}

BOOST_AUTO_TEST_CASE(MenuItemsDestroyedByClosedPopup)
{
    auto menubar = static_cast<Menubar*>(create("TaharezLook/Menubar"));
    menubar->setAllowMultiplePopups(true);
    for (int i = 0; i < 3; ++i)
        menubar->createChild("TaharezLook/MenuItem")->createChild("TaharezLook/PopupMenu");

    menubar->subscribeEvent(MenuBase::EventPopupClosed, [](const EventArgs& e)
    {
        Window* const popup = static_cast<const WindowEventArgs&>(e).window;
        WindowManager::getSingleton().destroyWindow(popup->getParent());
        return true;
    });
    menubar->closeAllChildPopups();
    BOOST_TEST(menubar->getItemCount() == 0u);
}

BOOST_AUTO_TEST_SUITE_END()
