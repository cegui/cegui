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
#include "CEGUI/widgets/MultiLineEditbox.h"
#include "CEGUI/Clipboard.h"
#include "CEGUI/ImageManager.h"
#include "CEGUI/System.h"
#include "CEGUI/text/TextUtils.h"

#include <boost/test/data/monomorphic.hpp>
#include <boost/test/data/test_case.hpp>
#include <boost/test/unit_test.hpp>

#include <random>
#include <vector>

using namespace CEGUI;
namespace bdata = boost::unit_test::data;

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

    void press(Key::Scan key)
    {
        d_context.injectKeyDown(key);
        d_context.injectKeyUp(key);
    }

    void click(float x, float y)
    {
        d_context.injectTimePulse(1.f); // Wait, so two clicks are not a double click
        d_context.injectMousePosition(x, y);
        d_context.injectMouseButtonDown(MouseButton::Left);
        d_context.injectMouseButtonUp(MouseButton::Left);
    }

    void setSize(float width, float height)
    {
        d_editbox->setSize(USize(UDim(0.f, width), UDim(0.f, height)));
    }

    Editbox* d_editbox;
    int d_fullCount = 0;
};

BOOST_FIXTURE_TEST_SUITE(EditboxTests, EditboxFixture)

BOOST_AUTO_TEST_CASE(TypingWithoutFont)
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

BOOST_AUTO_TEST_CASE(PasteInsertsWhatFits)
{
    d_editbox->setText("ab");
    d_editbox->setMaxTextLength(4);
    d_editbox->setCaretIndex(1);

    Clipboard& clipboard = *System::getSingleton().getClipboard();
    clipboard.setText("123");
    BOOST_TEST(d_editbox->performPaste(clipboard));
    BOOST_TEST(d_editbox->getText() == "a12b");
    BOOST_TEST(d_editbox->getCaretIndex() == 3u);
    BOOST_TEST(d_fullCount == 1);

    BOOST_TEST(!d_editbox->performPaste(clipboard));
    BOOST_TEST(d_editbox->getText() == "a12b");
}

BOOST_AUTO_TEST_CASE(ArrowKeysLeaveSelectionAtItsEnds)
{
    d_editbox->setText("abcdef");

    d_editbox->setCaretIndex(4);
    d_editbox->setSelection(1, 4);
    press(Key::Scan::ArrowLeft);
    BOOST_TEST(d_editbox->getCaretIndex() == 1u);
    BOOST_TEST(d_editbox->getSelectionLength() == 0u);

    d_editbox->setSelection(1, 4);
    press(Key::Scan::ArrowRight);
    BOOST_TEST(d_editbox->getCaretIndex() == 4u);
    BOOST_TEST(d_editbox->getSelectionLength() == 0u);
}

BOOST_AUTO_TEST_CASE(ShiftExtendsSelectionSetByCode)
{
    d_editbox->setText("abcdef");
    d_editbox->setCaretIndex(4);
    d_editbox->setSelection(2, 4);

    d_context.injectKeyDown(Key::Scan::LeftShift);
    press(Key::Scan::ArrowRight);
    d_context.injectKeyUp(Key::Scan::LeftShift);
    BOOST_TEST(d_editbox->getSelectionStart() == 2u);
    BOOST_TEST(d_editbox->getSelectionEnd() == 5u);
}

BOOST_AUTO_TEST_CASE(DoubleClickAtWordStartSelectsThatWord)
{
    setSize(300.f, 40.f);
    d_editbox->setText("one two");

    // Find the start of the second word
    float x = 0.f;
    while (x < 300.f && d_editbox->getCaretIndex() != 4)
        click(++x, 20.f);
    BOOST_TEST_REQUIRE(d_editbox->getCaretIndex() == 4u);

    d_context.injectMouseButtonDoubleClick(MouseButton::Left);
    BOOST_TEST(d_editbox->getSelectionStart() == 4u);
    BOOST_TEST(d_editbox->getSelectionEnd() == 7u);
}

BOOST_DATA_TEST_CASE(ClickAboveOrBelowTextMovesCaret, bdata::make({20.f, 180.f}), y)
{
    setSize(300.f, 200.f);
    d_editbox->setText("abcdefghijklmnop");

    click(60.f, 100.f);
    const size_t index = d_editbox->getCaretIndex();
    BOOST_TEST_REQUIRE(index > 0u);
    BOOST_TEST_REQUIRE(index < 16u);

    d_editbox->setCaretIndex(0);
    click(60.f, y);
    BOOST_TEST(d_editbox->getCaretIndex() == index);
}

BOOST_AUTO_TEST_CASE(EditedTextLooksLikeTheSameTextSetAtOnce)
{
    auto* const editbox = static_cast<MultiLineEditbox*>(WindowManager::getSingleton().createWindow("TaharezLook/MultiLineEditbox"));
    d_context.setRootWindow(editbox);
    editbox->setSize(USize(UDim(0.f, 300.f), UDim(0.f, 200.f)));
    editbox->setWordWrapEnabled(false);
    editbox->setText("first line\nsecond line\n\nthird line");
    editbox->activate();

    std::mt19937 random(1);
    for (int i = 0; i < 300; ++i)
    {
        const size_t length = editbox->getText().size() + 1;
        switch (random() % 8)
        {
            case 0: editbox->performUndo(); break;
            case 1: press(Key::Scan::Return); break;
            case 2: editbox->setSelection(random() % length, random() % length); press(Key::Scan::DeleteKey); break;
            case 3: editbox->setSelection(random() % length, random() % length); type(U"b"); break;
            case 4: editbox->setCaretIndex(random() % length); press(Key::Scan::Backspace); break;
            case 5: type(U"cd"); break; // The second letter is typed before the text is shown
            default: editbox->setCaretIndex(random() % length); type(U"a"); break;
        }

        RenderedText expected;
        BOOST_TEST_REQUIRE(expected.renderText(editbox->getText(), nullptr, editbox->getEffectiveFont(), editbox->getDefaultParagraphDirection()));
        expected.updateFormatting(300.f);

        const RenderedText& actual = editbox->getRenderedText();
        BOOST_TEST_REQUIRE(actual.getLineCount() == expected.getLineCount());
        for (size_t idx = 0; idx <= editbox->getText().size(); ++idx)
        {
            Rectf actualArea, expectedArea;
            BOOST_TEST_REQUIRE(actual.getTextIndexBounds(idx, actualArea) == expected.getTextIndexBounds(idx, expectedArea));
            BOOST_TEST_REQUIRE(actualArea == expectedArea);
        }
    }
}

BOOST_AUTO_TEST_CASE(UndoScrollsToCaret)
{
    setSize(100.f, 40.f);
    d_editbox->setText("a long text that does not fit into the edit box");
    d_editbox->setCaretIndex(d_editbox->getText().size());
    type(U"x");
    press(Key::Scan::Home);
    BOOST_TEST(d_editbox->getTextOffsetX() == 0.f);

    BOOST_TEST(d_editbox->performUndo());
    BOOST_TEST(d_editbox->getTextOffsetX() > 0.f);

    press(Key::Scan::Home);
    BOOST_TEST(d_editbox->performRedo());
    BOOST_TEST(d_editbox->getTextOffsetX() > 0.f);
}

BOOST_AUTO_TEST_CASE(ScrollPositionStaysInsideText)
{
    const char* const text = "a long text that does not fit";
    setSize(100.f, 40.f);
    d_editbox->setText(text);
    press(Key::Scan::End);
    BOOST_TEST_REQUIRE(d_editbox->getTextOffsetX() > 0.f);

    setSize(390.f, 40.f);
    d_editbox->getRenderedText();
    BOOST_TEST(d_editbox->getTextOffsetX() == 0.f);

    setSize(100.f, 40.f);
    press(Key::Scan::End);
    BOOST_TEST_REQUIRE(d_editbox->getTextOffsetX() > 0.f);

    d_editbox->setText("a");
    d_editbox->getRenderedText();
    BOOST_TEST(d_editbox->getTextOffsetX() == 0.f);
}

#if !defined(CEGUI_REGEX_MATCHER_NONE)
BOOST_AUTO_TEST_CASE(TextSetByCodeIsValidated)
{
    d_editbox->setValidationString("[0-9]*");
    int changes = 0;
    d_editbox->subscribeEvent(Editbox::EventTextValidityChanged, [&changes]() { ++changes; });

    d_editbox->setText("abc");
    BOOST_TEST((d_editbox->getTextMatchState() == RegexMatchState::Invalid));
    BOOST_TEST(d_editbox->getText() == "abc");
    BOOST_TEST(changes == 1);

    d_editbox->setText("123");
    BOOST_TEST((d_editbox->getTextMatchState() == RegexMatchState::Valid));
    BOOST_TEST(changes == 2);

    d_editbox->setText("456");
    BOOST_TEST(changes == 2);
}
#endif

BOOST_AUTO_TEST_CASE(ReadOnlyCursorDoesNotReplaceTheCursor)
{
    const Image* const cursor = &ImageManager::getSingleton().get("TaharezLook/MouseTextBar");
    const Image* const readOnlyCursor = &ImageManager::getSingleton().get("TaharezLook/MouseArrow");
    d_editbox->setCursor(cursor);
    d_editbox->setProperty("ReadOnlyCursorImage", "TaharezLook/MouseArrow");
    d_context.injectMousePosition(10.f, 10.f);
    BOOST_TEST(d_context.getCursorImage() == cursor);

    d_editbox->setReadOnly(true);
    BOOST_TEST(d_context.getCursorImage() == readOnlyCursor);
    BOOST_TEST(d_editbox->getCursor() == cursor);
    d_editbox->setReadOnly(false);
    BOOST_TEST(d_context.getCursorImage() == cursor);

    d_editbox->disable();
    BOOST_TEST(d_context.getCursorImage() == readOnlyCursor);
    d_editbox->enable();
    BOOST_TEST(d_context.getCursorImage() == cursor);

    // The cursor enters the read-only editbox
    d_context.injectMousePosition(-10.f, -10.f);
    d_editbox->setReadOnly(true);
    d_context.injectMousePosition(10.f, 10.f);
    BOOST_TEST(d_context.getCursorImage() == readOnlyCursor);
}

BOOST_AUTO_TEST_CASE(WordBoundaries)
{
    const String text("ab, cd");
    BOOST_TEST(TextUtils::getWordStartIndex(text, 6) == 4u);
    BOOST_TEST(TextUtils::getWordStartIndex(text, 4) == 2u);
    BOOST_TEST(TextUtils::getWordStartIndex(text, 2) == 0u);
    BOOST_TEST(TextUtils::getWordStartIndex(text, 0) == 0u);
    BOOST_TEST(TextUtils::getWordEndIndex(text, 0) == 2u);
    BOOST_TEST(TextUtils::getWordEndIndex(text, 2) == 3u);
    BOOST_TEST(TextUtils::getWordEndIndex(text, 3) == 3u);
    BOOST_TEST(TextUtils::getWordEndIndex(text, 4) == 6u);
}

// std::string has no conversion from UTF-32
#if CEGUI_STRING_CLASS != CEGUI_STRING_CLASS_ASCII

BOOST_AUTO_TEST_CASE(WordsContainUmlauts)
{
    const String text(U"schöne Grüße");
    const size_t second = String(U"schöne ").size();
    BOOST_TEST(TextUtils::getWordEndIndex(text, 0) == second - 1);
    BOOST_TEST(TextUtils::getWordStartIndex(text, text.size()) == second);
}

#endif

BOOST_AUTO_TEST_SUITE_END()

#if CEGUI_STRING_CLASS != CEGUI_STRING_CLASS_ASCII

// Umlauts have 2 bytes and the euro sign has 3 bytes in UTF-8
BOOST_FIXTURE_TEST_SUITE(EditboxMaxTextLengthTests, EditboxFixture)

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
