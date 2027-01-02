/***************************************************************************
 *   Copyright (C) 2004 - 2026 Paul D Turner & The CEGUI Development Team
 *   Copyright (C) 2027 Florian Richter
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

#include "CEGUI/FontManager.h"
#include "CEGUI/Image.h"
#include "CEGUI/text/Font.h"
#include "CEGUI/text/FontGlyph.h"

#include <boost/test/unit_test.hpp>

#include <sstream>
#include <string>

using namespace CEGUI;

struct FreeTypeFontFixture
{
    FreeTypeFontFixture() :
        d_font(FontManager::getSingleton().createFreeTypeFont("TestFont", 16.f, FontSizeUnit::Pixels, true, "DejaVuSans.ttf"))
    {
    }

    ~FreeTypeFontFixture() { FontManager::getSingleton().destroy("TestFont"); }

    float getKerning(char32_t first, char32_t second)
    {
        const FontGlyph* const firstGlyph = d_font.loadGlyph(d_font.getGlyphIndexForCodepoint(first));
        const FontGlyph* const secondGlyph = d_font.loadGlyph(d_font.getGlyphIndexForCodepoint(second));
        BOOST_REQUIRE((firstGlyph && secondGlyph));
        return d_font.getKerning(firstGlyph, *secondGlyph);
    }

    Font& d_font;
};

BOOST_FIXTURE_TEST_SUITE(FreeTypeFontTests, FreeTypeFontFixture)

BOOST_AUTO_TEST_CASE(KerningFollowsTheSize)
{
    // Two ASCII characters, then a pair with "\u00C4"
    for (const char32_t first : {U'A', U'\u00C4'})
    {
        d_font.setProperty("Size", "16");
        const float kerning = getKerning(first, U'V');
        BOOST_TEST(kerning < 0.f);
        BOOST_TEST(getKerning(first, U'V') == kerning);
        BOOST_TEST(getKerning(U'V', U'V') > kerning);

        d_font.setProperty("Size", "64");
        BOOST_TEST(getKerning(first, U'V') < kerning * 2.f);
    }
}

BOOST_AUTO_TEST_CASE(UnknownCharactersUseTheReplacement)
{
    BOOST_TEST(d_font.isCodepointAvailable(U'A'));
    BOOST_TEST(d_font.isCodepointAvailable(U'\u00C4'));
    BOOST_TEST(!d_font.isCodepointAvailable(U'\x01'));
    BOOST_TEST(!d_font.isCodepointAvailable(U'\U0010FFFF'));
    BOOST_TEST(d_font.getGlyphIndexForCodepoint(U'\x01') == d_font.getReplacementGlyphIndex());
    BOOST_TEST(d_font.getGlyphIndexForCodepoint(U'\U0010FFFF') == d_font.getReplacementGlyphIndex());
    BOOST_TEST(d_font.getGlyphIndexForCodepoint(U'A') != d_font.getReplacementGlyphIndex());
}

BOOST_AUTO_TEST_CASE(OutlinesAreCreatedOnce)
{
    const uint32_t glyph = d_font.getGlyphIndexForCodepoint(U'A');
    const Image* const outline = d_font.getOutline(glyph, 1.f);
    BOOST_REQUIRE(outline);
    BOOST_TEST(d_font.getOutline(glyph, 1.f) == outline);

    const Image* const thickOutline = d_font.getOutline(glyph, 2.f);
    BOOST_REQUIRE(thickOutline);
    BOOST_TEST(thickOutline->getRenderedSize().d_width > outline->getRenderedSize().d_width);

    BOOST_TEST(!d_font.getOutline(d_font.getGlyphIndexForCodepoint(U' '), 1.f));
}

BOOST_AUTO_TEST_CASE(CurveGlyphsFallBackToBitmaps)
{
    const uint32_t glyph = d_font.getGlyphIndexForCodepoint(U'A');
    const Sizef size = d_font.loadGlyph(glyph)->getImage()->getRenderedSize();

    // The null renderer does not support them
    d_font.setProperty("CurveGlyphs", "true");
    BOOST_TEST(d_font.getProperty("CurveGlyphs") == "true");
    BOOST_REQUIRE(d_font.loadGlyph(glyph)->getImage());
    BOOST_TEST((d_font.loadGlyph(glyph)->getImage()->getRenderedSize() == size));
    BOOST_TEST(d_font.getOutline(glyph, 1.f));
}

BOOST_AUTO_TEST_CASE(CurveGlyphsAreSavedInTheFontFile)
{
    FontManager& fonts = FontManager::getSingleton();
    const auto getXml = [&]()
    {
        std::ostringstream stream;
        fonts.writeFontToStream("TestFont", stream);
        return stream.str();
    };
    BOOST_TEST(getXml().find("curveGlyphs") == std::string::npos);

    d_font.setProperty("CurveGlyphs", "true");
    const std::string xml = getXml();
    fonts.destroy("TestFont");
    fonts.createFromString(xml);
    BOOST_TEST(fonts.get("TestFont").getProperty("CurveGlyphs") == "true");
}

BOOST_AUTO_TEST_SUITE_END()
