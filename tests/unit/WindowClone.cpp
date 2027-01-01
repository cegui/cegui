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
#include "CEGUI/SchemeManager.h"
#include "CEGUI/widgets/GridLayoutContainer.h"
#include "CEGUI/widgets/FrameWindow.h"
#include "CEGUI/widgets/MultiColumnList.h"
#include "CEGUI/widgets/ScrollablePane.h"
#include "CEGUI/widgets/Scrollbar.h"
#include "CEGUI/widgets/TabButton.h"
#include "CEGUI/widgets/TabControl.h"
#include "CEGUI/widgets/Titlebar.h"

#include <boost/test/data/monomorphic.hpp>
#include <boost/test/data/test_case.hpp>
#include <boost/test/unit_test.hpp>

using namespace CEGUI;
namespace bdata = boost::unit_test::data;

struct WindowCloneFixture : TestContext
{
    WindowCloneFixture() : TestContext(Sizef(800.f, 600.f))
    {
        d_context.setRootWindow(d_root);
    }

    template <typename T = Window>
    T* create(Window& parent, const String& type, const String& name)
    {
        return static_cast<T*>(parent.createChild(type, name));
    }

    //! Returns a copy inside another window of the same size, and checks that it is saved with the same text
    template <typename T>
    T* clone(const T& window)
    {
        auto* const copy = static_cast<T*>(window.clone());
        copy->setName(window.getName());
        create(*d_root, "DefaultWindow", "Copy")->addChild(copy);
        BOOST_TEST(d_windows.getLayoutAsString(*copy) == d_windows.getLayoutAsString(window));
        return copy;
    }

    WindowManager& d_windows = WindowManager::getSingleton();
    Window* const d_root = d_windows.createWindow("DefaultWindow");
};

BOOST_FIXTURE_TEST_SUITE(WindowCloneTests, WindowCloneFixture)

BOOST_AUTO_TEST_CASE(PropertiesAndUserStrings)
{
    Window* const window = create(*d_root, "TaharezLook/Button", "Source");
    window->setText("Text");
    window->setAlpha(0.5f);
    window->setArea(UVector2(cegui_absdim(1), cegui_absdim(2)), USize(cegui_reldim(0.5f), cegui_absdim(4)));
    window->setProperty("NormalTextColour", "ff112233");
    window->setUserString("Key", "Value");
    window->setVisible(false);

    Window* const copy = clone(*window);
    BOOST_TEST(copy->getText() == "Text");
    BOOST_TEST(copy->getUserString("Key") == "Value");
    BOOST_TEST(copy->getProperty("NormalTextColour") == "ff112233");
}

BOOST_AUTO_TEST_CASE(RendererAndLookOfAnUnmappedType)
{
    Window* const window = create(*d_root, "DefaultWindow", "Source");
    window->setWindowRenderer("Core/Default");
    window->setLookNFeel("TaharezLook/Label");

    Window* const copy = clone(*window);
    BOOST_TEST(copy->getWindowRendererName() == "Core/Default");
    BOOST_TEST(copy->getLookNFeel() == "TaharezLook/Label");
}

BOOST_AUTO_TEST_CASE(Tabs)
{
    auto* const control = create<TabControl>(*d_root, "TaharezLook/TabControl", "Source");
    control->setSize(USize(cegui_absdim(400), cegui_absdim(300)));
    for (const String name : {"Third", "First", "Second"})
        create(*create(*control, "DefaultWindow", name), "TaharezLook/Button", "Button")->setText(name);
    control->setSelectedTab("First");
    control->getTabContents("Second")->setText("Caption");

    TabControl* const copy = clone(*control);
    BOOST_TEST_REQUIRE(copy->getTabCount() == 3u);
    BOOST_TEST(copy->getSelectedTabIndex() == 1u);
    for (size_t i = 0; i < 3; ++i)
    {
        Window* const contents = copy->getTabContentsAtIndex(i);
        BOOST_TEST(contents != control->getTabContentsAtIndex(i));
        BOOST_TEST(contents->getName() == control->getTabContentsAtIndex(i)->getName());
        BOOST_TEST(contents->isVisible() == (i == 1));
        BOOST_TEST(contents->getChild("Button")->getText() == contents->getName());
        BOOST_TEST(copy->getButtonForTabContents(contents)->getText() == contents->getText());
    }
    // The buttons belong to the copy
    copy->getTabContents("Second")->setText("Other");
    BOOST_TEST(control->getButtonForTabContents(control->getTabContents("Second"))->getText() == "Caption");
    BOOST_TEST(copy->getButtonForTabContents(copy->getTabContents("Second"))->getText() == "Other");
}

BOOST_DATA_TEST_CASE(GridCells, bdata::make({true, false}), rowMajor)
{
    auto* const grid = create<GridLayoutContainer>(*d_root, "GridLayoutContainer", "Source");
    grid->setRowMajor(rowMajor);
    grid->setGridDimensions(3, 2);
    grid->addChildToCell(d_windows.createWindow("TaharezLook/Button", "A"), 2, 0);
    grid->addChildToCell(d_windows.createWindow("TaharezLook/Button", "B"), 1, 1);

    GridLayoutContainer* const copy = clone(*grid);
    BOOST_TEST(copy->getGridWidth() == 3u);
    BOOST_TEST(copy->getGridHeight() == 2u);
    BOOST_TEST(copy->getActualChildCount() == 2u);
    BOOST_TEST(copy->getChildAtCell(2, 0)->getName() == "A");
    BOOST_TEST(copy->getChildAtCell(1, 1)->getName() == "B");
}

BOOST_AUTO_TEST_CASE(AutoWindows)
{
    auto* const frame = create<FrameWindow>(*d_root, "TaharezLook/FrameWindow", "Source");
    frame->setSize(USize(cegui_absdim(300), cegui_absdim(200)));
    frame->setText("Caption");
    frame->getTitlebar()->setAlpha(0.25f);
    create(*frame, "TaharezLook/Button", "Button");

    FrameWindow* const copy = clone(*frame);
    BOOST_TEST(copy->getTitlebar()->getAlpha() == 0.25f);
    BOOST_TEST(copy->getTitlebar()->getText() == "Caption");
    BOOST_TEST(copy->getChildCount() == frame->getChildCount());
    BOOST_TEST(copy->getChild("Button")->getParent() == copy);
}

BOOST_AUTO_TEST_CASE(ListColumns)
{
    auto* const list = create<MultiColumnList>(*d_root, "TaharezLook/MultiColumnList", "Source");
    list->setSize(USize(cegui_absdim(300), cegui_absdim(200)));
    list->addColumn("First", 7, cegui_absdim(50));
    list->addColumn("Second", 8, cegui_reldim(0.5f));
    list->setSortColumnByID(8);

    MultiColumnList* const copy = clone(*list);
    BOOST_TEST_REQUIRE(copy->getColumnCount() == 2u);
    BOOST_TEST(copy->getColumnWithID(8) == 1u);
    BOOST_TEST(copy->getSortColumnID() == 8u);
}

BOOST_AUTO_TEST_CASE(ScrolledContent)
{
    auto* const pane = create<ScrollablePane>(*d_root, "TaharezLook/ScrollablePane", "Source");
    pane->setSize(USize(cegui_absdim(200), cegui_absdim(100)));
    for (const String name : {"C", "A", "B"})
        create(*pane, "TaharezLook/Button", name)->setSize(USize(cegui_absdim(100), cegui_absdim(500)));
    pane->setVerticalScrollPosition(0.5f);

    ScrollablePane* const copy = clone(*pane);
    BOOST_TEST(copy->getChildCount() == pane->getChildCount());
    const Window* const content = copy->getChild("A")->getParent();
    BOOST_TEST_REQUIRE(content->getChildCount() == 3u);
    BOOST_TEST(content->getChildAtIndex(0)->getName() == "C");
    BOOST_TEST(content->getChildAtIndex(2)->getName() == "B");
    BOOST_TEST(copy->getVerticalScrollPosition() == pane->getVerticalScrollPosition());
}

// The copy of every widget of the sample layouts is saved like the original
BOOST_DATA_TEST_CASE(Layouts, bdata::make({"TaharezLookOverview.layout", "TabControlSample.layout", "TextSample.layout",
    "TabPage.layout", "TabPage1.layout", "TabPage2.layout"}), file)
{
    SchemeManager::getSingleton().createFromFile("Generic.scheme");
    Window* const layout = d_windows.loadLayoutFromFile(file);
    layout->setName("Layout");
    d_root->addChild(layout);
    clone(*layout);
}

BOOST_AUTO_TEST_SUITE_END()
