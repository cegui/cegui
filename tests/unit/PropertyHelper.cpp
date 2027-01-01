/***********************************************************************
 *    created:    01/11/2012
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

#include "CEGUI/PropertyHelper.h"
#include "CEGUI/Colour.h"
#include "CEGUI/ColourRect.h"
#include "CEGUI/Exceptions.h"
#include "CEGUI/Rectf.h"
#include "CEGUI/Sizef.h"

#include <boost/test/unit_test.hpp>

#include <limits>

BOOST_AUTO_TEST_SUITE(PropertyHelper)

BOOST_AUTO_TEST_CASE(Integer)
{
    // --- toString
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<std::int32_t>::toString(0), "0");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<std::int32_t>::toString(1230), "1230");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<std::int32_t>::toString(-1230), "-1230");

    // --- fromString
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<std::int32_t>::fromString("0"), 0);
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<std::int32_t>::fromString("1230"), 1230);
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<std::int32_t>::fromString("-1230"), -1230);
}

BOOST_AUTO_TEST_CASE(Float)
{
    // --- toString
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<float>::toString(0), "0");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<float>::toString(123), "123");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<float>::toString(-123), "-123");

    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<float>::toString(123.1f), "123.1");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<float>::toString(-123.1f), "-123.1");

    // --- fromString
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<float>::fromString("0"), 0);
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<float>::fromString("123"), 123);
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<float>::fromString("-123"), -123);

    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<float>::fromString("123.1"), 123.1f);
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<float>::fromString("-123.1"), -123.1f);
}

BOOST_AUTO_TEST_CASE(Double)
{
    // --- toString
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<double>::toString(0), "0");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<double>::toString(123), "123");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<double>::toString(-123), "-123");

    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<double>::toString(123.1), "123.1");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<double>::toString(-123.1), "-123.1");

    // --- fromString
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<double>::fromString("0"), 0);
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<double>::fromString("123"), 123);
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<double>::fromString("-123"), -123);

    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<double>::fromString("123.1"), 123.1);
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<double>::fromString("-123.1"), -123.1);
}

BOOST_AUTO_TEST_CASE(NumberLimits)
{
    using Int16 = CEGUI::PropertyHelper<std::int16_t>;
    using Int64 = CEGUI::PropertyHelper<std::int64_t>;
    using UInt64 = CEGUI::PropertyHelper<std::uint64_t>;

    BOOST_CHECK_EQUAL(Int16::toString(-32768), "-32768");
    BOOST_CHECK_EQUAL(Int16::fromString("-32768"), -32768);
    BOOST_CHECK_THROW(Int16::fromString("32768"), CEGUI::InvalidRequestException);

    BOOST_CHECK_EQUAL(Int64::toString(std::numeric_limits<std::int64_t>::min()), "-9223372036854775808");
    BOOST_CHECK_EQUAL(Int64::fromString("-9223372036854775808"), std::numeric_limits<std::int64_t>::min());

    BOOST_CHECK_EQUAL(UInt64::toString(std::numeric_limits<std::uint64_t>::max()), "18446744073709551615");
    BOOST_CHECK_EQUAL(UInt64::fromString("18446744073709551615"), std::numeric_limits<std::uint64_t>::max());
    BOOST_CHECK_THROW(UInt64::fromString("18446744073709551616"), CEGUI::InvalidRequestException);
}

BOOST_AUTO_TEST_CASE(NumberFormats)
{
    using Int = CEGUI::PropertyHelper<std::int32_t>;
    using Float = CEGUI::PropertyHelper<float>;
    using Double = CEGUI::PropertyHelper<double>;

    // --- toString writes up to 8 significant digits
    BOOST_CHECK_EQUAL(Float::toString(0.1f), "0.1");
    BOOST_CHECK_EQUAL(Float::toString(1.0f / 3.0f), "0.33333334");
    BOOST_CHECK_EQUAL(Double::toString(1234567890.0), "1.2345679e+09");
    BOOST_CHECK_EQUAL(Double::toString(0.00001), "1e-05");

    // --- fromString ignores spaces, a plus sign and text after the number
    BOOST_CHECK_EQUAL(Int::fromString(" 12"), 12);
    BOOST_CHECK_EQUAL(Int::fromString("12 "), 12);
    BOOST_CHECK_EQUAL(Int::fromString("+12"), 12);
    BOOST_CHECK_EQUAL(Int::fromString("12.7"), 12);
    BOOST_CHECK_EQUAL(Float::fromString(" 1.5"), 1.5f);
    BOOST_CHECK_EQUAL(Float::fromString("+1.5"), 1.5f);
    BOOST_CHECK_EQUAL(Float::fromString("1.5 2.5"), 1.5f);
    BOOST_CHECK_EQUAL(Float::fromString(".5"), 0.5f);
    BOOST_CHECK_EQUAL(Float::fromString("5."), 5.0f);
    BOOST_CHECK_EQUAL(Float::fromString("1e3"), 1000.0f);

    // --- empty or incomplete numbers are 0
    BOOST_CHECK_EQUAL(Int::fromString(""), 0);
    BOOST_CHECK_EQUAL(Int::fromString("-"), 0);
    BOOST_CHECK_EQUAL(Float::fromString("."), 0.0f);

    // --- anything else is an error
    BOOST_CHECK_THROW(Int::fromString("abc"), CEGUI::InvalidRequestException);
    BOOST_CHECK_THROW(Float::fromString("abc"), CEGUI::InvalidRequestException);
    BOOST_CHECK_THROW(Float::fromString("inf"), CEGUI::InvalidRequestException);
    BOOST_CHECK_THROW(Double::fromString("nan"), CEGUI::InvalidRequestException);
}

BOOST_AUTO_TEST_CASE(Colour)
{
    // to string
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Colour>::toString(CEGUI::Colour(0xFFAA00C9)), "ffaa00c9");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Colour>::toString(CEGUI::Colour(0x00000000)), "00000000");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Colour>::toString(CEGUI::Colour(0xFFFFFFFF)), "ffffffff");

    // from string
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Colour>::fromString("ffaa00c9"), CEGUI::Colour(0xFFAA00C9));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Colour>::fromString("00000000"), CEGUI::Colour(0x00000000));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Colour>::fromString("ffffffff"), CEGUI::Colour(0xFFFFFFFF));

    // read out and back in
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Colour>::fromString(CEGUI::PropertyHelper<CEGUI::Colour>::toString(CEGUI::Colour(0xFFAA00C9))), CEGUI::Colour(0xFFAA00C9));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Colour>::fromString(CEGUI::PropertyHelper<CEGUI::Colour>::toString(CEGUI::Colour(0xFFFFFFFF))), CEGUI::Colour(0xFFFFFFFF));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Colour>::fromString(CEGUI::PropertyHelper<CEGUI::Colour>::toString(CEGUI::Colour(0x00000000))), CEGUI::Colour(0x00000000));
}

BOOST_AUTO_TEST_CASE(ColourRect)
{
    // to string
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::ColourRect>::toString(CEGUI::ColourRect(CEGUI::Colour(0xFFAA00C9), CEGUI::Colour(0xAAC9FF00), CEGUI::Colour(0x00000000), CEGUI::Colour(0x12345678))),
        "tl:ffaa00c9 tr:aac9ff00 bl:00000000 br:12345678");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::ColourRect>::toString(CEGUI::ColourRect(CEGUI::Colour(0x00000000))), "00000000");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::ColourRect>::toString(CEGUI::ColourRect(CEGUI::Colour(0xFFFFFFFF))), "ffffffff");

    // from string
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::ColourRect>::fromString("tl:ffaa00c9 tr:aac9ff00 bl:00000000 br:12345678"),
        CEGUI::ColourRect(CEGUI::Colour(0xFFAA00C9), CEGUI::Colour(0xAAC9FF00), CEGUI::Colour(0x00000000), CEGUI::Colour(0x12345678)));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::ColourRect>::fromString("00000000"), CEGUI::ColourRect(CEGUI::Colour(0x00000000)));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::ColourRect>::fromString("ffffffff"), CEGUI::ColourRect(CEGUI::Colour(0xFFFFFFFF)));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::ColourRect>::fromString(""), CEGUI::ColourRect(CEGUI::Colour(0xFF000000)));

    // read out and back in
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::ColourRect>::fromString(CEGUI::PropertyHelper<CEGUI::ColourRect>::toString(CEGUI::ColourRect(CEGUI::Colour(0xFFAA00C9), CEGUI::Colour(0xAAC9FF00), CEGUI::Colour(0x00000000), CEGUI::Colour(0x12345678)))),
        CEGUI::ColourRect(CEGUI::Colour(0xFFAA00C9), CEGUI::Colour(0xAAC9FF00), CEGUI::Colour(0x00000000), CEGUI::Colour(0x12345678)));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::ColourRect>::fromString(CEGUI::PropertyHelper<CEGUI::ColourRect>::toString(CEGUI::ColourRect(0xFFFFFFFF))), CEGUI::ColourRect(0xFFFFFFFF));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::ColourRect>::fromString(CEGUI::PropertyHelper<CEGUI::ColourRect>::toString(CEGUI::ColourRect(0x00000000))), CEGUI::ColourRect(0x00000000));
}

BOOST_AUTO_TEST_CASE(UDim)
{
    // to string
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::UDim>::toString(CEGUI::UDim(0.25f, 0.0f)), "{0.25,0}");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::UDim>::toString(CEGUI::UDim(0.0078125f, 15)), "{0.0078125,15}");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::UDim>::toString(CEGUI::UDim(0, 0)), "{0,0}");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::UDim>::toString(CEGUI::UDim(-123456.25f, 1234567)),
        "{-123456.25,1234567}");

    // from string
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::UDim>::fromString("{0.25,0}"), CEGUI::UDim(0.25f, 0.0f));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::UDim>::fromString("{0.0078125,15}"), CEGUI::UDim(0.0078125f, 15));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::UDim>::fromString("{0.0,0}"), CEGUI::UDim(0, 0));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::UDim>::fromString("-1234567.25 1234567"),
        CEGUI::UDim(-1234567.25f, 1234567));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::UDim>::fromString(""), CEGUI::UDim(0, 0));


    // read out and back in
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::UDim>::fromString(CEGUI::PropertyHelper<CEGUI::UDim>::toString(CEGUI::UDim(0.75f, 0.0f))),
        CEGUI::UDim(0.75f, 0.0f));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::UDim>::fromString(CEGUI::PropertyHelper<CEGUI::UDim>::toString(CEGUI::UDim(0.0078125f, 15))),
        CEGUI::UDim(0.0078125f, 15));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::UDim>::fromString(CEGUI::PropertyHelper<CEGUI::UDim>::toString(CEGUI::UDim(0, 0))),
        CEGUI::UDim(0, 0));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::UDim>::fromString(CEGUI::PropertyHelper<CEGUI::UDim>::toString(CEGUI::UDim(-123456.25f, 1234567))),
        CEGUI::UDim(-123456.25f, 1234567));
}

BOOST_AUTO_TEST_CASE(URect)
{
    // to string
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::URect>::toString(CEGUI::URect(CEGUI::UDim(0.25f, 0.0f), CEGUI::UDim(0.25f, 0.0f), CEGUI::UDim(0.75f, 0.0f), CEGUI::UDim(0.75f, 0.0f))), "{{0.25,0},{0.25,0},{0.75,0},{0.75,0}}");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::URect>::toString(CEGUI::URect(CEGUI::UDim(0.25f, 7), CEGUI::UDim(0.25f, 222), CEGUI::UDim(0.0078125f, 15), CEGUI::UDim(1, 13))), "{{0.25,7},{0.25,222},{0.0078125,15},{1,13}}");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::URect>::toString(CEGUI::URect(CEGUI::UDim(0, 0), CEGUI::UDim(0, 0), CEGUI::UDim(0, 0), CEGUI::UDim(0, 0))), "{{0,0},{0,0},{0,0},{0,0}}");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::URect>::toString(CEGUI::URect(CEGUI::UDim(-123456.25f, 1234567), CEGUI::UDim(1234567, 1234567), CEGUI::UDim(1234567, 1234567), CEGUI::UDim(1234567, 1234567))),
        "{{-123456.25,1234567},{1234567,1234567},{1234567,1234567},{1234567,1234567}}");

    // from string
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::URect>::fromString("{{0.25,0},{0.25,0},{0.75,0},{0.75,0}"), CEGUI::URect(CEGUI::UDim(0.25f, 0.0f), CEGUI::UDim(0.25f, 0.0f), CEGUI::UDim(0.75f, 0.0f), CEGUI::UDim(0.75f, 0.0f)));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::URect>::fromString("{{-0.25,7},{0.25,222},{0.0078125,15},{1,13}}"), CEGUI::URect(CEGUI::UDim(-0.25f, 7), CEGUI::UDim(0.25f, 222), CEGUI::UDim(0.0078125f, 15), CEGUI::UDim(1, 13)));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::URect>::fromString("{{0.0,0},{0,0.0},{0,0},{0,0}}"), CEGUI::URect(CEGUI::UDim(0, 0), CEGUI::UDim(0, 0), CEGUI::UDim(0, 0), CEGUI::UDim(0, 0)));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::URect>::fromString("{-1234567.25 1234567} {1234567 1234567} {1234567 1234567} {1234567 1234567}"),
        CEGUI::URect(CEGUI::UDim(-1234567.25f, 1234567), CEGUI::UDim(1234567, 1234567), CEGUI::UDim(1234567, 1234567), CEGUI::UDim(1234567, 1234567)));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::URect>::fromString(""), CEGUI::URect(CEGUI::UDim(0, 0), CEGUI::UDim(0, 0), CEGUI::UDim(0, 0), CEGUI::UDim(0, 0)));


    // read out and back in
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::URect>::fromString(CEGUI::PropertyHelper<CEGUI::URect>::toString(CEGUI::URect(CEGUI::UDim(0.25f, 0.0f), CEGUI::UDim(0.25f, 0.0f), CEGUI::UDim(0.75f, 0.0f), CEGUI::UDim(0.75f, 0.0f)))), 
        CEGUI::URect(CEGUI::UDim(0.25f, 0.0f), CEGUI::UDim(0.25f, 0.0f), CEGUI::UDim(0.75f, 0.0f), CEGUI::UDim(0.75f, 0.0f)));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::URect>::fromString(CEGUI::PropertyHelper<CEGUI::URect>::toString(CEGUI::URect(CEGUI::UDim(0.25f, 7), CEGUI::UDim(0.25f, 222), CEGUI::UDim(0.0078125f, 15), CEGUI::UDim(1, 13)))),
        CEGUI::URect(CEGUI::UDim(0.25f, 7), CEGUI::UDim(0.25f, 222), CEGUI::UDim(0.0078125f, 15), CEGUI::UDim(1, 13)));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::URect>::fromString(CEGUI::PropertyHelper<CEGUI::URect>::toString(CEGUI::URect(CEGUI::UDim(0, 0), CEGUI::UDim(0, 0), CEGUI::UDim(0, 0), CEGUI::UDim(0, 0)))),
        CEGUI::URect(CEGUI::UDim(0, 0), CEGUI::UDim(0, 0), CEGUI::UDim(0, 0), CEGUI::UDim(0, 0)));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::URect>::fromString(CEGUI::PropertyHelper<CEGUI::URect>::toString(CEGUI::URect(CEGUI::UDim(-123456.25f, 1234567), CEGUI::UDim(1234567, 1234567), CEGUI::UDim(1234567, 1234567), CEGUI::UDim(1234567, 1234567)))),
        CEGUI::URect(CEGUI::UDim(-123456.25f, 1234567), CEGUI::UDim(1234567, 1234567), CEGUI::UDim(1234567, 1234567), CEGUI::UDim(1234567, 1234567)));
}


BOOST_AUTO_TEST_CASE(USize)
{
    // to string
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::USize>::toString(CEGUI::USize(CEGUI::UDim(0.25f, 0.0f), CEGUI::UDim(0.75f, 0.0f))), "{{0.25,0},{0.75,0}}");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::USize>::toString(CEGUI::USize(CEGUI::UDim(0.25f, 222), CEGUI::UDim(0.0078125f, 15))), "{{0.25,222},{0.0078125,15}}");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::USize>::toString(CEGUI::USize(CEGUI::UDim(0, 0), CEGUI::UDim(0, 0))), "{{0,0},{0,0}}");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::USize>::toString(CEGUI::USize(CEGUI::UDim(-123456.25f, 1234567), CEGUI::UDim(1234567, 1234567))),
        "{{-123456.25,1234567},{1234567,1234567}}");

    // from string
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::USize>::fromString("{{0.25,0},{0.75,0}}"), CEGUI::USize(CEGUI::UDim(0.25f, 0.0f), CEGUI::UDim(0.75f, 0.0f)));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::USize>::fromString("{{0.25,222},{0.0078125,15}}"), CEGUI::USize(CEGUI::UDim(0.25f, 222), CEGUI::UDim(0.0078125f, 15)));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::USize>::fromString("{{0.0,0},{0,0.0}}"), CEGUI::USize(CEGUI::UDim(0, 0), CEGUI::UDim(0, 0)));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::USize>::fromString("{-1234567.25 1234567} {1234567 1234567}"),
        CEGUI::USize(CEGUI::UDim(-1234567.25f, 1234567), CEGUI::UDim(1234567, 1234567)));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::USize>::fromString(""), CEGUI::USize(CEGUI::UDim(0, 0), CEGUI::UDim(0, 0)));


    // read out and back in
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::USize>::fromString(CEGUI::PropertyHelper<CEGUI::USize>::toString(CEGUI::USize(CEGUI::UDim(0.25f, 0.0f), CEGUI::UDim(0.75f, 0.0f)))),
        CEGUI::USize(CEGUI::UDim(0.25f, 0.0f), CEGUI::UDim(0.75f, 0.0f)));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::USize>::fromString(CEGUI::PropertyHelper<CEGUI::USize>::toString(CEGUI::USize(CEGUI::UDim(0.25f, 222), CEGUI::UDim(0.0078125f, 15)))),
        CEGUI::USize(CEGUI::UDim(0.25f, 222), CEGUI::UDim(0.0078125f, 15)));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::USize>::fromString(CEGUI::PropertyHelper<CEGUI::USize>::toString(CEGUI::USize(CEGUI::UDim(0, 0), CEGUI::UDim(0, 0)))),
        CEGUI::USize(CEGUI::UDim(0, 0), CEGUI::UDim(0, 0)));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::USize>::fromString(CEGUI::PropertyHelper<CEGUI::USize>::toString(CEGUI::USize(CEGUI::UDim(-123456.25f, 1234567), CEGUI::UDim(1234567, 1234567)))),
        CEGUI::USize(CEGUI::UDim(-123456.25f, 1234567), CEGUI::UDim(1234567, 1234567)));
}


BOOST_AUTO_TEST_CASE(Rectf)
{
    // to string
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Rectf>::toString(CEGUI::Rectf(0.25f, 0.25f, 0.75f, 0.75f)), "l:0.25 t:0.25 r:0.75 b:0.75");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Rectf>::toString(CEGUI::Rectf(0, 0.0078125f, 0.75f, 0)), "l:0 t:0.0078125 r:0.75 b:0");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Rectf>::toString(CEGUI::Rectf(0, 0, 0, 0)), "l:0 t:0 r:0 b:0");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Rectf>::toString(CEGUI::Rectf(-123456.25f, 1234567, 1234567, 1234567)), "l:-123456.25 t:1234567 r:1234567 b:1234567");

    // from string
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Rectf>::fromString("l:0.25 t:0.25 r:0.75 b:0.75"), CEGUI::Rectf(0.25f, 0.25f, 0.75f, 0.75f));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Rectf>::fromString("l:0 t:0.0078125 r:0.75 b:0"), CEGUI::Rectf(0, 0.0078125f, 0.75f, 0));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Rectf>::fromString("l:0 t:0 r:0 b:0"), CEGUI::Rectf(0, 0, 0, 0));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Rectf>::fromString("l:-123456.25 t:1234567 r:1234567 b:1234567"), CEGUI::Rectf(-123456.25f, 1234567, 1234567, 1234567));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Rectf>::fromString(""), CEGUI::Rectf(0, 0, 0, 0));


    // read out and back in
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Rectf>::fromString(CEGUI::PropertyHelper<CEGUI::Rectf>::toString(CEGUI::Rectf(0.25f, 0.25f, 0.75f, 0.75f))), CEGUI::Rectf(0.25f, 0.25f, 0.75f, 0.75f));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Rectf>::fromString(CEGUI::PropertyHelper<CEGUI::Rectf>::toString(CEGUI::Rectf(0, 0.0078125f, 0.75f, 0))), CEGUI::Rectf(0, 0.0078125f, 0.75f, 0));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Rectf>::fromString(CEGUI::PropertyHelper<CEGUI::Rectf>::toString(CEGUI::Rectf(0, 0, 0, 0))), CEGUI::Rectf(0, 0, 0, 0));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Rectf>::fromString(CEGUI::PropertyHelper<CEGUI::Rectf>::toString(CEGUI::Rectf(-123456.25f, 1234567, 1234567, 1234567))), CEGUI::Rectf(-123456.25f, 1234567, 1234567, 1234567));
}

BOOST_AUTO_TEST_CASE(Sizef)
{
    // to string
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Sizef>::toString(CEGUI::Sizef(0.25f, 0.75f)), "w:0.25 h:0.75");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Sizef>::toString(CEGUI::Sizef(0.0078125f, 0)), "w:0.0078125 h:0");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Sizef>::toString(CEGUI::Sizef(0, 0)), "w:0 h:0");
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Sizef>::toString(CEGUI::Sizef(-123456.25f, 1234567)), "w:-123456.25 h:1234567");

    // from string
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Sizef>::fromString("w:0.25 h:0.75"), CEGUI::Sizef(0.25f,0.75f));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Sizef>::fromString("w:0.0078125 h:0"), CEGUI::Sizef(0.0078125f, 0));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Sizef>::fromString("w:0 h:0"), CEGUI::Sizef(0, 0));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Sizef>::fromString("w:-123456.25 h:1234567"), CEGUI::Sizef(-123456.25f, 1234567));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Sizef>::fromString(""), CEGUI::Sizef(0, 0));


    // read out and back in
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Sizef>::fromString(CEGUI::PropertyHelper<CEGUI::Sizef>::toString(CEGUI::Sizef(0.25f, 0.75f))), CEGUI::Sizef(0.25f, 0.75f));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Sizef>::fromString(CEGUI::PropertyHelper<CEGUI::Sizef>::toString(CEGUI::Sizef(0.0078125f, 0))), CEGUI::Sizef(0.0078125f, 0));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Sizef>::fromString(CEGUI::PropertyHelper<CEGUI::Sizef>::toString(CEGUI::Sizef(0, 0))), CEGUI::Sizef(0, 0));
    BOOST_CHECK_EQUAL(CEGUI::PropertyHelper<CEGUI::Sizef>::fromString(CEGUI::PropertyHelper<CEGUI::Sizef>::toString(CEGUI::Sizef(-123456.25f, 1234567))), CEGUI::Sizef(-123456.25f, 1234567));
}

BOOST_AUTO_TEST_CASE(UnifiedValuesAreReadLikeAStream)
{
    const float numbers[] = {0.f, -0.f, 1.f, -2.5f, 0.1f, 1.f / 3.f, 1e-7f, 123456789.f, 3.4e38f, 1e-45f};
    for (const float scale : numbers)
        for (const float offset : numbers)
        {
            const CEGUI::URect rect(CEGUI::UVector2(CEGUI::UDim(scale, offset), CEGUI::UDim(offset, scale)), CEGUI::UVector2(CEGUI::UDim(offset, offset), CEGUI::UDim(scale, scale)));
            std::stringstream stream;
            stream.precision(8);
            stream << rect;
            const CEGUI::String str = CEGUI::PropertyHelper<CEGUI::URect>::toString(rect);
            BOOST_TEST(str == CEGUI::String(stream.str()));
        }

    const char* const texts[] = {"{{0,1},{0.5,-2}}", " { { 0 , 1 } , { 0.5 , -2 } } ", "0 1 0.5 -2", "{0,1},{.5,-2.}", "{{0,+1},{5e-1,-2}}",
        "{{0,1},{0.5,-2}} text", "{{0 1}{0.5 -2", "{{0,1},{0.5}}", "{{0,a},{0.5,-2}}", "text", "{{0,1}", "{{0,1e99},{0,1}}", "{{nan,1},{0,1}}"};
    for (const char* const text : texts)
        BOOST_TEST_CONTEXT(text)
        {
            CEGUI::USize size;
            std::stringstream sizeStream(text);
            sizeStream >> size;
            if (sizeStream.fail())
                BOOST_CHECK_THROW(CEGUI::PropertyHelper<CEGUI::USize>::fromString(text), CEGUI::InvalidRequestException);
            else
                BOOST_TEST(CEGUI::PropertyHelper<CEGUI::USize>::fromString(text) == size);

            CEGUI::UVector2 vector;
            std::stringstream vectorStream(text);
            vectorStream >> vector;
            if (vectorStream.fail())
                BOOST_CHECK_THROW(CEGUI::PropertyHelper<CEGUI::UVector2>::fromString(text), CEGUI::InvalidRequestException);
            else
                BOOST_TEST(CEGUI::PropertyHelper<CEGUI::UVector2>::fromString(text) == vector);
        }
}

BOOST_AUTO_TEST_SUITE_END()
