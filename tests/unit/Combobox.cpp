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
#include "CEGUI/widgets/ComboDropList.h"
#include "CEGUI/widgets/Combobox.h"
#include "CEGUI/widgets/Editbox.h"
#include "CEGUI/widgets/PushButton.h"

#include <boost/test/unit_test.hpp>

using namespace CEGUI;

struct ComboboxFixture : TestContext
{
    ComboboxFixture() :
        TestContext(Sizef(400.f, 400.f)),
        d_combobox(static_cast<Combobox*>(WindowManager::getSingleton().createWindow("TaharezLook/Combobox")))
    {
        Window* const root = WindowManager::getSingleton().createWindow("DefaultWindow");
        d_context.setRootWindow(root);
        root->addChild(d_combobox);
        d_combobox->setSize(USize(cegui_absdim(200.f), cegui_absdim(200.f)));
        d_combobox->addItem(new StandardItem("First"));
        d_combobox->addItem(new StandardItem("Second"));

        d_combobox->subscribeEvent(Window::EventTextChanged, [this]() { ++d_textChangedCount; });
    }

    //! Opens the list and clicks on its first item
    void selectFirstItem()
    {
        d_combobox->showDropList();
        const glm::vec2 pos = d_combobox->getDropList()->getUnclippedInnerRect().get().d_min + glm::vec2(12.f, 14.f);
        d_context.injectMousePosition(pos.x, pos.y);
        d_context.injectMouseButtonDown(MouseButton::Left);
        d_context.injectMouseButtonUp(MouseButton::Left);
    }

    void destroyOn(const String& event)
    {
        d_combobox->subscribeEvent(event, [this]() { WindowManager::getSingleton().destroyWindow(d_combobox); });
    }

    bool isAlive() const { return WindowManager::getSingleton().isAlive(d_combobox); }

    Combobox* d_combobox;
    int d_textChangedCount = 0;
};

BOOST_FIXTURE_TEST_SUITE(ComboboxEvents, ComboboxFixture)

BOOST_AUTO_TEST_CASE(SelectingItemChangesText)
{
    selectFirstItem();
    BOOST_TEST(d_combobox->getText() == "First");
    BOOST_TEST(d_textChangedCount == 1);
}

BOOST_AUTO_TEST_CASE(TypingChangesText)
{
    d_combobox->getEditbox()->activate();
    d_context.injectChar('a');
    BOOST_TEST(d_combobox->getText() == "a");
    BOOST_TEST(d_textChangedCount == 1);
}

BOOST_AUTO_TEST_CASE(SettingTextFiresOnce)
{
    d_combobox->setText("Second");
    BOOST_TEST(d_combobox->getEditbox()->getText() == "Second");
    BOOST_TEST(d_textChangedCount == 1);
}

BOOST_AUTO_TEST_CASE(DestroyedByAcceptedSelection)
{
    destroyOn(Combobox::EventListSelectionAccepted);
    BOOST_CHECK_NO_THROW(selectFirstItem());
    BOOST_TEST(!isAlive());
}

BOOST_AUTO_TEST_CASE(DestroyedBySettingText)
{
    destroyOn(Combobox::EventListSelectionAccepted);
    BOOST_CHECK_NO_THROW(d_combobox->setText("Second"));
    BOOST_TEST(!isAlive());
}

BOOST_AUTO_TEST_CASE(DestroyedByChangedText)
{
    int acceptedCount = 0;
    d_combobox->subscribeEvent(Combobox::EventListSelectionAccepted, [&]() { ++acceptedCount; });
    destroyOn(Window::EventTextChanged);
    BOOST_CHECK_NO_THROW(selectFirstItem());
    BOOST_TEST(!isAlive());
    BOOST_TEST(acceptedCount == 0);
}

BOOST_AUTO_TEST_CASE(DestroyedWithOpenList)
{
    d_combobox->showDropList();
    BOOST_CHECK_NO_THROW(WindowManager::getSingleton().destroyWindow(d_combobox));
    BOOST_TEST(!isAlive());
}

BOOST_AUTO_TEST_CASE(ClosingWithoutAChoiceKeepsTheSelection)
{
    const auto openAndLeave = [this](bool clickOutside)
    {
        d_combobox->showDropList();
        d_combobox->getDropList()->setArmed(true);
        const glm::vec2 pos = d_combobox->getDropList()->getUnclippedInnerRect().get().d_min + glm::vec2(12.f, 14.f);
        d_context.injectMousePosition(pos.x - 1.f, pos.y);
        d_context.injectMousePosition(pos.x, pos.y);
        BOOST_TEST_REQUIRE(d_combobox->getSelectedItem());
        BOOST_TEST(d_combobox->getSelectedItem()->getText() == "First"); // follows the cursor
        if (clickOutside)
        {
            d_context.injectMousePosition(390.f, 390.f);
            d_context.injectMouseButtonDown(MouseButton::Left);
            d_context.injectMouseButtonUp(MouseButton::Left);
        }
        else
        {
            d_combobox->hideDropList();
        }
        BOOST_TEST(!d_combobox->isDropDownListVisible());
    };

    for (const bool clickOutside : {false, true})
    {
        BOOST_TEST_CONTEXT(clickOutside)
        {
            d_combobox->setText("Second");
            openAndLeave(clickOutside);
            BOOST_TEST(d_combobox->getText() == "Second");
            BOOST_TEST_REQUIRE(d_combobox->getSelectedItem());
            BOOST_TEST(d_combobox->getSelectedItem()->getText() == "Second");

            // The text is not in the list
            d_combobox->setText("Other");
            openAndLeave(clickOutside);
            BOOST_TEST(d_combobox->getText() == "Other");
            BOOST_TEST(!d_combobox->getSelectedItem());
        }
    }

    selectFirstItem();
    BOOST_TEST(d_combobox->getText() == "First");
    BOOST_TEST_REQUIRE(d_combobox->getSelectedItem());
    BOOST_TEST(d_combobox->getSelectedItem()->getText() == "First");
}

BOOST_AUTO_TEST_SUITE_END()
