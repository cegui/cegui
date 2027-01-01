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
#include "CEGUI/WindowFactoryManager.h"
#include "CEGUI/falagard/WidgetLookManager.h"
#include "CEGUI/Window.h"
#include "CEGUI/WindowManager.h"
#include "TestContext.h"

#include <boost/test/unit_test.hpp>

#include <utility>

using namespace CEGUI;

BOOST_AUTO_TEST_SUITE(TooltipTests)

// For a cursor that is drawn by the operating system
BOOST_AUTO_TEST_CASE(IsPlacedNextToACursorWithoutAnImage)
{
    TestContext context(Sizef(800, 600));
    GUIContext& gui = context.d_context;

    CEGUI::Window* const root = WindowManager::getSingleton().createWindow("DefaultWindow");
    root->setSize(USize(cegui_reldim(1), cegui_reldim(1)));
    gui.setRootWindow(root);

    CEGUI::Window* const button = root->createChild("TaharezLook/Button");
    button->setSize(USize(cegui_reldim(1), cegui_reldim(1)));
    button->setTooltipText("tip");

    gui.setDefaultTooltipType("TaharezLook/Tooltip");
    gui.setCursorSize(20, 30);

    gui.injectMousePosition(100, 100);
    gui.injectTimePulse(gui.getTooltipHoverTime() + 0.1f);
    gui.injectTimePulse(0.1f);

    const CEGUI::Window* const tooltip = root->getChildAtIndex(1);
    BOOST_TEST(tooltip->getUnclippedOuterRect().get().left() == 120.f);
    BOOST_TEST(tooltip->getUnclippedOuterRect().get().top() == 130.f);
}

BOOST_AUTO_TEST_CASE(SourceDestroyedWhenShown)
{
    TestContext context(Sizef(800, 600));
    GUIContext& gui = context.d_context;
    CEGUI::Window* const root = WindowManager::getSingleton().createWindow("DefaultWindow");
    root->setSize(USize(cegui_reldim(1), cegui_reldim(1)));
    gui.setRootWindow(root);
    CEGUI::Window* button = root->createChild("TaharezLook/Button");
    button->setSize(USize(cegui_reldim(1), cegui_reldim(1)));
    button->setTooltipText("tip");
    gui.setDefaultTooltipType("TaharezLook/Tooltip");
    root->subscribeEvent(Element::EventChildAdded, [&button]
    {
        if (CEGUI::Window* const destroyed = std::exchange(button, nullptr))
            WindowManager::getSingleton().destroyWindow(destroyed);
    });

    gui.injectMousePosition(100, 100);
    gui.injectTimePulse(gui.getTooltipHoverTime() + 0.1f);
    BOOST_TEST(!button);
    BOOST_TEST(!gui.getTooltipObject("TaharezLook/Tooltip")->isVisible());
}

BOOST_AUTO_TEST_CASE(TextOfAnotherLookIsMeasured)
{
    WidgetLookManager::getSingleton().parseLookNFeelSpecificationFromString(R"(<Falagard version="7">
        <WidgetLook name="Test/Text">
            <NamedArea name="TextArea">
                <Area>
                    <Dim type="LeftEdge"><AbsoluteDim value="0" /></Dim>
                    <Dim type="TopEdge"><AbsoluteDim value="0" /></Dim>
                    <Dim type="Width"><UnifiedDim scale="1" type="Width" /></Dim>
                    <Dim type="Height"><UnifiedDim scale="1" type="Height" /></Dim>
                </Area>
            </NamedArea>
            <StateImagery name="Enabled">
                <Layer><Section look="TaharezLook/Tooltip" section="label" /></Layer>
            </StateImagery>
            <StateImagery name="Normal">
                <Layer><Section look="TaharezLook/TabButton" section="label" /></Layer>
            </StateImagery>
        </WidgetLook>
    </Falagard>)");
    WindowFactoryManager::getSingleton().addFalagardWindowMapping("Test/Tooltip", "CEGUI/Tooltip", "Test/Text", "Core/Tooltip");
    WindowFactoryManager::getSingleton().addFalagardWindowMapping("Test/TabButton", "CEGUI/TabButton", "Test/Text", "Core/TabButton");

    {
        TestContext context(Sizef(800, 600));
        CEGUI::Window* const tabControl = WindowManager::getSingleton().createWindow("TaharezLook/TabControl");
        context.d_context.setRootWindow(tabControl);
        for (CEGUI::Window* const window : {tabControl->createChild("Test/Tooltip"),
            tabControl->getChild("__auto_TabPane__Buttons")->createChild("Test/TabButton")})
        {
            window->setText("Short");
            const float width = window->getContentSize().d_width;
            BOOST_TEST(width > 0.f);
            window->setText("A much longer text");
            BOOST_TEST(window->getContentSize().d_width > width);
        }
    }

    WindowFactoryManager::getSingleton().removeFalagardWindowMapping("Test/Tooltip");
    WindowFactoryManager::getSingleton().removeFalagardWindowMapping("Test/TabButton");
    WidgetLookManager::getSingleton().eraseWidgetLook("Test/Text");
}

BOOST_AUTO_TEST_SUITE_END()
