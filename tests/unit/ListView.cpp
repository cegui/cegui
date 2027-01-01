/***********************************************************************
 *    created:    Sun May 25 2014
 *    author:     Timotei Dolean <timotei21@gmail.com>
*************************************************************************/
/***************************************************************************
 *   Copyright (C) 2004 - 2014 Paul D Turner & The CEGUI Development Team
 *
 *    Permission is hereby granted, free of charge, to any person obtaining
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
#include <boost/test/unit_test.hpp>

#include "ItemModelStub.h"
#include "CEGUI/GUIContext.h"
#include "CEGUI/Renderer.h"
#include "CEGUI/System.h"
#include "CEGUI/text/Font.h"
#include "CEGUI/WindowManager.h"
#include "CEGUI/widgets/Scrollbar.h"

// Yup. We need this in order to easily inject/call event handlers without having
// to go through GUIContext, or inherit from widgets in order to test them.
#define protected public
#include "CEGUI/views/ListView.h"

using namespace CEGUI;

//----------------------------------------------------------------------------//
static const String ITEM1 = "ITEM 1";
static const String ITEM2 = "ITEM 2";
static const String ITEM3 = "ITEM 3";
static const String ITEM_WITH_6LINES = "THIS\nIS\nA\nMULTILINE\nLINE\n";

//----------------------------------------------------------------------------//
struct ListViewFixture
{
    ListViewFixture() :
        context(System::getSingleton().createGUIContext(
            System::getSingleton().getRenderer()->getDefaultRenderTarget()))
    {
        System::getSingleton().notifyDisplaySizeChanged(Sizef(100, 100));

        view = static_cast<ListView*>(WindowManager::getSingleton().createWindow("TaharezLook/ListView", "lv"));
        view->setWindowRenderer("Core/ListView");
        view->setModel(&model);
        context.setDefaultFont("DejaVuSans-12");
        context.setRootWindow(view);
        font_height = view->getEffectiveFont()->getFontHeight();
        items_pos = view->getViewRenderer()->getViewRenderArea().d_min;
    }

    ~ListViewFixture()
    {
        WindowManager::getSingleton().destroyWindow(view);
        System::getSingleton().destroyGUIContext(context);
    }

    GUIContext& context;
    ListView* view;
    ItemModelStub model;
    float font_height;
    glm::vec2 items_pos;
};

BOOST_FIXTURE_TEST_SUITE(ListViewTestSuite, ListViewFixture)

//----------------------------------------------------------------------------//
BOOST_AUTO_TEST_CASE(IndexAt_NoItems_ReturnsInvalidIndex)
{
    ModelIndex index = view->indexAt(items_pos + glm::vec2(1, 0));

    BOOST_TEST_REQUIRE(index.d_modelData == nullptr);
}

//----------------------------------------------------------------------------//
BOOST_AUTO_TEST_CASE(IndexAt_PositionInsideSingleObject_ReturnsCorrectIndex)
{
    model.d_items.push_back(ITEM1);

    ModelIndex index = view->indexAt(items_pos + glm::vec2(1, font_height / 2.0f));

    BOOST_TEST_REQUIRE(index.d_modelData != nullptr);
    BOOST_TEST_REQUIRE(*(static_cast<String*>(index.d_modelData)) == ITEM1);
}

//----------------------------------------------------------------------------//
BOOST_AUTO_TEST_CASE(IndexAt_PositionInsideSingleObjectListWithOffset_ReturnsCorrectIndex)
{
    float x_offset = 500;
    float y_offset = 354;
    view->setPosition(UVector2(cegui_absdim(x_offset), cegui_absdim(y_offset)));
    model.d_items.push_back(ITEM1);

    ModelIndex index = view->indexAt(items_pos + glm::vec2(
        x_offset + 1,
        y_offset + font_height / 2.0f));

    BOOST_TEST_REQUIRE(index.d_modelData != nullptr);
    BOOST_TEST_REQUIRE(*(static_cast<String*>(index.d_modelData)) == ITEM1);
}

// Test fails so it's disabled. This should be fixed!
#if 0

//----------------------------------------------------------------------------//
BOOST_AUTO_TEST_CASE(IndexAt_PositionInsideSingleObjectListWithScrollbar_ReturnsCorrectIndex)
{
    for (std::int32_t i = 0; i < 100; ++i)
        model.d_items.push_back(" item .." + PropertyHelper<std::int32_t>::toString(i));
    model.d_items.push_back(ITEM1);
    view->setSize(USize(cegui_absdim(100), cegui_absdim(font_height * 10)));
    view->prepareForRender();
    view->getVertScrollbar()->setUnitIntervalScrollPosition(1.0f);

    ModelIndex index = view->indexAt(items_pos + glm::vec2(1, 9 * font_height + font_height / 2.0f));

    BOOST_TEST_REQUIRE(index.d_modelData != nullptr);
    BOOST_TEST_REQUIRE(*(static_cast<String*>(index.d_modelData)) == ITEM1);
}

#endif

//----------------------------------------------------------------------------//
BOOST_AUTO_TEST_CASE(IndexAt_PositionOutsideSingleObject_ReturnsInvalidIndex)
{
    model.d_items.push_back(ITEM1);

    ModelIndex index = view->indexAt(items_pos + glm::vec2(1, font_height * 2));

    BOOST_TEST_REQUIRE(index.d_modelData == nullptr);
}

//----------------------------------------------------------------------------//
BOOST_AUTO_TEST_CASE(IndexAt_PositionInsideSecondObject_ReturnsCorrectIndex)
{
    model.d_items.push_back(ITEM1);
    model.d_items.push_back(ITEM2);

    ModelIndex index = view->indexAt(items_pos + glm::vec2(1, font_height * 2));

    BOOST_TEST_REQUIRE(index.d_modelData != nullptr);
    BOOST_TEST_REQUIRE(*(static_cast<String*>(index.d_modelData)) == ITEM2);
}

//----------------------------------------------------------------------------//
BOOST_AUTO_TEST_CASE(SetSelectedItem_InitialSelection_SelectsFirstObject)
{
    model.d_items.push_back(ITEM1);
    model.d_items.push_back(ITEM2);

    bool selected = view->setSelectedIndex(ModelIndex(&model.d_items.at(0)));
    view->prepareForRender();

    BOOST_TEST_REQUIRE(selected);
    BOOST_TEST_REQUIRE(view->getItems().at(0)->d_isSelected);
}

//----------------------------------------------------------------------------//
BOOST_AUTO_TEST_CASE(SetSelectedItem_SecondSelection_SelectsSecondObject)
{
    model.d_items.push_back(ITEM1);
    model.d_items.push_back(ITEM2);
    view->setSelectedIndex(ModelIndex(&model.d_items.at(0)));
    view->prepareForRender();

    bool selected = view->setSelectedIndex(ModelIndex(&model.d_items.at(1)));
    view->prepareForRender();

    BOOST_TEST_REQUIRE(selected);
    BOOST_TEST_REQUIRE(!view->getItems().at(0)->d_isSelected);
    BOOST_TEST_REQUIRE(view->getItems().at(1)->d_isSelected);
}

//----------------------------------------------------------------------------//
BOOST_AUTO_TEST_CASE(ItemAdded_ProperSelectionIsPersisted)
{
    model.d_items.push_back(ITEM1);
    model.d_items.push_back(ITEM2);
    view->setSelectedIndex(ModelIndex(&model.d_items.at(1)));
    view->prepareForRender();

    model.d_items.insert(model.d_items.begin() + 1, 1, ITEM3);
    model.notifyChildrenAdded(model.getRootIndex(), 1, 1);

    view->prepareForRender();

    BOOST_TEST_REQUIRE(!view->getItems().at(0)->d_isSelected);
    BOOST_TEST_REQUIRE(!view->getItems().at(1)->d_isSelected);
    BOOST_TEST_REQUIRE(view->getItems().at(2)->d_isSelected);
}

//----------------------------------------------------------------------------//
BOOST_AUTO_TEST_CASE(ItemRemoved_RenderingHeightIsUpdated)
{
    model.d_items.push_back(ITEM1);
    model.d_items.push_back(ITEM2);
    model.d_items.push_back(ITEM3);
    view->prepareForRender();

    model.notifyChildrenWillBeRemoved(model.getRootIndex(), 0, 3);
    model.d_items.clear();
    model.notifyChildrenRemoved(model.getRootIndex(), 0, 3);

    view->prepareForRender();

    BOOST_TEST_REQUIRE(view->getRenderedTotalHeight() <= 0.01f);
}

//----------------------------------------------------------------------------//
BOOST_AUTO_TEST_CASE(ItemRemoved_NothingIsSelectedAndRenderingHeightIsUpdated)
{
    model.d_items.push_back(ITEM1);
    model.d_items.push_back(ITEM2);
    model.d_items.push_back(ITEM3);
    view->setSelectedIndex(ModelIndex(&model.d_items.at(1)));
    view->prepareForRender();

    float itemSize = view->getRenderedTotalHeight() / 3;

    model.notifyChildrenWillBeRemoved(model.getRootIndex(), 1, 1);
    model.d_items.erase(model.d_items.begin() + 1);
    model.notifyChildrenRemoved(model.getRootIndex(), 1, 1);

    view->prepareForRender();

    BOOST_TEST_REQUIRE(view->getItems().size() == 2);
    BOOST_TEST_REQUIRE(!view->getItems().at(0)->d_isSelected);
    BOOST_TEST_REQUIRE(!view->getItems().at(1)->d_isSelected);
    BOOST_TEST_REQUIRE(view->getRenderedTotalHeight() <= (itemSize * 2 + 0.01f));
}

//----------------------------------------------------------------------------//
BOOST_AUTO_TEST_CASE(ItemNameChanged_UpdatesRenderedString)
{
    model.d_items.push_back(ITEM1);
    view->prepareForRender();
    BOOST_TEST(1 == view->getItems().at(0)->d_renderedText.getLineCount());

    model.notifyChildrenDataWillChange(model.getRootIndex(), 0, 1);
    model.d_items.at(0) = ITEM_WITH_6LINES;
    model.notifyChildrenDataChanged(model.getRootIndex(), 0, 1);

    view->prepareForRender();
    BOOST_TEST_REQUIRE(view->getItems().at(0)->d_renderedText.getLineCount() == 6);
}

//----------------------------------------------------------------------------//
void triggerSelectRangeEvent(glm::vec2 position, ItemView* view)
{
    MouseButtonEventArgs args(view, position, MouseButton::Left, ModifierKey::LeftShift, MouseButton::Left);
    view->onMouseButtonDown(args);
}

BOOST_AUTO_TEST_CASE(SelectRange)
{
    model.d_items.push_back(ITEM1);
    model.d_items.push_back(ITEM2);
    model.d_items.push_back(ITEM3);
    view->prepareForRender();
    view->setMultiSelectEnabled(true);

    view->setSelectedIndex(ModelIndex(&model.d_items.at(0)));

    triggerSelectRangeEvent(items_pos + glm::vec2(1, font_height * 2.0f + font_height / 2.0f), view);

    BOOST_TEST_REQUIRE(view->getIndexSelectionStates().size() == 3);
}

//----------------------------------------------------------------------------//
BOOST_AUTO_TEST_CASE(SortEnabled_IsEnabled_ListIsSorted)
{
    model.d_items.push_back(ITEM3);
    model.d_items.push_back(ITEM2);
    model.d_items.push_back(ITEM1);
    view->prepareForRender();

    view->setSortMode(ViewSortMode::Ascending);
    view->prepareForRender();

    ModelIndex index = view->indexAt(items_pos + glm::vec2(1, font_height * 2.0f + font_height / 2.0f));
    BOOST_TEST_REQUIRE(*(static_cast<String*>(index.d_modelData)) == ITEM3);
}

//----------------------------------------------------------------------------//
BOOST_AUTO_TEST_CASE(AutoSizeWithoutPixelAlignment)
{
    Window* const root = WindowManager::getSingleton().createWindow("DefaultWindow");
    context.setRootWindow(root);
    root->addChild(view);
    for (const String& item : {ITEM1, ITEM2, ITEM3})
        model.d_items.push_back(item);

    view->setPixelAligned(false);
    view->setSize(USize(cegui_absdim(70.3f), cegui_absdim(45.5f)));
    view->prepareForRender();
    view->setAutoResizeHeightEnabled(true);
    const float frameHeight = view->getPixelSize().d_height - view->getViewRenderer()->getViewRenderArea().getHeight();
    BOOST_TEST(view->getPixelSize().d_height >= frameHeight + font_height * 3.f);
    BOOST_TEST(view->getPixelSize().d_height <= frameHeight + font_height * 3.f + 3.f);

    root->removeChild(view);
    context.setRootWindow(view);
    WindowManager::getSingleton().destroyWindow(root);
}

BOOST_AUTO_TEST_SUITE_END()
