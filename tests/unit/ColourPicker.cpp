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
#ifdef CEGUI_TEST_COMMON_DIALOGS

#include "CEGUI/CommonDialogs/ColourPicker/ColourPicker.h"
#include "CEGUI/CommonDialogs/ColourPicker/Conversions.h"
#include "CEGUI/CommonDialogs/Module.h"
#include "CEGUI/SchemeManager.h"
#include "CEGUI/WindowManager.h"
#include "TestContext.h"

#include <boost/test/unit_test.hpp>

using namespace CEGUI;

namespace
{
struct ColourPickerFixture
{
    ColourPickerFixture()
    {
        static bool s_loaded = false;
        if (!s_loaded)
        {
            initialiseCEGUICommonDialogs();
            SchemeManager::getSingleton().createFromFile("VanillaSkin.scheme");
            SchemeManager::getSingleton().createFromFile("VanillaCommonDialogs.scheme");
            s_loaded = true;
        }

        d_root->setSize(USize(cegui_reldim(1), cegui_reldim(1)));
        d_context.d_context.setRootWindow(d_root);
        d_picker = d_root->createChild("Vanilla/ColourPicker");
        d_picker->setArea(UVector2(cegui_absdim(10), cegui_absdim(10)), USize(cegui_absdim(40), cegui_absdim(40)));
        d_picker->subscribeEvent(CEGUI::ColourPicker::EventClosedPicker, [this] { ++d_closeEvents; });
    }

    void click()
    {
        d_context.d_context.injectMousePosition(30, 30);
        d_context.d_context.injectMouseButtonDown(MouseButton::Left);
        d_context.d_context.injectMouseButtonUp(MouseButton::Left);
    }

    //! The dialog is a second child of the root window
    bool isDialogOpen() const { return d_root->getChildCount() == 2; }

    int d_closeEvents = 0;
    TestContext d_context{Sizef(800, 600)};
    CEGUI::Window* const d_root = WindowManager::getSingleton().createWindow("DefaultWindow");
    CEGUI::Window* d_picker;
};
}

BOOST_FIXTURE_TEST_SUITE(ColourPickerTests, ColourPickerFixture)

BOOST_AUTO_TEST_CASE(HidingClosesTheDialog)
{
    click();
    BOOST_TEST_REQUIRE(isDialogOpen());

    d_picker->hide();
    BOOST_TEST(!isDialogOpen());
    BOOST_TEST(d_closeEvents == 1);

    d_picker->show();
    BOOST_TEST(!isDialogOpen());
    click();
    BOOST_TEST(isDialogOpen());
}

BOOST_AUTO_TEST_CASE(DestroyingClosesTheSharedDialog)
{
    d_root->createChild("Vanilla/ColourPicker"); // keeps the dialog alive
    click();
    BOOST_TEST_REQUIRE(d_root->getChildCount() == 3);

    d_root->destroyChild(d_picker);
    BOOST_TEST(d_root->getChildCount() == 1);
    BOOST_TEST(d_closeEvents == 1);
}

BOOST_AUTO_TEST_CASE(HidingWithoutADialogDoesNothing)
{
    d_picker->hide();
    BOOST_TEST(d_closeEvents == 0);
}

BOOST_AUTO_TEST_CASE(ConversionsKeepTheColour)
{
    int changed = 0;
    for (int r = 0; r < 256; r += 5)
        for (int g = 0; g < 256; g += 5)
            for (int b = 0; b < 256; b += 5)
            {
                const RGB_Colour colour(static_cast<unsigned char>(r), static_cast<unsigned char>(g), static_cast<unsigned char>(b));
                const RGB_Colour results[] = {
                    ColourPickerConversions::toRGB(ColourPickerConversions::toCeguiColour(colour)),
                    ColourPickerConversions::toRGB(ColourPickerConversions::toHSV(colour)),
                    ColourPickerConversions::toRGB(ColourPickerConversions::toLab(colour))};
                for (const RGB_Colour& result : results)
                    if (result.r != colour.r || result.g != colour.g || result.b != colour.b)
                        ++changed;
            }
    BOOST_TEST(changed == 0);
}

BOOST_AUTO_TEST_SUITE_END()

#endif
