/***********************************************************************
 *    created:    19/08/2012
 *    author:     Martin Preisler
 *************************************************************************/
/***************************************************************************
 *   Copyright (C) 2004 - 2012 Paul D Turner & The CEGUI Development Team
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

#include "CEGUI/Sizef.h"
#include "CEGUI/Colour.h"
#include "CEGUI/ColourRect.h"
#include "CEGUI/Rectf.h"
#include "CEGUI/UDim.h"
#include "CEGUI/URect.h"
#include "CEGUI/USize.h"
#include "CEGUI/UVector.h"

#include <type_traits>

#include <boost/test/unit_test.hpp>

BOOST_AUTO_TEST_SUITE(SizeTests)

BOOST_AUTO_TEST_CASE(ConstructionAssignment)
{
    CEGUI::Sizef a(0, 0);
    CEGUI::Sizef b(0, 0);

    BOOST_TEST(a == b);
    BOOST_TEST(a * 1 == b);
    BOOST_TEST(a * 0 == b);
}

BOOST_AUTO_TEST_CASE(Clamping)
{
    CEGUI::Sizef a;

    a = CEGUI::Sizef(1, 1);
    a.clamp(CEGUI::Sizef(1, 1), CEGUI::Sizef(2, 2));
    BOOST_TEST(a == CEGUI::Sizef(1, 1));

    a = CEGUI::Sizef(1, 1);
    a.clamp(CEGUI::Sizef(0, 0), CEGUI::Sizef(1, 1));
    BOOST_TEST(a == CEGUI::Sizef(1, 1));

    a = CEGUI::Sizef(1, 1);
    a.clamp(CEGUI::Sizef(0, 0), CEGUI::Sizef(0.5f, 0.5f));
    BOOST_TEST(a == CEGUI::Sizef(0.5f, 0.5f));

    a = CEGUI::Sizef(1, 1);
    a.clamp(CEGUI::Sizef(2, 2), CEGUI::Sizef(2, 2));
    BOOST_TEST(a == CEGUI::Sizef(2, 2));
}

BOOST_AUTO_TEST_CASE(AspectRatio)
{
    CEGUI::Sizef a;

    a = CEGUI::Sizef(1, 1);
    a.scaleToAspect(CEGUI::AspectMode::Ignore, 100.0f);
    BOOST_TEST(a == CEGUI::Sizef(1, 1));

    a = CEGUI::Sizef(1, 1);
    a.scaleToAspect(CEGUI::AspectMode::Shrink, 1.0f / 2.0f);
    BOOST_TEST(a == CEGUI::Sizef(0.5f, 1.0f));

    a = CEGUI::Sizef(1, 1);
    a.scaleToAspect(CEGUI::AspectMode::Expand, 1.0f / 2.0f);
    BOOST_TEST(a == CEGUI::Sizef(1.0f, 2.0f));

    a = CEGUI::Sizef(1, 1);
    a.scaleToAspect(CEGUI::AspectMode::Shrink, 2.0f / 1.0f);
    BOOST_TEST(a == CEGUI::Sizef(1.0f, 0.5f));

    a = CEGUI::Sizef(1, 1);
    a.scaleToAspect(CEGUI::AspectMode::Expand, 2.0f / 1.0f);
    BOOST_TEST(a == CEGUI::Sizef(2.0f, 1.0f));
}

BOOST_AUTO_TEST_CASE(ValueTypesTriviallyCopyableAndConstexpr)
{
    static_assert(std::is_trivially_copyable_v<CEGUI::UDim>);
    static_assert(std::is_trivially_copyable_v<CEGUI::UBox>);
    static_assert(std::is_trivially_copyable_v<CEGUI::UVector2>);
    static_assert(std::is_trivially_copyable_v<CEGUI::UVector3>);
    static_assert(std::is_trivially_copyable_v<CEGUI::USize>);
    static_assert(std::is_trivially_copyable_v<CEGUI::URect>);
    static_assert(std::is_trivially_copyable_v<CEGUI::Sizef>);
    static_assert(std::is_trivially_copyable_v<CEGUI::Rectf>);
    static_assert(std::is_trivially_copyable_v<CEGUI::Colour>);
    static_assert(std::is_trivially_copyable_v<CEGUI::ColourRect>);

    constexpr CEGUI::UDim half = 50.f * CEGUI::UDim::percent() + 4.f * CEGUI::UDim::px();
    constexpr CEGUI::USize usize(half, CEGUI::UDim::relative());
    constexpr CEGUI::Sizef sz(100.f, 50.f);
    constexpr CEGUI::Colour white(1.f, 1.f, 1.f, 1.f);
    constexpr CEGUI::ColourRect rect(white);
    BOOST_TEST(half == CEGUI::UDim(0.5f, 4.f));
    BOOST_TEST(usize.d_width == half);
    BOOST_TEST(sz == CEGUI::Sizef(100.f, 50.f));
    BOOST_TEST(rect.d_top_left == white);
}

BOOST_AUTO_TEST_SUITE_END()
