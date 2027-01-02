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
#include "CEGUI/GeometryBuffer.h"
#include "CEGUI/Image.h"
#include "CEGUI/ImageManager.h"
#include "CEGUI/Renderer.h"
#include "CEGUI/System.h"
#include "CEGUI/text/Font.h"
#include "CEGUI/text/FontGlyph.h"
#include "CEGUI/text/LegacyTextParser.h"
#include "CEGUI/text/RenderedText.h"
#include "CEGUI/text/RenderedTextStyle.h"

#include <boost/test/data/monomorphic.hpp>
#include <boost/test/data/test_case.hpp>
#include <boost/test/unit_test.hpp>

#include <cmath>

using namespace CEGUI;
namespace bdata = boost::unit_test::data;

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
        renderedText.updateDynamicObjectExtents(nullptr);
        renderedText.updateFormatting(10000.f);
        return renderedText.getExtents().d_width;
    }

    size_t countVertices(const String& text, const Rectf* clipRect = nullptr)
    {
        RenderedText renderedText;
        renderedText.renderText(text, &d_parser, &d_font);
        renderedText.updateFormatting(1000.f);
        std::vector<GeometryBuffer*> buffers;
        renderedText.createRenderGeometry(buffers, glm::vec2(0.f, 0.f), nullptr, clipRect);
        size_t count = 0;
        for (GeometryBuffer* const buffer : buffers)
        {
            count += buffer->getVertexCount();
            System::getSingleton().getRenderer()->destroyGeometryBuffer(*buffer);
        }
        return count;
    }

    Font& d_font = FontManager::getSingleton().get("DejaVuSans-12");
    LegacyTextParser d_parser;
};

BOOST_FIXTURE_TEST_SUITE(RenderedTextTests, RenderedTextFixture)

BOOST_DATA_TEST_CASE(InvalidTagsAreSkipped,
    bdata::make({"[vert-alignment='Unknown']", "[image-size='x']", "[padding='1']", "[font='Unknown']", "[colour='x']"}), tag)
{
    const float width = getWidth("Text", &d_parser);
    BOOST_TEST(width > 0.f);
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

BOOST_AUTO_TEST_CASE(ImagesTakeSpace)
{
    // The image also removes the kerning between the letters
    const float width = getWidth("ab", &d_parser);
    const float imageWidth = ImageManager::getSingleton().get("TaharezLook/MenuLeft").getRenderedSize().d_width;
    BOOST_TEST(std::abs(getWidth("a[image='TaharezLook/MenuLeft']b", &d_parser) - (width + imageWidth)) < 0.5f);
    BOOST_TEST(std::abs(getWidth("a[image-size='w:50 h:20'][image='TaharezLook/MenuLeft']b", &d_parser) - (width + 50.f)) < 0.5f);
    BOOST_TEST(std::abs(getWidth("a[image-width='30'][image-height='10'][image='TaharezLook/MenuLeft']b", &d_parser) - (width + 30.f)) < 0.5f);
    BOOST_TEST(std::abs(getWidth("a[image-width='30'][reset='image'][image='TaharezLook/MenuLeft']b", &d_parser) - (width + imageWidth)) < 0.5f);
}

BOOST_AUTO_TEST_CASE(StyledTextIsDrawn)
{
    const size_t count = countVertices("Text");
    BOOST_TEST(count == 4u * 6u);
    BOOST_TEST(countVertices("[colour='FF00FF00'][padding='l:1 t:2 r:3 b:4'][vert-formatting='CentreAligned']Text") == count);
    for (const char* tag : {"[bg-colour='FF0000FF']", "[underline='true']", "[strikeout='true']",
        "[outline-size='1'][outline-colour='FF0000FF']", "[image-size='w:20 h:20'][image='TaharezLook/MenuLeft']"})
    {
        BOOST_TEST_CONTEXT(tag)
        {
            BOOST_TEST(countVertices(String(tag) + "Text") > count);
        }
    }
    BOOST_TEST(countVertices("[underline='true'][bg-colour='FF0000FF'][reset='full']Text") == count);
}

// The cursor and the selection use these positions
BOOST_DATA_TEST_CASE(TagsAndEscapesKeepThePositions,
    bdata::make({"[colour='FF00FF00']ab", "a[colour='FF00FF00']b", "a[underline='true'][font='']b", "\\[ab", "a\\\\b", "a\\xb",
        "[image-size='w:20 h:20']a[image='TaharezLook/MenuLeft']b"}), markup)
{
    const String text = markup;
    RenderedText renderedText;
    BOOST_TEST_REQUIRE(renderedText.renderText(text, &d_parser, &d_font));
    renderedText.updateDynamicObjectExtents(nullptr);
    renderedText.updateFormatting(1000.f);

    // The last character is always the "b"
    Rectf bounds;
    BOOST_TEST_REQUIRE(renderedText.getTextIndexBounds(text.length() - 1, bounds));
    BOOST_TEST(std::abs(bounds.right() - renderedText.getExtents().d_width) < 0.01f);
    BOOST_TEST(renderedText.getTextIndexAtPoint(glm::vec2(bounds.left() + bounds.getWidth() * 0.5f, 2.f)) == text.length() - 1);
}

BOOST_AUTO_TEST_CASE(BackslashAtTheEndIsShown)
{
    BOOST_TEST(getWidth("a\\", &d_parser) == getWidth("a\\\\", &d_parser));
}

BOOST_AUTO_TEST_CASE(BackgroundStartsAtItsText)
{
    const Rectf firstHalf(0.f, 0.f, getWidth("aaaa", &d_parser) - 1.f, 100.f);
    const size_t count = countVertices("aaaab", &firstHalf);
    BOOST_TEST(countVertices("aaaa[bg-colour='FF0000FF']b", &firstHalf) == count);
    BOOST_TEST(countVertices("[bg-colour='FF0000FF']aaaa[bg-colour='00000000']b", &firstHalf) > count);
}

BOOST_AUTO_TEST_CASE(OnlyVisibleBackgroundsAreDrawn)
{
    const size_t count = countVertices("Text");
    BOOST_TEST(countVertices("[bg-colour='FF0000FF']Text") == count + 6u);
    const Rectf clipper(500.f, 0.f, 600.f, 100.f);
    BOOST_TEST(countVertices("[bg-colour='FF0000FF']Text", &clipper) == countVertices("Text", &clipper));
}

BOOST_AUTO_TEST_CASE(IncrementalPlainTextEditMatchesFullRender)
{
    Font* const font = &d_font;

    const auto checkEqual = [font](const RenderedText& inc, const String& text)
    {
        RenderedText full;
        BOOST_TEST_REQUIRE(full.renderText(text, nullptr, font, DefaultParagraphDirection::LeftToRight));
        full.updateFormatting(300.f);

        BOOST_TEST(inc.getLineCount() == full.getLineCount());
        BOOST_TEST(std::abs(inc.getExtents().d_width - full.getExtents().d_width) < 0.01f);
        BOOST_TEST(std::abs(inc.getExtents().d_height - full.getExtents().d_height) < 0.01f);
        for (size_t i = 0; i <= text.size(); ++i)
        {
            Rectf incRect, fullRect;
            BOOST_TEST(inc.getTextIndexBounds(i, incRect) == full.getTextIndexBounds(i, fullRect));
            BOOST_TEST(std::abs(incRect.left() - fullRect.left()) < 0.01f);
            BOOST_TEST(std::abs(incRect.top() - fullRect.top()) < 0.01f);
        }
    };

    String text = "first line\nsecond line\nthird line";
    RenderedText inc;
    BOOST_TEST_REQUIRE(inc.renderText(text, nullptr, font, DefaultParagraphDirection::LeftToRight));
    inc.updateFormatting(300.f);

    // Insert inside middle paragraph
    text.insert(17, "XYZ");
    BOOST_TEST_REQUIRE(inc.updatePlainTextEdit(text, 17, 0, 3, font, DefaultParagraphDirection::LeftToRight));
    inc.updateFormatting(300.f);
    checkEqual(inc, text);

    // Delete entire middle paragraph content leaving it empty
    text.erase(11, 14);
    BOOST_TEST_REQUIRE(inc.updatePlainTextEdit(text, 11, 14, 0, font, DefaultParagraphDirection::LeftToRight));
    inc.updateFormatting(300.f);
    checkEqual(inc, text);

    // Inserting or deleting across a newline must fall back to full renderText()
    String withNewline = text;
    withNewline.insert(2, "\n");
    BOOST_TEST(!inc.updatePlainTextEdit(withNewline, 2, 0, 1, font, DefaultParagraphDirection::LeftToRight));
    String merged = text;
    merged.erase(10, 1);
    BOOST_TEST(!inc.updatePlainTextEdit(merged, 10, 1, 0, font, DefaultParagraphDirection::LeftToRight));

    // The text has changed at a second place
    BOOST_TEST(!inc.updatePlainTextEdit("a" + text + "\n", 0, 0, 1, font, DefaultParagraphDirection::LeftToRight));
}

BOOST_AUTO_TEST_CASE(VerticalClipRectSkipsOffscreenParagraphs)
{
    String text;
    for (int i = 0; i < 40; ++i)
        text += "Paragraph line " + std::to_string(i) + "\n";

    const size_t fullVerts = countVertices(text);
    const Rectf clip(0.f, 0.f, 400.f, 50.f);
    const size_t clippedVerts = countVertices(text, &clip);
    BOOST_TEST(clippedVerts > 0u);
    BOOST_TEST(clippedVerts < fullVerts / 4u);
}

BOOST_AUTO_TEST_SUITE_END()
