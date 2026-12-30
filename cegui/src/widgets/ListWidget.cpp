/***********************************************************************
    created:    Sat Jul 19 2014
    author:     Timotei Dolean <timotei21@gmail.com>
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
#include "CEGUI/widgets/ListWidget.h"

namespace CEGUI
{

//----------------------------------------------------------------------------//
const String ListWidget::EventNamespace("ListWidget");
const String ListWidget::WidgetTypeName("CEGUI/ListWidget");

//----------------------------------------------------------------------------//
ListWidget::ListWidget(const String& type, const String& name) :
    ListView(type, name)
{
}

//----------------------------------------------------------------------------//
ListWidget::~ListWidget()
{
}
//----------------------------------------------------------------------------//
void ListWidget::initialiseComponents()
{
    ListView::initialiseComponents();
    setModel(&d_standardItemModel);
}

//----------------------------------------------------------------------------//
void ListWidget::setIndexSelectionState(size_t item_index, bool state)
{
    if (item_index >= getItemCount())
    {
        throw InvalidRequestException(
            "the value passed in the 'item_index' parameter is out of range for this ListWidget.");
    }

    ListView::setIndexSelectionState(
        d_standardItemModel.makeIndex(item_index, d_standardItemModel.getRootIndex()), state);
}

//----------------------------------------------------------------------------//
void ListWidget::setIndexSelectionState(StandardItem* item, bool state)
{
    if (item == nullptr)
    {
        throw InvalidRequestException("the item passed was null.");
    }

    ListView::setIndexSelectionState(d_standardItemModel.getIndexForItem(item), state);
}
//----------------------------------------------------------------------------//
StandardItem* ListWidget::getFirstSelectedItem()
{
    return getNextSelectedItem(nullptr);
}

//----------------------------------------------------------------------------//
StandardItem* ListWidget::getNextSelectedItem(const StandardItem* start_item)
{
    if (d_indexSelectionStates.empty())
        return nullptr;

    int child_id = d_standardItemModel.getChildId(start_item);
    if (start_item != nullptr && child_id == -1)
        return nullptr;

    size_t index = start_item == nullptr ? 0 : (static_cast<size_t>(child_id) + 1);
    size_t list_size = getItemCount();

    for (; index < list_size; ++index)
    {
        if (isIndexSelected(index))
        {
            return getItemAtIndex(index);
        }
    }

    return nullptr;
}

//----------------------------------------------------------------------------//
StandardItemModel* ListWidget::getModel() const
{
    return const_cast<StandardItemModel*>(&d_standardItemModel);
}

//----------------------------------------------------------------------------//
void ListWidget::addItem(const String& text)
{
    d_standardItemModel.addItem(text);
}

//----------------------------------------------------------------------------//
void ListWidget::addItem(StandardItem* item)
{
    d_standardItemModel.addItem(item);
}

//----------------------------------------------------------------------------//
void ListWidget::insertItem(StandardItem* item, const StandardItem* position)
{
    d_standardItemModel.insertItem(item, position);
}

//----------------------------------------------------------------------------//
void ListWidget::removeItem(const StandardItem* item)
{
    d_standardItemModel.removeItem(item);
}

//----------------------------------------------------------------------------//
size_t ListWidget::getItemCount() const
{
    return d_standardItemModel.getChildCount(d_standardItemModel.getRootIndex());
}

//----------------------------------------------------------------------------//
size_t ListWidget::getSelectedItemsCount() const
{
    return d_indexSelectionStates.size();
}

//----------------------------------------------------------------------------//
StandardItem* ListWidget::getItemAtIndex(size_t index)
{
    return d_standardItemModel.getItemForIndex(
        d_standardItemModel.makeIndex(index, d_standardItemModel.getRootIndex()));
}

//----------------------------------------------------------------------------//
StandardItem* ListWidget::findItemWithText(const String& text, const StandardItem* start_item)
{
    int child_id = d_standardItemModel.getChildId(start_item);
    if (start_item != nullptr && child_id == -1)
        return nullptr;

    // if start_item is NULL begin search at beginning, else start at item after start_item
    size_t index = start_item == nullptr ? 0 : (static_cast<size_t>(child_id) + 1);
    size_t list_size = getItemCount();

    while (index < list_size)
    {
        if (getItemAtIndex(index)->getText() == text)
        {
            return getItemAtIndex(index);
        }

        index++;
    }

    return nullptr;
}

//----------------------------------------------------------------------------//
void ListWidget::clearList()
{
    d_standardItemModel.clear(true);

    WindowEventArgs args(this);
    onViewContentsChanged(args);
}

//----------------------------------------------------------------------------//
bool ListWidget::isItemInList(const StandardItem* item)
{
    //TODO: move this logic to the model?
    size_t child_count = d_standardItemModel.getChildCount(d_standardItemModel.getRootIndex());
    for (size_t i = 0; i < child_count; ++i)
    {
        if (item == d_standardItemModel.getItemForIndex(
                d_standardItemModel.makeIndex(i, d_standardItemModel.getRootIndex())))
            return true;
    }

    return false;
}

//----------------------------------------------------------------------------//
bool ListWidget::isItemSelected(const StandardItem* item)
{
    for (SelectionStatesVector::const_iterator itor = getIndexSelectionStates().begin();
        itor != getIndexSelectionStates().end(); ++itor)
    {
        if (item == d_standardItemModel.getItemForIndex(itor->d_selectedIndex))
        {
            return true;
        }
    }

    return false;
}

//----------------------------------------------------------------------------//
bool ListWidget::isIndexSelected(size_t index)
{
    //TODO: make a macro/inline function for lists that makes an index - since Root is always the parent
    return ListView::isIndexSelected(d_standardItemModel.makeIndex(index, d_standardItemModel.getRootIndex()));
}

//----------------------------------------------------------------------------//
void ListWidget::ensureIndexIsVisible(const StandardItem* item)
{
    ListView::ensureIndexIsVisible(d_standardItemModel.getIndexForItem(item));
}

}
