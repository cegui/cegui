/***************************************************************************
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
#include "CEGUI/widgets/Menubar.h"
#include "CEGUI/widgets/MenuItem.h"
#include "CEGUI/widgets/PopupMenu.h"

#include <boost/test/unit_test.hpp>
#include <vector>

using namespace CEGUI;

struct MenuBaseFixture : TestContext
{
    MenuBaseFixture() : TestContext(Sizef(800.f, 600.f))
    {
        d_context.setRootWindow(d_menubar);
        for (MenuItem*& item : d_items)
        {
            item = static_cast<MenuItem*>(WindowManager::getSingleton().createWindow("TaharezLook/MenuItem"));
            item->addChild(WindowManager::getSingleton().createWindow("TaharezLook/PopupMenu"));
            d_menubar->addItem(item);
        }
    }

    Menubar* const d_menubar = static_cast<Menubar*>(
        WindowManager::getSingleton().createWindow("TaharezLook/Menubar"));
    MenuItem* d_items[2] = {};
};

BOOST_FIXTURE_TEST_SUITE(MenuBaseTests, MenuBaseFixture)

BOOST_AUTO_TEST_CASE(ClosingOneOfMultiplePopups)
{
    d_menubar->setAllowMultiplePopups(true);
    for (MenuItem* const item : d_items)
        item->openPopupMenu();
    BOOST_TEST(d_items[0]->getPopupMenu()->isVisible());
    BOOST_TEST(d_items[1]->getPopupMenu()->isVisible());

    d_items[0]->closePopupMenu();
    BOOST_TEST(!d_items[0]->isOpened());
    BOOST_TEST(!d_items[0]->getPopupMenu()->isVisible());
    BOOST_TEST(d_items[1]->getPopupMenu()->isVisible());
}

BOOST_AUTO_TEST_CASE(OnlyOpenPopupsSendTheClosedEvent)
{
    d_menubar->setAllowMultiplePopups(true);
    d_items[0]->openPopupMenu();
    std::vector<const Window*> closedPopups;
    d_menubar->subscribeEvent(MenuBase::EventPopupClosed, [&](const EventArgs& args)
    {
        closedPopups.push_back(static_cast<const WindowEventArgs&>(args).window);
        return true;
    });

    d_menubar->setAllowMultiplePopups(false); // closes all popups
    BOOST_TEST_REQUIRE(closedPopups.size() == 1u);
    BOOST_TEST(closedPopups[0] == d_items[0]->getPopupMenu());
}

BOOST_AUTO_TEST_SUITE_END()
