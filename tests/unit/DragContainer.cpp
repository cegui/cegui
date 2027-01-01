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
#include "CEGUI/widgets/DragContainer.h"

#include <boost/test/unit_test.hpp>

using namespace CEGUI;

struct DragContainerFixture : TestContext
{
    DragContainerFixture() :
        TestContext(Sizef(100.f, 100.f)),
        d_root(WindowManager::getSingleton().createWindow("DefaultWindow")),
        d_left(createChild("DefaultWindow", 0.f, 50.f)),
        d_right(createChild("DefaultWindow", 50.f, 50.f)),
        d_item(static_cast<DragContainer*>(createChild("DragContainer", 0.f, 10.f)))
    {
        d_context.setRootWindow(d_root);

        d_context.injectMousePosition(5.f, 5.f);
        d_context.injectMouseButtonDown(MouseButton::Left);
        d_context.injectMousePosition(30.f, 5.f);
        BOOST_TEST_REQUIRE(d_item->isBeingDragged());
        BOOST_TEST_REQUIRE(d_item->getCurrentDropTarget() == d_left);

        d_item->subscribeEvent(DragContainer::EventDragDropTargetChanged, [this]() { ++d_targetChangedCount; });
    }

    Window* createChild(const String& type, float x, float width)
    {
        Window* const child = d_root->createChild(type);
        child->setPosition(UVector2(cegui_absdim(x), cegui_absdim(0.f)));
        child->setSize(USize(cegui_absdim(width), cegui_absdim(50.f)));
        return child;
    }

    //! Destroys the window when the event is fired
    static void destroyOn(Window* sender, const String& event, Window* window)
    {
        sender->subscribeEvent(event, [window]() { WindowManager::getSingleton().destroyWindow(window); });
    }

    static bool isAlive(const Window* window) { return WindowManager::getSingleton().isAlive(window); }

    Window* d_root;
    Window* d_left;
    Window* d_right;
    DragContainer* d_item;
    int d_targetChangedCount = 0;
};

BOOST_FIXTURE_TEST_SUITE(DragContainerTests, DragContainerFixture)

BOOST_AUTO_TEST_CASE(ItemDestroyedByDrop)
{
    destroyOn(d_left, Window::EventDragDropItemDropped, d_item);
    d_context.injectMouseButtonUp(MouseButton::Left);
    BOOST_TEST(!isAlive(d_item));
    BOOST_TEST(!d_context.getInputCaptureWindow());
}

BOOST_AUTO_TEST_CASE(ItemDestroyedByLeavingTarget)
{
    int enterCount = 0;
    d_right->subscribeEvent(Window::EventDragDropItemEnters, [&]() { ++enterCount; });
    destroyOn(d_left, Window::EventDragDropItemLeaves, d_item);

    d_context.injectMousePosition(70.f, 5.f);
    BOOST_TEST(!isAlive(d_item));
    BOOST_TEST(enterCount == 0);
    BOOST_TEST(d_targetChangedCount == 0);

    // The new target should not keep a connection to the deleted item
    WindowManager::getSingleton().cleanDeadPool();
    WindowManager::getSingleton().destroyWindow(d_right);
}

BOOST_AUTO_TEST_CASE(ItemDestroyedByEnteringTarget)
{
    destroyOn(d_right, Window::EventDragDropItemEnters, d_item);
    d_context.injectMousePosition(70.f, 5.f);
    BOOST_TEST(!isAlive(d_item));
    BOOST_TEST(d_targetChangedCount == 0);
}

BOOST_AUTO_TEST_CASE(NewTargetDestroyedByLeavingTarget)
{
    destroyOn(d_left, Window::EventDragDropItemLeaves, d_right);
    d_context.injectMousePosition(70.f, 5.f);
    BOOST_TEST(d_item->isBeingDragged());
    BOOST_TEST(d_item->getCurrentDropTarget() != d_right);
}

BOOST_AUTO_TEST_CASE(TargetDestroyed)
{
    WindowManager::getSingleton().destroyWindow(d_left);
    BOOST_TEST(d_item->isBeingDragged());
    BOOST_TEST(d_item->getCurrentDropTarget() == d_root);
}

BOOST_AUTO_TEST_CASE(RootDestroyedAsTarget)
{
    d_context.injectMousePosition(70.f, 80.f);
    BOOST_TEST_REQUIRE(d_item->getCurrentDropTarget() == d_root);
    WindowManager::getSingleton().destroyWindow(d_root);
    BOOST_TEST(!isAlive(d_item));
    BOOST_TEST(d_targetChangedCount <= 2);
}

BOOST_AUTO_TEST_CASE(PickedUpItemFollowsTheCursor)
{
    d_context.injectMouseButtonUp(MouseButton::Left);
    BOOST_TEST_REQUIRE(!d_item->isBeingDragged());

    d_item->setPosition(UVector2(cegui_absdim(0.f), cegui_absdim(0.f)));
    d_item->setStickyModeEnabled(true);
    d_context.injectMousePosition(5.f, 5.f);
    d_context.injectMouseButtonDown(MouseButton::Left);
    d_context.injectMouseButtonUp(MouseButton::Left);
    BOOST_TEST_REQUIRE(d_item->isBeingDragged());

    d_context.injectMousePosition(70.f, 5.f);
    BOOST_TEST(d_item->getPosition().d_x.d_offset == 65.f);
    BOOST_TEST(d_item->getCurrentDropTarget() == d_right);

    d_context.injectMouseButtonDown(MouseButton::Left);
    d_context.injectMouseButtonUp(MouseButton::Left);
    BOOST_TEST(!d_item->isBeingDragged());
    BOOST_TEST(!d_context.getInputCaptureWindow());
}

BOOST_AUTO_TEST_CASE(ClickSentByCodePicksUp)
{
    d_context.injectMouseButtonUp(MouseButton::Left);
    d_item->setPosition(UVector2(cegui_absdim(0.f), cegui_absdim(0.f)));
    d_item->setStickyModeEnabled(true);
    d_context.injectMousePosition(5.f, 5.f);
    d_context.injectMouseButtonClick(MouseButton::Left);
    BOOST_TEST_REQUIRE(d_item->isBeingDragged());

    d_context.injectMousePosition(70.f, 5.f);
    BOOST_TEST(d_item->getCurrentDropTarget() == d_right);
}

BOOST_AUTO_TEST_CASE(AlphaIsRestoredIfTheParentAlphaChanged)
{
    BOOST_TEST(d_item->getAlpha() == d_item->getDragAlpha());
    d_root->setAlpha(0.8f);
    d_context.injectMouseButtonUp(MouseButton::Left);
    BOOST_TEST_REQUIRE(!d_item->isBeingDragged());
    BOOST_TEST(d_item->getAlpha() == 1.f);
}

BOOST_AUTO_TEST_CASE(AlphaIsRestoredIfTheDragAlphaChanged)
{
    d_item->setDragAlpha(0.3f);
    BOOST_TEST(d_item->getAlpha() == 0.3f);
    d_context.injectMouseButtonUp(MouseButton::Left);
    BOOST_TEST(d_item->getAlpha() == 1.f);
}

BOOST_AUTO_TEST_CASE(AlphaSetDuringTheDragIsUsedAfterwards)
{
    d_item->setAlpha(0.7f);
    BOOST_TEST(d_item->getAlpha() == d_item->getDragAlpha());
    d_context.injectMouseButtonUp(MouseButton::Left);
    BOOST_TEST(d_item->getAlpha() == 0.7f);
}

BOOST_AUTO_TEST_SUITE_END()
