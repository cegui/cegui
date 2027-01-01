/***********************************************************************
 *    created:    21/5/2013
 *    author:     Timotei Dolean
 *************************************************************************/
/***************************************************************************
 *   Copyright (C) 2004 - 2013 Paul D Turner & The CEGUI Development Team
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

#include "TestContext.h"
#include <vector>
#include <iostream>

#include "CEGUI/CEGUI.h"

using namespace CEGUI;

struct InputInjectionFixture : TestContext
{
    InputInjectionFixture() :
        TestContext(Sizef(100, 100)),
        d_buttonHandledCount(0),
        d_windowHandledCount(0),
        d_guiContext(&d_context)
    {
        d_guiContext->setDefaultFont("DejaVuSans-12");

        d_window = WindowManager::getSingleton().createWindow("DefaultWindow");
        d_window->setPosition(UVector2(cegui_reldim(0.0f), cegui_reldim(0.0f)));
        d_window->setSize(USize(cegui_reldim(1.0f), cegui_reldim(1.0f)));

        d_button = WindowManager::getSingleton().createWindow("CEGUI/PushButton");
        d_button->setPosition(UVector2(cegui_reldim(0.2f), cegui_reldim(0.2f)));
        d_button->setSize(USize(cegui_reldim(0.2f), cegui_reldim(0.2f)));

        d_editbox = static_cast<Editbox*>(WindowManager::getSingleton().createWindow("TaharezLook/Editbox"));
        d_editbox->setPosition(UVector2(cegui_reldim(0.9f), cegui_reldim(0.9f)));
        d_editbox->setSize(USize(cegui_reldim(0.1f), cegui_reldim(0.1f)));

        d_window->addChild(d_editbox);
        d_window->addChild(d_button);

        d_guiContext->setRootWindow(d_window);

        d_windowConnections.push_back(
            d_window->subscribeEvent(Window::EventClick,
                Event::Subscriber(&InputInjectionFixture::handleWindowEvent, this))
            );
        d_buttonConnections.push_back(
            d_button->subscribeEvent(PushButton::EventClicked,
                Event::Subscriber(&InputInjectionFixture::handleButtonEvent, this))
            );
    }

    ~InputInjectionFixture()
    {
        disconnectConnections(d_windowConnections);
        disconnectConnections(d_buttonConnections);
    }

    bool handleButtonEvent(const EventArgs&)
    {
        ++d_buttonHandledCount;
        return true;
    }

    bool handleWindowEvent(const EventArgs&)
    {
        ++d_windowHandledCount;
        return true;
    }

    void disconnectConnections(std::vector<Event::Connection>& connections)
    {
        for(std::vector<Event::Connection>::iterator itor = connections.begin();
            itor != connections.end(); ++itor)
        {
            (*itor)->disconnect();
        }
    }

    int d_buttonHandledCount;
    int d_windowHandledCount;

    Window* d_window;
    Window* d_button;
    Editbox* d_editbox;

    GUIContext* d_guiContext;

    std::vector<Event::Connection> d_windowConnections;
    std::vector<Event::Connection> d_buttonConnections;
};

//----------------------------------------------------------------------------//
static void doClick(GUIContext* ctx, float position_x, float position_y)
{
    BOOST_TEST_REQUIRE(ctx->injectMousePosition(position_x, position_y));
    BOOST_TEST_REQUIRE(ctx->injectMouseButtonDown(MouseButton::Left));
    BOOST_TEST_REQUIRE(ctx->injectMouseButtonUp(MouseButton::Left));
}

static void pressKey(GUIContext* ctx, Key::Scan key)
{
    BOOST_TEST_REQUIRE(ctx->injectKeyDown(key));
    ctx->injectKeyUp(key);
}

static void pressKeyWithControl(GUIContext* ctx, Key::Scan key)
{
    ctx->injectKeyDown(Key::Scan::LeftControl);
    pressKey(ctx, key);
    ctx->injectKeyUp(Key::Scan::LeftControl);
}

//----------------------------------------------------------------------------//
BOOST_FIXTURE_TEST_SUITE(InputInjectionTests, InputInjectionFixture)

BOOST_AUTO_TEST_CASE(OneClickOnWindow)
{
    // we check for both: a) being handled, b) have the expected final result
    BOOST_TEST_REQUIRE(d_guiContext->injectMouseButtonClick(MouseButton::Left));

    BOOST_TEST_REQUIRE(d_windowHandledCount == 1);
    BOOST_TEST_REQUIRE(d_buttonHandledCount == 0);
}

BOOST_AUTO_TEST_CASE(MultipleClicksOnWindow)
{
    BOOST_TEST_REQUIRE(d_guiContext->injectMouseButtonClick(MouseButton::Left));
    BOOST_TEST_REQUIRE(d_guiContext->injectMouseButtonClick(MouseButton::Left));

    BOOST_TEST_REQUIRE(d_windowHandledCount == 2);
    BOOST_TEST_REQUIRE(d_buttonHandledCount == 0);
}

BOOST_AUTO_TEST_CASE(OneClickOnButton)
{
    doClick(d_guiContext, 30.0f, 30.0f);

    BOOST_TEST_REQUIRE(d_windowHandledCount == 0);
    BOOST_TEST_REQUIRE(d_buttonHandledCount == 1);
}

BOOST_AUTO_TEST_CASE(InsertSimpleText)
{
    // focus the editbox
    doClick(d_guiContext, 91.0f, 91.0f);

    BOOST_TEST_REQUIRE(d_guiContext->injectChar('W'));
    BOOST_TEST_REQUIRE(d_guiContext->injectChar('o'));
    BOOST_TEST_REQUIRE(d_guiContext->injectChar('W'));

    BOOST_TEST_REQUIRE(d_editbox->getText() == "WoW");
}

BOOST_AUTO_TEST_CASE(DeleteTextWithBackspace)
{
    // focus the editbox
    doClick(d_guiContext, 91.0f, 91.0f);

    BOOST_TEST_REQUIRE(d_guiContext->injectChar('W'));
    BOOST_TEST_REQUIRE(d_guiContext->injectChar('o'));
    BOOST_TEST_REQUIRE(d_guiContext->injectChar('k'));
    pressKey(d_guiContext, Key::Scan::Backspace);
    BOOST_TEST_REQUIRE(d_guiContext->injectChar('W'));

    BOOST_TEST_REQUIRE(d_editbox->getText() == "WoW");
}

BOOST_AUTO_TEST_CASE(DeleteTextWithDelete)
{
    // focus the editbox
    doClick(d_guiContext, 91.0f, 91.0f);

    BOOST_TEST_REQUIRE(d_guiContext->injectChar('W'));
    BOOST_TEST_REQUIRE(d_guiContext->injectChar('o'));
    BOOST_TEST_REQUIRE(d_guiContext->injectChar('k'));
    BOOST_TEST_REQUIRE(d_guiContext->injectChar('W'));
    pressKey(d_guiContext, Key::Scan::ArrowLeft);
    pressKey(d_guiContext, Key::Scan::ArrowLeft);
    pressKey(d_guiContext, Key::Scan::DeleteKey);

    BOOST_TEST_REQUIRE(d_editbox->getText() == "WoW");
}

BOOST_AUTO_TEST_CASE(MouseSelectAllTextCopyAndPaste)
{
    // focus the editbox
    doClick(d_guiContext, 91.0f, 91.0f);

    d_editbox->setText("WoW rocks");

    // select all text
    BOOST_TEST_REQUIRE(d_guiContext->injectMouseButtonTripleClick(MouseButton::Left));
    BOOST_TEST_REQUIRE(d_editbox->getSelectionLength() == 9);

    pressKeyWithControl(d_guiContext, Key::Scan::C);

    // deselect the text
    d_editbox->setSelection(0, 0);

    pressKeyWithControl(d_guiContext, Key::Scan::V);

    BOOST_TEST_REQUIRE(d_editbox->getText() == "WoW rocksWoW rocks");
}

BOOST_AUTO_TEST_CASE(MouseSelectWordAndDelete)
{
    // focus the editbox
    doClick(d_guiContext, 92.0f, 92.0f);

    d_editbox->setText("WoW rocks");

    // select 'WoW'
    BOOST_TEST_REQUIRE(d_guiContext->injectMouseButtonDoubleClick(MouseButton::Left));
    BOOST_TEST_REQUIRE(d_editbox->getSelectionLength() == 3);
    pressKey(d_guiContext, Key::Scan::DeleteKey);
    BOOST_TEST_REQUIRE(d_editbox->getText() == " rocks");
}

BOOST_AUTO_TEST_CASE(KeyboardSelectCharactersAndDelete)
{
    // focus the editbox
    doClick(d_guiContext, 91.0f, 91.0f);

    d_editbox->setText("WoW rocks");

    // select 'WoW'
    d_guiContext->injectKeyDown(Key::Scan::LeftShift);
    pressKey(d_guiContext, Key::Scan::ArrowRight);
    pressKey(d_guiContext, Key::Scan::ArrowRight);
    pressKey(d_guiContext, Key::Scan::ArrowRight);
    pressKey(d_guiContext, Key::Scan::ArrowRight);

    BOOST_TEST_REQUIRE(d_editbox->getSelectionLength() == 4);
    d_guiContext->injectKeyUp(Key::Scan::LeftShift);
    pressKey(d_guiContext, Key::Scan::DeleteKey);
    BOOST_TEST_REQUIRE(d_editbox->getText() == "rocks");
}

BOOST_AUTO_TEST_CASE(KeyboardSelectWordAndDelete)
{
    // focus the editbox
    doClick(d_guiContext, 91.0f, 91.0f);

    d_editbox->setText("WoW rocks");

    // select 'WoW'
    d_guiContext->injectKeyDown(Key::Scan::LeftShift);
    d_guiContext->injectKeyDown(Key::Scan::LeftControl);
    pressKey(d_guiContext, Key::Scan::ArrowRight);

    BOOST_TEST_REQUIRE(d_editbox->getSelectionLength() == 4);
    d_guiContext->injectKeyUp(Key::Scan::LeftControl);
    d_guiContext->injectKeyUp(Key::Scan::LeftShift);
    pressKey(d_guiContext, Key::Scan::DeleteKey);
    BOOST_TEST_REQUIRE(d_editbox->getText() == "rocks");
}

BOOST_AUTO_TEST_CASE(MouseButtonUpWithoutDownIsNoClick)
{
    int clickCount = 0;
    Window* const label = d_window->createChild("TaharezLook/Label");
    label->setArea(cegui_reldim(0.5f), cegui_reldim(0.5f), cegui_reldim(0.2f), cegui_reldim(0.2f));
    label->subscribeEvent(Window::EventClick, [&clickCount] { ++clickCount; });
    d_guiContext->injectMousePosition(60.0f, 60.0f);
    d_guiContext->injectMouseButtonDown(MouseButton::Left);
    d_guiContext->injectMouseButtonUp(MouseButton::Left);
    BOOST_TEST_REQUIRE(clickCount == 1);

    // The mouse button was pressed outside of the application
    d_guiContext->injectMouseButtonUp(MouseButton::Left);
    BOOST_TEST_REQUIRE(clickCount == 1);
}

BOOST_AUTO_TEST_CASE(CheckboxOfADisabledParentIgnoresKeys)
{
    auto checkbox = static_cast<ToggleButton*>(d_window->createChild("TaharezLook/Checkbox"));
    checkbox->activate();
    pressKey(d_guiContext, Key::Scan::Return);
    BOOST_TEST_REQUIRE(checkbox->isSelected());

    d_window->disable();
    d_guiContext->injectKeyDown(Key::Scan::Return);
    d_guiContext->injectKeyUp(Key::Scan::Return);
    BOOST_TEST_REQUIRE(checkbox->isSelected());
}

BOOST_AUTO_TEST_CASE(RemovedWindowDoesNotSendTheInputToItsParent)
{
    struct Input
    {
        const String& event;
        void (*inject)(GUIContext&);
    };
    const Input inputs[] = {
        { Window::EventCursorMove, [](GUIContext& context) { context.injectMousePosition(60.f, 60.f); } },
        { Window::EventScroll, [](GUIContext& context) { context.injectMouseWheelChange(1.f); } },
        { Window::EventClick, [](GUIContext& context) { context.injectMouseButtonClick(MouseButton::Left); } },
        { Window::EventDoubleClick, [](GUIContext& context) { context.injectMouseButtonDoubleClick(MouseButton::Left); } },
        { Window::EventTripleClick, [](GUIContext& context) { context.injectMouseButtonTripleClick(MouseButton::Left); } },
        { Window::EventMouseButtonDown, [](GUIContext& context) { context.injectMouseButtonDown(MouseButton::Right); } },
        { Window::EventMouseButtonUp, [](GUIContext& context) { context.injectMouseButtonUp(MouseButton::Right); } },
        { Window::EventKeyDown, [](GUIContext& context) { context.injectKeyDown(Key::Scan::F5); } },
        { Window::EventKeyUp, [](GUIContext& context) { context.injectKeyUp(Key::Scan::F5); } },
        { Window::EventCharacterKey, [](GUIContext& context) { context.injectChar('a'); } }
    };

    GUIContext& context = d_window->getGUIContext();
    for (const Input& input : inputs)
    {
        BOOST_TEST_CONTEXT(input.event)
        {
            Window* const parent = d_window->createChild("TaharezLook/FrameWindow");
            Window* const child = parent->createChild("TaharezLook/FrameWindow");
            for (Window* const window : { parent, child })
            {
                window->setSize(USize(cegui_absdim(100.f), cegui_absdim(100.f)));
                window->setCursorInputPropagationEnabled(true);
            }
            context.injectMousePosition(50.f, 50.f);
            child->activate();

            int parentCount = 0;
            int childCount = 0;
            parent->subscribeEvent(input.event, [&]() { ++parentCount; });
            child->subscribeEvent(input.event, [&](const EventArgs&)
            {
                ++childCount;
                d_window->removeChild(parent);
                return false;
            });
            input.inject(context);
            BOOST_TEST(childCount == 1);
            BOOST_TEST(parentCount == 0);
            WindowManager::getSingleton().destroyWindow(parent);
        }
    }
}

BOOST_AUTO_TEST_CASE(WindowIsRedrawnIfItsChildTakesTheFocus)
{
    Window* const child = d_editbox->createChild("TaharezLook/Editbox");
    d_editbox->activate();
    BOOST_TEST_REQUIRE(d_editbox->isFocused());

    int invalidatedCount = 0;
    const Event::ScopedConnection connection = d_editbox->subscribeEvent(Window::EventInvalidated, [&]() { ++invalidatedCount; });
    child->activate();
    BOOST_TEST(child->isFocused());
    BOOST_TEST(!d_editbox->isFocused());
    BOOST_TEST(invalidatedCount > 0);
}

BOOST_AUTO_TEST_CASE(BackspaceWhileShiftIsHeld)
{
    doClick(d_guiContext, 91.0f, 91.0f);

    BOOST_TEST_REQUIRE(d_guiContext->injectChar('W'));
    d_guiContext->injectKeyDown(Key::Scan::LeftShift);
    pressKey(d_guiContext, Key::Scan::Backspace);
    d_guiContext->injectKeyUp(Key::Scan::LeftShift);

    BOOST_TEST(d_editbox->getText().empty());
}

BOOST_AUTO_TEST_SUITE_END()
