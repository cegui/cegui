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
#include "CEGUI/widgets/MultiColumnList.h"
#include "CEGUI/FontManager.h"
#include "CEGUI/SchemeManager.h"
#include "CEGUI/WindowManager.h"
#include "CEGUI/text/Font.h"
#include "CEGUI/widgets/ListboxTextItem.h"
#include "TestContext.h"

#include <boost/test/unit_test.hpp>

using namespace CEGUI;

namespace
{
const Colour Red(1.f, 0.f, 0.f);
const Colour Green(0.f, 1.f, 0.f);
const Colour Blue(0.f, 0.f, 1.f);

//! The list of this skin has colour properties
const char* getSkinnedListType()
{
    if (!SchemeManager::getSingleton().isDefined("WindowsLookSkin"))
        SchemeManager::getSingleton().createFromFile("WindowsLook.scheme");
    return "WindowsLook/MultiColumnList";
}

struct MultiColumnListFixture
{
    MultiColumnListFixture()
    {
        d_list->setSize(USize(cegui_reldim(1), cegui_reldim(1)));
        d_context.d_context.setRootWindow(d_list);
        d_list->addColumn("A long column title", 0, cegui_absdim(100));
        d_list->addRow(d_item, 0);
        d_list->setProperty("NormalTextColour", PropertyHelper<ColourRect>::toString(ColourRect(Red)));
        d_list->setProperty("SelectedTextColour", PropertyHelper<ColourRect>::toString(ColourRect(Green)));
    }

    Colour getDrawnColour()
    {
        d_context.d_context.draw();
        return d_item->getTextColours().d_top_left;
    }

    float getAutoSizedColumnWidth()
    {
        d_list->autoSizeColumnHeader(0);
        return d_list->getListHeader()->getSegmentFromColumn(0).getPixelSize().d_width;
    }

    TestContext d_context{Sizef(800, 600)};
    CEGUI::MultiColumnList* const d_list = static_cast<CEGUI::MultiColumnList*>(
        WindowManager::getSingleton().createWindow(getSkinnedListType()));
    ListboxTextItem* const d_item = new ListboxTextItem("item");
};
}

BOOST_FIXTURE_TEST_SUITE(MultiColumnList, MultiColumnListFixture)

BOOST_AUTO_TEST_CASE(ItemsHaveTheColourOfTheList)
{
    BOOST_CHECK_EQUAL(getDrawnColour(), Red);

    d_item->setSelected(true);
    d_list->invalidate();
    BOOST_CHECK_EQUAL(getDrawnColour(), Green);
}

BOOST_AUTO_TEST_CASE(ItemKeepsItsOwnColour)
{
    d_item->setTextColours(Blue);
    BOOST_CHECK_EQUAL(getDrawnColour(), Blue);

    d_item->setSelected(true);
    d_list->invalidate();
    BOOST_CHECK_EQUAL(getDrawnColour(), Blue);
}

BOOST_AUTO_TEST_CASE(AutoSizedColumnCanFitItsTitle)
{
    const float itemWidth = getAutoSizedColumnWidth();
    const auto& title = d_list->getListHeader()->getSegmentFromColumn(0);
    const float titleWidth = title.getEffectiveFont()->getTextExtent(title.getText());
    BOOST_TEST(itemWidth < titleWidth);

    d_list->setAutoSizeColumnUsesHeader(true);
    const float width = getAutoSizedColumnWidth();
    BOOST_TEST(width >= titleWidth);
    BOOST_TEST(width < titleWidth + 50); // only the border of the title is added
    BOOST_TEST(getAutoSizedColumnWidth() == width);
}

BOOST_AUTO_TEST_CASE(ItemUsesTheNewFontOfTheList)
{
    const float width = d_item->getPixelSize().d_width;
    Font* const font = FontManager::createFromFile("DejaVuSans-14.font").front();
    d_list->setFont(font);
    BOOST_TEST(d_item->getPixelSize().d_width > width);

    d_list->setFont(nullptr);
    FontManager::getSingleton().destroy(*font);
}

BOOST_AUTO_TEST_CASE(ItemWithoutAListHasASize)
{
    ListboxTextItem item("item");
    item.setFont(d_list->getEffectiveFont());
    BOOST_TEST(item.getPixelSize().d_width == d_item->getPixelSize().d_width);
}

BOOST_AUTO_TEST_CASE(CopiedHeaderCanHaveNoColumns)
{
    Window* const header = WindowManager::getSingleton().createWindow("TaharezLook/ListHeader");
    Window* copy = nullptr;
    BOOST_CHECK_NO_THROW(copy = header->clone());
    WindowManager::getSingleton().destroyWindow(header);
    if (copy)
        WindowManager::getSingleton().destroyWindow(copy);
}

BOOST_AUTO_TEST_SUITE_END()
