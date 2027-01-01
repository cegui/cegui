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
#include "CEGUI/widgets/Menubar.h"
#include "CEGUI/widgets/MenuItem.h"
#include "CEGUI/widgets/PopupMenu.h"
#include "CEGUI/FontManager.h"
#include "CEGUI/text/Font.h"

#include <boost/test/unit_test.hpp>

using namespace CEGUI;

struct ItemListBaseFixture : TestContext
{
    ItemListBaseFixture() : TestContext(Sizef(800.f, 600.f))
    {
        d_context.setRootWindow(d_root);
        for (int i = 0; i < 3; ++i)
            d_first->addItem(createItem());
        d_second->addItem(createItem());
        d_second->addItem(createItem());
    }

    static MenuItem* createItem()
    {
        return static_cast<MenuItem*>(WindowManager::getSingleton().createWindow("TaharezLook/MenuItem"));
    }

    Window* const d_root = WindowManager::getSingleton().createWindow("DefaultWindow");
    Menubar* const d_first = static_cast<Menubar*>(d_root->createChild("TaharezLook/Menubar"));
    Menubar* const d_second = static_cast<Menubar*>(d_root->createChild("TaharezLook/Menubar"));
};

BOOST_FIXTURE_TEST_SUITE(ItemListBaseTests, ItemListBaseFixture)

BOOST_AUTO_TEST_CASE(AddItemOfAnotherList)
{
    ItemEntry* const item = d_first->getItemFromIndex(0);
    d_second->addItem(item);
    BOOST_TEST(d_first->getItemCount() == 2u);
    BOOST_TEST(d_second->getItemCount() == 3u);
    BOOST_TEST(d_second->getItemIndex(item) == 2u);
    BOOST_TEST(d_second->isItemInList(item));

    d_second->removeItem(item);
    BOOST_TEST(d_second->getItemCount() == 2u);
}

BOOST_AUTO_TEST_CASE(InsertItemOfAnotherList)
{
    ItemEntry* const item = d_first->getItemFromIndex(0);
    d_second->insertItem(item, d_second->getItemFromIndex(1));
    BOOST_TEST(d_first->getItemCount() == 2u);
    BOOST_TEST(d_second->getItemCount() == 3u);
    BOOST_TEST(d_second->getItemIndex(item) == 1u);
    BOOST_TEST(d_second->isItemInList(item));
}

BOOST_AUTO_TEST_CASE(InsertNewItems)
{
    MenuItem* const first = createItem();
    d_first->insertItem(first, nullptr);
    BOOST_TEST(d_first->getItemIndex(first) == 0u);

    MenuItem* const third = createItem();
    d_first->insertItem(third, d_first->getItemFromIndex(2));
    BOOST_TEST(d_first->getItemIndex(third) == 2u);
    BOOST_TEST(d_first->getItemCount() == 5u);

    MenuItem* const unused = createItem();
    BOOST_CHECK_THROW(d_first->insertItem(unused, d_second->getItemFromIndex(0)), InvalidRequestException);
    WindowManager::getSingleton().destroyWindow(unused);
}

BOOST_AUTO_TEST_CASE(NullIsNotInTheList)
{
    BOOST_TEST(!d_first->isItemInList(nullptr));
}

BOOST_AUTO_TEST_CASE(PopupMenuMovedToAnotherParent)
{
    auto item = static_cast<MenuItem*>(d_first->getItemFromIndex(0));
    Window* const popup = item->createChild("TaharezLook/PopupMenu");
    item->openPopupMenu();
    BOOST_TEST(item->isOpened());

    d_root->addChild(popup);
    BOOST_TEST_REQUIRE(!item->getPopupMenu());
    BOOST_TEST(!item->isOpened());

    WindowManager::getSingleton().destroyWindow(popup);
    WindowManager::getSingleton().cleanDeadPool();
    int closedCount = 0;
    const Event::ScopedConnection connection = d_first->subscribeEvent(MenuBase::EventPopupClosed, [&closedCount]() { ++closedCount; });
    d_first->changePopupMenuItem(nullptr);
    item->openPopupMenu();
    BOOST_TEST(closedCount == 0);
    BOOST_TEST(!item->isOpened());
}

BOOST_AUTO_TEST_CASE(FontSizeChange)
{
    Font& font = FontManager::getSingleton().createFreeTypeFont(
        "MenuFont", 10.f, FontSizeUnit::Pixels, true, "DejaVuSans.ttf");
    d_context.setDefaultFont(&font);

    auto popup = static_cast<PopupMenu*>(d_root->createChild("TaharezLook/PopupMenu"));
    popup->setAutoResizeEnabled(true);
    popup->createChild("TaharezLook/MenuItem")->setText("Text");
    const Sizef oldSize = popup->getPixelSize();

    // This item keeps its size because it is not in a menu
    Window* const item = d_root->createChild("TaharezLook/MenuItem");
    int redraws = 0;
    const Event::ScopedConnection connection = item->subscribeEvent(Window::EventInvalidated, [&redraws]() { ++redraws; });

    font.setProperty("Size", "30");
    BOOST_TEST(popup->getPixelSize().d_width > oldSize.d_width);
    BOOST_TEST(popup->getPixelSize().d_height > oldSize.d_height);
    BOOST_TEST(redraws > 0);

    d_context.setDefaultFont(nullptr);
    FontManager::getSingleton().destroy(font);
}

BOOST_AUTO_TEST_CASE(PopupMenusOpenedByMouse)
{
    d_second->hide(); // It covers the first menu bar
    d_first->setSize(USize(cegui_absdim(600.f), cegui_absdim(40.f)));
    MenuItem* items[2];
    for (int i = 0; i < 2; ++i)
    {
        items[i] = static_cast<MenuItem*>(d_first->getItemFromIndex(i));
        items[i]->setText("Item");
        items[i]->createChild("TaharezLook/PopupMenu")->createChild("TaharezLook/MenuItem")->setText("Child");
    }
    const auto moveTo = [this](const Window& window)
    {
        const Rectf area = window.getUnclippedOuterRect().get();
        d_context.injectMousePosition((area.left() + area.right()) * 0.5f, (area.top() + area.bottom()) * 0.5f);
    };
    const auto click = [this]()
    {
        d_context.injectMouseButtonDown(MouseButton::Left);
        d_context.injectMouseButtonUp(MouseButton::Left);
    };

    moveTo(*items[0]);
    BOOST_TEST(items[0]->isHovering());
    BOOST_TEST(!items[0]->isOpened());
    click();
    BOOST_TEST(items[0]->isOpened());

    // An open menu follows the cursor
    moveTo(*items[1]);
    BOOST_TEST(!items[0]->isOpened());
    BOOST_TEST(items[1]->isOpened());
    click();
    BOOST_TEST(!items[1]->isOpened());

    // A click on an item without a popup menu closes the menu
    click();
    moveTo(*items[1]->getPopupMenu()->getChildAtIndex(0));
    int clicks = 0;
    const Event::ScopedConnection connection =
        items[1]->getPopupMenu()->getChildAtIndex(0)->subscribeEvent(MenuItem::EventClicked, [&clicks]() { ++clicks; });
    click();
    BOOST_TEST(clicks == 1);
    BOOST_TEST(!items[1]->isOpened());
}

BOOST_AUTO_TEST_SUITE_END()
