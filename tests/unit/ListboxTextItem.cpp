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
#include "CEGUI/text/RenderedTextStyle.h"
#include "CEGUI/text/TextParser.h"
#include "CEGUI/widgets/ListboxTextItem.h"

#include <boost/test/unit_test.hpp>

using namespace CEGUI;

//! Replaces every text with one letter
class OneLetterParser : public TextParser
{
public:
    bool parse(const String&, std::u32string& outText, std::vector<size_t>& outOriginalIndices,
        std::vector<uint16_t>&, std::vector<RenderedTextElementPtr>&) override
    {
        outText.push_back('x');
        outOriginalIndices.push_back(0);
        return true;
    }
};

BOOST_AUTO_TEST_SUITE(ListboxTextItemTests)

BOOST_AUTO_TEST_CASE(EnablingTheParsingKeepsACustomParser)
{
    OneLetterParser parser;
    ListboxTextItem item("A long text");
    item.setFont("DejaVuSans-12");
    const float fullWidth = item.getPixelSize().d_width;

    item.setCustomTextParser(&parser);
    const float parsedWidth = item.getPixelSize().d_width;
    BOOST_TEST(parsedWidth < fullWidth);

    item.setTextParsingEnabled(true);
    BOOST_TEST(item.getPixelSize().d_width == parsedWidth);
    item.setTextParsingEnabled(false);
    BOOST_TEST(item.getPixelSize().d_width == fullWidth);
}

BOOST_AUTO_TEST_SUITE_END()
