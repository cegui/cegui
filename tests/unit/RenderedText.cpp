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

#include "CEGUI/FontManager.h"
#include "CEGUI/text/Font.h"
#include "CEGUI/text/FontGlyph.h"
#include "CEGUI/text/LegacyTextParser.h"
#include "CEGUI/text/RenderedText.h"
#include "CEGUI/text/RenderedTextStyle.h"

#include <boost/test/unit_test.hpp>

using namespace CEGUI;

//! Fails after it has added a style for the first character
class FailingTextParser : public TextParser
{
public:
    bool parse(const String&, std::u32string& outText, std::vector<size_t>& outOriginalIndices,
        std::vector<uint16_t>& outElementIndices, std::vector<RenderedTextElementPtr>& outElements) override
    {
        outText.push_back('x');
        outOriginalIndices.push_back(0);
        outElementIndices.push_back(3);
        outElements.push_back(std::make_unique<RenderedTextStyle>());
        return false;
    }
};

struct RenderedTextFixture
{
    float getWidth(const String& text, TextParser* parser)
    {
        RenderedText renderedText;
        renderedText.renderText(text, parser, &d_font);
        renderedText.updateFormatting(10000.f);
        return renderedText.getExtents().d_width;
    }

    Font& d_font = FontManager::getSingleton().get("DejaVuSans-12");
    LegacyTextParser d_parser;
};

BOOST_FIXTURE_TEST_SUITE(RenderedTextTests, RenderedTextFixture)

BOOST_AUTO_TEST_CASE(InvalidTagsAreSkipped)
{
    const float width = getWidth("Text", &d_parser);
    BOOST_TEST(width > 0.f);
    for (const char* tag : {"[vert-alignment='Unknown']", "[image-size='x']", "[padding='1']", "[font='Unknown']", "[colour='x']"})
        BOOST_TEST(getWidth(String(tag) + "Text", &d_parser) == width);
}

BOOST_AUTO_TEST_CASE(FailedParserKeepsNoStyles)
{
    FailingTextParser parser;
    BOOST_TEST(getWidth("Text", &parser) == getWidth("Text", nullptr));
}

BOOST_AUTO_TEST_CASE(DifferentFontsHaveNoKerning)
{
    FontManager::getSingleton().createFromFile("DejaVuSans-14.font");
    const String other = "[font='DejaVuSans-14']";
    for (const char first : {'A', 'T', 'V', 'f', 'r'})
    {
        const float advance = d_font.loadGlyph(d_font.getGlyphIndexForCodepoint(first))->getAdvance();
        for (const String second : {"V", "o", "A", "j", "."})
            BOOST_TEST(getWidth(String(1, first) + other + second, &d_parser) == advance + getWidth(other + second, &d_parser));
    }
    FontManager::getSingleton().destroy("DejaVuSans-14");
}

BOOST_AUTO_TEST_SUITE_END()
