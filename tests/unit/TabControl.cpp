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
#include "CEGUI/widgets/TabButton.h"
#include "CEGUI/widgets/TabControl.h"

#include <boost/test/unit_test.hpp>

#include <cmath>
#include <utility>

struct TabControlFixture : TestContext
{
    TabControlFixture() :
        TestContext(CEGUI::Sizef(800.f, 600.f)),
        d_root(CEGUI::WindowManager::getSingleton().createWindow("DefaultWindow"))
    {
        d_context.setRootWindow(d_root);

        d_tabControl = static_cast<CEGUI::TabControl*>(d_root->createChild("TaharezLook/TabControl"));
        d_tabControl->setSize(CEGUI::USize(cegui_reldim(1.f), cegui_reldim(1.f)));

        d_first = d_tabControl->createChild("DefaultWindow", "First");
        d_second = d_tabControl->createChild("DefaultWindow", "Second");
        d_third = d_tabControl->createChild("DefaultWindow", "Third");

        d_tabControl->subscribeEvent(CEGUI::TabControl::EventSelectionChanged, [this] { ++d_selectionChangedCount; });
    }

    static void destroy(CEGUI::Window*& window)
    {
        if (CEGUI::Window* const destroyed = std::exchange(window, nullptr))
            CEGUI::WindowManager::getSingleton().destroyWindow(destroyed);
    }

    // Only the contents of the selected tab are visible
    void checkSelected(const CEGUI::Window* selected)
    {
        BOOST_TEST(d_tabControl->getTabContentsAtIndex(d_tabControl->getSelectedTabIndex()) == selected);

        for (size_t i = 0; i < d_tabControl->getTabCount(); ++i)
        {
            CEGUI::Window* contents = d_tabControl->getTabContentsAtIndex(i);
            BOOST_TEST_REQUIRE(contents);
            BOOST_TEST(contents->isVisible() == (contents == selected));
            BOOST_TEST(d_tabControl->isTabContentsSelected(contents) == (contents == selected));
        }
    }

    CEGUI::Window* d_root;
    CEGUI::TabControl* d_tabControl;
    CEGUI::Window* d_first;
    CEGUI::Window* d_second;
    CEGUI::Window* d_third;
    int d_selectionChangedCount = 0;
};

BOOST_FIXTURE_TEST_SUITE(TabControlTests, TabControlFixture)

BOOST_AUTO_TEST_CASE(SelectTab)
{
    checkSelected(d_first);

    d_tabControl->setSelectedTab("Third");
    checkSelected(d_third);
    BOOST_TEST(d_selectionChangedCount == 1);

    d_tabControl->setSelectedTab("Third");
    BOOST_TEST(d_selectionChangedCount == 1);

    d_tabControl->setSelectedTabAtIndex(3);
    checkSelected(d_third);
    BOOST_TEST(d_selectionChangedCount == 1);
}

BOOST_AUTO_TEST_CASE(AddTabAtIndex)
{
    using namespace CEGUI;
    d_tabControl->setSelectedTab("Second");
    d_selectionChangedCount = 0;

    const auto add = [this](const String& name, size_t index)
    {
        Window* const contents = WindowManager::getSingleton().createWindow("DefaultWindow", name);
        d_tabControl->addTabAtIndex(contents, index);
        return contents;
    };
    BOOST_TEST(d_tabControl->getTabContentsAtIndex(0) == d_first);
    Window* const front = add("Front", 0);
    BOOST_TEST(d_tabControl->getTabContentsAtIndex(0) == front);
    Window* const middle = add("Middle", 2);
    BOOST_TEST(d_tabControl->getTabContentsAtIndex(2) == middle);
    Window* const end = add("End", 100);
    BOOST_TEST(d_tabControl->getTabContentsAtIndex(5) == end);
    BOOST_TEST(d_tabControl->getTabCount() == 6u);
    checkSelected(d_second);
    BOOST_TEST(d_selectionChangedCount == 0);

    d_tabControl->addTab(d_first);
    BOOST_TEST(d_tabControl->getTabCount() == 6u);
    checkSelected(d_second);

    // The buttons are placed in the same order
    float right = 0.f;
    for (size_t i = 0; i < d_tabControl->getTabCount(); ++i)
    {
        const Rectf area = d_tabControl->getButtonForTabContents(d_tabControl->getTabContentsAtIndex(i))->getUnclippedOuterRect().get();
        BOOST_TEST(area.left() >= right);
        right = area.right();
    }
}

BOOST_AUTO_TEST_CASE(MoveTab)
{
    const auto checkOrder = [this](const CEGUI::Window* a, const CEGUI::Window* b, const CEGUI::Window* c)
    {
        BOOST_TEST(d_tabControl->getTabContentsAtIndex(0) == a);
        BOOST_TEST(d_tabControl->getTabContentsAtIndex(1) == b);
        BOOST_TEST(d_tabControl->getTabContentsAtIndex(2) == c);
        BOOST_TEST(d_first->getParent()->getChildAtIndex(0) == a);
        BOOST_TEST(d_first->getParent()->getChildAtIndex(2) == c);
    };
    d_tabControl->moveTab(0, 1);
    checkOrder(d_second, d_first, d_third);
    d_tabControl->moveTab(0, 2);
    checkOrder(d_first, d_third, d_second);
    d_tabControl->moveTab("Second", 0);
    checkOrder(d_second, d_first, d_third);
    d_tabControl->moveTab(0, 100);
    checkOrder(d_first, d_third, d_second);
    d_tabControl->moveTab(1, 1);
    d_tabControl->moveTab(7, 0);
    checkOrder(d_first, d_third, d_second);
    BOOST_CHECK_THROW(d_tabControl->moveTab("Missing", 0), CEGUI::UnknownObjectException);

    checkSelected(d_first);
    BOOST_TEST(d_selectionChangedCount == 0);
}

BOOST_AUTO_TEST_CASE(SelectedTabIsSaved)
{
    using namespace CEGUI;
    WindowManager& windows = WindowManager::getSingleton();
    BOOST_TEST(d_tabControl->getProperty("SelectedTab") == "First");
    BOOST_TEST(d_tabControl->isPropertyDefault("SelectedTab"));
    BOOST_TEST((windows.getLayoutAsString(*d_tabControl).find("SelectedTab") == String::npos));

    d_tabControl->setProperty("SelectedTab", "Second");
    checkSelected(d_second);
    BOOST_TEST(!d_tabControl->isPropertyDefault("SelectedTab"));
    BOOST_TEST(d_tabControl->getPropertyDefault("SelectedTab") == "First");

    auto copy = static_cast<TabControl*>(windows.loadLayoutFromString(windows.getLayoutAsString(*d_tabControl)));
    BOOST_TEST(copy->getTabCount() == 3u);
    BOOST_TEST(copy->getProperty("SelectedTab") == "Second");
    BOOST_TEST(copy->getSelectedTabIndex() == 1u);

    // A tab that does not exist yet is selected when it is added, except if another one was selected before
    copy->setProperty("SelectedTab", "Later");
    BOOST_TEST(copy->getSelectedTabIndex() == 1u);
    copy->createChild("DefaultWindow", "Later");
    BOOST_TEST(copy->getSelectedTabIndex() == 3u);
    copy->setProperty("SelectedTab", "Last");
    copy->setSelectedTab("First");
    copy->createChild("DefaultWindow", "Last");
    BOOST_TEST(copy->getSelectedTabIndex() == 0u);
    windows.destroyWindow(copy);

    auto empty = static_cast<TabControl*>(windows.createWindow("TaharezLook/TabControl"));
    BOOST_TEST(empty->getProperty("SelectedTab") == "");
    BOOST_TEST(empty->isPropertyDefault("SelectedTab"));
    windows.destroyWindow(empty);
}

BOOST_AUTO_TEST_CASE(ContentsDestroyed)
{
    d_tabControl->setSelectedTab("Second");

    destroy(d_second);
    BOOST_TEST(d_tabControl->getTabCount() == 2);
    checkSelected(d_third);

    destroy(d_third);
    checkSelected(d_first);

    destroy(d_first);
    BOOST_TEST(d_tabControl->getTabCount() == 0);
    BOOST_TEST(!d_tabControl->getTabContentsAtIndex(0));
}

BOOST_AUTO_TEST_CASE(ButtonCanNotBeCreated)
{
    CEGUI::WindowManager& windows = CEGUI::WindowManager::getSingleton();
    d_tabControl->setProperty("TabButtonType", "Missing");
    CEGUI::Window* const window = windows.createWindow("DefaultWindow");
    BOOST_CHECK_THROW(d_tabControl->addTab(window), CEGUI::UnknownObjectException);

    BOOST_TEST(!window->getParent());
    BOOST_TEST(d_tabControl->getTabCount() == 3u);
    BOOST_TEST(!windows.getLayoutAsString(*d_root).empty());
    windows.destroyWindow(window);
}

BOOST_AUTO_TEST_CASE(ContentsMoved)
{
    d_root->addChild(d_first);
    BOOST_TEST(d_first->getParent() == d_root);
    BOOST_TEST(d_tabControl->getTabCount() == 2);
    checkSelected(d_second);

    d_tabControl->addChild(d_first);
    BOOST_TEST(d_tabControl->getTabCount() == 3);
    checkSelected(d_second);
}

BOOST_AUTO_TEST_CASE(ContentsRenamed)
{
    CEGUI::TabButton* const button = d_tabControl->getButtonForTabContents(d_first);
    d_first->setName("Renamed");
    d_first->setText("Text");
    BOOST_TEST(button->getText() == "Text");

    // The old name is free again
    CEGUI::Window* const added = d_tabControl->createChild("DefaultWindow", "First");
    BOOST_TEST(d_tabControl->getTabCount() == 4);

    d_tabControl->removeTab("Renamed");
    BOOST_TEST(d_tabControl->getTabCount() == 3);
    BOOST_TEST(d_tabControl->getTabContentsAtIndex(2) == added);
    checkSelected(d_second);
    CEGUI::WindowManager::getSingleton().destroyWindow(d_first);
}

BOOST_AUTO_TEST_CASE(NameAlreadyUsed)
{
    CEGUI::Window* const duplicate = CEGUI::WindowManager::getSingleton().createWindow("DefaultWindow", "First");
    BOOST_CHECK_THROW(d_tabControl->addTab(duplicate), CEGUI::AlreadyExistsException);
    CEGUI::WindowManager::getSingleton().destroyWindow(duplicate);

    BOOST_TEST(!d_tabControl->getTabContentsAtIndex(3));
    d_tabControl->setSelectedTab("Second");
    checkSelected(d_second);
}

BOOST_AUTO_TEST_CASE(ButtonTypeIsNoButton)
{
    d_tabControl->setProperty("TabButtonType", "TaharezLook/StaticText");
    CEGUI::Window* const window = CEGUI::WindowManager::getSingleton().createWindow("DefaultWindow");
    BOOST_CHECK_THROW(d_tabControl->addTab(window), CEGUI::InvalidRequestException);
    CEGUI::WindowManager::getSingleton().destroyWindow(window);
}

// WindowManager::destroyAllWindows() destroys the buttons before the tabs
BOOST_AUTO_TEST_CASE(ButtonDestroyedFirst)
{
    CEGUI::WindowManager& windows = CEGUI::WindowManager::getSingleton();
    windows.destroyWindow(d_tabControl->getChild("__auto_TabPane__Buttons/__auto_btnSecond"));
    windows.cleanDeadPool();
    BOOST_TEST(d_tabControl->getTabCount() == 2u);

    destroy(d_second);
    destroy(d_first);
    BOOST_TEST(d_tabControl->getTabCount() == 1u);
    checkSelected(d_third);
}

BOOST_AUTO_TEST_CASE(SelectedTabRemovedWhileHidden)
{
    d_tabControl->hide();
    d_tabControl->removeTab("First");
    checkSelected(d_second);
    CEGUI::WindowManager::getSingleton().destroyWindow(d_first);
}

BOOST_AUTO_TEST_CASE(OldTabDestroyedWhenHidden)
{
    d_first->subscribeEvent(CEGUI::Window::EventHidden, [&] { destroy(d_first); });

    d_tabControl->setSelectedTab("Second");
    BOOST_TEST(d_tabControl->getTabCount() == 2);
    checkSelected(d_second);
    BOOST_TEST(d_selectionChangedCount == 1);
}

BOOST_AUTO_TEST_CASE(NewTabDestroyedWhenSelected)
{
    d_first->subscribeEvent(CEGUI::Window::EventHidden, [&] { destroy(d_second); });

    d_tabControl->setSelectedTab("Second");
    BOOST_TEST(d_tabControl->getTabCount() == 2);
    checkSelected(d_third);
}

BOOST_AUTO_TEST_CASE(OtherTabSelectedByHandler)
{
    d_second->subscribeEvent(CEGUI::Window::EventShown, [&] { d_tabControl->setSelectedTab("Third"); });

    d_tabControl->setSelectedTab("Second");
    checkSelected(d_third);
}

BOOST_AUTO_TEST_CASE(DestroyedBySelection)
{
    d_first->subscribeEvent(CEGUI::Window::EventHidden, [&]
    {
        CEGUI::WindowManager::getSingleton().destroyWindow(d_tabControl);
    });

    d_tabControl->setSelectedTab("Second");
    BOOST_TEST(d_root->getChildCount() == 0);
}

BOOST_AUTO_TEST_CASE(RemovedByHandlerWhenAdded)
{
    CEGUI::Window* const pane = d_tabControl->getChild("__auto_TabPane__");
    CEGUI::Window* const added = CEGUI::WindowManager::getSingleton().createWindow("DefaultWindow", "Added");
    pane->subscribeEvent(CEGUI::Window::EventChildAdded, [&] { pane->removeChild(added); });

    d_tabControl->addTab(added);
    BOOST_TEST(d_tabControl->getTabCount() == 3);
    BOOST_TEST(!d_tabControl->getTabContentsAtIndex(3));
    checkSelected(d_first);
    CEGUI::WindowManager::getSingleton().destroyWindow(added);
}

BOOST_AUTO_TEST_CASE(TabButtonsHaveNoGaps)
{
    d_tabControl->setTabTextPadding(CEGUI::UDim(0.f, 14.f));
    for (const char* label : {"Game", "Video", "Audio", "Controls"})
        d_tabControl->createChild("DefaultWindow", label)->setText(label);

    const CEGUI::Window* const pane = d_tabControl->getChild("__auto_TabPane__Buttons");
    for (const char* label : {"Game", "Video", "Audio", "Controls"})
    {
        const CEGUI::Window* const button = pane->getChild(CEGUI::String("__auto_btn") + label);
        const CEGUI::Window* const previous = pane->getChildAtIndex(pane->getChildIndex(button) - 1);
        const CEGUI::Rectf area = button->getUnclippedOuterRect().get();
        BOOST_TEST(area.left() == previous->getUnclippedOuterRect().get().right());
        BOOST_TEST(area.left() == std::round(area.left()));
    }
}

BOOST_AUTO_TEST_SUITE_END()
