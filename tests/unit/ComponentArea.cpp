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
#include "CEGUI/Exceptions.h"
#include "CEGUI/WindowManager.h"
#include "CEGUI/falagard/Dimensions.h"
#include "CEGUI/falagard/ImageryComponent.h"
#include "CEGUI/falagard/ImagerySection.h"

#include <boost/test/unit_test.hpp>

using namespace CEGUI;

BOOST_AUTO_TEST_SUITE(ComponentAreaTests)

BOOST_AUTO_TEST_CASE(SizeDependsOnTheMatchingEdges)
{
    ComponentArea area;
    area.d_left = Dimension(AbsoluteDim(10.f), DimensionType::LeftEdge);
    area.d_top = Dimension(AbsoluteDim(40.f), DimensionType::TopEdge);
    area.d_right_or_width = Dimension(UnifiedDim(UDim(1.f, -5.f), DimensionType::RightEdge), DimensionType::RightEdge);
    area.d_bottom_or_height = Dimension(UnifiedDim(UDim(1.f, -5.f), DimensionType::BottomEdge), DimensionType::BottomEdge);

    Window* const window = WindowManager::getSingleton().createWindow("DefaultWindow");
    // Half a pixel is subtracted because the area may be rounded
    BOOST_TEST(area.getWidthLowerBoundAsFuncOfWindowWidth(*window) == UDim(1.f, -15.5f));
    BOOST_TEST(area.getHeightLowerBoundAsFuncOfWindowHeight(*window) == UDim(1.f, -45.5f));
    WindowManager::getSingleton().destroyWindow(window);
}

BOOST_AUTO_TEST_CASE(DimensionCanBeAssignedToItself)
{
    Dimension dimension(AbsoluteDim(5.f), DimensionType::Width);
    const Dimension& same = dimension;
    dimension = same;
    dimension.setBaseDimension(dimension.getBaseDimension());

    const auto* const value = dynamic_cast<const AbsoluteDim*>(&dimension.getBaseDimension());
    BOOST_TEST_REQUIRE(value);
    BOOST_TEST(value->getBaseValue() == 5.f);
    BOOST_TEST((dimension.getDimensionType() == DimensionType::Width));
}

BOOST_AUTO_TEST_CASE(BoundsOfOperators)
{
    Window* const window = WindowManager::getSingleton().createWindow("DefaultWindow");
    AbsoluteDim small(4.f);
    AbsoluteDim large(20.f);
    AbsoluteDim zero(0.f);
    UnifiedDim relative(UDim(0.5f, 0.f), DimensionType::Width);
    const auto getBound = [&](DimensionOperator op, BaseDim* left, BaseDim* right)
    {
        return OperatorDim(op, left, right).getLowerBoundAsUDim(*window, DimensionType::Width);
    };

    BOOST_TEST(getBound(DimensionOperator::Max, &small, &large) == UDim(0.f, 20.f));
    BOOST_TEST(getBound(DimensionOperator::Min, &small, &large) == UDim(0.f, 4.f));
    BOOST_TEST(getBound(DimensionOperator::Max, &small, &small) == UDim(0.f, 4.f));
    BOOST_TEST(getBound(DimensionOperator::Divide, &large, &small) == UDim(0.f, 5.f));
    BOOST_TEST(getBound(DimensionOperator::Divide, &large, &zero) == UDim(0.f, 0.f));
    BOOST_CHECK_THROW(getBound(DimensionOperator::Divide, &large, &relative), InvalidRequestException);

    // Half a pixel is subtracted because the relative size may be rounded
    BOOST_TEST(getBound(DimensionOperator::Subtract, &relative, &small) == UDim(0.5f, -4.5f));
    BOOST_TEST(getBound(DimensionOperator::Subtract, &large, &relative) == UDim(-0.5f, 19.5f));

    // A missing operand counts as 0
    BOOST_TEST(getBound(DimensionOperator::Add, &small, nullptr) == UDim(0.f, 4.f));
    BOOST_TEST(getBound(DimensionOperator::Add, nullptr, nullptr) == UDim(0.f, 0.f));
    WindowManager::getSingleton().destroyWindow(window);
}

BOOST_AUTO_TEST_CASE(BoundsOfASectionLeftAndAboveOfItsWindow)
{
    ComponentArea area;
    area.d_left = Dimension(AbsoluteDim(-30.f), DimensionType::LeftEdge);
    area.d_top = Dimension(AbsoluteDim(-20.f), DimensionType::TopEdge);
    area.d_right_or_width = Dimension(AbsoluteDim(10.f), DimensionType::Width);
    area.d_bottom_or_height = Dimension(AbsoluteDim(10.f), DimensionType::Height);
    ImageryComponent image;
    image.setComponentArea(area);
    ImagerySection section("section");
    section.addImageryComponent(image);

    Window* const window = WindowManager::getSingleton().createWindow("DefaultWindow");
    const Rectf expected(-30.f, -20.f, -20.f, -10.f);
    BOOST_TEST((section.getBoundingRect(*window) == expected));
    BOOST_TEST((section.getBoundingRect(*window, Rectf(0.f, 0.f, 50.f, 50.f)) == expected));
    WindowManager::getSingleton().destroyWindow(window);
}

BOOST_AUTO_TEST_SUITE_END()
