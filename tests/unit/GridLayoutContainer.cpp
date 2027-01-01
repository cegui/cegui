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
#include "CEGUI/widgets/GridLayoutContainer.h"

#include <boost/test/data/monomorphic.hpp>
#include <boost/test/data/test_case.hpp>
#include <boost/test/unit_test.hpp>

using namespace CEGUI;
namespace bdata = boost::unit_test::data;

struct GridLayoutContainerFixture : TestContext
{
    GridLayoutContainerFixture() :
        TestContext(Sizef(800.f, 600.f)),
        d_grid(static_cast<GridLayoutContainer*>(WindowManager::getSingleton().createWindow("GridLayoutContainer")))
    {
        d_context.setRootWindow(d_grid);
    }

    Window* addButton(size_t x, size_t y)
    {
        Window* const button = WindowManager::getSingleton().createWindow("TaharezLook/Button");
        d_grid->addChildToCell(button, x, y);
        return button;
    }

    GridLayoutContainer* const d_grid;
};

BOOST_FIXTURE_TEST_SUITE(GridLayoutContainerTests, GridLayoutContainerFixture)

BOOST_AUTO_TEST_CASE(EmptyCellsHaveAParent)
{
    d_grid->setGridDimensions(3, 2);
    BOOST_TEST_REQUIRE(d_grid->getChildCount() == 6u);
    for (size_t i = 0; i < d_grid->getChildCount(); ++i)
        BOOST_TEST(d_grid->getChildAtIndex(i)->getParent() == d_grid);
}

BOOST_AUTO_TEST_CASE(ShrinkingKeepsTheWindowsOfTheCells)
{
    d_grid->setGridDimensions(2, 2);
    Window* const button = WindowManager::getSingleton().createWindow("TaharezLook/Button");
    d_grid->addChildToCell(button, 0, 0);
    d_grid->setGridDimensions(1, 1);
    BOOST_TEST(d_grid->getChildCount() == 1u);
    BOOST_TEST(d_grid->getChildAtIndex(0) == button);
}

BOOST_DATA_TEST_CASE(EmptyGridRejectsAnIndex, bdata::make({true, false}), rowMajor)
{
    d_grid->setGridDimensions(0, 0);
    d_grid->setRowMajor(rowMajor);
    Window* const button = WindowManager::getSingleton().createWindow("TaharezLook/Button");
    BOOST_CHECK_THROW(d_grid->addChildAtIndex(button, 0), InvalidRequestException);
    WindowManager::getSingleton().destroyWindow(button);
}

BOOST_AUTO_TEST_CASE(MoveChildToCell)
{
    d_grid->setGridDimensions(3, 2);
    Window* const button = addButton(0, 0);
    d_grid->moveChildToCell(button, 2, 0);
    BOOST_TEST(d_grid->getChildAtCell(2, 0) == button);
    d_grid->moveChildToCell(button, 2, 1);
    BOOST_TEST(d_grid->getChildAtCell(2, 1) == button);
    d_grid->moveChildToCell(button, 1, 0);
    BOOST_TEST(d_grid->getChildAtCell(1, 0) == button);
}

BOOST_AUTO_TEST_CASE(MoveChildToCellGrowsTheGrid)
{
    d_grid->setGridDimensions(2, 2);
    d_grid->setAutoGrowing(true);
    Window* const button = addButton(1, 1);
    d_grid->moveChildToCell(button, 3, 2);
    BOOST_TEST(d_grid->getGridWidth() == 4u);
    BOOST_TEST(d_grid->getGridHeight() == 3u);
    BOOST_TEST(d_grid->getChildAtCell(3, 2) == button);
}

BOOST_AUTO_TEST_CASE(AddExistingChildToCell)
{
    d_grid->setGridDimensions(2, 2);
    Window* const first = addButton(0, 0);
    Window* const second = addButton(1, 0);

    d_grid->addChildToCell(first, 1, 1);
    BOOST_TEST(d_grid->getChildAtCell(1, 1) == first);
    BOOST_TEST(d_grid->getChildAtCell(1, 0) == second);

    BOOST_CHECK_THROW(d_grid->addChildToCell(first, 1, 0), InvalidRequestException);
    d_grid->addChildToCell(first, 1, 0, true);
    BOOST_TEST(d_grid->getChildAtCell(1, 0) == first);
    BOOST_TEST(!WindowManager::getSingleton().isAlive(second));
    BOOST_TEST(d_grid->getActualChildCount() == 1u);
    BOOST_TEST(d_grid->getChildCount() == 4u);

    d_grid->addChildToCell(first, 1, 0);
    BOOST_TEST(d_grid->getChildAtCell(1, 0) == first);
}

BOOST_AUTO_TEST_CASE(AddExistingChildAtIndex)
{
    d_grid->setGridDimensions(2, 2);
    Window* const first = addButton(0, 0);
    Window* const second = addButton(1, 0);
    d_grid->addChildAtIndex(second, 0);
    BOOST_TEST(d_grid->getChildAtIndex(0) == second);
    BOOST_TEST(d_grid->getChildAtIndex(1) == first);

    Window* const third = WindowManager::getSingleton().createWindow("TaharezLook/Button");
    d_grid->addChild(third);
    BOOST_TEST(d_grid->getActualChildCount() == 3u);
}

BOOST_AUTO_TEST_CASE(FailedAddDoesNotReplaceAWindowLater)
{
    d_grid->setGridDimensions(2, 2);
    Window* const first = addButton(0, 0);
    Window* const sameName = WindowManager::getSingleton().createWindow("TaharezLook/Button", first->getName());
    BOOST_CHECK_THROW(d_grid->addChildToCell(sameName, 0, 0, true), AlreadyExistsException);

    sameName->setName("other");
    d_grid->addChild(sameName);
    BOOST_TEST(d_grid->getChildAtCell(0, 0) == first);
    BOOST_TEST(d_grid->getChildAtCell(1, 0) == sameName);
}

BOOST_AUTO_TEST_CASE(CellsOutsideOfTheGridAreIgnored)
{
    d_grid->setGridDimensions(2, 2);
    Window* const button = addButton(0, 1);
    d_grid->removeChildFromCell(2, 0);
    BOOST_TEST(d_grid->getChildAtCell(0, 1) == button);
    d_grid->swapCells(2, 0, 1, 1);
    BOOST_TEST(d_grid->getChildAtCell(0, 1) == button);
}

BOOST_AUTO_TEST_SUITE_END()
