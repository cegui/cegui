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

#include "CEGUI/FontManager.h"
#include "CEGUI/GUIContext.h"
#include "CEGUI/Renderer.h"
#include "CEGUI/System.h"
#include "CEGUI/Window.h"
#include "CEGUI/WindowManager.h"

#include <boost/test/unit_test.hpp>

#include <utility>

/*
 * Event handlers can remove, move and destroy the windows that are just being
 * added, attached, resized or drawn.
 */
struct WindowEventsFixture
{
    WindowEventsFixture() :
        d_context(CEGUI::System::getSingleton().createGUIContext(
            CEGUI::System::getSingleton().getRenderer()->getDefaultRenderTarget())),
        d_root(CEGUI::WindowManager::getSingleton().createWindow("DefaultWindow"))
    {
        CEGUI::System::getSingleton().notifyDisplaySizeChanged(CEGUI::Sizef(800.f, 600.f));
        d_context.setRootWindow(d_root);

        d_first = createButton(*d_root);
        d_second = createButton(*d_root);
        d_third = createButton(*d_root);
    }

    ~WindowEventsFixture()
    {
        CEGUI::WindowManager::getSingleton().destroyWindow(d_root);
        CEGUI::System::getSingleton().destroyGUIContext(d_context);
    }

    static CEGUI::Window* createButton(CEGUI::Window& parent)
    {
        CEGUI::Window* button = parent.createChild("TaharezLook/Button");
        button->setSize(CEGUI::USize(cegui_reldim(0.5f), cegui_reldim(0.5f)));
        button->setText("Text");
        return button;
    }

    static void destroy(CEGUI::Window*& window)
    {
        if (CEGUI::Window* const destroyed = std::exchange(window, nullptr))
            CEGUI::WindowManager::getSingleton().destroyWindow(destroyed);
    }

    CEGUI::GUIContext& d_context;
    CEGUI::Window* d_root;
    CEGUI::Window* d_first;
    CEGUI::Window* d_second;
    CEGUI::Window* d_third;
};

BOOST_FIXTURE_TEST_SUITE(WindowEvents, WindowEventsFixture)

BOOST_AUTO_TEST_CASE(DestroyedWhenLeavingOldParent)
{
    CEGUI::Window* child = createButton(*d_first);
    d_first->subscribeEvent(CEGUI::Window::EventChildRemoved, [&] { destroy(child); });

    d_second->addChild(child);
    BOOST_CHECK(!child);
    BOOST_CHECK_EQUAL(d_first->getChildCount(), 0);
    BOOST_CHECK_EQUAL(d_second->getChildCount(), 0);
}

BOOST_AUTO_TEST_CASE(MovedWhenLeavingOldParent)
{
    CEGUI::Window* child = createButton(*d_first);
    d_first->subscribeEvent(CEGUI::Window::EventChildRemoved, [&] { d_third->addChild(child); });

    d_second->addChild(child);
    BOOST_CHECK_EQUAL(child->getParent(), d_third);
    BOOST_CHECK_EQUAL(d_second->getChildCount(), 0);
    BOOST_CHECK_EQUAL(d_third->getChildCount(), 1);
}

BOOST_AUTO_TEST_CASE(NewParentDestroyedWhenLeavingOldParent)
{
    CEGUI::Window* child = createButton(*d_first);
    d_first->subscribeEvent(CEGUI::Window::EventChildRemoved, [&] { destroy(d_second); });

    d_second->addChild(child);
    BOOST_CHECK(!child->getParent());
    BOOST_CHECK(!child->getGUIContextPtr());
    CEGUI::WindowManager::getSingleton().destroyWindow(child);
}

BOOST_AUTO_TEST_CASE(RemovedByZOrderEventWhenAdded)
{
    CEGUI::Window* child = CEGUI::WindowManager::getSingleton().createWindow("TaharezLook/Button");
    child->subscribeEvent(CEGUI::Window::EventZOrderChanged, [&]
    {
        if (child->getParent())
            child->getParent()->removeChild(child);
    });

    int addedCount = 0;
    d_root->subscribeEvent(CEGUI::Window::EventChildAdded, [&] { ++addedCount; });

    d_root->addChild(child);
    BOOST_CHECK(!child->getParent());
    BOOST_CHECK(!child->getGUIContextPtr());
    BOOST_CHECK_EQUAL(addedCount, 0);
    CEGUI::WindowManager::getSingleton().destroyWindow(child);
}

BOOST_AUTO_TEST_CASE(DestroyedBySizedEventWhenAdded)
{
    CEGUI::Window* child = CEGUI::WindowManager::getSingleton().createWindow("TaharezLook/Button");
    child->setSize(CEGUI::USize(cegui_reldim(1.f), cegui_reldim(1.f)));
    child->subscribeEvent(CEGUI::Window::EventSized, [&] { destroy(child); });

    d_root->addChild(child);
    BOOST_CHECK(!child);
    BOOST_CHECK_EQUAL(d_root->getChildCount(), 3);
}

BOOST_AUTO_TEST_CASE(DestroyedBySizedEvent)
{
    d_first->subscribeEvent(CEGUI::Window::EventSized, [&] { destroy(d_first); });

    // The next sibling must not be skipped
    d_root->setSize(CEGUI::USize(cegui_absdim(400.f), cegui_absdim(300.f)));
    BOOST_CHECK_EQUAL(d_root->getChildCount(), 2);
    BOOST_CHECK_EQUAL(d_second->getPixelSize(), CEGUI::Sizef(200.f, 150.f));
    BOOST_CHECK_EQUAL(d_third->getPixelSize(), CEGUI::Sizef(200.f, 150.f));
}

BOOST_AUTO_TEST_CASE(DestroyedByFontEvent)
{
    int fontChangedCount = 0;
    d_first->subscribeEvent(CEGUI::Window::EventFontChanged, [&] { destroy(d_first); });
    d_second->subscribeEvent(CEGUI::Window::EventFontChanged, [&] { ++fontChangedCount; });

    CEGUI::FontManager::getSingleton().createFromFile("DejaVuSans-14.font");
    d_context.setDefaultFont("DejaVuSans-14");
    BOOST_CHECK_EQUAL(d_root->getChildCount(), 2);
    BOOST_CHECK_EQUAL(fontChangedCount, 1);
}

BOOST_AUTO_TEST_CASE(SiblingsDestroyedByDeactivationWhenRemoved)
{
    CEGUI::Window* const parent = createButton(*d_root);
    CEGUI::Window* const active = createButton(*parent);
    CEGUI::Window* sibling1 = createButton(*parent);
    CEGUI::Window* sibling2 = createButton(*parent);
    CEGUI::Window* const last = createButton(*parent);
    active->activate();
    BOOST_REQUIRE(active->isActive());
    active->subscribeEvent(CEGUI::Window::EventDeactivated, [&]
    {
        destroy(sibling1);
        destroy(sibling2);
    });

    d_root->removeChild(parent);
    BOOST_CHECK_EQUAL(parent->getChildCount(), 2);
    BOOST_CHECK(!last->getGUIContextPtr());
    CEGUI::WindowManager::getSingleton().destroyWindow(parent);
}

BOOST_AUTO_TEST_CASE(DestroyedWhenDrawn)
{
    d_first->subscribeEvent(CEGUI::Window::EventRenderingStarted, [&] { destroy(d_first); });
    d_second->subscribeEvent(CEGUI::Window::EventRenderingEnded, [&] { destroy(d_second); });

    d_context.draw();
    d_context.markAsDirty();
    d_context.draw();
    BOOST_CHECK_EQUAL(d_root->getChildCount(), 1);
}

BOOST_AUTO_TEST_CASE(RemovedWhenDrawn)
{
    d_first->subscribeEvent(CEGUI::Window::EventRenderingStarted, [&] { d_root->removeChild(d_first); });
    d_second->subscribeEvent(CEGUI::Window::EventRenderingEnded, [&] { d_root->removeChild(d_second); });

    d_context.draw();
    d_context.markAsDirty();
    d_context.draw();
    BOOST_CHECK_EQUAL(d_root->getChildCount(), 1);
    CEGUI::WindowManager::getSingleton().destroyWindow(d_first);
    CEGUI::WindowManager::getSingleton().destroyWindow(d_second);
}

BOOST_AUTO_TEST_CASE(SiblingsDestroyedWhenDrawn)
{
    d_first->subscribeEvent(CEGUI::Window::EventRenderingEnded, [&]
    {
        destroy(d_second);
        destroy(d_third);
    });

    d_context.draw();
    BOOST_CHECK_EQUAL(d_root->getChildCount(), 1);
}

BOOST_AUTO_TEST_CASE(SurfaceOwnerDestroyedWhenDrawn)
{
    d_first->setUsingAutoRenderingSurface(true);
    BOOST_REQUIRE(d_first->getRenderingSurface());
    createButton(*d_first)->subscribeEvent(CEGUI::Window::EventRenderingEnded, [&] { destroy(d_first); });

    d_context.draw();
    BOOST_CHECK(!d_first);
    BOOST_CHECK_EQUAL(d_root->getChildCount(), 2);
}

BOOST_AUTO_TEST_CASE(HiddenMenusFireEventsAndLoseTheFocus)
{
    for (const char* type : {"TaharezLook/Menubar", "TaharezLook/PopupMenu"})
    {
        CEGUI::Window* const menu = d_root->createChild(type);
        menu->show();
        int hiddenCount = 0;
        menu->subscribeEvent(CEGUI::Window::EventHidden, [&] { ++hiddenCount; });
        menu->activate();
        menu->captureInput();
        BOOST_REQUIRE(menu->isFocused());
        BOOST_REQUIRE_EQUAL(d_context.getInputCaptureWindow(), menu);

        menu->hide();
        BOOST_CHECK_EQUAL(hiddenCount, 1);
        BOOST_CHECK(!menu->isFocused());
        BOOST_CHECK(!d_context.getInputCaptureWindow());
    }
}

BOOST_AUTO_TEST_CASE(WindowCannotBecomeItsOwnAncestor)
{
    using namespace CEGUI;
    Window* const root = WindowManager::getSingleton().createWindow("DefaultWindow");
    Window* const oldParent = root->createChild("DefaultWindow", "old");
    Window* const newParent = root->createChild("DefaultWindow", "new");
    Window* const child = oldParent->createChild("DefaultWindow", "child");
    {
        // The handler moves the new parent into the child while the child changes its parent
        Event::ScopedConnection connection = oldParent->subscribeEvent(Window::EventChildRemoved,
            [=](const EventArgs&) { child->addChild(newParent); });
        newParent->addChild(child);
    }

    BOOST_TEST(newParent->getParent() == child);
    BOOST_TEST(!child->getParent());
    WindowManager::getSingleton().destroyWindow(child);
    WindowManager::getSingleton().destroyWindow(root);
}

BOOST_AUTO_TEST_SUITE_END()
