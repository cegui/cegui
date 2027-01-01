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
#include "CEGUI/Exceptions.h"
#include "CEGUI/FontManager.h"
#include "CEGUI/ImageManager.h"
#include "CEGUI/text/PixmapFont.h"

#include <boost/test/data/monomorphic.hpp>
#include <boost/test/data/test_case.hpp>
#include <boost/test/unit_test.hpp>

using namespace CEGUI;
namespace bdata = boost::unit_test::data;

struct PixmapFontFixture
{
    PixmapFontFixture() :
        d_font(static_cast<PixmapFont&>(FontManager::getSingleton().createPixmapFont("FairChar", "FairChar.imageset", "imagesets")))
    {
    }

    ~PixmapFontFixture() { FontManager::getSingleton().destroy("FairChar"); }

    PixmapFont& d_font;
};

BOOST_FIXTURE_TEST_SUITE(PixmapFontTests, PixmapFontFixture)

BOOST_AUTO_TEST_CASE(MappingProperty)
{
    BOOST_TEST(!d_font.isCodepointAvailable('A'));
    const std::uint32_t revision = Font::getGlobalRevision();
    d_font.setProperty("Mapping", "65,12.5,A");
    BOOST_TEST(Font::getGlobalRevision() != revision);
    BOOST_TEST(d_font.isCodepointAvailable('A'));
}

BOOST_DATA_TEST_CASE(InvalidMappingsAreRejected, bdata::make({"", "65", "65,12.5", "65,12.5,"}), mapping)
{
    BOOST_CHECK_THROW(d_font.setProperty("Mapping", mapping), InvalidRequestException);
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE(FontLoadingTests)

BOOST_AUTO_TEST_CASE(LoadedPixmapFontIsRegistered)
{
    FontManager& fonts = FontManager::getSingleton();
    const auto loaded = fonts.createFromFile("FairChar-30.font");
    BOOST_TEST_REQUIRE(loaded.size() == 1u);
    BOOST_TEST_REQUIRE(fonts.isDefined("FairChar"));
    BOOST_TEST(&fonts.get("FairChar") == loaded.front());
    fonts.destroy("FairChar");
}

BOOST_AUTO_TEST_CASE(BrokenFontIsRemoved)
{
    FontManager& fonts = FontManager::getSingleton();
    BOOST_CHECK_THROW(fonts.createFromString(R"(<Fonts version="4">
        <Font name="BrokenFont" filename="FairChar.imageset" type="Pixmap">
            <Mapping codepoint="65" image="Unknown" />
        </Font>
    </Fonts>)"), Exception);
    BOOST_TEST(!fonts.isDefined("BrokenFont"));
}

BOOST_AUTO_TEST_CASE(DestroyedFontsAreNotUsed)
{
    FontManager& fonts = FontManager::getSingleton();
    Font& ownFont = fonts.createFreeTypeFont("Own", 12.f, FontSizeUnit::Points, true, "DejaVuSans.ttf");
    Font& defaultFont = fonts.createFreeTypeFont("Default", 14.f, FontSizeUnit::Points, true, "DejaVuSans.ttf");

    TestContext context(Sizef(800.f, 600.f));
    Window* const root = WindowManager::getSingleton().createWindow("DefaultWindow");
    Window* const label = root->createChild("TaharezLook/Label");
    Window* const editbox = root->createChild("TaharezLook/Editbox");
    context.d_context.setRootWindow(root);
    context.d_context.setDefaultFont(&defaultFont);
    label->setText("Label");
    editbox->setText("Text");
    editbox->setFont(&ownFont);
    editbox->activate();
    context.d_context.draw();

    fonts.destroy("Own");
    BOOST_TEST(!editbox->getFont());
    BOOST_TEST((editbox->getEffectiveFont() == &defaultFont));
    context.d_context.draw();

    int changeCount = 0;
    label->subscribeEvent(Window::EventFontChanged, [&changeCount]() { ++changeCount; });
    fonts.destroy("Default");
    BOOST_TEST(changeCount == 1);
    BOOST_TEST((context.d_context.getDefaultFont() != &defaultFont));
    context.d_context.injectChar('a');
    context.d_context.draw();
}

BOOST_AUTO_TEST_CASE(FontsCanBeLoadedAfterAnError)
{
    FontManager& fonts = FontManager::getSingleton();
    for (int i = 0; i < 2; ++i)
    {
        BOOST_CHECK_THROW(fonts.createFreeTypeFont("Broken", 12.f, FontSizeUnit::Points, true, "FairChar-30.font"), Exception);
        BOOST_TEST(!fonts.isDefined("Broken"));
    }
    BOOST_TEST(fonts.createFreeTypeFont("Valid", 12.f, FontSizeUnit::Points, true, "DejaVuSans.ttf").getFontHeight() > 0.f);
    fonts.destroy("Valid");
}

BOOST_AUTO_TEST_SUITE_END()
