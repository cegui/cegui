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
#include "CEGUI/Window.h"
#include "CEGUI/WindowManager.h"
#include "TestContext.h"

#include <boost/test/unit_test.hpp>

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

BOOST_AUTO_TEST_SUITE_END()
