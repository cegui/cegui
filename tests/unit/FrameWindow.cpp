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
#include "CEGUI/FontManager.h"
#include "CEGUI/text/Font.h"
#include "CEGUI/widgets/FrameWindow.h"
#include "CEGUI/widgets/Titlebar.h"

#include <boost/test/unit_test.hpp>

struct FrameWindowFixture : TestContext
{
    FrameWindowFixture() :
        TestContext(CEGUI::Sizef(800.f, 600.f)),
        d_root(CEGUI::WindowManager::getSingleton().createWindow("DefaultWindow"))
    {
        d_context.setRootWindow(d_root);

        d_window = createFrameWindow(100.f);
        d_window->subscribeEvent(CEGUI::FrameWindow::EventDragSizingStarted, [this]() { ++d_sizingStartedCount; });
        d_window->subscribeEvent(CEGUI::FrameWindow::EventDragSizingEnded, [this]() { ++d_sizingEndedCount; });
    }

    CEGUI::FrameWindow* createFrameWindow(float position)
    {
        auto window = static_cast<CEGUI::FrameWindow*>(d_root->createChild("TaharezLook/FrameWindow"));
        window->setPosition(CEGUI::UVector2(cegui_absdim(position), cegui_absdim(position)));
        window->setSize(CEGUI::USize(cegui_absdim(300.f), cegui_absdim(200.f)));
        return window;
    }

    void click(const glm::vec2& position)
    {
        d_context.injectMousePosition(position.x, position.y);
        d_context.injectMouseButtonDown(CEGUI::MouseButton::Left);
        d_context.injectMouseButtonUp(CEGUI::MouseButton::Left);
    }

    CEGUI::Window* d_root;
    CEGUI::FrameWindow* d_window;
    int d_sizingStartedCount = 0;
    int d_sizingEndedCount = 0;
};

BOOST_FIXTURE_TEST_SUITE(FrameWindowTests, FrameWindowFixture)

BOOST_AUTO_TEST_CASE(ContentsFollowFrameAndTitleBar)
{
    CEGUI::Window* content = d_window->createChild("DefaultWindow");
    content->setSize(CEGUI::USize(cegui_reldim(1.f), cegui_reldim(1.f)));
    const CEGUI::Rectf area = content->getUnclippedOuterRect().get();

    d_window->setTitleBarEnabled(false);
    const CEGUI::Rectf areaWithoutTitleBar = content->getUnclippedOuterRect().get();
    BOOST_TEST(areaWithoutTitleBar.top() < area.top());
    BOOST_TEST(content->getPixelSize().d_height > area.getHeight());

    d_window->setFrameEnabled(false);
    BOOST_TEST(content->getUnclippedOuterRect().get().left() < areaWithoutTitleBar.left());
    BOOST_TEST(content->getPixelSize().d_width > areaWithoutTitleBar.getWidth());

    d_window->setFrameEnabled(true);
    d_window->setTitleBarEnabled(true);
    BOOST_TEST(content->getUnclippedOuterRect().get() == area);
}

BOOST_AUTO_TEST_CASE(SizingAtTitleBarOfWindowInBackground)
{
    createFrameWindow(150.f)->activate();
    BOOST_TEST_REQUIRE(!d_window->isInFront());

    const glm::vec2 position = d_window->getTitlebar()->getUnclippedOuterRect().get().getPosition();
    click(position + glm::vec2(30.f, 1.f));
    BOOST_TEST(d_window->isInFront());
    BOOST_TEST(d_sizingStartedCount == 1);
    BOOST_TEST(d_sizingEndedCount == 1);
}

BOOST_AUTO_TEST_CASE(NoSizingEventWithoutSizing)
{
    d_window->activate();
    BOOST_TEST_REQUIRE(d_window->captureInput());
    d_window->releaseInput();
    BOOST_TEST(d_sizingStartedCount == 0);
    BOOST_TEST(d_sizingEndedCount == 0);
}

BOOST_AUTO_TEST_CASE(CaptionColourOfANestedFrameWindowIsSaved)
{
    using namespace CEGUI;
    WindowManager& windows = WindowManager::getSingleton();
    Window* const outer = windows.createWindow("TaharezLook/FrameWindow");
    outer->createChild("TaharezLook/FrameWindow", "inner")->setProperty("CaptionColour", "ff112233");

    Window* const copy = windows.loadLayoutFromString(windows.getLayoutAsString(*outer));
    BOOST_TEST(copy->getChild("inner")->getProperty("CaptionColour") == "ff112233");
    windows.destroyWindow(copy);
    windows.destroyWindow(outer);
}

BOOST_AUTO_TEST_CASE(RemovedByTheCursorMoveEvent)
{
    d_window->subscribeEvent(CEGUI::Window::EventCursorMove, [this]() { d_root->removeChild(d_window); });
    BOOST_CHECK_NO_THROW(d_context.injectMousePosition(250.f, 200.f));
    BOOST_TEST(!d_window->getParent());
    CEGUI::WindowManager::getSingleton().destroyWindow(d_window);
}

BOOST_AUTO_TEST_CASE(TitleBarUsesTheFontOfTheFrame)
{
    using namespace CEGUI;
    FontManager& fonts = FontManager::getSingleton();
    Font* const small = &fonts.createFreeTypeFont("TitleBarTestSmall", 8.f, FontSizeUnit::Points, true, "DejaVuSans.ttf");
    Font* const large = &fonts.createFreeTypeFont("TitleBarTestLarge", 30.f, FontSizeUnit::Points, true, "DejaVuSans.ttf");

    Titlebar* const titlebar = d_window->getTitlebar();
    BOOST_TEST(titlebar->getEffectiveFont() == d_context.getDefaultFont());

    d_window->setFont(small);
    BOOST_TEST(titlebar->getEffectiveFont() == small);
    BOOST_TEST(!titlebar->getFont());
    const float height = titlebar->getPixelSize().d_height;

    int changedCount = 0;
    Event::ScopedConnection connection = titlebar->subscribeEvent(Window::EventFontChanged, [&changedCount]() { ++changedCount; });
    d_window->setFont(large);
    BOOST_TEST(changedCount == 1);
    BOOST_TEST(titlebar->getPixelSize().d_height > height);

    titlebar->setFont(small);
    changedCount = 0;
    d_window->setFont(nullptr);
    BOOST_TEST(titlebar->getEffectiveFont() == small);
    BOOST_TEST(changedCount == 0);
    titlebar->setFont(nullptr);
    BOOST_TEST(titlebar->getEffectiveFont() == d_context.getDefaultFont());

    auto detached = static_cast<FrameWindow*>(WindowManager::getSingleton().createWindow("TaharezLook/FrameWindow"));
    detached->setFont(large);
    BOOST_TEST(detached->getTitlebar()->getEffectiveFont() == large);
    WindowManager::getSingleton().destroyWindow(detached);

    fonts.destroy(*small);
    fonts.destroy(*large);
}

BOOST_AUTO_TEST_SUITE_END()
