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
#include "CEGUI/views/StandardItemModel.h"
#include "CEGUI/text/Font.h"
#include "CEGUI/views/TreeView.h"
#include "CEGUI/widgets/Scrollbar.h"

#include <boost/test/unit_test.hpp>

using namespace CEGUI;
namespace tt = boost::test_tools;

struct ItemViewKeyboardFixture : TestContext
{
    ItemViewKeyboardFixture() : TestContext(Sizef(800.f, 600.f))
    {
        d_context.setDefaultFont("DejaVuSans-12");
        d_context.setRootWindow(WindowManager::getSingleton().createWindow("DefaultWindow"));
        for (const char* text : {"b", "c", "a"})
            d_model.addItem(String(text));
    }

    ItemView& createView(const String& type, ViewSortMode sortMode)
    {
        ItemView& view = *static_cast<ItemView*>(d_context.getRootWindow()->createChild(type));
        view.setSize(USize(cegui_absdim(200.f), cegui_absdim(45.f)));
        view.setModel(&d_model);
        view.setSortMode(sortMode);
        view.activate();
        return view;
    }

    //! Presses the key three times and returns the texts that were selected
    String pressKey(const ItemView& view, Key::Scan key)
    {
        String texts;
        for (int i = 0; i < 3; ++i)
        {
            d_context.injectKeyDown(key);
            d_context.injectKeyUp(key);
            BOOST_TEST_REQUIRE(view.getIndexSelectionStates().size() == 1u);
            texts += d_model.getData(view.getIndexSelectionStates().back().d_selectedIndex);
        }
        return texts;
    }

    StandardItemModel d_model;
};

BOOST_FIXTURE_TEST_SUITE(ItemViewKeyboard, ItemViewKeyboardFixture)

BOOST_AUTO_TEST_CASE(ArrowKeysFollowTheSortOrder)
{
    for (const char* type : {"TaharezLook/ListView", "TaharezLook/TreeView"})
    {
        BOOST_TEST_CONTEXT(type)
        {
            const ItemView& ascending = createView(type, ViewSortMode::Ascending);
            BOOST_TEST(pressKey(ascending, Key::Scan::ArrowDown) == "abc");
            BOOST_TEST(pressKey(ascending, Key::Scan::ArrowUp) == "baa");

            const ItemView& descending = createView(type, ViewSortMode::Descending);
            BOOST_TEST(pressKey(descending, Key::Scan::ArrowDown) == "cba");

            const ItemView& unsorted = createView(type, ViewSortMode::NoSorting);
            BOOST_TEST(pressKey(unsorted, Key::Scan::ArrowDown) == "bca");
        }
    }
}

BOOST_AUTO_TEST_CASE(ArrowKeysScrollToTheItem)
{
    for (const char* type : {"TaharezLook/ListView", "TaharezLook/TreeView"})
    {
        BOOST_TEST_CONTEXT(type)
        {
            ItemView& view = createView(type, ViewSortMode::NoSorting);
            d_context.draw();
            const Scrollbar& scrollbar = *view.getVertScrollbar();
            const float maxPosition = scrollbar.getDocumentSize() - scrollbar.getPageSize();
            BOOST_TEST_REQUIRE(maxPosition > 0.f);

            pressKey(view, Key::Scan::ArrowDown);
            BOOST_TEST(scrollbar.getScrollPosition() == maxPosition, tt::tolerance(0.01f));
            pressKey(view, Key::Scan::ArrowUp);
            BOOST_TEST(scrollbar.getScrollPosition() == 0.f);
        }
    }
}

BOOST_AUTO_TEST_CASE(TreeViewScrollsToSubtreeItems)
{
    StandardItem* const parent = new StandardItem("parent");
    for (int i = 0; i < 5; ++i)
        parent->addItem(new StandardItem("child"));
    d_model.addItem(parent);
    TreeView& view = static_cast<TreeView&>(createView("TaharezLook/TreeView", ViewSortMode::NoSorting));
    d_context.draw();
    const ModelIndex child = d_model.makeIndex(4, d_model.getIndexForItem(parent));
    const Scrollbar& scrollbar = *view.getVertScrollbar();

    // A closed subtree scrolls to its parent, which is the last of the 4 items
    view.ensureIndexIsVisible(child);
    const float closedPosition = scrollbar.getScrollPosition();
    BOOST_TEST(closedPosition == scrollbar.getDocumentSize() - scrollbar.getPageSize(), tt::tolerance(0.01f));

    view.expandAllSubtrees();
    view.ensureIndexIsVisible(child);
    BOOST_TEST(scrollbar.getScrollPosition() > closedPosition);
    BOOST_TEST(scrollbar.getScrollPosition() == scrollbar.getDocumentSize() - scrollbar.getPageSize(), tt::tolerance(0.01f));
}

BOOST_AUTO_TEST_CASE(TreeViewIsRedrawnIfTheExpanderMarginChanges)
{
    TreeView& view = static_cast<TreeView&>(createView("TaharezLook/TreeView", ViewSortMode::NoSorting));
    d_context.draw();
    BOOST_TEST_REQUIRE(!d_context.isDirty());
    view.setSubtreeExpanderMargin(view.getSubtreeExpanderMargin() + 10.f);
    BOOST_TEST(d_context.isDirty());
}

BOOST_AUTO_TEST_CASE(TreeViewTextsFollowTheModelAndFont)
{
    TreeView& view = static_cast<TreeView&>(createView("TaharezLook/TreeView", ViewSortMode::NoSorting));
    d_context.draw();
    const Sizef oldSize = view.getRootItemState().d_renderedChildren[0]->d_size;
    BOOST_TEST(oldSize.d_width > 0.f);

    d_model.updateItemText(static_cast<StandardItem*>(d_model.makeIndex(0, d_model.getRootIndex()).d_modelData), "longer text");
    d_context.draw();
    const Sizef newSize = view.getRootItemState().d_renderedChildren[0]->d_size;
    BOOST_TEST(newSize.d_width > oldSize.d_width);

    Font* const font = view.getEffectiveFont();
    const String fontSize = font->getProperty("Size");
    font->setProperty("Size", "30pt");
    d_context.draw();
    BOOST_TEST(view.getRootItemState().d_renderedChildren[0]->d_size.d_width > newSize.d_width);
    BOOST_TEST(view.getRootItemState().d_renderedChildren[0]->d_size.d_height > newSize.d_height);
    font->setProperty("Size", fontSize);

    d_context.draw();
    BOOST_TEST(view.getRootItemState().d_renderedChildren[0]->d_size.d_width == newSize.d_width);
}

BOOST_AUTO_TEST_SUITE_END()
