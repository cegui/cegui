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
#include "CEGUI/FontManager.h"
#include "CEGUI/GeometryBuffer.h"
#include "CEGUI/Renderer.h"
#include "CEGUI/System.h"
#include "CEGUI/text/Font.h"
#include "CEGUI/text/LegacyTextParser.h"
#include "CEGUI/text/RenderedText.h"

#include <boost/test/data/monomorphic.hpp>
#include <boost/test/data/test_case.hpp>
#include <boost/test/unit_test.hpp>

using namespace CEGUI;
namespace bdata = boost::unit_test::data;

struct TextPaddingFixture : TestContext
{
    TextPaddingFixture() : TestContext(Sizef(800.f, 600.f)) {}

    RenderedText render(const String& text, float areaWidth = 10000.f)
    {
        RenderedText renderedText;
        renderedText.setWordWrapEnabled(true);
        renderedText.renderText(text, &d_parser, &d_font);
        renderedText.updateDynamicObjectExtents(nullptr);
        renderedText.updateFormatting(areaWidth);
        return renderedText;
    }

    Sizef getSize(const String& text) { return render(text).getExtents(); }
    float getWidth(const String& text) { return getSize(text).d_width; }
    float getHeight(const String& text) { return getSize(text).d_height; }

    //! Returns the area of the character that is at the index in the text with tags
    Rectf getBounds(const RenderedText& renderedText, size_t index)
    {
        Rectf bounds;
        BOOST_TEST_REQUIRE(renderedText.getTextIndexBounds(index, bounds));
        return bounds;
    }

    size_t countVertices(const String& text, const Rectf& clipRect)
    {
        std::vector<GeometryBuffer*> buffers;
        render(text).createRenderGeometry(buffers, glm::vec2(0.f, 0.f), nullptr, &clipRect);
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

BOOST_AUTO_TEST_SUITE(TextPaddingTests, *boost::unit_test::tolerance(0.01f))

BOOST_FIXTURE_TEST_CASE(SidesAreAddedOncePerTag, TextPaddingFixture)
{
    const float width = getWidth("abcd");
    BOOST_TEST(getWidth("[left-padding='10']abcd") == width + 10.f);
    BOOST_TEST(getWidth("[right-padding='7']abcd") == width + 7.f);
    BOOST_TEST(getWidth("[padding='l:10 t:0 r:7 b:0']abcd") == width + 17.f);
    BOOST_TEST(getWidth("ab[left-padding='10']cd") == width + 10.f);

    // Other tags do not add it again
    BOOST_TEST(getWidth("[left-padding='10']ab[underline='true']cd") == width + 10.f);
    BOOST_TEST(getWidth("[left-padding='10'][colour='FF00FF00']ab[top-padding='2']cd") == width + 10.f);

    // Another padding tag starts another padded part, also with the same value
    BOOST_TEST(getWidth("[left-padding='10']ab[left-padding='10']cd") == width + 20.f);
    BOOST_TEST(getWidth("[padding='l:0 t:0 r:7 b:0']ab[padding='l:0 t:0 r:0 b:0']cd") == width + 7.f);
    BOOST_TEST(getWidth("[left-padding='10']ab[reset='full']cd") == width + 10.f);
}

BOOST_FIXTURE_TEST_CASE(ImagesAreAPartOfTheText, TextPaddingFixture)
{
    const String image = "[image-size='w:20 h:10'][image='TaharezLook/MenuLeft']";
    const float width = getWidth(image + "ab");
    BOOST_TEST(getWidth("[left-padding='10']" + image + "ab") == width + 10.f);
    BOOST_TEST(getWidth("[right-padding='5']" + image + "[right-padding='0']ab") == width + 5.f);
}

BOOST_FIXTURE_TEST_CASE(EveryLineIsPadded, TextPaddingFixture)
{
    const String text = "aaaa aaaa aaaa aaaa";
    const float width = getWidth("aaaa aaaa");
    const float spaceWidth = getWidth("a a") - getWidth("aa"); // A space at the end of a line needs room before it is skipped

    const RenderedText padded = render("[padding='l:10 t:0 r:5 b:0']" + text, width + spaceWidth + 16.f);
    BOOST_TEST(padded.getLineCount() == 2u);
    BOOST_TEST(padded.getExtents().d_width == width + 15.f);
    const size_t start = String("[padding='l:10 t:0 r:5 b:0']").length();
    BOOST_TEST(getBounds(padded, start).left() == 10.f);
    BOOST_TEST(getBounds(padded, start + 10).left() == 10.f);
    BOOST_TEST(getBounds(padded, start + 10).top() == d_font.getFontHeight());

    // The right padding needs its space too
    BOOST_TEST(render("[padding='l:10 t:0 r:5 b:0']" + text, width + 14.f).getLineCount() == 4u);
    BOOST_TEST(getWidth("[left-padding='10']a\nabcd") == getWidth("abcd") + 10.f);
}

BOOST_FIXTURE_TEST_CASE(TopAndBottomIncreaseTheLine, TextPaddingFixture)
{
    const float height = d_font.getFontHeight();
    BOOST_TEST(getHeight("[padding='l:0 t:3 r:0 b:4']a") == height + 7.f);

    // Every part of the line counts, not only the first of the tallest ones
    BOOST_TEST(getHeight("a[bottom-padding='4']b") == height + 4.f);
    BOOST_TEST(getHeight("[top-padding='3']a[top-padding='0'][bottom-padding='4']b") == height + 4.f);
    BOOST_TEST(getHeight("a\n[top-padding='3']b") == 2.f * height + 3.f);

    // Once for images
    BOOST_TEST(getHeight("[padding='l:0 t:3 r:0 b:4'][image-size='w:20 h:50'][image='TaharezLook/MenuLeft']") == 57.f);
}

BOOST_FIXTURE_TEST_CASE(BottomPaddingMovesTheTextUp, TextPaddingFixture)
{
    const float height = d_font.getFontHeight();
    const String text = "a[bottom-padding='4']b";
    const RenderedText renderedText = render(text);
    BOOST_TEST(getBounds(renderedText, 0).top() == 4.f);
    BOOST_TEST(getBounds(renderedText, text.length() - 1).top() == 0.f);
    BOOST_TEST(getBounds(renderedText, text.length() - 1).getHeight() == height);

    const String centred = "a[vert-formatting='CentreAligned'][top-padding='6']b[padding='l:0 t:0 r:0 b:0']c";
    BOOST_TEST(getBounds(render(centred), centred.length() - 1).top() == 3.f);
    BOOST_TEST(getBounds(render(centred), centred.find(']', centred.find("top-")) + 1).top() == 6.f);
}

BOOST_FIXTURE_TEST_CASE(HitTestingFollowsThePadding, TextPaddingFixture)
{
    const String text = "a[padding='l:10 t:0 r:8 b:0']b[padding='l:0 t:0 r:0 b:0']c";
    const RenderedText renderedText = render(text);
    const size_t indexB = text.find("]b") + 1;
    const size_t indexC = text.length() - 1;
    const Rectf a = getBounds(renderedText, 0);
    const Rectf b = getBounds(renderedText, indexB);
    const Rectf c = getBounds(renderedText, indexC);
    BOOST_TEST(b.left() == a.right() + 10.f);
    BOOST_TEST(c.left() == b.right() + 8.f);

    for (const auto& item : {std::make_pair(a, size_t(0)), std::make_pair(b, indexB), std::make_pair(c, indexC)})
    {
        float relPos = -1.f;
        const glm::vec2 centre(item.first.left() + item.first.getWidth() * 0.5f, 2.f);
        BOOST_TEST(renderedText.getTextIndexAtPoint(centre, &relPos) == item.second);
        BOOST_TEST(relPos == 0.5f, boost::test_tools::tolerance(0.2f));
    }

    float relPos = -1.f;
    BOOST_TEST(renderedText.getTextIndexAtPoint(glm::vec2(b.left() - 5.f, 2.f), &relPos) == indexB);
    BOOST_TEST(relPos == 0.f);
}

BOOST_FIXTURE_TEST_CASE(BackgroundStartsAtItsText, TextPaddingFixture)
{
    const float width = getWidth("aaaa");
    const Rectf firstHalf(0.f, 0.f, width - 1.f, 100.f);
    const size_t count = countVertices("aaaab", firstHalf);
    BOOST_TEST(countVertices("aaaa[bg-colour='FF0000FF']b", firstHalf) == count);
    BOOST_TEST(countVertices("[bg-colour='FF0000FF']aaaa[bg-colour='00000000']b", firstHalf) > count);
}

BOOST_FIXTURE_TEST_CASE(LetterSpacingIsBetweenCharacters, TextPaddingFixture)
{
    const float width = getWidth("aaaa");
    BOOST_TEST(getWidth("[letter-spacing='3']aaaa") == width + 9.f);
    BOOST_TEST(getWidth("[letter-spacing='-1']aaaa") == width - 3.f);
    BOOST_TEST(getWidth("[letter-spacing='3']aaaa[letter-spacing='0']a") == getWidth("aaaaa") + 12.f);
    BOOST_TEST(getWidth("[letter-spacing='3'][reset='font']aaaa") == width);
    BOOST_TEST(getWidth("[letter-spacing='3'][reset='full']aaaa") == width);
    BOOST_TEST(getWidth("[letter-spacing='x']aaaa") == width);
}

BOOST_DATA_TEST_CASE_F(TextPaddingFixture, ExtremeValuesAreLaidOut,
    bdata::make({"-1000", "0", "0.25", "100000"}), value)
{
    for (const char* const tag : {"left-padding", "right-padding", "top-padding", "bottom-padding", "letter-spacing"})
    {
        BOOST_TEST_CONTEXT(tag)
        {
            const String text = String("one [") + tag + "='" + value + "']two   three[image='TaharezLook/MenuLeft'] four\n\nfive";
            const RenderedText renderedText = render(text, 50.f);
            BOOST_TEST(renderedText.getLineCount() >= 3u);
            BOOST_TEST(renderedText.getExtents().d_height >= 0.f);
            countVertices(text, Rectf(0.f, 0.f, 100.f, 100.f));
        }
    }
}

BOOST_AUTO_TEST_SUITE_END()
