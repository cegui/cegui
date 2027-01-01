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
#include "CEGUI/Colour.h"

#include <boost/test/unit_test.hpp>

using namespace CEGUI;

BOOST_AUTO_TEST_SUITE(ColourTests)

BOOST_AUTO_TEST_CASE(InvertedColourHasANewArgbValue)
{
    Colour colour(0xFF102030);
    BOOST_TEST(colour.getARGB() == 0xFF102030u);
    colour.invertColour();
    BOOST_TEST(colour.getARGB() == 0xFFEFDFCFu);
    colour.invertColourWithAlpha();
    BOOST_TEST(colour.getARGB() == 0x00102030u);
}

BOOST_AUTO_TEST_CASE(ArgbValueIsRoundedAndInRange)
{
    BOOST_TEST(Colour(0.1f, 0.2f, 0.3f, 1.f).getARGB() == 0xFF1A334Du);

    const Colour grey(0xFF808080);
    BOOST_TEST((grey + grey + grey).getARGB() == 0xFFFFFFFFu);
    BOOST_TEST(Colour(-1.f, 0.f, 0.f, 1.f).getARGB() == 0xFF000000u);

    for (argb_t i = 0; i < 256; ++i)
    {
        Colour colour(i * 0x01010101u);
        colour.setRed(colour.getRed()); // calculates the value again
        BOOST_TEST(colour.getARGB() == i * 0x01010101u);
    }
}

BOOST_AUTO_TEST_SUITE_END()
