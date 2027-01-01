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
#include "CEGUI/text/Font.h"
#include "CEGUI/FontManager.h"
#include "CEGUI/GeometryBuffer.h"
#include "CEGUI/falagard/WidgetLookFeel.h"
#include "CEGUI/falagard/WidgetLookManager.h"
#include "TestContext.h"

#include <boost/test/data/monomorphic.hpp>
#include <boost/test/data/test_case.hpp>
#include <boost/test/unit_test.hpp>

using namespace CEGUI;
namespace bdata = boost::unit_test::data;

struct StaticTextFixture : TestContext
{
    StaticTextFixture() : TestContext(Sizef(800.f, 600.f))
    {
        d_context.setRootWindow(WindowManager::getSingleton().createWindow("DefaultWindow"));
        d_window = d_context.getRootWindow()->createChild("TaharezLook/StaticText");
        d_window->setProperty("WordWrap", "true");
        d_window->setProperty("VertScrollbar", "true");
        d_window->setSize(USize(cegui_absdim(100.f), cegui_absdim(60.f)));
    }

    float getWidth() const { return d_window->getPixelSize().d_width; }

    //! Checks that the window has the smallest width that shows the whole text without a scrollbar
    void checkFits()
    {
        const Window* const scrollbar = d_window->getChild("__auto_vscrollbar__");
        d_window->getProperty("VertExtent"); // updates the scrollbars
        BOOST_TEST(!scrollbar->isVisible());

        const float width = getWidth();
        d_window->setAdjustWidthToContent(false);
        d_window->setAdjustHeightToContent(false);
        d_window->setWidth(cegui_absdim(width - 4.f));
        d_window->getProperty("VertExtent");
        BOOST_TEST(scrollbar->isVisible());
    }

    Window* d_window;
    const String d_longText = "Some words that need more than one line in a window with a fixed height of sixty pixels";
};

BOOST_FIXTURE_TEST_SUITE(StaticTextTests, StaticTextFixture)

BOOST_AUTO_TEST_CASE(WrappedTextAdjustsTheWidth)
{
    d_window->setAdjustWidthToContent(true);
    d_window->setText(d_longText);
    const float width = getWidth();
    BOOST_TEST(width > 100.f);
    BOOST_TEST(width < 800.f);

    // The previous size does not matter
    d_window->setText("Short");
    BOOST_TEST(getWidth() < 100.f);
    d_window->setText(d_longText);
    BOOST_TEST(getWidth() == width);
    checkFits();
}

BOOST_AUTO_TEST_CASE(AlignmentAfterTheSizeWasAdjusted)
{
    d_window->setProperty("WordWrap", "false");
    d_window->setText("Short");
    const auto getTextLeft = [this]()
    {
        d_window->draw();
        return d_window->getGeometryBuffers().back()->getVertexData().front();
    };
    const float left = getTextLeft();

    // A single line is centred while the width is adjusted
    d_window->setAdjustWidthToContent(true);
    getTextLeft();
    d_window->setAdjustWidthToContent(false);
    d_window->setWidth(cegui_absdim(100.f));
    BOOST_TEST(getTextLeft() == left);
}

BOOST_DATA_TEST_CASE(SizeOfAFontInATagChanges, bdata::make({"TaharezLook/StaticText", "TaharezLook/Label"}), type)
{
    FontManager& fonts = FontManager::getSingleton();
    Font& font = fonts.createFreeTypeFont("TagFont", 12.f, FontSizeUnit::Pixels, true, "DejaVuSans.ttf");
    Window* const window = d_context.getRootWindow()->createChild(type);
    window->setFont("DejaVuSans-12");
    window->setText("[font='TagFont']Text");
    d_context.draw();

    bool isInvalidated = false;
    window->subscribeEvent(Window::EventInvalidated, [&](const EventArgs&) { isInvalidated = true; return true; });
    font.setProperty("Size", "24");
    BOOST_TEST(isInvalidated);

    WindowManager::getSingleton().destroyWindow(window);
    fonts.destroy("TagFont");
}

BOOST_AUTO_TEST_CASE(ExtentFollowsAFontInATag)
{
    FontManager& fonts = FontManager::getSingleton();
    Font& font = fonts.createFreeTypeFont("TagFont", 12.f, FontSizeUnit::Pixels, true, "DejaVuSans.ttf");
    d_window->setFont("DejaVuSans-12");
    d_window->setText("[font='TagFont']Text");
    const float width = d_window->getProperty<float>("HorzExtent");
    font.setProperty("Size", "24");
    BOOST_TEST(d_window->getProperty<float>("HorzExtent") > width * 1.5f);

    d_window->setText("");
    fonts.destroy("TagFont");
}

BOOST_AUTO_TEST_CASE(WindowsOfALookKeepTheirOwnText)
{
    FontManager& fonts = FontManager::getSingleton();
    Font& font = fonts.createFreeTypeFont("LabelFont", 12.f, FontSizeUnit::Pixels, true, "DejaVuSans.ttf");
    Window* const root = d_context.getRootWindow();
    Window* const shortLabel = root->createChild("TaharezLook/Label");
    Window* const longLabel = root->createChild("TaharezLook/Label");
    shortLabel->setFont(&font);
    longLabel->setFont(&font);
    shortLabel->setText("Text");
    longLabel->setText("A much longer text");

    const TextComponent& component =
        WidgetLookManager::getSingleton().getWidgetLook("TaharezLook/Label").getImagerySection("Label").getTextComponents().front();
    const Sizef& shortExtent = component.getTextExtent(*shortLabel);
    const Sizef& longExtent = component.getTextExtent(*longLabel);
    const float width = shortExtent.d_width;
    BOOST_TEST(longExtent.d_width > width * 2.f);

    font.setProperty("Size", "24");
    BOOST_TEST(component.getTextExtent(*shortLabel).d_width > width * 1.5f);

    shortLabel->setText("A much longer text");
    BOOST_TEST(component.getTextExtent(*shortLabel).d_width == component.getTextExtent(*longLabel).d_width);

    WindowManager::getSingleton().destroyWindow(longLabel);
    shortLabel->setText("");
    BOOST_TEST(component.getTextExtent(*shortLabel).d_width == 0.f);

    WindowManager::getSingleton().destroyWindow(shortLabel);
    fonts.destroy("LabelFont");
}

BOOST_AUTO_TEST_SUITE_END()
