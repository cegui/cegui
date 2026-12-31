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
#include "CEGUI/widgets/GridLayoutContainer.h"

#include <boost/test/unit_test.hpp>

using namespace CEGUI;

struct LayoutContainerFixture : TestContext
{
    LayoutContainerFixture() :
        TestContext(Sizef(800.f, 600.f))
    {
        d_context.setRootWindow(WindowManager::getSingleton().createWindow("DefaultWindow"));
    }

    LayoutContainer* createContainer(const String& type)
    {
        auto* const container = static_cast<LayoutContainer*>(WindowManager::getSingleton().createWindow(type));
        d_context.getRootWindow()->addChild(container);
        return container;
    }

    static Window* createChild(float width, float height)
    {
        Window* const child = WindowManager::getSingleton().createWindow("DefaultWindow");
        child->setSize(USize(cegui_absdim(width), cegui_absdim(height)));
        child->setMargin(UBox(cegui_absdim(5.f)));
        return child;
    }

    static void checkSize(const Window* window, float width, float height)
    {
        BOOST_TEST(window->getPixelSize().d_width == width);
        BOOST_TEST(window->getPixelSize().d_height == height);
    }
};

BOOST_FIXTURE_TEST_SUITE(LayoutContainerTests, LayoutContainerFixture)

BOOST_AUTO_TEST_CASE(HiddenChildrenTakeNoSpace)
{
    for (const bool vertical : {true, false})
    {
        BOOST_TEST_CONTEXT((vertical ? "vertical" : "horizontal"))
        {
            LayoutContainer* const container = createContainer(vertical ? "VerticalLayoutContainer" : "HorizontalLayoutContainer");
            Window* const first = createChild(20.f, 20.f);
            Window* const large = createChild(60.f, 60.f);
            Window* const last = createChild(20.f, 20.f);
            large->hide(); // before it is added
            for (Window* const child : {first, large, last})
                container->addChild(child);

            const auto check = [&](float lastPos, float length, float thickness)
            {
                BOOST_TEST(container->needsLayouting());
                container->layoutIfNecessary();
                BOOST_TEST((vertical ? last->getYPosition() : last->getXPosition()).d_offset == lastPos);
                checkSize(container, vertical ? thickness : length, vertical ? length : thickness);
            };

            check(35.f, 60.f, 30.f);
            large->show();
            check(105.f, 130.f, 70.f);
            large->hide();
            check(35.f, 60.f, 30.f);
        }
    }
}

BOOST_AUTO_TEST_CASE(HiddenChildrenTakeNoSpaceInAGrid)
{
    auto* const grid = static_cast<GridLayoutContainer*>(createContainer("GridLayoutContainer"));
    grid->setGridDimensions(2, 2);
    Window* const large = createChild(60.f, 60.f);
    Window* const last = createChild(20.f, 20.f);
    grid->addChildToCell(createChild(20.f, 20.f), 0, 0);
    grid->addChildToCell(large, 0, 1);
    grid->addChildToCell(last, 1, 1);
    grid->layoutIfNecessary();
    BOOST_TEST(last->getXPosition().d_offset == 75.f);
    checkSize(grid, 100.f, 100.f);

    // The other children stay in their cells
    large->hide();
    grid->layoutIfNecessary();
    BOOST_TEST(last->getXPosition().d_offset == 35.f);
    BOOST_TEST(last->getYPosition().d_offset == 35.f);
    checkSize(grid, 60.f, 60.f);
}

BOOST_AUTO_TEST_CASE(RemovedChildrenDoNotTriggerLayouting)
{
    LayoutContainer* const container = createContainer("VerticalLayoutContainer");
    Window* const child = createChild(20.f, 20.f);
    container->addChild(child);
    container->removeChild(child);
    container->layoutIfNecessary();
    child->hide();
    child->show();
    BOOST_TEST(!container->needsLayouting());
    WindowManager::getSingleton().destroyWindow(child);
}

BOOST_AUTO_TEST_SUITE_END()
