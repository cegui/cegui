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

#include "CEGUI/PropertySet.h"

#include <boost/test/unit_test.hpp>

BOOST_AUTO_TEST_SUITE(PropertySetTests)

class TestPropertySet : public CEGUI::PropertySet
{
public:
    TestPropertySet():
        d_memberValue(0)
    {
        defineProperty();
    }

    void setMemberValue(int value)
    {
        d_memberValue = value;
    }

    int getMemberValue() const
    {
        return d_memberValue;
    }

    void defineProperty()
    {
        const CEGUI::String propertyOrigin = "TestPropertySet";

        CEGUI_DEFINE_PROPERTY(TestPropertySet, int, "MemberValue", "", &TestPropertySet::setMemberValue, &TestPropertySet::getMemberValue, 0);
    }

private:
    int d_memberValue;
};

BOOST_AUTO_TEST_CASE(Definition)
{
    TestPropertySet set;

    BOOST_TEST_REQUIRE(set.isPropertyPresent("MemberValue"));

    // non-existing retrieval must throw
    BOOST_CHECK_THROW(set.getProperty("NonExistant"), CEGUI::UnknownObjectException);
    // non-existing set must throw
    BOOST_CHECK_THROW(set.setProperty("NonExistant", "Whoo"), CEGUI::UnknownObjectException);
    // duplicate definition must throw
    BOOST_CHECK_THROW(set.defineProperty(), CEGUI::AlreadyExistsException);
}

BOOST_AUTO_TEST_CASE(SettingGetting)
{
    TestPropertySet set;

    BOOST_TEST(!set.isPropertyPresent("BogusValue"));

    BOOST_TEST_REQUIRE(set.isPropertyPresent("MemberValue"));

    // Value retrieval
    BOOST_TEST(set.getProperty<int>("MemberValue") == 0);
    BOOST_TEST(set.getProperty<float>("MemberValue") == 0.f); // this should fallback to string and still work!
    BOOST_TEST(set.getProperty("MemberValue") == "0");

    // Value setting
    BOOST_CHECK_NO_THROW(set.setProperty<int>("MemberValue", 10));
    BOOST_TEST(set.getProperty<int>("MemberValue") == 10);
}

BOOST_AUTO_TEST_CASE(TryGetAndRangeIteration)
{
    TestPropertySet set;
    set.setProperty<int>("MemberValue", 7);

    BOOST_TEST(set.tryGetProperty("MemberValue").value_or("") == "7");
    BOOST_TEST(!set.tryGetProperty("Missing").has_value());
    BOOST_TEST(set.tryGetProperty<int>("MemberValue").value_or(-1) == 7);
    BOOST_TEST(set.tryGetProperty<float>("MemberValue").value_or(-1.f) == 7.f);
    BOOST_TEST(!set.tryGetProperty<int>("Missing").has_value());
    BOOST_TEST(set.getPropertyOr<int>("MemberValue", 99) == 7);
    BOOST_TEST(set.getPropertyOr<int>("Missing", 99) == 99);

    size_t count = 0;
    for (const auto& entry : set.getPropertyIterator())
    {
        BOOST_TEST(entry.first == "MemberValue");
        ++count;
    }
    BOOST_TEST(count == 1u);
}

BOOST_AUTO_TEST_SUITE_END()
