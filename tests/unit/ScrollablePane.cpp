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
#include "CEGUI/widgets/ScrollablePane.h"
#include "CEGUI/widgets/Scrollbar.h"
#include "CEGUI/widgets/ScrolledContainer.h"

#include <boost/test/unit_test.hpp>

using namespace CEGUI;

struct ScrollablePaneFixture : TestContext
{
    ScrollablePaneFixture() : TestContext(Sizef(800.f, 600.f))
    {
        d_pane->setSize(USize(cegui_absdim(200.f), cegui_absdim(200.f)));
        d_context.setRootWindow(d_pane);
        d_child->setArea(cegui_absdim(0.f), cegui_absdim(0.f), cegui_absdim(50.f), cegui_absdim(50.f));
    }

    ScrollablePane* const d_pane = static_cast<ScrollablePane*>(
        WindowManager::getSingleton().createWindow("TaharezLook/ScrollablePane"));
    Window* const d_child = d_pane->createChild("DefaultWindow");
};

BOOST_FIXTURE_TEST_SUITE(ScrollablePaneTests, ScrollablePaneFixture)

BOOST_AUTO_TEST_CASE(ContentContainsAlignedChildren)
{
    const Sizef view = d_pane->getViewableArea().getSize();
    d_child->setHorizontalAlignment(HorizontalAlignment::Right);
    d_child->setVerticalAlignment(VerticalAlignment::Bottom);

    // The child reaches over the right and bottom border
    d_child->setPosition(UVector2(cegui_absdim(20.f), cegui_absdim(30.f)));
    const Rectf area = d_pane->getContentPane()->getChildExtentsArea();
    BOOST_TEST(area.right() >= d_pane->getViewableArea().getWidth() + 20.f);
    BOOST_TEST(area.bottom() >= d_pane->getViewableArea().getHeight() + 30.f);
    BOOST_TEST(area.right() <= view.d_width + 20.f);
    BOOST_TEST(area.bottom() <= view.d_height + 30.f);
    BOOST_TEST(d_pane->getHorzScrollbar()->isVisible());
    BOOST_TEST(d_pane->getVertScrollbar()->isVisible());
}

BOOST_AUTO_TEST_CASE(ContentFollowsItsOffset)
{
    // The content reaches from the left border of the child to 0, so its size stays the same
    d_child->setSize(USize(cegui_absdim(100.f), cegui_absdim(100.f)));
    for (const float pos : {-20.f, -30.f, -10.f})
    {
        d_child->setPosition(UVector2(cegui_absdim(pos), cegui_absdim(pos)));
        BOOST_TEST(d_pane->getContentPane()->getPixelSize().d_width == 100.f);
        BOOST_TEST(d_pane->getContentPane()->getXPosition().d_offset == -pos);
        BOOST_TEST(d_pane->getContentPane()->getYPosition().d_offset == -pos);
    }
}

BOOST_AUTO_TEST_CASE(HiddenChildrenDoNotExtendTheContent)
{
    Window* const large = d_pane->createChild("DefaultWindow");
    large->setSize(USize(cegui_absdim(100.f), cegui_absdim(500.f)));
    BOOST_TEST(d_pane->getVertScrollbar()->isVisible());

    large->hide();
    BOOST_TEST(d_pane->getContentPane()->getPixelSize().d_height == 50.f);
    BOOST_TEST(!d_pane->getVertScrollbar()->isVisible());

    large->show();
    BOOST_TEST(d_pane->getContentPane()->getPixelSize().d_height == 500.f);
    BOOST_TEST(d_pane->getVertScrollbar()->isVisible());
}

// The size of the child decides if scrollbars are needed, and they change its size
BOOST_AUTO_TEST_CASE(ContentOfALoadedLayoutFollowsTheVisibleArea)
{
    const auto check = [](const ScrollablePane& pane)
    {
        const Sizef view = pane.getViewableArea().getSize();
        const ScrolledContainer* const content = pane.getContentPane();
        BOOST_TEST(pane.getVertScrollbar()->isVisible());
        BOOST_TEST(content->getChildAtIndex(0)->getPixelSize().d_width == std::round(0.04f * view.d_width + 169.4f));
        BOOST_TEST(content->getPixelSize().d_width == content->getChildAtIndex(0)->getPixelSize().d_width);
        BOOST_TEST(content->getPixelSize().d_height == content->getChildExtentsArea().getHeight());
    };

    WindowManager& winMgr = WindowManager::getSingleton();
    for (int width = 180; width <= 190; ++width)
    {
        Window* const loaded = winMgr.loadLayoutFromString(
            "<GUILayout version='4'><Window type='TaharezLook/ScrollablePane' name='loaded'>"
            "<Property name='Size' value='{{0," + String(std::to_string(width)) + "},{0,310}}'/>"
            "<Window type='DefaultWindow' name='child'>"
            "<Property name='Area' value='{{0,0},{1.13,-31},{0.04,169.4},{1.13,-31}}'/>"
            "</Window></Window></GUILayout>");
        d_context.setRootWindow(loaded);
        check(static_cast<ScrollablePane&>(*loaded));
        d_context.setRootWindow(d_pane);
        winMgr.destroyWindow(loaded);
    }
}

// Destroying a pane also leaves its content without a parent for a moment
BOOST_AUTO_TEST_CASE(ContentWithoutParentHasAFixedSize)
{
    Window* const content = WindowManager::getSingleton().createWindow("ScrolledContainer");
    Window* const child = content->createChild("DefaultWindow");
    child->setArea(URect(cegui_reldim(1.f), cegui_reldim(1.f), UDim(1.f, 100.f), UDim(2.f, 50.f)));
    BOOST_TEST(content->getPixelSize().d_width == 100.f);
    BOOST_TEST(content->getPixelSize().d_height == 50.f);
    WindowManager::getSingleton().destroyWindow(content);
}

BOOST_AUTO_TEST_CASE(ChildIsAddedAtTheIndex)
{
    Window* const first = WindowManager::getSingleton().createWindow("DefaultWindow", "first");
    d_pane->addChildAtIndex(first, 0);
    BOOST_TEST_REQUIRE(d_pane->getContentPane()->getChildCount() == 2u);
    BOOST_TEST(d_pane->getContentPane()->getChildAtIndex(0) == first);
    BOOST_TEST(d_pane->getContentPane()->getChildAtIndex(1) == d_child);
}

BOOST_AUTO_TEST_CASE(ChildIsPlacedInTheFixedContentWidth)
{
    auto* const content = static_cast<ScrolledContainer*>(d_child->getParent());
    content->setAdjustWidthToContent(false);
    content->setWidth(cegui_absdim(500.f));
    d_child->setSize(USize(cegui_reldim(1.f), cegui_absdim(50.f)));
    BOOST_TEST(d_child->getPixelSize().d_width == 500.f);

    d_child->setHorizontalAlignment(HorizontalAlignment::Right);
    d_child->setWidth(cegui_absdim(100.f));
    const float left = d_child->getUnclippedOuterRect().get().left() - content->getUnclippedOuterRect().get().left();
    BOOST_TEST(left == 400.f);
}

BOOST_AUTO_TEST_CASE(FixedContentStartsAtZero)
{
    auto* const content = static_cast<ScrolledContainer*>(d_child->getParent());
    d_child->setPosition(UVector2(cegui_absdim(-30.f), cegui_absdim(-20.f)));
    BOOST_TEST((content->getContentPixelRect().getPosition() == glm::vec2(-30.f, -20.f)));

    content->setAdjustWidthToContent(false);
    BOOST_TEST((content->getContentPixelRect().getPosition() == glm::vec2(0.f, -20.f)));
    content->setAdjustHeightToContent(false);
    BOOST_TEST((content->getContentPixelRect().getPosition() == glm::vec2(0.f, 0.f)));
}

BOOST_AUTO_TEST_SUITE_END()
