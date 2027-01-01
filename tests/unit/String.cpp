/***********************************************************************
 *    created:    11/6/2011
 *    author:     Martin Preisler
 *************************************************************************/
/***************************************************************************
 *   Copyright (C) 2004 - 2011 Paul D Turner & The CEGUI Development Team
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

#include "CEGUI/String.h"

#include <boost/test/data/monomorphic.hpp>
#include <boost/test/data/test_case.hpp>
#include <boost/test/unit_test.hpp>

namespace bdata = boost::unit_test::data;

// it's not worth it to test std::string, is it?
#if (CEGUI_STRING_CLASS == CEGUI_STRING_CLASS_UTF_32) || (CEGUI_STRING_CLASS == CEGUI_STRING_CLASS_UTF_8)

BOOST_AUTO_TEST_SUITE(StringTests)

BOOST_AUTO_TEST_CASE(ConstructionAssignment)
{
    CEGUI::String a;

    BOOST_TEST(a == "");
    BOOST_TEST(a.length() == 0);
    a = "abc";
    BOOST_TEST(a == "abc");
    BOOST_TEST(a.length() == 3);
}

BOOST_AUTO_TEST_CASE(Operators)
{
    CEGUI::String a = "ABC";
    CEGUI::String b = "BCD";

    BOOST_TEST(a == a);
    BOOST_TEST(b == b);

    BOOST_TEST(a != b);
}

BOOST_AUTO_TEST_CASE(Equality)
{
    const CEGUI::String name = "Button";

    BOOST_TEST(name == CEGUI::String("Button"));
    BOOST_TEST(!(name != CEGUI::String("Button")));
}

BOOST_DATA_TEST_CASE(DifferentTextsAreNotEqual, bdata::make({"", "Butto", "Button1", "Cutton"}), text)
{
    const CEGUI::String name = "Button";
    const CEGUI::String other = text;
    BOOST_TEST(name != other);
    BOOST_TEST(!(name == other));
}

BOOST_AUTO_TEST_CASE(OrderWithOtherTextTypes)
{
    const CEGUI::String b = "b";
    const auto check = [&](const auto& a, const auto& same, const auto& c)
    {
        BOOST_TEST((a < b && a <= b && !(a > b) && !(a >= b)));
        BOOST_TEST((!(same < b) && same <= b && !(same > b) && same >= b));
        BOOST_TEST((!(c < b) && !(c <= b) && c > b && c >= b));
    };
    check(static_cast<const char*>("a"), static_cast<const char*>("b"), static_cast<const char*>("c"));
    check(static_cast<const char32_t*>(U"a"), static_cast<const char32_t*>(U"b"), static_cast<const char32_t*>(U"c"));
    check(std::string("a"), std::string("b"), std::string("c"));
    check(std::u32string(U"a"), std::u32string(U"b"), std::u32string(U"c"));
}

#if CEGUI_STRING_CLASS == CEGUI_STRING_CLASS_UTF_8
BOOST_AUTO_TEST_CASE(CodePointIteratorsCanBeCompared)
{
    const CEGUI::String text = "ab";
    CEGUI::String::codepoint_iterator first(text.begin(), text.begin(), text.end());
    const CEGUI::String::codepoint_iterator second(text.begin() + 1, text.begin(), text.end());
    BOOST_TEST((first != second));
    ++first;
    BOOST_TEST((first == second));
}
#endif

BOOST_AUTO_TEST_SUITE_END()

#endif
