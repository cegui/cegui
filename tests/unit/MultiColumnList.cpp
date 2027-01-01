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
#include "CEGUI/widgets/ListHeader.h"
#include "CEGUI/widgets/ListHeaderSegment.h"
#include "CEGUI/Exceptions.h"
#include "CEGUI/widgets/MultiColumnList.h"
#include "CEGUI/FontManager.h"
#include "CEGUI/SchemeManager.h"
#include "CEGUI/WindowManager.h"
#include "CEGUI/text/Font.h"
#include "CEGUI/widgets/ListboxTextItem.h"
#include "CEGUI/widgets/Scrollbar.h"
#include "TestContext.h"

#include <boost/test/data/monomorphic.hpp>
#include <boost/test/data/test_case.hpp>
#include <boost/test/unit_test.hpp>

using namespace CEGUI;
namespace bdata = boost::unit_test::data;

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

BOOST_FIXTURE_TEST_SUITE(MultiColumnListTests, MultiColumnListFixture)

BOOST_AUTO_TEST_CASE(ItemsHaveTheColourOfTheList)
{
    BOOST_TEST(getDrawnColour() == Red);

    d_item->setSelected(true);
    d_list->invalidate();
    BOOST_TEST(getDrawnColour() == Green);
}

BOOST_AUTO_TEST_CASE(ItemKeepsItsOwnColour)
{
    d_item->setTextColours(Blue);
    BOOST_TEST(getDrawnColour() == Blue);

    d_item->setSelected(true);
    d_list->invalidate();
    BOOST_TEST(getDrawnColour() == Blue);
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

BOOST_AUTO_TEST_CASE(SortColumnIsSavedOnce)
{
    d_list->addColumn("second", 1, cegui_absdim(100));
    d_list->addColumn("third", 2, cegui_absdim(100));
    d_list->setSortColumnByID(2);

    WindowManager& windows = WindowManager::getSingleton();
    const String layout = windows.getLayoutAsString(*d_list);
    const String property("name=\"SortColumnID\" value=\"2\"");
    BOOST_TEST(layout.find(property) == layout.rfind(property));

    Window* const copy = windows.loadLayoutFromString(layout);
    BOOST_TEST(static_cast<CEGUI::MultiColumnList*>(copy)->getSortColumnID() == 2u);
    windows.destroyWindow(copy);
}

BOOST_AUTO_TEST_SUITE_END()

struct MultiColumnListGridFixture : TestContext
{
    MultiColumnListGridFixture() : TestContext(Sizef(800.f, 600.f))
    {
        d_context.setRootWindow(WindowManager::getSingleton().createWindow("DefaultWindow"));
        d_list = static_cast<CEGUI::MultiColumnList*>(d_context.getRootWindow()->createChild("TaharezLook/MultiColumnList"));
        d_list->setSize(USize(cegui_absdim(400.f), cegui_absdim(300.f)));
        for (unsigned int column = 0; column < 3; ++column)
            d_list->addColumn("Column", column + 10, cegui_absdim(100.f));
        for (const char* text : {"b", "c", "a"})
        {
            const unsigned int row = d_list->addRow(new ListboxTextItem(text), 10);
            d_list->setItem(new ListboxTextItem(String(text) + "2"), 11, row);
            d_list->setItem(new ListboxTextItem(String(text) + "3"), 12, row);
        }
        d_list->setUserSortControlEnabled(false);
    }

    //! The texts of all items, the rows are separated by a space
    String getTexts() const
    {
        String texts;
        for (unsigned int row = 0; row < d_list->getRowCount(); ++row)
        {
            if (row)
                texts += " ";
            for (unsigned int column = 0; column < d_list->getColumnCount(); ++column)
                if (const ListboxItem* const item = d_list->getItemAtGridReference(MCLGridRef(row, column)))
                    texts += item->getText();
        }
        return texts;
    }

    unsigned int select(unsigned int row, unsigned int column)
    {
        d_list->setItemSelectState(MCLGridRef(row, column), true);
        return d_list->getSelectedCount();
    }

    void moveToHeader(float x)
    {
        const Rectf area = d_list->getListHeader()->getUnclippedOuterRect().get();
        d_context.injectMousePosition(area.left() + x, (area.top() + area.bottom()) * 0.5f);
    }

    CEGUI::MultiColumnList* d_list;
};

namespace
{
using Mode = CEGUI::MultiColumnList::SelectionMode;

struct SelectionSample
{
    Mode mode;
    unsigned int first; //!< Number of selected items after the first click
    unsigned int second; //!< Number of selected items after the second click
};

std::ostream& operator <<(std::ostream& stream, const SelectionSample& sample)
{
    return stream << PropertyHelper<Mode>::toString(sample.mode);
}

const SelectionSample SelectionSamples[] = {
    {Mode::RowSingle, 3, 3}, {Mode::RowMultiple, 3, 6},
    {Mode::CellSingle, 1, 1}, {Mode::CellMultiple, 1, 2},
    {Mode::ColumnSingle, 3, 3}, {Mode::ColumnMultiple, 3, 6},
    // Only the second row or column can be selected
    {Mode::NominatedRowSingle, 1, 1}, {Mode::NominatedRowMultiple, 1, 1},
    {Mode::NominatedColumnSingle, 1, 1}, {Mode::NominatedColumnMultiple, 1, 1}};
}

BOOST_FIXTURE_TEST_SUITE(MultiColumnListGridTests, MultiColumnListGridFixture)

BOOST_AUTO_TEST_CASE(ColumnsAndRowsChange)
{
    BOOST_TEST(getTexts() == "bb2b3 cc2c3 aa2a3");
    d_list->moveColumnWithID(12, 0);
    BOOST_TEST(getTexts() == "b3bb2 c3cc2 a3aa2");
    BOOST_TEST(d_list->getColumnWithID(12) == 0u);

    d_list->insertColumn("New", 20, cegui_absdim(50.f), 1);
    BOOST_TEST(d_list->getColumnWithHeaderText("New") == 1u);
    d_list->setItem(new ListboxTextItem("x"), 20, 1);
    BOOST_TEST(getTexts() == "b3bb2 c3xcc2 a3aa2");
    d_list->removeColumnWithID(20);
    d_list->removeColumn(0);
    BOOST_TEST(getTexts() == "bb2 cc2 aa2");

    d_list->insertRow(new ListboxTextItem("d"), 10, 1, 5);
    BOOST_TEST(getTexts() == "bb2 d cc2 aa2");
    BOOST_TEST(d_list->getRowWithID(5) == 1u);
    d_list->removeRow(0);
    BOOST_TEST(getTexts() == "d cc2 aa2");

    BOOST_CHECK_THROW(d_list->removeRow(3), InvalidRequestException);
    BOOST_CHECK_THROW(d_list->removeColumn(2), InvalidRequestException);
    BOOST_CHECK_THROW(d_list->getColumnWithID(20), InvalidRequestException);

    d_list->resetList();
    BOOST_TEST(d_list->getRowCount() == 0u);
    BOOST_TEST(d_list->getColumnCount() == 2u);
}

BOOST_AUTO_TEST_CASE(SortedRows)
{
    d_list->setSortColumnByID(11);
    d_list->setSortDirection(ListHeaderSegment::SortDirection::Ascending);
    BOOST_TEST(getTexts() == "aa2a3 bb2b3 cc2c3");
    d_list->setSortDirection(ListHeaderSegment::SortDirection::Descending);
    BOOST_TEST(getTexts() == "cc2c3 bb2b3 aa2a3");
    BOOST_TEST(d_list->addRow(new ListboxTextItem("bb"), 11) == 1u);
}

BOOST_DATA_TEST_CASE(SelectionModes, bdata::make(SelectionSamples), sample)
{
    d_list->setNominatedSelectionColumnID(11);
    d_list->setNominatedSelectionRow(1);
    d_list->setSelectionMode(sample.mode);
    d_list->clearAllSelections();
    BOOST_TEST(select(1, 1) == sample.first);
    BOOST_TEST(select(2, 2) == sample.second);
}

BOOST_AUTO_TEST_CASE(FindItems)
{
    const ListboxItem* const item = d_list->findListItemWithText("c2", nullptr);
    BOOST_TEST_REQUIRE(item);
    BOOST_TEST((d_list->getItemGridReference(item) == MCLGridRef(1, 1)));
    BOOST_TEST(d_list->isListboxItemInColumn(item, 1));
    BOOST_TEST(!d_list->isListboxItemInRow(item, 0));
    BOOST_TEST(d_list->findColumnItemWithText("c2", 1, nullptr) == item);
    BOOST_TEST(!d_list->findColumnItemWithText("c2", 0, nullptr));
    BOOST_TEST(d_list->findRowItemWithText("c2", 1, nullptr) == item);
    BOOST_TEST(!d_list->findRowItemWithText("c2", 2, nullptr));
    BOOST_TEST(!d_list->findListItemWithText("c2", item));
}

BOOST_AUTO_TEST_CASE(ScrollToItem)
{
    for (int i = 0; i < 100; ++i)
        d_list->addRow(new ListboxTextItem("x"), 10);
    d_list->setColumnHeaderWidth(0, cegui_absdim(1000.f));
    BOOST_TEST(d_list->getVertScrollbar()->isVisible());
    BOOST_TEST(d_list->getHorzScrollbar()->isVisible());

    d_list->ensureItemIsVisible(MCLGridRef(102, 2));
    BOOST_TEST(d_list->getVertScrollbar()->getUnitIntervalScrollPosition() == 1.f);
    BOOST_TEST(d_list->getHorzScrollbar()->getUnitIntervalScrollPosition() == 1.f);
    d_list->ensureItemIsVisible(MCLGridRef(0, 0));
    BOOST_TEST(d_list->getVertScrollbar()->getScrollPosition() == 0.f);
}

BOOST_AUTO_TEST_CASE(MouseSelectsRows)
{
    d_list->setSelectionMode(CEGUI::MultiColumnList::SelectionMode::RowMultiple);
    const auto click = [this](unsigned int row)
    {
        const Rectf area = d_list->getUnclippedOuterRect().get();
        const Rectf rows = d_list->getListRenderArea();
        const float rowHeight = d_list->getHighestRowItemHeight(0);
        d_context.injectMousePosition(area.left() + rows.left() + 5.f, area.top() + rows.top() + (row + 0.5f) * rowHeight);
        d_context.injectMouseButtonDown(MouseButton::Left);
        d_context.injectMouseButtonUp(MouseButton::Left);
    };

    click(1);
    BOOST_TEST(d_list->getSelectedCount() == 3u);
    BOOST_TEST(d_list->isItemSelected(MCLGridRef(1, 0)));
    d_context.injectKeyDown(Key::Scan::LeftControl);
    click(2);
    BOOST_TEST(d_list->getSelectedCount() == 6u);
    d_context.injectKeyUp(Key::Scan::LeftControl);
    click(0);
    BOOST_TEST(d_list->getSelectedCount() == 3u);
    d_context.injectKeyDown(Key::Scan::LeftShift);
    click(2);
    BOOST_TEST(d_list->getSelectedCount() == 9u);
}

BOOST_AUTO_TEST_CASE(MouseChangesColumns)
{
    d_list->setUserSortControlEnabled(true);
    moveToHeader(150.f);
    for (const char* texts : {"cc2c3 bb2b3 aa2a3", "aa2a3 bb2b3 cc2c3"})
    {
        d_context.injectMouseButtonDown(MouseButton::Left);
        d_context.injectMouseButtonUp(MouseButton::Left);
        BOOST_TEST(getTexts() == texts);
    }
    BOOST_TEST(d_list->getSortColumnID() == 11u);

    // Drag the right border of the first column
    moveToHeader(98.f);
    d_context.injectMouseButtonDown(MouseButton::Left);
    moveToHeader(128.f);
    d_context.injectMouseButtonUp(MouseButton::Left);
    BOOST_TEST(d_list->getListHeader()->getSegmentFromColumn(0).getPixelSize().d_width == 130.f);

    // Drag the first column to the end
    moveToHeader(50.f);
    d_context.injectMouseButtonDown(MouseButton::Left);
    moveToHeader(70.f);
    moveToHeader(300.f);
    d_context.injectMouseButtonUp(MouseButton::Left);
    BOOST_TEST(getTexts() == "a2a3a b2b3b c2c3c");
}

BOOST_AUTO_TEST_CASE(ColumnsAreSaved)
{
    WindowManager& windows = WindowManager::getSingleton();
    d_list->setSortColumnByID(12);
    d_list->setSortDirection(ListHeaderSegment::SortDirection::Ascending);
    auto copy = static_cast<CEGUI::MultiColumnList*>(windows.loadLayoutFromString(windows.getLayoutAsString(*d_list)));
    BOOST_TEST(copy->getColumnCount() == 3u);
    BOOST_TEST(copy->getColumnWithID(11) == 1u);
    BOOST_TEST(copy->getSortColumnID() == 12u);
    BOOST_TEST((copy->getSortDirection() == ListHeaderSegment::SortDirection::Ascending));
    BOOST_TEST((copy->getColumnHeaderWidth(1) == cegui_absdim(100.f)));
    windows.destroyWindow(copy);
}

BOOST_AUTO_TEST_CASE(ColumnHeaderFieldsCanHaveAnyOrder)
{
    const unsigned int first = d_list->getColumnCount();
    for (const char* const value : {"text:Name width:{0.5,10} id:7", "text:Name id:7 width:{0.5,10}",
        "id:7 width:{0.5,10} text:Name", "width:{0.5,10} text:Name id:7"})
    {
        BOOST_TEST_CONTEXT(value)
        {
            d_list->setProperty("ColumnHeader", value);
            const unsigned int column = d_list->getColumnCount() - 1;
            BOOST_TEST(d_list->getHeaderSegmentForColumn(column).getText() == "Name");
            BOOST_TEST(d_list->getHeaderSegmentForColumn(column).getID() == 7u);
            BOOST_TEST((d_list->getColumnHeaderWidth(column) == UDim(0.5f, 10.f)));
            d_list->removeColumn(column);
        }
    }

    BOOST_CHECK_THROW(d_list->setProperty("ColumnHeader", "text:Name width:0.5 id:7"), InvalidRequestException);
    BOOST_TEST(d_list->getColumnCount() == first);
}

BOOST_AUTO_TEST_CASE(SegmentTypeIsNoSegment)
{
    const unsigned int columns = d_list->getColumnCount();
    d_list->getListHeader()->setProperty("SegmentWidgetType", "DefaultWindow");
    BOOST_CHECK_THROW(d_list->addColumn("New", 99, cegui_absdim(50)), InvalidRequestException);
    BOOST_TEST(d_list->getColumnCount() == columns);
}

BOOST_AUTO_TEST_SUITE_END()
