/***********************************************************************
 *    created:    Wed Jul 30 2014
 *    author:     Timotei Dolean <timotei21@gmail.com>
 *************************************************************************/
/***************************************************************************
 *   Copyright (C) 2004 - 2014 Paul D Turner & The CEGUI Development Team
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
#include <boost/test/unit_test.hpp>

#include "CEGUI/views/StandardItemModel.h"

using namespace CEGUI;

BOOST_AUTO_TEST_SUITE(StandardItemModelTestSuite)

//----------------------------------------------------------------------------//
BOOST_AUTO_TEST_CASE(Insert_NullPosition_InsertsAtBeginning)
{
    StandardItemModel model;
    model.addItem("i1");

    model.insertItem(new StandardItem("i2"), nullptr);

    BOOST_TEST_REQUIRE(model.getChildCount(model.getRootIndex()) == 2);
    BOOST_TEST_REQUIRE(model.getData(model.makeIndex(0, model.getRootIndex()), ItemDataRole::Text) == "i2");
}

//----------------------------------------------------------------------------//
BOOST_AUTO_TEST_CASE(Insert_NonNullPosition_InsertsBefore)
{
    StandardItemModel model;
    model.addItem("i1");
    model.addItem("i2");

    model.insertItem(new StandardItem("i3"), model.getItemForIndex(model.makeIndex(1, model.getRootIndex())));

    BOOST_TEST_REQUIRE(model.getChildCount(model.getRootIndex()) == 3);
    BOOST_TEST_REQUIRE(model.getData(model.makeIndex(1, model.getRootIndex()), ItemDataRole::Text) == "i3");
}

BOOST_AUTO_TEST_CASE(Insert_ChildOfNode_InsertsBefore)
{
    StandardItemModel model;
    model.addItem("i1");
    model.addItem("i2");

    ModelIndex i1_index = model.makeIndex(0, model.getRootIndex());
    StandardItem* i1_child1 = new StandardItem("i1-child1");
    model.addItemAtPosition(i1_child1, i1_index, 0);

    BOOST_TEST_REQUIRE(model.getChildCount(i1_index) == 1);
    BOOST_TEST_REQUIRE(i1_child1->getText() == model.getData(model.makeIndex(0, i1_index), ItemDataRole::Text));

    model.insertItem(new StandardItem("i1-child2"), i1_child1);
    BOOST_TEST_REQUIRE(model.getChildCount(i1_index) == 2);
    BOOST_TEST_REQUIRE(model.getData(model.makeIndex(0, i1_index), ItemDataRole::Text) == "i1-child2");
    BOOST_TEST_REQUIRE(i1_child1->getText() == model.getData(model.makeIndex(1, i1_index), ItemDataRole::Text));
}

//----------------------------------------------------------------------------//
BOOST_AUTO_TEST_CASE(UpdateItemText_NotifiesAboutTheChangedItem)
{
    StandardItemModel model;
    model.addItem("i1");
    model.addItem("i2");

    size_t changedId = 0;
    model.subscribeEvent(ItemModel::EventChildrenDataChanged, [&changedId](const EventArgs& args)
    {
        changedId = static_cast<const ModelEventArgs&>(args).d_startId;
        return true;
    });
    model.updateItemText(model.getItemForIndex(model.makeIndex(1, model.getRootIndex())), "new");
    BOOST_TEST_REQUIRE(changedId == 1);
}

BOOST_AUTO_TEST_SUITE_END()
