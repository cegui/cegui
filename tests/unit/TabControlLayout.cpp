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

#include "CEGUI/CoordConverter.h"
#include "CEGUI/FontManager.h"
#include "CEGUI/GUIContext.h"
#include "CEGUI/Renderer.h"
#include "CEGUI/System.h"
#include "CEGUI/WindowManager.h"
#include "CEGUI/widgets/TabButton.h"
#include "CEGUI/widgets/TabControl.h"

#include <boost/test/unit_test.hpp>

#include <cmath>
#include <string>

struct TabControlLayoutFixture
{
    TabControlLayoutFixture() :
        d_context(CEGUI::System::getSingleton().createGUIContext(
            CEGUI::System::getSingleton().getRenderer()->getDefaultRenderTarget())),
        d_root(CEGUI::WindowManager::getSingleton().createWindow("DefaultWindow"))
    {
        CEGUI::System::getSingleton().notifyDisplaySizeChanged(CEGUI::Sizef(800.f, 600.f));
        d_context.setRootWindow(d_root);

        d_tabControl = static_cast<CEGUI::TabControl*>(d_root->createChild("TaharezLook/TabControl"));
        d_tabControl->setSize(CEGUI::USize(cegui_absdim(400.f), cegui_absdim(300.f)));
        d_tabControl->setTabHeight(cegui_absdim(30.f));
    }

    ~TabControlLayoutFixture()
    {
        CEGUI::WindowManager::getSingleton().destroyWindow(d_root);
        CEGUI::System::getSingleton().destroyGUIContext(d_context);
    }

    void addTabs(size_t count)
    {
        for (size_t i = 0; i < count; ++i)
            d_tabControl->createChild("DefaultWindow", "Tab" + std::to_string(i))->setText("Tab");
    }

    CEGUI::Window* getButtonPane() const
    {
        return d_tabControl->getChild(CEGUI::TabControl::TabButtonPaneName);
    }

    CEGUI::Window* getButton(size_t index) const
    {
        return getButtonPane()->getChildAtIndex(index);
    }

    float getButtonLeft(size_t index) const
    {
        return CEGUI::CoordConverter::asAbsolute(
            getButton(index)->getXPosition(), getButtonPane()->getPixelSize().d_width);
    }

    float getButtonRight(size_t index) const
    {
        return getButtonLeft(index) + getButton(index)->getPixelSize().d_width;
    }

    bool isScrollButtonVisible(const CEGUI::String& name) const
    {
        return d_tabControl->getChild(name)->isVisible();
    }

    CEGUI::GUIContext& d_context;
    CEGUI::Window* d_root;
    CEGUI::TabControl* d_tabControl;
};

BOOST_FIXTURE_TEST_SUITE(TabControlLayout, TabControlLayoutFixture)

BOOST_AUTO_TEST_CASE(RelativePaddingScrollButtons)
{
    d_tabControl->setTabTextPadding(cegui_reldim(0.1f));
    addTabs(6);

    // The buttons need more than the available 400 pixels
    BOOST_CHECK(getButtonRight(5) > 480.f);
    BOOST_CHECK(isScrollButtonVisible(CEGUI::TabControl::ButtonScrollRight));
    BOOST_CHECK(!isScrollButtonVisible(CEGUI::TabControl::ButtonScrollLeft));
    BOOST_CHECK(getButton(0)->isVisible());
    BOOST_CHECK(!getButton(5)->isVisible());
}

BOOST_AUTO_TEST_CASE(RelativePaddingMakeTabVisible)
{
    d_tabControl->setTabTextPadding(cegui_reldim(0.1f));
    addTabs(6);

    d_tabControl->makeTabVisibleAtIndex(5);
    BOOST_CHECK(getButton(5)->isVisible());
    BOOST_CHECK(getButtonLeft(5) > 0.f);
    BOOST_CHECK(getButtonRight(5) < 401.f);
    BOOST_CHECK(!getButton(0)->isVisible());
    BOOST_CHECK(isScrollButtonVisible(CEGUI::TabControl::ButtonScrollLeft));

    d_tabControl->makeTabVisibleAtIndex(0);
    BOOST_CHECK(getButton(0)->isVisible());
    BOOST_CHECK(getButtonLeft(0) > -1.f);
}

BOOST_AUTO_TEST_CASE(DragButtons)
{
    d_tabControl->setTabTextPadding(cegui_absdim(40.f));
    addTabs(6);

    d_context.injectMousePosition(200.f, 15.f);
    d_context.injectMouseButtonDown(CEGUI::MouseButton::Middle);
    BOOST_CHECK(std::abs(getButtonLeft(0)) < 1.f);

    d_context.injectMousePosition(170.f, 15.f);
    BOOST_CHECK(std::abs(getButtonLeft(0) + 30.f) < 1.f);

    d_context.injectMousePosition(180.f, 15.f);
    BOOST_CHECK(std::abs(getButtonLeft(0) + 20.f) < 1.f);

    d_context.injectMouseButtonUp(CEGUI::MouseButton::Middle);
    d_context.injectMousePosition(150.f, 15.f);
    BOOST_CHECK(std::abs(getButtonLeft(0) + 20.f) < 1.f);
}

BOOST_AUTO_TEST_CASE(DragEndsWhenCaptureIsLost)
{
    d_tabControl->setTabTextPadding(cegui_absdim(40.f));
    addTabs(6);

    int draggedCount = 0;
    for (size_t i = 0; i < d_tabControl->getTabCount(); ++i)
        getButton(i)->subscribeEvent(CEGUI::TabButton::EventDragged, [&draggedCount] { ++draggedCount; });

    d_context.injectMousePosition(200.f, 15.f);
    d_context.injectMouseButtonDown(CEGUI::MouseButton::Middle);
    BOOST_CHECK_EQUAL(draggedCount, 1);

    CEGUI::Window* const captureWindow = d_context.getInputCaptureWindow();
    BOOST_REQUIRE(captureWindow);
    captureWindow->releaseInput();

    d_context.injectMousePosition(190.f, 15.f);
    BOOST_CHECK_EQUAL(draggedCount, 1);
}

BOOST_AUTO_TEST_CASE(FontChanged)
{
    addTabs(2);

    int fontChangedCount = 0;
    d_tabControl->subscribeEvent(CEGUI::Window::EventFontChanged, [&fontChangedCount] { ++fontChangedCount; });

    CEGUI::Font* const font = CEGUI::FontManager::createFromFile("DejaVuSans-14.font").front();
    const float oldWidth = getButton(0)->getPixelSize().d_width;
    d_tabControl->setFont(font);

    BOOST_CHECK_EQUAL(fontChangedCount, 1);
    BOOST_CHECK_EQUAL(getButton(0)->getFont(), font);
    BOOST_CHECK(getButton(0)->getPixelSize().d_width != oldWidth);
    BOOST_CHECK(std::abs(getButtonLeft(1) - getButtonRight(0)) < 1.f);
}

BOOST_AUTO_TEST_CASE(AddTabWithoutFont)
{
    // A window outside of a GUI context has no default font
    auto* const tabControl = static_cast<CEGUI::TabControl*>(
        CEGUI::WindowManager::getSingleton().createWindow("TaharezLook/TabControl"));
    tabControl->createChild("DefaultWindow", "Tab")->setText("Tab");
    BOOST_CHECK_EQUAL(tabControl->getTabCount(), 1);

    // The default font of the context determines the tab height
    d_root->addChild(tabControl);
    BOOST_CHECK(tabControl->getTabHeight().d_offset > 8.f);

    const CEGUI::Window* const buttonPane = tabControl->getChild(CEGUI::TabControl::TabButtonPaneName);
    BOOST_CHECK(buttonPane->getPixelSize().d_height > 8.f);
    BOOST_CHECK(static_cast<const CEGUI::Window*>(buttonPane->getChildAtIndex(0))->getPixelSize().d_width > 10.f);
}

BOOST_AUTO_TEST_SUITE_END()
