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
#include "TestContext.h"
#include "CEGUI/FontManager.h"
#include "CEGUI/widgets/Editbox.h"

#include <boost/test/unit_test.hpp>

#include <vector>

using namespace CEGUI;

struct EditboxFixture : TestContext
{
    EditboxFixture() :
        TestContext(Sizef(400.f, 400.f)),
        d_editbox(static_cast<Editbox*>(WindowManager::getSingleton().createWindow("TaharezLook/Editbox")))
    {
        d_context.setRootWindow(d_editbox);
        d_editbox->activate();
        d_editbox->subscribeEvent(Editbox::EventEditboxFull, [this]() { ++d_fullCount; });
    }

    void type(const std::u32string& text)
    {
        for (const char32_t codePoint : text)
            d_context.injectChar(codePoint);
    }

    Editbox* d_editbox;
    int d_fullCount = 0;
};

BOOST_FIXTURE_TEST_CASE(EditboxTypingWithoutFont, EditboxFixture)
{
    FontManager& fontManager = FontManager::getSingleton();
    std::vector<String> fontNames;
    for (const auto& pair : fontManager.getRegisteredFonts())
        fontNames.push_back(pair.first);
    fontManager.destroyAll();

    type(U"a");
    BOOST_TEST(d_editbox->getText().empty());

    // Load the fonts again for the other tests
    for (const String& name : fontNames)
        fontManager.createFromFile(name + ".font");
}

// std::string has no conversion from UTF-32
#if CEGUI_STRING_CLASS != CEGUI_STRING_CLASS_ASCII

// Umlauts have 2 bytes and the euro sign has 3 bytes in UTF-8
BOOST_FIXTURE_TEST_SUITE(EditboxMaxTextLength, EditboxFixture)

BOOST_AUTO_TEST_CASE(TypingCountsCharacters)
{
    d_editbox->setMaxTextLength(3);
    type(U"ä€ü");
    BOOST_TEST(d_fullCount == 0);
    BOOST_TEST((d_editbox->getText() == String(U"ä€ü")));

    type(U"a");
    BOOST_TEST(d_fullCount == 1);
    BOOST_TEST((d_editbox->getText() == String(U"ä€ü")));
}

BOOST_AUTO_TEST_CASE(ReplacingSelectionCountsCharacters)
{
    d_editbox->setText(String(U"ä€ü"));
    d_editbox->setMaxTextLength(3);
    d_editbox->setSelection(0, String(U"ä").size());
    type(U"€");
    BOOST_TEST(d_fullCount == 0);
    BOOST_TEST((d_editbox->getText() == String(U"€€ü")));
}

BOOST_AUTO_TEST_CASE(FittingTextIsNotTrimmed)
{
    d_editbox->setText(String(U"ä€ü"));
    d_editbox->setMaxTextLength(3);
    BOOST_TEST((d_editbox->getText() == String(U"ä€ü")));
}

BOOST_AUTO_TEST_CASE(TrimmingKeepsWholeCharacters)
{
    d_editbox->setText(String(U"ä€ü"));
    d_editbox->setMaxTextLength(2);
    BOOST_TEST((d_editbox->getText() == String(U"ä€")));

    d_editbox->setMaxTextLength(0);
    BOOST_TEST(d_editbox->getText().empty());
}

BOOST_AUTO_TEST_SUITE_END()

#endif
