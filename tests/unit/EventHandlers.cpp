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
#include "CEGUI/views/ListView.h"
#include "CEGUI/views/StandardItemModel.h"
#include "CEGUI/views/TreeView.h"
#include "CEGUI/widgets/Combobox.h"
#include "CEGUI/widgets/Editbox.h"
#include "CEGUI/widgets/FrameWindow.h"
#include "CEGUI/widgets/Menubar.h"
#include "CEGUI/widgets/MenuItem.h"
#include "CEGUI/widgets/MultiColumnList.h"
#include "CEGUI/widgets/MultiLineEditbox.h"
#include "CEGUI/widgets/PopupMenu.h"
#include "CEGUI/widgets/ScrollablePane.h"
#include "CEGUI/widgets/Scrollbar.h"
#include "CEGUI/widgets/Slider.h"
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

BOOST_FIXTURE_TEST_SUITE(EventHandlerTests, EventHandlersFixture)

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
    static_cast<MenuItem*>(menubar->getItemFromIndex(0))->openPopupMenu();

    menubar->subscribeEvent(MenuBase::EventPopupClosed, [menubar](const EventArgs&)
    {
        while (menubar->getItemCount())
            WindowManager::getSingleton().destroyWindow(menubar->getItemFromIndex(0));
        WindowManager::getSingleton().cleanDeadPool();
        return true;
    });
    menubar->closeAllChildPopups();
    BOOST_TEST(menubar->getItemCount() == 0u);
}

BOOST_AUTO_TEST_CASE(SliderDestroyedByValue)
{
    auto slider = static_cast<Slider*>(create("TaharezLook/Slider"));
    destroyOn(*slider, Slider::EventValueChanged);
    slider->setCurrentValue(0.5f);
    BOOST_TEST(!d_window);
}

BOOST_AUTO_TEST_CASE(SliderDestroyedByInput)
{
    moveCursorOverWindow();
    destroyOn(*create("TaharezLook/Slider"), Window::EventMouseButtonDown);
    d_context.injectMouseButtonDown(MouseButton::Left);
    d_context.injectMouseButtonUp(MouseButton::Left);
    BOOST_TEST(!d_window);

    auto slider = static_cast<Slider*>(create("TaharezLook/Slider"));
    slider->activate();
    destroyOn(*slider, Window::EventScroll);
    d_context.injectMouseWheelChange(1.f);
    BOOST_TEST(!d_window);
}

//! The model outlives the views
struct ItemViewModel
{
    void addItems()
    {
        for (int i = 0; i < 30; ++i)
            d_model.addItem("Item");
    }

    StandardItemModel d_model;
};

struct ItemViewHandlersFixture : ItemViewModel, EventHandlersFixture
{
    //! Sets a model with items, so that the view shows its scrollbar later, when the items are drawn or searched
    void setFilledModel(ItemView& view)
    {
        view.setModel(nullptr);
        addItems();
        view.setModel(&d_model);
    }

    template <typename Test>
    void forEachView(Test test)
    {
        for (const char* type : {"TaharezLook/ListView", "TaharezLook/TreeView"})
        {
            BOOST_TEST_CONTEXT(type)
            {
                d_model.clear();
                auto view = static_cast<ItemView*>(create(type));
                view->setModel(&d_model);
                view->activate();
                test(*view);
                BOOST_TEST(!d_window);
                WindowManager::getSingleton().cleanDeadPool();
            }
        }
    }
};

BOOST_FIXTURE_TEST_CASE(ItemViewDestroyedByInput, ItemViewHandlersFixture)
{
    moveCursorOverWindow();
    forEachView([this](ItemView& view)
    {
        addItems();
        destroyOn(view, Window::EventMouseButtonDown);
        d_context.injectMouseButtonDown(MouseButton::Left);
        d_context.injectMouseButtonUp(MouseButton::Left);
    });
    forEachView([this](ItemView& view)
    {
        addItems();
        destroyOn(view, Window::EventKeyDown);
        d_context.injectKeyDown(Key::Scan::ArrowDown);
        d_context.injectKeyUp(Key::Scan::ArrowDown);
    });
    forEachView([this](ItemView& view)
    {
        addItems();
        destroyOn(view, Window::EventScroll);
        d_context.injectMouseWheelChange(1.f);
    });
}

BOOST_FIXTURE_TEST_CASE(ItemViewDestroyedByScrollbar, ItemViewHandlersFixture)
{
    forEachView([this](ItemView& view)
    {
        destroyOn(*view.getVertScrollbar(), Window::EventShown);
        addItems();
        d_context.draw();
    });
    forEachView([this](ItemView& view)
    {
        setFilledModel(view);
        destroyOn(*view.getVertScrollbar(), Window::EventShown);
        d_context.draw();
    });
    forEachView([this](ItemView& view)
    {
        setFilledModel(view);
        destroyOn(*view.getVertScrollbar(), Window::EventShown);
        view.indexAt(glm::vec2(50.f, 50.f));
    });
    forEachView([this](ItemView& view)
    {
        setFilledModel(view);
        destroyOn(*view.getVertScrollbar(), Window::EventShown);
        view.ensureIndexIsVisible(d_model.makeIndex(20, d_model.getRootIndex()));
    });
    forEachView([this](ItemView& view)
    {
        destroyOn(*view.getVertScrollbar(), Window::EventShown);
        view.setVertScrollbarDisplayMode(ScrollbarDisplayMode::Shown);
    });
}

BOOST_AUTO_TEST_CASE(MultiLineEditboxDestroyedByInput)
{
    moveCursorOverWindow();
    create("TaharezLook/MultiLineEditbox")->activate();
    destroyOn(*d_window, Window::EventScroll);
    d_context.injectMouseWheelChange(1.f);
    BOOST_TEST(!d_window);
}

BOOST_AUTO_TEST_CASE(MultiLineEditboxDestroyedByScrollbar)
{
    const String text("1\n2\n3\n4\n5\n6\n7\n8\n9\n10\n11\n12\n13\n14\n15");
    for (const bool isDrawn : {true, false})
    {
        auto editbox = static_cast<MultiLineEditbox*>(create("TaharezLook/MultiLineEditbox"));
        d_context.draw(); // hides the scrollbar
        destroyOn(*editbox->getVertScrollbar(), Window::EventShown);
        editbox->setText(text);
        if (isDrawn)
            d_context.draw();
        else
            editbox->ensureCaretIsVisible();
        BOOST_TEST(!d_window);
    }

    // The scrollbar is hidden again
    auto editbox = static_cast<MultiLineEditbox*>(create("TaharezLook/MultiLineEditbox"));
    editbox->setText(text);
    d_context.draw();
    BOOST_TEST_REQUIRE(editbox->getVertScrollbar()->isVisible());
    destroyOn(*editbox->getVertScrollbar(), Window::EventHidden);
    editbox->setText("");
    d_context.draw();
    BOOST_TEST(!d_window);
}

BOOST_AUTO_TEST_CASE(SiblingsDestroyedByInvalidation)
{
    Window* const parent = d_root->createChild("DefaultWindow");
    Window* const first = parent->createChild("DefaultWindow");
    create("DefaultWindow");
    parent->addChild(d_window);
    destroyOn(*first, Window::EventInvalidated);
    first->subscribeEvent(Window::EventInvalidated, [] { WindowManager::getSingleton().cleanDeadPool(); });

    parent->invalidate(true);
    BOOST_TEST(!d_window);
    BOOST_TEST(parent->getChildCount() == 1u);
}

BOOST_AUTO_TEST_SUITE_END()
